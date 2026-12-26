// Lyra-cpp — SWR check for CW that the radio keys itself (Hermes Lite 2).
//
// Voice and Tune give a steady carrier, so "over the limit for 200 ms" is a
// plain timer there.  CW stops and starts: a dit at 25 wpm is under 50 ms, so
// that timer would never run out.  This counts readings taken while the
// carrier is up and lets the gaps between elements pass.  Readings on the
// rising or falling edge of an element are left out, because forward and
// reflected power are not sampled at the same instant.

#pragma once

#include <algorithm>
#include <cmath>

namespace lyra::tx {

class CwSwrDwell {
public:
    void reset() { over_ = 0; peakFwd_ = 0.0; }

    // One 50 ms reading.  True once `need` full-carrier readings in a row
    // were at or over `limit`; `swr` is then the last one.
    bool tick(double fwdW, double revW, double limit, double fwdFloorW,
              double revFloorW, int need, double *swr) {
        if (!(fwdW >= fwdFloorW)) return false;          // gap (or no reading)
        peakFwd_ = std::max(fwdW, peakFwd_ * 0.98);      // follows drive down
        if (fwdW < 0.6 * peakFwd_) return false;         // edge of an element
        double r = 1.0;
        if (revW >= revFloorW) {
            const double rho = std::min(0.999, std::sqrt(revW / fwdW));
            r = (1.0 + rho) / (1.0 - rho);
        }
        if (swr) *swr = r;
        over_ = r >= limit ? over_ + 1 : 0;
        if (over_ < need) return false;
        over_ = 0;
        return true;
    }

private:
    int    over_ = 0;
    double peakFwd_ = 0.0;
};

} // namespace lyra::tx
