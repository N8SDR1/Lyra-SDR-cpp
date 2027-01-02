// PureSignal timing settings (Settings > Hardware > Transmit, Advanced).
#pragma once

#include <cmath>

namespace lyra::ps {

struct PsTuning {
    double moxWaitS = 0.2;     // after key-down, before feedback is collected
    double calWaitS = 0.0;     // between calibrations
    int    ampDelayNs = 150;   // + delays the TX side, - the feedback side

    bool operator==(const PsTuning &o) const {
        return moxWaitS == o.moxWaitS && calWaitS == o.calWaitS
            && ampDelayNs == o.ampDelayNs;
    }
    bool operator!=(const PsTuning &o) const { return !(*this == o); }
};

inline constexpr double kPsMoxWaitMin = 0.1, kPsMoxWaitMax = 1.0;
inline constexpr double kPsCalWaitMax = 10.0;
inline constexpr int kPsDelayMaxNs = 20000, kPsDelayStepNs = 10;

// Anything out of range or not a number becomes a usable value.
inline PsTuning clampPsTuning(PsTuning t) {
    const PsTuning d;
    auto fix = [](double v, double lo, double hi, double def) {
        if (!std::isfinite(v)) return def;
        v = std::round(v * 10.0) / 10.0;
        return v < lo ? lo : v > hi ? hi : v;
    };
    t.moxWaitS = fix(t.moxWaitS, kPsMoxWaitMin, kPsMoxWaitMax, d.moxWaitS);
    t.calWaitS = fix(t.calWaitS, 0.0, kPsCalWaitMax, d.calWaitS);
    if (t.ampDelayNs > kPsDelayMaxNs) t.ampDelayNs = kPsDelayMaxNs;
    if (t.ampDelayNs < -kPsDelayMaxNs) t.ampDelayNs = -kPsDelayMaxNs;
    return t;
}

}  // namespace lyra::ps
