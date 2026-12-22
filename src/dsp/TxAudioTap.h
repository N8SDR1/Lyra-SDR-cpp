// Lyra — turns finished transmit blocks into 48 kHz mono for the TX monitor.
//
// Input is the modulator's output (interleaved I/Q doubles) at 48 kHz times a
// whole ratio: 1 on Protocol 1, 4 on Protocol 2.  On SSB and digital modes
// the I lane is the transmitted audio itself.  Strictly READ-ONLY on the
// input: that buffer goes to the radio next.
//
// The transmitter leaves its last block in place once it has stopped, so an
// exact repeat of a block is stale and plays as silence.
//
// TX pump thread only.  No allocation after the first block at a given ratio.

#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace lyra::dsp {

class TxAudioTap {
public:
    static constexpr int kAudioRate = 48000;
    static constexpr int kMaxFrames = 4096;

    // True for the rates process() can convert.
    static bool supports(int rate) {
        return rate >= kAudioRate && rate % kAudioRate == 0
            && rate / kAudioRate <= 8;
    }

    // n I/Q frames in, returns the mono frames written to out (at most n).
    int process(const double *iq, int n, int rate, double *out) {
        if (!iq || !out || n <= 0 || n > kMaxFrames || !supports(rate)) return 0;
        const std::size_t len = static_cast<std::size_t>(2) * n;
        const bool stale = last_.size() == len
                        && std::equal(iq, iq + len, last_.begin());
        last_.assign(iq, iq + len);

        const int r = rate / kAudioRate;
        if (r == 1) {
            for (int i = 0; i < n; ++i) out[i] = stale ? 0.0 : iq[2 * i];
            return n;
        }
        if (r != ratio_) design(r);
        const int taps = static_cast<int>(h_.size());
        int m = 0;
        for (int i = 0; i < n; ++i) {
            hist_[pos_] = hist_[pos_ + taps] = stale ? 0.0 : iq[2 * i];
            pos_ = (pos_ + 1) % taps;
            if (++phase_ < r) continue;
            phase_ = 0;
            double acc = 0.0;
            const double *x = &hist_[pos_];      // oldest .. newest
            for (int k = 0; k < taps; ++k) acc += h_[k] * x[k];
            out[m++] = acc;
        }
        return m;
    }

private:
    // Windowed-sinc low-pass at 20 kHz, unity at DC.  The widest transmit
    // filter is 10 kHz, so voice is untouched and nothing folds back onto it.
    void design(int r) {
        ratio_ = r;
        const int taps = 24 * r + 1;
        const double fc = 20000.0 / (double(kAudioRate) * r);
        const double pi = std::acos(-1.0);
        h_.assign(taps, 0.0);
        double sum = 0.0;
        for (int k = 0; k < taps; ++k) {
            const double t = k - (taps - 1) / 2.0;
            const double s = t == 0.0 ? 2.0 * fc
                                      : std::sin(2.0 * pi * fc * t) / (pi * t);
            const double a = 2.0 * pi * k / (taps - 1);
            h_[k] = s * (0.42 - 0.5 * std::cos(a) + 0.08 * std::cos(2.0 * a));
            sum += h_[k];
        }
        for (double &v : h_) v /= sum;
        hist_.assign(static_cast<std::size_t>(2) * taps, 0.0);
        pos_ = phase_ = 0;
    }

    std::vector<double> last_, h_, hist_;
    int ratio_ = 0, pos_ = 0, phase_ = 0;
};

}  // namespace lyra::dsp
