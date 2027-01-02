// True Peak ALC with the real engine: loud wide audio, peaks measured eight
// times between the samples, with the switch off and on.
#include <QDir>
#include <QLibrary>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

static int fails = 0;
static void expect(bool ok, const char *w) { std::printf("  %s: %s\n", ok ? "ok" : "FAIL", w); fails += !ok; }

int main(int argc, char **argv) {
    const QString dir = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QStringLiteral("build/_native");
    qputenv("PATH", (QDir::toNativeSeparators(QDir(dir).absolutePath()) + ";").toLocal8Bit() + qgetenv("PATH"));
    QLibrary lib(QDir(dir).absoluteFilePath("wdsp.dll"));
    if (!lib.load()) { expect(false, "wdsp.dll loads"); return 1; }
#define FN(name, ...) auto name = reinterpret_cast<void (*)(__VA_ARGS__)>(lib.resolve(#name)); \
    if (!name) { expect(false, #name); return 1; }
    FN(OpenChannel, int, int, int, int, int, int, int, int, double, double, double, double, int)
    FN(CloseChannel, int)
    FN(SetChannelState, int, int, int)
    FN(fexchange0, int, double *, double *, int *)
    FN(SetTXAMode, int, int)
    FN(SetTXABandpassFreqs, int, double, double)
    FN(SetTXAALCMaxGain, int, double)
    FN(SetTXAALCTruePeak, int, int)
#undef FN
    const int ch = 1, n = 64, rate = 96000;
    double over[2] = {}, sample[2] = {}, avg[2] = {};
    for (int on = 0; on < 2; ++on) {
        OpenChannel(ch, n, 64, rate, rate, rate, 1, 0, 0.0, 0.0, 0.0, 0.0, 1);
        SetTXAMode(ch, 1);
        SetTXABandpassFreqs(ch, 50.0, 10000.0);
        SetTXAALCMaxGain(ch, 3.0);
        SetTXAALCTruePeak(ch, on);
        SetChannelState(ch, 1, 0);
        // The same loud, wide audio both times: many tones up to 10 kHz.
        std::mt19937 rng(5);
        std::uniform_real_distribution<double> u(0.0, 1.0);
        std::vector<double> f(60), p(60);
        for (int i = 0; i < 60; ++i) { f[i] = 200 + 9700 * u(rng); p[i] = 6.2831853 * u(rng); }
        std::vector<double> in(2 * n), out(2 * n), I, Q;
        long t = 0;
        for (int b = 0; b < 3 * rate / n; ++b) {
            for (int i = 0; i < n; ++i, ++t) {
                double s = 0;
                for (int k = 0; k < 60; ++k) s += std::sin(6.2831853 * f[k] * t / rate + p[k]);
                in[2 * i] = 0.3 * s; in[2 * i + 1] = 0;
            }
            int err = 0;
            fexchange0(ch, in.data(), out.data(), &err);
            for (int i = 0; i < n; ++i) { I.push_back(out[2 * i]); Q.push_back(out[2 * i + 1]); }
        }
        SetChannelState(ch, 0, 1);
        CloseChannel(ch);
        const int half = 24;
        double w[8][2 * half];
        for (int k = 1; k < 8; ++k)
            for (int j = 0; j < 2 * half; ++j) {
                const double d = k / 8.0 - (j - half + 1), x = 3.14159265358979 * d;
                w[k][j] = std::sin(x) / x * 0.5 * (1 + std::cos(x / half));
            }
        for (size_t i = rate; i + half + 1 < I.size(); ++i) {
            const double m = std::hypot(I[i], Q[i]);
            sample[on] = std::max(sample[on], m);
            over[on] = std::max(over[on], m);
            avg[on] += m * m;
            if (m < 0.7) continue;
            for (int k = 1; k < 8; ++k) {
                double a = 0, c = 0;
                for (int j = 0; j < 2 * half; ++j) {
                    a += w[k][j] * I[i + j - half + 1]; c += w[k][j] * Q[i + j - half + 1];
                }
                over[on] = std::max(over[on], std::hypot(a, c));
            }
        }
        avg[on] = 10 * std::log10(avg[on] / (I.size() - rate));
        std::printf("    true peak %s: samples %.4f, between them %.4f (%+.2f dB), average %.2f dB\n",
                    on ? "on " : "off", sample[on], over[on], 20 * std::log10(over[on]), avg[on]);
    }
    expect(sample[0] > 0.9 && sample[0] <= 1.005, "off: the ALC is limiting, samples stay at full");
    expect(over[1] < over[0], "on: peaks between samples are lower");
    expect(over[1] <= 1.01, "on: nothing above full");
    expect(avg[0] - avg[1] < 0.6, "on: loudness hardly changes");
    std::printf("test_true_peak: %s\n", fails ? "FAILED" : "ALL PASS");
    return fails ? 1 : 0;
}
