// Lyra — TxAudioTap: the TX monitor's copy of the finished transmit signal.
// The point that matters most: the block that goes to the radio is unchanged.
#include "dsp/TxAudioTap.h"

#include <cstdio>
#include <cstring>
#include <vector>

using lyra::dsp::TxAudioTap;
static int g_fail = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %d: %s\n", __LINE__, #c); ++g_fail; } } while (0)

// Level (dB) of `want` Hz in the tap's output for a tone at `hz`.
static double level(int r, double hz, double want) {
    const double pi = std::acos(-1.0);
    TxAudioTap tap;
    const int n = 64 * r, rate = 48000 * r;
    std::vector<double> iq(2 * n), out(n), all;
    for (int b = 0; b < 750; ++b) {
        for (int i = 0; i < n; ++i) {
            const double t = 2.0 * pi * hz * (b * n + i) / rate;
            iq[2 * i] = std::cos(t); iq[2 * i + 1] = -std::sin(t);
        }
        const std::vector<double> before = iq;
        const int m = tap.process(iq.data(), n, rate, out.data());
        CHECK(m == 64);
        CHECK(!std::memcmp(before.data(), iq.data(), sizeof(double) * iq.size()));
        all.insert(all.end(), out.begin(), out.begin() + m);
    }
    double c = 0, s = 0; int k = 0;
    for (std::size_t i = all.size() / 2; i < all.size(); ++i, ++k) {
        c += all[i] * std::cos(2 * pi * want * i / 48000);
        s += all[i] * std::sin(2 * pi * want * i / 48000);
    }
    return 20 * std::log10(2 * std::sqrt(c * c + s * s) / k + 1e-12);
}

int main() {
    for (int r : {1, 4}) {
        for (double hz : {100.0, 1000.0, 3000.0, 9900.0}) {
            const double l = level(r, hz, hz);
            std::printf("x%d %5.0f Hz: %6.3f dB\n", r, hz, l);
            CHECK(l > -0.1 && l < 0.1);
        }
    }
    const double alias = level(4, 47000.0, 1000.0);   // would fold to 1 kHz
    std::printf("x4 alias: %.1f dB\n", alias);
    CHECK(alias < -60.0);

    // A block left behind by a stopped transmitter is silence, both rates.
    for (int r : {1, 4}) {
        TxAudioTap tap;
        const int n = 64 * r;
        std::vector<double> iq(2 * n, 0.5), out(n);
        iq[0] = 0.25;
        for (int b = 0; b < 6; ++b) tap.process(iq.data(), n, 48000 * r, out.data());
        for (int i = 0; i < 64; ++i) CHECK(out[i] == 0.0);
    }
    TxAudioTap t; double x[4] = {}, y[2];
    CHECK(t.process(x, 2, 44100, y) == 0);           // unsupported rate
    CHECK(t.process(x, 0, 48000, y) == 0);
    std::printf("test_tx_audio_tap: %s\n", g_fail ? "FAILED" : "ALL PASS");
    return g_fail != 0;
}
