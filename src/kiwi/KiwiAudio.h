// Lyra — audio from a remote receiver: jitter buffer and rate converter.
//
// The network side pushes mono blocks at the receiver's rate; the sound
// device pulls 48 kHz stereo.  The two clocks differ slightly, so the
// conversion ratio is nudged to keep the buffer near its target.  No Qt.
#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <vector>

namespace lyra::kiwi {

class KiwiAudio {
public:
    static constexpr int    kOutRate   = 48000;
    static constexpr double kTargetSec = 0.35;
    static constexpr double kMaxSec    = 1.5;

    KiwiAudio();

    void setInputRate(double hz);
    void push(const float *x, int n);
    void pull(std::int16_t *lr, int frames);    // always fills the block
    void clear();

    void   setGain(double g) { gain_.store(g, std::memory_order_relaxed); }
    // Level that left for the speakers, for Anti-VOX.
    double level() const { return level_.load(std::memory_order_relaxed); }
    double bufferedSec() const;

private:
    static constexpr int kTaps   = 24;
    static constexpr int kPhases = 256;
    double fillLocked() const { return double(buf_.size()) - pos_; }

    mutable std::mutex  mtx_;
    std::vector<float>  kernel_;        // (kPhases + 1) * kTaps
    std::vector<float>  buf_;           // unread input, oldest first
    double pos_     = 0.0;              // read position in buf_
    double inRate_  = 12000.0;
    double trim_    = 0.0;              // smoothed ratio correction
    bool   filling_ = true;
    float  fade_    = 0.0f;
    float  last_    = 0.0f;
    std::atomic<double> gain_{1.0};
    std::atomic<double> level_{0.0};
};

}  // namespace lyra::kiwi
