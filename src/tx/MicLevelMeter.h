// Lyra — microphone level for the VOX gate.
//
// Fed by the TX pump with the mic block AFTER the source is chosen (radio
// mic, Line In or a PC mic through VAC) and BEFORE the DSP rack, so it is
// the same on every radio.  The pump runs in receive as well.
//
// One writer (the pump thread), one reader (the Qt main-thread VOX poll).
// It only listens: the audio block is never changed.
#pragma once

#include <atomic>
#include <cmath>
#include <cstdint>

namespace lyra::tx {

class MicLevelMeter {
public:
    // Interleaved {I, Q} block.  The transmitter uses I, so I is measured.
    void feed(const double *iq, int n, double rate = 48000.0) noexcept {
        if (!iq || n <= 0) return;
        double sum = 0.0;
        for (int i = 0; i < n; ++i) sum += iq[2 * i] * iq[2 * i];
        const double rms  = std::sqrt(sum / n);
        const double prev = level_.load(std::memory_order_relaxed);
        // About 12 ms: a single click does not slam it, speech is quick.
        const double a = 1.0 - std::exp(-n / (rate * 0.0117));
        double next = prev + a * (rms - prev);
        if (!std::isfinite(next)) next = 0.0;
        level_.store(next, std::memory_order_relaxed);
        blocks_.fetch_add(1, std::memory_order_relaxed);
    }

    // Audio that must never key VOX (a program's audio over TCI).
    void feedSilence() noexcept {
        level_.store(0.0, std::memory_order_relaxed);
        blocks_.fetch_add(1, std::memory_order_relaxed);
    }

    // The mic is silenced on purpose just after key-down (mic hold): keep
    // the last level, or VOX would take the hold for the end of speech.
    void hold() noexcept { blocks_.fetch_add(1, std::memory_order_relaxed); }

    // Reader.  0 when no block arrived since the last call: a level left
    // over from a stopped stream must not hold the transmitter on.
    double read() noexcept {
        const std::uint32_t b = blocks_.load(std::memory_order_relaxed);
        const bool fresh = b != seen_;
        seen_ = b;
        return fresh ? level_.load(std::memory_order_relaxed) : 0.0;
    }

private:
    std::atomic<double>        level_{0.0};
    std::atomic<std::uint32_t> blocks_{0};
    std::uint32_t              seen_ = 0;   // reader only
};

inline MicLevelMeter &voxMicLevel() {
    static MicLevelMeter m;
    return m;
}

}  // namespace lyra::tx
