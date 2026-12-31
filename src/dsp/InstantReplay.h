// Copyright (C) 2026 Brent Crier (N9BC) - part of Lyra (GPLv3+) per NOTICE.md
//
// Instant replay: hears again what was just received.  Keeps the last two
// minutes of the receive audio in memory and plays from it in place of the
// live audio, which goes on being kept meanwhile.
//
// process() runs on the audio thread only: no locks, no allocation, no disk.
// The rest is called on the main thread.  Nothing is kept until enable(), and
// disable() gives the memory back.
#pragma once

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <thread>
#include <vector>

namespace lyra::dsp {

class InstantReplay {
public:
    static constexpr int kStepSec = 15;    // each press goes back this much more
    static constexpr int kMaxSec  = 60;    // and never further than this
    static constexpr int kKeepSec = 120;   // room to keep a minute while playing it

    void enable(int rate) {
        if (enabled_.load(std::memory_order_relaxed) || rate <= 0) return;
        rate_ = rate;
        cap_  = std::int64_t(rate) * kKeepSec;
        ring_.assign(static_cast<std::size_t>(cap_ * 2), 0.0f);
        gain_.assign(static_cast<std::size_t>(cap_ / kGainStep + 1), 1.0f);
        // Never freed or moved: the caller may still be reading the last block.
        if (out_.empty()) out_.assign(static_cast<std::size_t>(kMaxBlock * 2), 0.0);
        presses_.store(0, std::memory_order_relaxed);   // pressed while off
        enabled_.store(true);
    }
    // Stop keeping audio and free the memory.  The audio thread never waits;
    // this waits for a block already in process(), a few microseconds.
    void disable() {
        if (!enabled_.load(std::memory_order_relaxed)) return;
        enabled_.store(false);
        while (busy_.load()) std::this_thread::yield();
        std::vector<float>().swap(ring_);
        std::vector<float>().swap(gain_);
        cap_ = head_ = pos_ = end_ = 0;
        back_ = 0;
        fade_ = kFade;
        playing_ = false;
        written_.store(0, std::memory_order_relaxed);
        presses_.store(0, std::memory_order_relaxed);
        shown_.store(0, std::memory_order_relaxed);
        stop_.store(false, std::memory_order_relaxed);
    }
    bool enabled() const { return enabled_.load(std::memory_order_relaxed); }
    void press() { presses_.fetch_add(1, std::memory_order_relaxed); }
    // Back to live.  Holds even if no audio arrives for a while: a Protocol 2
    // radio sends none while transmitting, and the replay must not resume.
    void stop() {
        presses_.store(0, std::memory_order_relaxed);
        stop_.store(true, std::memory_order_relaxed);
    }
    // How far back the replay started, or 0 while the audio is live.
    int backSec() const {
        return stop_.load(std::memory_order_relaxed)
                   ? 0 : shown_.load(std::memory_order_relaxed);
    }

    // The last maxSec of receive audio (less if less is kept), oldest first,
    // as mono with the AF gain taken back out.  Main thread.  The audio thread
    // goes on writing meanwhile, a good second behind what is read here.
    std::vector<float> copyMono(int maxSec) const {
        std::vector<float> mono;
        if (!enabled_.load(std::memory_order_acquire)) return mono;
        const std::int64_t end = written_.load(std::memory_order_acquire);
        const std::int64_t n = std::min({end, std::int64_t(maxSec) * rate_,
                                         cap_ - rate_});
        mono.resize(static_cast<std::size_t>(n));
        for (std::int64_t i = 0; i < n; ++i) {
            const std::int64_t f = (end - n + i) % cap_;
            const float g = gain_[static_cast<std::size_t>(f / kGainStep)];
            const std::size_t at = static_cast<std::size_t>(f) * 2;
            mono[static_cast<std::size_t>(i)] =
                0.5f * (ring_[at] + ring_[at + 1]) / g;
        }
        // Held up for over a second: the oldest part may have been replaced.
        const std::int64_t over = std::min(
            n, written_.load(std::memory_order_acquire) + kMaxBlock - cap_ - (end - n));
        if (over > 0) mono.erase(mono.begin(), mono.begin() + over);
        return mono;
    }

    // One block of stereo frames in, the block to be heard out.  Transmitting
    // ends a replay, and is not kept: 15 seconds back is 15 of receiving.
    // afGain is the listening gain already in the audio, for copyMono().
    const double *process(const double *audio, int n, bool transmitting,
                          double afGain = 1.0) {
        if (n <= 0 || n > kMaxBlock) return audio;
        // Raised before enabled_ is read, so disable() cannot free under us.
        const Busy busy(busy_);
        if (!enabled_.load()) return audio;
        const bool stopped = stop_.exchange(false, std::memory_order_relaxed);
        const int presses  = presses_.exchange(0, std::memory_order_relaxed);
        if (transmitting) {
            playing_ = false;
            fade_ = kFade;
            shown_.store(0, std::memory_order_relaxed);
            return audio;
        }
        if (stopped && playing_) { playing_ = false; fade_ = 0; }
        for (int i = 0; i < presses; ++i) {
            if (!playing_) { end_ = head_; back_ = 0; playing_ = true; }
            // No further than there is: just after Start there may be less.
            const auto kept = static_cast<int>(
                std::min<std::int64_t>((end_ + rate_ - 1) / rate_, kMaxSec));
            back_ = std::min(back_ + kStepSec, kept);
            pos_  = end_ - std::int64_t(back_) * rate_;
            fade_ = 0;
        }
        for (int f = 0; f < n; ++f, ++head_) {
            const std::size_t at = static_cast<std::size_t>(head_ % cap_) * 2;
            ring_[at]     = static_cast<float>(audio[2 * f]);
            ring_[at + 1] = static_cast<float>(audio[2 * f + 1]);
            if (f == 0 || head_ % kGainStep == 0)
                gain_[static_cast<std::size_t>(head_ % cap_ / kGainStep)] =
                    afGain > 0.0 ? static_cast<float>(afGain) : 1.0f;
        }
        written_.store(head_, std::memory_order_release);
        if (playing_) pos_ = std::max({pos_, head_ - cap_, std::int64_t(0)});
        if (!playing_ && fade_ >= kFade) {
            shown_.store(0, std::memory_order_relaxed);
            return audio;
        }
        for (int f = 0; f < n; ++f) {
            double l = audio[2 * f], r = audio[2 * f + 1];
            if (playing_ && pos_ >= end_) { playing_ = false; fade_ = 0; }
            if (playing_) {
                const std::size_t at = static_cast<std::size_t>(pos_++ % cap_) * 2;
                l = ring_[at];
                r = ring_[at + 1];
            }
            // Each jump fades in over 5 ms, or it would click.
            const double g = fade_ >= kFade ? 1.0 : double(fade_++) / kFade;
            out_[static_cast<std::size_t>(2 * f)]     = l * g;
            out_[static_cast<std::size_t>(2 * f + 1)] = r * g;
        }
        shown_.store(playing_ ? back_ : 0, std::memory_order_relaxed);
        return out_.data();
    }

private:
    static constexpr int kMaxBlock = 8192;
    static constexpr int kFade     = 240;
    static constexpr int kGainStep = 256;    // frames per kept AF gain
    struct Busy {
        explicit Busy(std::atomic<bool> &f) : flag(f) { flag.store(true); }
        ~Busy() { flag.store(false, std::memory_order_release); }
        std::atomic<bool> &flag;
    };
    std::atomic<bool> enabled_{false}, busy_{false}, stop_{false};
    std::atomic<int>  presses_{0}, shown_{0};
    std::vector<float>  ring_, gain_;
    std::atomic<std::int64_t> written_{0};   // head_, for copyMono()
    std::vector<double> out_;
    std::int64_t cap_ = 0, head_ = 0, pos_ = 0, end_ = 0;   // in frames
    int  rate_ = 48000, back_ = 0, fade_ = kFade;
    bool playing_ = false;
};

}  // namespace lyra::dsp
