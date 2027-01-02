#include "dsp/AudioScope.h"

#include <algorithm>
#include <cmath>

namespace lyra::dsp {

namespace {
constexpr double kPi = 3.14159265358979323846;

void fft(std::vector<float> &re, std::vector<float> &im) {
    const int n = int(re.size());
    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) { std::swap(re[i], re[j]); std::swap(im[i], im[j]); }
    }
    for (int len = 2; len <= n; len <<= 1) {
        const double ang = -2.0 * kPi / len;
        const double wr = std::cos(ang), wi = std::sin(ang);
        for (int i = 0; i < n; i += len) {
            double cr = 1.0, ci = 0.0;
            for (int k = 0; k < len / 2; ++k) {
                const int a = i + k, b = a + len / 2;
                const float tr = float(re[b] * cr - im[b] * ci);
                const float ti = float(re[b] * ci + im[b] * cr);
                re[b] = re[a] - tr;  im[b] = im[a] - ti;
                re[a] += tr;         im[a] += ti;
                const double t = cr * wr - ci * wi;
                ci = cr * wi + ci * wr;
                cr = t;
            }
        }
    }
}
}  // namespace

// ── Feed ────────────────────────────────────────────────────────────────────

AudioScopeFeed::AudioScopeFeed() {
    for (Ring &r : ring_) {
        r.v = std::make_unique<std::atomic<float>[]>(kRing);
        for (int i = 0; i < kRing; ++i) r.v[i].store(0.0f, std::memory_order_relaxed);
    }
}

void AudioScopeFeed::feedRx(const double *lr, int frames, double gain) noexcept {
    if (!on() || !lr || frames <= 0) return;
    Ring &a = ring_[Rx1], &b = ring_[Rx2];
    const std::uint64_t c = a.count.load(std::memory_order_relaxed);
    for (int i = 0; i < frames; ++i) {
        const int k = int((c + i) & (kRing - 1));
        a.v[k].store(float(lr[2 * i] * gain), std::memory_order_relaxed);
        b.v[k].store(float(lr[2 * i + 1] * gain), std::memory_order_relaxed);
    }
    a.count.store(c + frames, std::memory_order_release);
    b.count.store(c + frames, std::memory_order_release);
}

void AudioScopeFeed::feedTx(const double *mono, int n) noexcept {
    if (!on() || !mono || n <= 0) return;
    Ring &r = ring_[Tx];
    const std::uint64_t c = r.count.load(std::memory_order_relaxed);
    for (int i = 0; i < n; ++i)
        r.v[int((c + i) & (kRing - 1))].store(float(mono[i]), std::memory_order_relaxed);
    r.count.store(c + n, std::memory_order_release);
}

void AudioScopeFeed::latest(Source s, int n, std::vector<float> &out) const {
    n = std::clamp(n, 0, kRing / 2);            // the writer stays well clear
    out.resize(std::size_t(n));
    const std::uint64_t c = written(s);
    for (int i = 0; i < n; ++i) {
        const std::uint64_t back = std::uint64_t(n - i);
        out[std::size_t(i)] = back > c ? 0.0f
            : ring_[s].v[int((c - back) & (kRing - 1))].load(std::memory_order_relaxed);
    }
}

// ── Analysis ────────────────────────────────────────────────────────────────

AudioScopeAnalysis::AudioScopeAnalysis()
    : win_(kFft), re_(kFft), im_(kFft), pow_(kBins), slow_(kBins),
      db_(kBins), peak_(kBins) {
    for (int i = 0; i < kFft; ++i)
        win_[i] = float(0.5 - 0.5 * std::cos(2.0 * kPi * i / kFft));
    reset();
}

void AudioScopeAnalysis::reset() {
    std::fill(pow_.begin(), pow_.end(), 0.0);
    std::fill(slow_.begin(), slow_.end(), 0.0);
    std::fill(db_.begin(), db_.end(), float(kFloorDb));
    clearPeak();
    fresh_ = true;
}

void AudioScopeAnalysis::clearPeak() {
    std::fill(peak_.begin(), peak_.end(), float(kFloorDb));
}

void AudioScopeAnalysis::update(const std::vector<float> &x, double smooth,
                                double peakFallDb) {
    if (int(x.size()) < kFft) return;
    const float *p = x.data() + (x.size() - kFft);
    for (int i = 0; i < kFft; ++i) { re_[i] = p[i] * win_[i]; im_[i] = 0.0f; }
    fft(re_, im_);
    const double norm = 4.0 / kFft;             // Hann: a sine reads its peak
    const double s = fresh_ ? 0.0 : std::clamp(smooth, 0.0, 0.95);
    const double l = fresh_ ? 0.0 : 0.97;
    for (int i = 0; i < kBins; ++i) {
        const double m2 = (double(re_[i]) * re_[i] + double(im_[i]) * im_[i])
                        * norm * norm;
        pow_[i]  = s * pow_[i] + (1.0 - s) * m2;
        slow_[i] = l * slow_[i] + (1.0 - l) * m2;
        db_[i]   = float(std::max(kFloorDb, 10.0 * std::log10(pow_[i] + 1e-14)));
        peak_[i] = float(std::max(double(db_[i]), peak_[i] - peakFallDb));
    }
    fresh_ = false;
}

AudioScopeAnalysis::Tone AudioScopeAnalysis::strongest(int rate) const {
    Tone t;
    int best = 0;
    for (int i = 2; i < kBins - 1; ++i)          // not the DC corner
        if (best == 0 || db_[i] > db_[best]) best = i;
    if (best == 0 || db_[best] < -100.0f) return t;
    const double a = db_[best - 1], b = db_[best], c = db_[best + 1];
    const double d = a - 2.0 * b + c;
    const double off = std::abs(d) > 1e-9 ? std::clamp(0.5 * (a - c) / d, -0.5, 0.5) : 0.0;
    t.hz = (best + off) * binHz(rate);
    t.db = b - 0.25 * (a - c) * off;
    return t;
}

std::vector<AudioScopeAnalysis::Tone>
AudioScopeAnalysis::peaks(const std::vector<float> &d, int rate, double maxHz,
                          int count, double apartHz, double riseDb) {
    std::vector<Tone> out;
    const double bw = binHz(rate);
    const int end = std::min(int(d.size()) - 1, int(maxHz / bw));
    float top = float(kFloorDb);
    for (int i = 2; i < end; ++i) top = std::max(top, d[i]);
    if (top < -100.0f) return out;
    std::vector<int> cand;
    for (int i = 2; i < end; ++i) {
        if (d[i] < top - 50.0f || d[i] < d[i - 1] || d[i] <= d[i + 1]) continue;
        // Walk out each way until higher ground; the dip on the way must be
        // deep enough, or this is only a ripple on a bigger peak.
        auto stands = [&](int dir) {
            float low = d[i];
            for (int k = i + dir; k >= 0 && k <= end; k += dir) {
                low = std::min(low, d[k]);
                if (d[i] - low >= riseDb) return true;
                if (d[k] > d[i]) return false;
            }
            return false;
        };
        if (stands(-1) && stands(1)) cand.push_back(i);
    }
    std::sort(cand.begin(), cand.end(), [&](int a, int b) { return d[a] > d[b]; });
    for (int i : cand) {
        const double a = d[i - 1], b = d[i], c = d[i + 1], q = a - 2.0 * b + c;
        const double off = std::abs(q) > 1e-9 ? std::clamp(0.5 * (a - c) / q, -0.5, 0.5) : 0.0;
        const double hz = (i + off) * bw;
        bool near = false;
        for (const Tone &t : out) near = near || std::abs(t.hz - hz) < apartHz;
        if (near) continue;
        out.push_back({hz, b - 0.25 * (a - c) * off});
        if (int(out.size()) >= count) break;
    }
    return out;
}

bool AudioScopeAnalysis::reach(int rate, double downDb, double *loHz,
                               double *hiHz) const {
    // About 60 Hz wide, so one stray bin does not count as audio.
    constexpr int kHalf = 2;
    std::vector<double> v(kBins, 0.0);
    double top = 0.0;
    for (int i = kHalf; i < kBins - kHalf; ++i) {
        double a = 0.0;
        for (int k = -kHalf; k <= kHalf; ++k) a += slow_[i + k];
        v[i] = a / (2 * kHalf + 1);
        top = std::max(top, v[i]);
    }
    if (top < 1e-10) return false;
    const double lim = top * std::pow(10.0, -downDb / 10.0);
    int lo = -1, hi = -1;
    for (int i = kHalf; i < kBins - kHalf; ++i)
        if (v[i] >= lim) { if (lo < 0) lo = i; hi = i; }
    if (lo < 0) return false;
    if (loHz) *loHz = lo * binHz(rate);
    if (hiHz) *hiHz = hi * binHz(rate);
    return true;
}

void AudioScopeAnalysis::levels(const std::vector<float> &x, double *peakDb,
                                double *avgDb) {
    double pk = 0.0, sq = 0.0;
    for (float f : x) { pk = std::max(pk, std::abs(double(f))); sq += double(f) * f; }
    const double rms = x.empty() ? 0.0 : std::sqrt(sq / double(x.size()));
    auto db = [](double v) { return v < 1e-7 ? kFloorDb : 20.0 * std::log10(v); };
    if (peakDb) *peakDb = db(pk);
    if (avgDb)  *avgDb  = db(rms);
}

int AudioScopeAnalysis::trigger(const std::vector<float> &x, int span) {
    const int last = int(x.size()) - span;
    if (last <= 0) return 0;
    // Must first go clearly below zero, so noise near zero does not fire it.
    float pk = 0.0f;
    for (float f : x) pk = std::max(pk, std::abs(f));
    const float arm = -0.15f * pk;
    int cross = -1;
    for (int i = last; i > 0; --i) {
        if (cross < 0) {
            if (x[i - 1] < 0.0f && x[i] >= 0.0f) cross = i;
        } else if (x[i] <= arm) {
            return cross;
        } else if (x[i - 1] < 0.0f && x[i] >= 0.0f) {
            cross = i;
        }
    }
    return last;
}

}  // namespace lyra::dsp
