// DeskHPSDR ps_menu.c::ps_calibration_timer auto-att math.
// Hunt from GetPSInfo[4] (FB), never from cal-count [5]. A muted
// coupler (FB=0, pad 31) must still step ATT down or collect never starts.

#pragma once

#include <cmath>

namespace lyra::ps {

inline int autoAttDeltaDb(int fb) {
    if (fb > 275)
        return 15;
    if (fb < 25)
        return -15;
    return static_cast<int>(
        std::lround(20.0 * std::log10(static_cast<double>(fb) / 152.293)));
}

// P2 (min>=0): Desk 165 / 140. HL2: Thetis 181 / 128.
inline bool autoAttNeedsStep(int fb, int attDb, int minDb, int maxDb) {
    (void)maxDb;
    if (minDb >= 0)
        return fb > 165 || (fb < 140 && attDb > minDb);
    return fb > 181 || (fb <= 128 && attDb > minDb);
}

// Voice: may the pad move after this calibration attempt? `flags` is the
// engine's info[6]. An attempt the engine rejected measures a feedback level
// that is no reason to LOWER the pad. Raising it when the feedback is far too
// hot stays allowed: that is what cures the rejection. Older engines never
// pass flags here (0) and keep their behaviour.
inline bool voicePadNeedsStep(int fb, int flags, int attDb, int minDb,
                              bool strict) {
    if (fb > 181) return true;
    if (strict && (fb <= 0 || flags != 0)) return false;
    return fb <= 128 && attDb > minDb;
}

// Switch PureSignal off when the engine reports the amplifier as over-driven
// on several calibrations in a row while the feedback itself is not too hot.
class OverdriveStop {
public:
    static constexpr int kInARow = 3;
    void reset() { n_ = 0; }
    bool attempt(int fb, int flags) {
        if (!(flags & 2) || fb > 181) { n_ = 0; return false; }
        return ++n_ == kInARow;
    }
private:
    int n_ = 0;
};

}  // namespace lyra::ps
