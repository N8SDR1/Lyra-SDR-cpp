// Lyra — Audio Scope: a listen-only copy of the audio, and what it measures.
//
// AudioScopeFeed is filled by the audio threads (one writer for receive, one
// for transmit) and read by the panel.  It never blocks and never changes the
// audio.  While the panel is closed it is off and costs one flag read.
//
// AudioScopeAnalysis is plain maths on a copied block.  No Qt, no threads.
#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

namespace lyra::dsp {

class AudioScopeFeed {
public:
    static constexpr int kRate = 48000;
    static constexpr int kRing = 1 << 15;       // 0.68 s

    enum Source { Rx1, Rx2, Tx, kSources };

    AudioScopeFeed();

    void setOn(bool on) { on_.store(on, std::memory_order_relaxed); }
    bool on() const { return on_.load(std::memory_order_relaxed); }

    // Receive thread: left = RX1, right = RX2 (the same as RX1 with SUB off).
    void feedRx(const double *lr, int frames, double gain) noexcept;
    // Transmit thread: finished audio, mono.
    void feedTx(const double *mono, int n) noexcept;

    // Panel: samples written so far, and the newest `n` of them (n <= kRing/2).
    std::uint64_t written(Source s) const {
        return ring_[s].count.load(std::memory_order_acquire);
    }
    void latest(Source s, int n, std::vector<float> &out) const;

private:
    struct Ring {
        std::unique_ptr<std::atomic<float>[]> v;
        std::atomic<std::uint64_t> count{0};
    };
    Ring ring_[kSources];
    std::atomic<bool> on_{false};
};

class AudioScopeAnalysis {
public:
    static constexpr int kFft  = 4096;
    static constexpr int kBins = kFft / 2 + 1;
    static constexpr double kFloorDb = -140.0;

    AudioScopeAnalysis();

    static double binHz(int rate) { return double(rate) / kFft; }

    // Newest kFft samples in.  `smooth` 0..0.95 is how much of the old picture
    // stays; `peakFallDb` per call, 0 = the peak line stays.
    void update(const std::vector<float> &x, double smooth, double peakFallDb);
    void clearPeak();
    void reset();

    const std::vector<float> &db() const { return db_; }        // dBFS, sine = its level
    const std::vector<float> &peakDb() const { return peak_; }

    struct Tone { double hz = 0.0, db = kFloorDb; };
    Tone strongest(int rate) const;

    // The hot points: up to `count` separate peaks of `d` (db() or peakDb()),
    // strongest first, at least `apartHz` from each other and standing at
    // least `riseDb` above the dip on both sides.
    static std::vector<Tone> peaks(const std::vector<float> &d, int rate,
                                   double maxHz, int count, double apartHz,
                                   double riseDb);

    // Lowest and highest audio still within `downDb` of the strongest, from a
    // slow average.  False when there is no audio to speak of.
    bool reach(int rate, double downDb, double *loHz, double *hiHz) const;

    // Peak and average level of a block, dBFS (a full-scale sine is 0 / -3).
    static void levels(const std::vector<float> &x, double *peakDb, double *avgDb);

    // Where to start drawing `span` samples so the picture holds still: the
    // latest rising zero crossing that leaves room, or the end if there is none.
    static int trigger(const std::vector<float> &x, int span);

private:
    std::vector<float>  win_, re_, im_;
    std::vector<double> pow_, slow_;
    std::vector<float>  db_, peak_;
    bool   fresh_ = true;
};

}  // namespace lyra::dsp
