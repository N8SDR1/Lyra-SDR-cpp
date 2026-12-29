// Lyra — the quick TX monitor's copy of the operator's transmit filter.
//
// Runs on a COPY of the mic audio at 48 kHz, for the headphones only; the
// transmit chain never sees it.  Butterworth low-pass (72 dB/octave) at the
// high edge and high-pass (24 dB/octave) at the low edge.  Recursive, so it
// adds about a millisecond where a sharp FIR would add tens.
//
// setEdges() may be called from any thread.  process() is TX pump thread
// only, and never allocates.

#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>

namespace lyra::dsp {

class MonitorFilter {
public:
    // Audio passband in positive Hz.  lowHz <= 0 means no low cut.
    void setEdges(double lowHz, double highHz) {
        low_.store(lowHz, std::memory_order_relaxed);
        high_.store(highHz, std::memory_order_relaxed);
    }

    void process(double *x, int n, double gain) {
        const double lo = low_.load(std::memory_order_relaxed);
        const double hi = high_.load(std::memory_order_relaxed);
        if (lo != curLow_ || hi != curHigh_) design(lo, hi);
        for (int i = 0; i < n; ++i) {
            double v = x[i] * gain;
            for (int s = 0; s < used_; ++s) {
                Section &q = sec_[s];
                const double y = q.b0 * v + q.z1;
                q.z1 = q.b1 * v - q.a1 * y + q.z2;
                q.z2 = q.b2 * v - q.a2 * y;
                v = y;
            }
            x[i] = v;
        }
        // Silence must not decay into denormals: they are slow to compute.
        for (int s = 0; s < used_; ++s) {
            if (std::abs(sec_[s].z1) < 1e-25) sec_[s].z1 = 0.0;
            if (std::abs(sec_[s].z2) < 1e-25) sec_[s].z2 = 0.0;
        }
    }

private:
    static constexpr double kRate = 48000.0;
    static constexpr int kLowPass = 6, kHighPass = 2;   // second-order sections
    struct Section { double b0, b1, b2, a1, a2, z1, z2; };

    void design(double lo, double hi) {
        curLow_ = lo;
        curHigh_ = hi;
        used_ = 0;
        const double top = std::clamp(hi, 100.0, 20000.0);
        for (int k = 0; k < kLowPass; ++k) add(top, k, kLowPass, false);
        if (lo > 0.0)
            for (int k = 0; k < kHighPass; ++k)
                add(std::min(lo, top), k, kHighPass, true);
    }

    void add(double hz, int k, int count, bool highPass) {
        const double pi = std::acos(-1.0);
        const double w = 2.0 * pi * hz / kRate, c = std::cos(w);
        const double q = 0.5 / std::cos(pi * (2 * k + 1) / (4.0 * count));
        const double alpha = std::sin(w) / (2.0 * q), a0 = 1.0 + alpha;
        const double b = (highPass ? 1.0 + c : 1.0 - c) / a0;
        sec_[used_++] = {b / 2.0, highPass ? -b : b, b / 2.0,
                         -2.0 * c / a0, (1.0 - alpha) / a0, 0.0, 0.0};
    }

    std::atomic<double> low_{200.0}, high_{3100.0};
    double curLow_ = -1.0, curHigh_ = -1.0;
    Section sec_[kLowPass + kHighPass]{};
    int used_ = 0;
};

}  // namespace lyra::dsp
