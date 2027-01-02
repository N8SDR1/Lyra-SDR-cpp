// PureSignal correction in numbers for Amp View: how much the engine changes
// gain and phase at 25 % and 50 % drive, compared with full drive.
#pragma once
#include <cmath>
#include <initializer_list>

namespace lyra::ps {

struct PsCorrNumbers {
    bool   valid = false;
    double lowDb = 0.0, midDb = 0.0;     // 25 % and 50 % drive
    double lowDeg = 0.0, midDeg = 0.0;
};

inline double wrapDeg(double d) {
    d = std::fmod(d + 180.0, 360.0);
    return d < 0.0 ? d + 180.0 : d - 180.0;
}

// Gains are linear. Not valid until the engine has made a curve.
inline PsCorrNumbers psCorrNumbers(double gLow, double gMid, double gTop,
                                   double phLow, double phMid, double phTop) {
    PsCorrNumbers r;
    for (double v : {gLow, gMid, gTop})
        if (!std::isfinite(v) || v <= 0.0) return r;
    for (double v : {phLow, phMid, phTop})
        if (!std::isfinite(v)) return r;
    r.valid = true;
    r.lowDb = 20.0 * std::log10(gLow / gTop);
    r.midDb = 20.0 * std::log10(gMid / gTop);
    r.lowDeg = wrapDeg(phLow - phTop);
    r.midDeg = wrapDeg(phMid - phTop);
    return r;
}

// Both engines give the correction as a gain; the plot wants the level that
// leaves the correction for drive x (0..1).
inline double psCorrectedLevel(double x, double gain) { return x * gain; }

}  // namespace lyra::ps
