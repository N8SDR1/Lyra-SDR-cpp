// Correction numbers and the corrected level for Amp View.
#include "ps/PsCorrNumbers.h"
#include <cstdio>
using namespace lyra::ps;
static int fails = 0;
#define CHECK(x) do { const bool ok_ = (x); if (!ok_) ++fails; \
    std::printf("%s  %s\n", ok_ ? "ok  " : "FAIL", #x); } while (0)
static bool near(double a, double b) { return std::fabs(a - b) < 0.01; }
int main() {
    // A real line from an 80 m run: 1.134 / 1.010 / 1.000, 2.2 / 0.5 deg.
    auto r = psCorrNumbers(1.134, 1.010, 1.000, 2.2, 0.5, 0.0);
    CHECK(r.valid); CHECK(near(r.lowDb, 1.09)); CHECK(near(r.midDb, 0.09));
    CHECK(near(r.lowDeg, 2.2)); CHECK(near(r.midDeg, 0.5));
    r = psCorrNumbers(2, 2, 2, -80, -80, -80);           // same everywhere
    CHECK(near(r.lowDb, 0) && near(r.midDeg, 0));
    r = psCorrNumbers(1, 1, 1, 179, -179, -178);         // across the wrap
    CHECK(near(r.lowDeg, -3) && near(r.midDeg, -1));
    CHECK(near(wrapDeg(540), -180) || near(wrapDeg(540), 180));
    CHECK(!psCorrNumbers(0, 0, 0, 0, 0, 0).valid);       // no curve yet
    CHECK(!psCorrNumbers(1, NAN, 1, 0, 0, 0).valid);
    CHECK(!psCorrNumbers(1, 1, 1, NAN, 0, 0).valid);
    CHECK(near(psCorrectedLevel(0.5, 1.0), 0.5));        // no correction = diagonal
    CHECK(near(psCorrectedLevel(0.25, 1.134), 0.2835));
    std::printf("test_ps_corr_numbers: %s\n", fails ? "FAILED" : "ALL PASS");
    return fails ? 1 : 0;
}
