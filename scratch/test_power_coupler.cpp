// Forward / reverse watts per Protocol 2 model, and which models need their
// saved meter calibration cleared after v0.25.56.
#include "hardware/PowerCoupler.h"
#include "hardware/HardwareCatalog.h"
#include <cmath>
#include <cstdio>
using namespace lyra::hardware;
static int bad = 0;
static void ck(const QString &n, bool ok)
{ std::printf("%s %s\n", ok ? "PASS" : "FAIL", qPrintable(n)); bad += !ok; }
static bool near_(double a, double b, double tol) { return std::fabs(a - b) <= tol; }
int main()
{
    // KG4WQQ: ANAN-7000DLE, 130-140 W on the external meter, Lyra said 72 W.
    int raw = 0;
    while (kHermesCoupler.forwardW(raw) < 72.0) ++raw;
    const double fixed = powerCouplerFor("ANAN-7000DLE").forwardW(raw);
    std::printf("raw %d: was 72 W, now %.1f W\n", raw, fixed);
    ck("7000DLE 72 W report becomes 125-135 W", fixed > 125 && fixed < 135);
    // Independent reference numbers at raw = 3000 (5 V boards, 3.3 V boards).
    ck("G2 unchanged", near_(powerCouplerFor("ANAN-G2").forwardW(3000), 109.44, .05));
    ck("7000DLE == G2 sensor", powerCouplerFor("ANAN-7000DLE").basis() == powerCouplerFor("ANAN-G2").basis());
    ck("8000DLE", near_(powerCouplerFor("ANAN-8000DLE").forwardW(3000), 165.72, .05));
    ck("200D unchanged", near_(powerCouplerFor("ANAN-200D").forwardW(3000), 123.74, .05));
    ck("Brick unchanged", near_(powerCouplerFor("BRICK-SDR").forwardW(3000), 61.28, .05));
    ck("6 m reverse uses its own value", powerCouplerFor("ANAN-7000DLE").reverseW(2000, true)
        < powerCouplerFor("ANAN-7000DLE").reverseW(2000, false));
    ck("no signal reads 0 W", powerCouplerFor("ANAN-8000DLE").forwardW(0) == 0.0);
    ck("lower case key", powerCouplerFor("anan-7000dle").vref == 5.0);
    const char *changed[] = {"ANAN-7000DLE", "ANAN-8000DLE", "ORIONMKII", "ANVELINA-PRO3", "RED-PITAYA"};
    for (const char *k : changed) {
        ck(QString("%1 is a real catalog key").arg(k), modelByKey(k) != nullptr);
        ck(QString("%1 calibration is cleared").arg(k),
           powerCouplerFor(k).basis() != powerCouplerBefore02557(k).basis());
    }
    const char *kept[] = {"BRICK-SDR", "BRICK3-SDR", "ANAN-G2", "ANAN-G2-1K", "ANAN-200D", "ANAN-100D"};
    for (const char *k : kept) {
        ck(QString("%1 is a real catalog key").arg(k), modelByKey(k) != nullptr);
        ck(QString("%1 calibration is kept").arg(k),
           powerCouplerFor(k).basis() == powerCouplerBefore02557(k).basis());
    }
    std::printf(bad ? "%d FAILED\n" : "test_power_coupler: ALL PASS\n", bad);
    return bad != 0;
}
