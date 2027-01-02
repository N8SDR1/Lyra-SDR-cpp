// Lyra — "Learn my voice".  See PhrotLearn.h.
//
// rotate() is the same filter the engine's phase rotator runs (phrot.c,
// Warren Pratt NR0V, GPL v3+): first-order all-pass stages in a row.

#include "tx/PhrotLearn.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace lyra::tx {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr int kTail = 30;          // blocks kept after speech: 0.3 s

void rotate(std::vector<float> &x, double rate, double hz) {
    const double g = std::tan(kPi * hz / rate), b = (g - 1.0) / (g + 1.0);
    double x1[kPhrotStages] = {}, y1[kPhrotStages] = {};
    for (float &s : x) {
        double v = s;
        for (int n = 0; n < kPhrotStages; ++n) {
            const double y = b * v + x1[n] - b * y1[n];
            x1[n] = v; y1[n] = y; v = y;
        }
        s = float(v);
    }
}

// The voice as one sideband between the filter edges: the signal and the
// same signal turned 90 degrees.  Together they give the envelope, which is
// what the transmitter has to fit under its peak.
struct Pair { std::vector<float> i, q; };

Pair sideband(const std::vector<float> &x, double rate, PhrotBand band) {
    constexpr int kHalf = 511;
    const double lo = std::clamp(band.lowHz, 20.0, 1000.0) / rate;
    const double hi = std::clamp(band.highHz, 1500.0, rate * 0.45) / rate;
    std::vector<float> c(kHalf + 1), s(kHalf + 1);
    for (int k = 0; k <= kHalf; ++k) {
        const double w = 0.42 + 0.5 * std::cos(kPi * k / (kHalf + 1))
                         + 0.08 * std::cos(2 * kPi * k / (kHalf + 1));
        c[k] = float(w * (k ? (std::sin(2 * kPi * hi * k) - std::sin(2 * kPi * lo * k)) / (kPi * k)
                            : 2 * (hi - lo)));
        s[k] = float(w * (k ? (std::cos(2 * kPi * lo * k) - std::cos(2 * kPi * hi * k)) / (kPi * k)
                            : 0.0));
    }
    Pair p{std::vector<float>(x.size(), 0.0f), std::vector<float>(x.size(), 0.0f)};
    const std::ptrdiff_t n = std::ptrdiff_t(x.size());
    for (std::ptrdiff_t t = kHalf; t + kHalf < n; ++t) {
        float a = c[0] * x[t], b = 0.0f;
        for (int k = 1; k <= kHalf; ++k) {
            const float l = x[t - k], r = x[t + k];
            a += c[k] * (l + r);
            b += s[k] * (l - r);
        }
        p.i[t] = a;
        p.q[t] = b;
    }
    return p;
}

// Loud enough to matter: within 20 dB of the strong syllables.
std::vector<int> speechBlocks(const std::vector<float> &x, int len) {
    std::vector<double> rms(x.size() / len);
    for (std::size_t b = 0; b < rms.size(); ++b) {
        double s = 0.0;
        for (int i = 0; i < len; ++i) { const double v = x[b * len + i]; s += v * v; }
        rms[b] = std::sqrt(s / len);
    }
    if (rms.empty()) return {};
    std::vector<double> o = rms;
    const auto at = o.begin() + std::ptrdiff_t(0.99 * double(o.size() - 1));
    std::nth_element(o.begin(), at, o.end());
    const double gate = *at * 0.1;
    std::vector<int> v;
    for (std::size_t b = 0; b < rms.size(); ++b)
        if (rms[b] > gate && rms[b] > 0.0) v.push_back(int(b));
    return v;
}

// The rotator delays the sound, so the speech is found again every time.
PhrotShape shapeOf(const Pair &p, int len) {
    const auto blocks = speechBlocks(p.i, len);
    double crest = 0.0, uneven = 0.0;
    for (int b : blocks) {
        double e2 = 0.0, pk = 0.0, hi = 0.0, lo = 0.0;
        for (int k = b * len; k < (b + 1) * len; ++k) {
            const double i = p.i[k], q = p.q[k], m = i * i + q * q;
            e2 += i * i; pk = std::max(pk, m);
            hi = std::max(hi, i); lo = std::max(lo, -i);
        }
        if (e2 > 0.0) crest += std::sqrt(pk / (e2 / len));
        if (hi + lo > 0.0) uneven += std::abs(hi - lo) / (hi + lo);
    }
    PhrotShape s;
    const double n = double(std::max<std::size_t>(1, blocks.size()));
    s.crestDb = crest > 0.0 ? 20.0 * std::log10(crest / n) : 0.0;
    s.uneven  = uneven / n;
    return s;
}

Pair rotated(const Pair &p, double rate, double hz) {
    Pair r = p;
    if (hz > 0.0) { rotate(r.i, rate, hz); rotate(r.q, rate, hz); }
    return r;
}

std::vector<float> cut(const std::vector<float> &x, std::size_t at, std::size_t n) {
    at = std::min(at, x.size() - std::min(x.size(), n));
    return {x.begin() + std::ptrdiff_t(at),
            x.begin() + std::ptrdiff_t(std::min(x.size(), at + n))};
}

// Where the picture is taken: steady, strong speech with a middling peak, so
// a click or a hard consonant does not stand for the whole voice.
std::size_t typicalMoment(const std::vector<float> &x, int len, std::size_t n) {
    struct Moment { std::size_t at; double power, crest; };
    std::vector<Moment> v;
    const std::size_t parts = n / std::size_t(len);
    for (std::size_t at = 0; parts && at + n <= x.size(); at += std::size_t(len)) {
        double sum = 0.0, pk = 0.0, least = 1e30;
        for (std::size_t b = 0; b < parts; ++b) {
            double s = 0.0;
            for (int k = 0; k < len; ++k) {
                const double a = x[at + b * len + k];
                s += a * a; pk = std::max(pk, std::abs(a));
            }
            sum += s; least = std::min(least, s);
        }
        if (sum > 0.0 && least > 0.25 * sum / double(parts))
            v.push_back({at, sum, pk / std::sqrt(sum)});
    }
    if (v.empty()) return 0;
    std::sort(v.begin(), v.end(), [](const Moment &a, const Moment &b) { return a.power > b.power; });
    v.resize(std::max<std::size_t>(1, v.size() / 5));
    const auto mid = v.begin() + std::ptrdiff_t(v.size() / 2);
    std::nth_element(v.begin(), mid, v.end(),
                     [](const Moment &a, const Moment &b) { return a.crest < b.crest; });
    return mid->at;
}
} // namespace

PhrotCapture &phrotCapture() {
    static PhrotCapture c;
    return c;
}

void PhrotCapture::start() {
    std::lock_guard<std::mutex> lk(m_);
    kept_.clear();
    kept_.reserve(std::size_t(kRate) * kSpeechSeconds * 2);
    fill_ = tail_ = 0;
    loud_ = 0.0;
    speech_.store(0, std::memory_order_relaxed);
    level_.store(0.0, std::memory_order_relaxed);
    clipped_.store(false, std::memory_order_relaxed);
    on_.store(true, std::memory_order_release);
}

std::vector<float> PhrotCapture::stop() {
    on_.store(false, std::memory_order_release);
    std::lock_guard<std::mutex> lk(m_);
    std::vector<float> v;
    v.swap(kept_);
    return v;
}

void PhrotCapture::feed(const double *iq, int n) noexcept {
    if (!on_.load(std::memory_order_acquire) || !iq) return;
    std::unique_lock<std::mutex> lk(m_, std::try_to_lock);
    if (!lk.owns_lock() || !on_.load(std::memory_order_relaxed)) return;
    blocks_.fetch_add(1, std::memory_order_relaxed);
    for (int i = 0; i < n; ++i) {
        const double v = iq[2 * i];
        block_[fill_++] = std::isfinite(v) ? float(v) : 0.0f;
        if (fill_ < kBlock) continue;
        fill_ = 0;
        double s = 0.0, pk = 0.0;
        for (float f : block_) { s += double(f) * f; pk = std::max(pk, std::abs(double(f))); }
        const double rms = std::sqrt(s / kBlock);
        level_.store(pk, std::memory_order_relaxed);
        if (pk >= 0.999) clipped_.store(true, std::memory_order_relaxed);
        // Speech = within 25 dB of the loudest lately (forgotten over ~10 s)
        // and above -60 dBFS.
        loud_ = std::max(rms, loud_ * 0.999);
        const bool talk = rms > loud_ * 0.056 && rms > 0.001;
        if (talk) tail_ = kTail;
        if (tail_ <= 0 || kept_.size() + kBlock > kept_.capacity()) continue;
        if (!talk) --tail_;
        kept_.insert(kept_.end(), block_, block_ + kBlock);
        if (talk) speech_.fetch_add(kBlock, std::memory_order_relaxed);
    }
}

PhrotShape measurePhrot(const std::vector<float> &voice, double rate, double hz, PhrotBand band) {
    const int len = std::max(1, int(rate / 100.0));
    return shapeOf(rotated(sideband(voice, rate, band), rate, hz), len);
}

PhrotResult learnPhrot(const std::vector<float> &voice, double rate, double nowHz,
                       PhrotBand band, const std::atomic<bool> *cancel) {
    PhrotResult r;
    const int len = std::max(1, int(rate / 100.0));
    if (speechBlocks(voice, len).size() < 500) return r;   // under 5 s of speech
    const Pair in = sideband(voice, rate, band);
    const auto stopped = [&] { return cancel && cancel->load(std::memory_order_relaxed); };

    double best = 0.0, bestDb = 1e9;
    const auto tryHz = [&](double hz) {
        hz = std::clamp(5.0 * std::round(hz / 5.0), kPhrotMinHz, kPhrotMaxHz);
        const double db = shapeOf(rotated(in, rate, hz), len).crestDb;
        if (db < bestDb) { bestDb = db; best = hz; }
    };
    constexpr int kSteps = 20;
    const double ratio = std::pow(kPhrotMaxHz / kPhrotMinHz, 1.0 / kSteps);
    for (int k = 0; k <= kSteps; ++k) {
        if (stopped()) return r;
        tryHz(kPhrotMinHz * std::pow(ratio, k));
    }
    for (double w = std::sqrt(ratio); w > 1.015; w = std::sqrt(w)) {
        const double c = best;
        if (stopped()) return r;
        tryHz(c * w);
        tryHz(c / w);
    }

    const Pair a = rotated(in, rate, nowHz), b = rotated(in, rate, best);
    r.now    = shapeOf(a, len);
    r.best   = shapeOf(b, len);
    r.bestHz = best;
    const std::size_t n = std::size_t(rate * 0.05), at = typicalMoment(a.i, len, n);
    r.nowWave  = cut(a.i, at, n);
    r.bestWave = cut(b.i, at, n);
    r.ok = !stopped();
    return r;
}

} // namespace lyra::tx
