#include "KiwiAudio.h"

#include <algorithm>
#include <cmath>

namespace lyra::kiwi {

KiwiAudio::KiwiAudio() : kernel_(size_t(kPhases + 1) * kTaps) {
    constexpr double kPi = 3.14159265358979323846;
    constexpr double kCut = 0.94;       // of the input Nyquist
    for (int p = 0; p <= kPhases; ++p) {
        double sum = 0.0;
        float *k = &kernel_[size_t(p) * kTaps];
        for (int t = 0; t < kTaps; ++t) {
            const double x = t - (kTaps / 2 - 1) - double(p) / kPhases;
            const double s = std::abs(x) < 1e-9
                ? kCut : std::sin(kPi * kCut * x) / (kPi * x);
            const double w = std::abs(x) >= kTaps / 2 ? 0.0
                : 0.42 + 0.5 * std::cos(2 * kPi * x / kTaps)
                      + 0.08 * std::cos(4 * kPi * x / kTaps);
            k[t] = float(s * w);
            sum += k[t];
        }
        for (int t = 0; t < kTaps; ++t) k[t] = float(k[t] / sum);
    }
}

void KiwiAudio::setInputRate(double hz) {
    std::lock_guard<std::mutex> lk(mtx_);
    if (hz >= 4000.0 && hz <= 96000.0) inRate_ = hz;
}

void KiwiAudio::clear() {
    std::lock_guard<std::mutex> lk(mtx_);
    buf_.clear();
    pos_ = trim_ = 0.0;
    filling_ = true;
    fade_ = last_ = 0.0f;
    level_.store(0.0, std::memory_order_relaxed);
}

double KiwiAudio::bufferedSec() const {
    std::lock_guard<std::mutex> lk(mtx_);
    return fillLocked() / inRate_;
}

void KiwiAudio::push(const float *x, int n) {
    if (!x || n <= 0) return;
    std::lock_guard<std::mutex> lk(mtx_);
    buf_.insert(buf_.end(), x, x + n);
    // A burst after a network hiccup: jump back to the normal delay.
    if (fillLocked() > kMaxSec * inRate_) {
        buf_.erase(buf_.begin(),
                   buf_.end() - std::ptrdiff_t(kTargetSec * inRate_));
        pos_ = 0.0;
        fade_ = 0.0f;
    }
}

void KiwiAudio::pull(std::int16_t *lr, int frames) {
    if (!lr || frames <= 0) return;
    std::lock_guard<std::mutex> lk(mtx_);
    const float gain = float(gain_.load(std::memory_order_relaxed));
    if (filling_ && fillLocked() >= kTargetSec * inRate_) filling_ = false;

    // Below target = play a hair slower, above = faster; 0.5 % at most.
    const double err = fillLocked() / (kTargetSec * inRate_) - 1.0;
    trim_ += 0.02 * (std::clamp(0.01 * err, -0.005, 0.005) - trim_);
    const double step = inRate_ / kOutRate * (1.0 + (filling_ ? 0.0 : trim_));
    constexpr float kFade = 1.0f / 480.0f;      // 10 ms

    double sum = 0.0;
    for (int f = 0; f < frames; ++f) {
        float y;
        const size_t i = size_t(pos_);
        if (!filling_ && i + kTaps < buf_.size()) {
            const double ph = (pos_ - double(i)) * kPhases;
            const int    p  = int(ph);
            const float  a  = float(ph - p);
            const float *k0 = &kernel_[size_t(p) * kTaps];
            const float *k1 = k0 + kTaps;
            const float *x  = &buf_[i];
            y = 0.0f;
            for (int t = 0; t < kTaps; ++t)
                y += x[t] * (k0[t] + a * (k1[t] - k0[t]));
            pos_ += step;
            fade_ = std::min(1.0f, fade_ + kFade);
            y *= fade_;
            last_ = y;
        } else {                        // ran dry: ease out, then refill
            filling_ = true;
            fade_ = 0.0f;
            last_ *= 0.99f;
            y = last_;
        }
        y = std::clamp(y * gain, -1.0f, 1.0f);
        sum += double(y) * y;
        lr[2 * f] = lr[2 * f + 1] = std::int16_t(y * 32767.0f);
    }
    level_.store(std::sqrt(sum / frames), std::memory_order_relaxed);

    const size_t used = size_t(pos_);
    if (used > 4096 || used >= buf_.size()) {
        const size_t cut = std::min(used, buf_.size());
        buf_.erase(buf_.begin(), buf_.begin() + std::ptrdiff_t(cut));
        pos_ -= double(cut);
    }
}

}  // namespace lyra::kiwi
