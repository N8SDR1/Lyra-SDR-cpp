// Lyra — MonitorFilter: the quick TX monitor follows the TX filter, applies
// mic gain and adds almost no delay.
#include "dsp/MonitorFilter.h"

#include <cstdio>
#include <vector>

using lyra::dsp::MonitorFilter;
static int g_fail = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %d: %s\n", __LINE__, #c); ++g_fail; } } while (0)

static double levelDb(MonitorFilter &f, double hz, double gain = 1.0) {
    const double pi = std::acos(-1.0);
    double b[64], c = 0, s = 0; int k = 0;
    for (int n = 0; n < 48000; n += 64) {
        for (int i = 0; i < 64; ++i) b[i] = std::cos(2 * pi * hz * (n + i) / 48000);
        f.process(b, 64, gain);
        if (n >= 24000) for (int i = 0; i < 64; ++i, ++k) {
            c += b[i] * std::cos(2 * pi * hz * (n + i) / 48000);
            s += b[i] * std::sin(2 * pi * hz * (n + i) / 48000);
        }
    }
    return 20 * std::log10(2 * std::sqrt(c * c + s * s) / k + 1e-12);
}

// Delay (ms) of a speech-like burst centred on 1 kHz.
static double delayMs(double lo, double hi) {
    const double pi = std::acos(-1.0);
    MonitorFilter f; f.setEdges(lo, hi);
    std::vector<double> x(9600), y;
    for (int i = 0; i < 9600; ++i) {
        const double t = (i - 2400) / 48000.0;
        x[i] = std::cos(2 * pi * 1000 * t) * std::exp(-t * t / (2 * 0.002 * 0.002));
    }
    y = x;
    for (int i = 0; i < 9600; i += 64) f.process(&y[i], 64, 1.0);
    double a = 0, b = 0, c = 0, d = 0;
    for (int i = 0; i < 9600; ++i) {
        a += i * x[i] * x[i]; b += x[i] * x[i];
        c += i * y[i] * y[i]; d += y[i] * y[i];
    }
    return (c / d - a / b) / 48.0;
}

int main() {
    MonitorFilter f;
    f.setEdges(100, 10000);
    CHECK(std::abs(levelDb(f, 1000)) < 0.1);
    CHECK(std::abs(levelDb(f, 5000)) < 0.1);
    f.setEdges(100, 2000);                       // live change, 10K to 2K
    CHECK(std::abs(levelDb(f, 1000)) < 0.1);
    CHECK(std::abs(levelDb(f, 1700)) < 0.5);
    CHECK(levelDb(f, 3000) < -35);
    CHECK(levelDb(f, 5000) < -80);
    CHECK(levelDb(f, 30) < -35);                 // low cut
    CHECK(std::abs(levelDb(f, 1000, 2.0) - 6.02) < 0.1);   // mic gain
    f.setEdges(0, 3000);                         // AM: no low cut
    CHECK(std::abs(levelDb(f, 30)) < 0.1);
    for (double hi : {50.0, 200.0, 24000.0}) {   // silly edges stay stable
        f.setEdges(5000, hi);
        CHECK(std::isfinite(levelDb(f, 1000)) && levelDb(f, 1000) < 1.0);
    }
    const double d2 = delayMs(100, 2000), d3 = delayMs(200, 3100), d10 = delayMs(100, 10000);
    std::printf("delay: 2K %.2f ms, 3.1K %.2f ms, 10K %.2f ms\n", d2, d3, d10);
    CHECK(d2 < 3 && d3 < 3 && d10 < 3);
    std::printf(g_fail ? "%d FAILED\n" : "all passed\n", g_fail);
    return g_fail != 0;
}
