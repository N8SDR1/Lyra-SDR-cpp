// Pulsed tune: the tune carrier switched on and off with soft edges, so an
// amplifier can be loaded at full peak power with a low average.
//
// TunePulse holds the operator's three numbers and keeps them possible: the
// generator sends nothing at all when the pulse does not fit its period.
// PulseSwr measures SWR while pulsing.  Qt-free, so it can be tested alone.
#pragma once

#include <algorithm>
#include <cmath>
#include <deque>

namespace lyra::tx {

struct TunePulse {
    static constexpr int kMinRate = 5,  kMaxRate = 50;    // per second
    static constexpr int kMinDuty = 5,  kMaxDuty = 80;    // % of the period
    static constexpr int kMinRamp = 2,  kMaxRamp = 20;    // ms, each edge
    static constexpr int kMinOff  = 10;                   // % kept silent

    bool on     = false;    // false = steady carrier
    int  rate   = 30;
    int  duty   = 25;
    int  rampMs = 6;

    // Longest full-power part that still fits beside the two edges.
    static int maxDuty(int rate, int rampMs) {
        return std::clamp(100 - kMinOff - 2 * rampMs * rate / 10,
                          kMinDuty, kMaxDuty);
    }
    static int maxRamp(int rate) {          // leaves room for kMinDuty
        return std::clamp((100 - kMinOff - kMinDuty) * 10 / (2 * rate),
                          kMinRamp, kMaxRamp);
    }
    TunePulse fitted() const {
        TunePulse p = *this;
        p.rate   = std::clamp(p.rate, kMinRate, kMaxRate);
        p.rampMs = std::clamp(p.rampMs, kMinRamp, maxRamp(p.rate));
        p.duty   = std::clamp(p.duty, kMinDuty, maxDuty(p.rate, p.rampMs));
        return p;
    }

    double periodMs() const { return 1000.0 / rate; }
    double onMs()     const { return periodMs() * duty / 100.0; }
    double pulseMs()  const { return onMs() + 2.0 * rampMs; }
    // Average power as a part of the peak: a raised-cosine edge carries 3/8.
    double powerShare() const {
        return (onMs() + 2.0 * rampMs * 0.375) / periodMs();
    }
};

// SWR of a carrier that is gone most of the time.  Forward and reflected
// power are averaged over the same whole pulses, so their ratio is that of
// the carrier, whenever each of the two happened to be read.
class PulseSwr {
public:
    void start(const TunePulse &p) {
        windowMs_ = std::max(200.0, 2.0 * p.periodMs());
        share_    = p.powerShare();
        clear();
    }
    void clear() { q_.clear(); fwd_ = rev_ = 0.0; over_ = 0; }

    void add(double ms, double fwdW, double revW) {
        if (!(fwdW >= 0.0) || !(revW >= 0.0)) return;       // NaN: no reading
        q_.push_back({ms, fwdW, revW});
        fwd_ += fwdW;
        rev_ += revW;
        while (q_.size() > 1 && ms - q_[1].ms >= windowMs_) {
            fwd_ -= q_.front().fwd;
            rev_ -= q_.front().rev;
            q_.pop_front();
        }
    }
    // The floors are those of a steady carrier.
    bool swr(double fwdFloorW, double revFloorW, double *out) const {
        if (q_.size() < 8 || q_.back().ms - q_.front().ms < windowMs_ * 0.95)
            return false;
        const double f = fwd_ / double(q_.size()), r = rev_ / double(q_.size());
        if (f < fwdFloorW * share_) return false;
        *out = 1.0;
        if (r >= revFloorW * share_) {
            const double rho = std::min(0.999, std::sqrt(r / f));
            *out = (1.0 + rho) / (1.0 - rho);
        }
        return true;
    }
    // True once `need` checks in a row were at or over `limit`.
    bool tick(double limit, double fwdFloorW, double revFloorW, int need,
              double *out) {
        double s = 1.0;
        if (!swr(fwdFloorW, revFloorW, &s) || s < limit) { over_ = 0; return false; }
        if (++over_ < need) return false;
        *out = s;
        clear();            // a folded drive is judged on fresh readings
        return true;
    }

private:
    struct R { double ms, fwd, rev; };
    std::deque<R> q_;
    double windowMs_ = 200.0, share_ = 1.0, fwd_ = 0.0, rev_ = 0.0;
    int    over_ = 0;
};

} // namespace lyra::tx
