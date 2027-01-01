// Pulsed tune: the settings always fit, SWR is right whatever moment the two
// powers are read, and the engine really makes the pulses that were asked for.
#include "tx/TunePulse.h"

#include <QCoreApplication>
#include <QDir>
#include <QLibrary>

#include <cstdio>
#include <random>
#include <vector>

using lyra::tx::PulseSwr;
using lyra::tx::TunePulse;

static int fails = 0;
static void expect(bool ok, const char *what) {
    std::printf("  %s: %s\n", ok ? "ok" : "FAIL", what);
    if (!ok) ++fails;
}

// Power of the pulse at time t (ms), 1 = full.
static double shape(const TunePulse &p, double t) {
    t = std::fmod(t, p.periodMs());
    const double pi = 3.14159265358979, r = p.rampMs, on = p.onMs();
    double a = 0.0;
    if (t < r) a = 0.5 * (1.0 - std::cos(pi * t / r));
    else if (t < r + on) a = 1.0;
    else if (t < 2 * r + on) a = 0.5 * (1.0 + std::cos(pi * (t - r - on) / r));
    return a * a;
}

// Reads forward and reflected at different moments, like a radio that sends
// them in turn.  Returns the ms until it trips, or -1.
static double tripsAt(TunePulse p, double trueSwr, double lagMs, double limit,
                      double noise, double *seen = nullptr) {
    std::mt19937 rng(7);
    std::normal_distribution<double> n(0.0, noise);
    const double rho = (trueSwr - 1) / (trueSwr + 1);
    PulseSwr m;
    m.start(p);
    double next = 50.0, out = 0.0;
    for (double t = 0; t < 3000; t += 6.0 + (rng() % 30) / 10.0) {
        m.add(t, std::max(0.0, 100.0 * shape(p, t) * (1 + n(rng))),
              std::max(0.0, 100.0 * rho * rho * shape(p, t + lagMs) * (1 + n(rng))));
        if (t < next) continue;
        next += 50.0;
        double s = 0;
        if (m.swr(0.2, 0.05, &s) && seen) *seen = std::max(*seen, s);
        if (t > 200 && m.tick(limit, 0.2, 0.05, 4, &out)) return t;
    }
    return -1;
}

static void testSettings() {
    std::printf("settings\n");
    const TunePulse d;
    expect(!d.on && d.rate == 30 && d.duty == 25 && d.rampMs == 6,
           "starts steady; 30 per second, 25 %, 6 ms");
    const TunePulse f = d.fitted();
    expect(f.duty == 25 && f.rampMs == 6, "the start values fit as they are");
    bool fit = true, stable = true;
    for (int r = -5; r <= 200; ++r)
        for (int q = -5; q <= 120; q += 5)
            for (int m = -5; m <= 60; ++m) {
                TunePulse p; p.rate = r; p.duty = q; p.rampMs = m;
                p = p.fitted();
                const TunePulse again = p.fitted();
                stable &= again.rate == p.rate && again.duty == p.duty
                          && again.rampMs == p.rampMs;
                // The engine's own sum, in samples.
                const int per = int(96000.0 / p.rate);
                const int off = per - int(p.duty / 100.0 * 96000.0 / p.rate)
                                - 2 * int(p.rampMs / 1000.0 * 96000);
                fit &= off >= per / 12;
            }
    expect(fit, "any three numbers end up as pulses with a gap");
    expect(stable, "fitting twice changes nothing");
}

static void testSwr() {
    std::printf("SWR on pulses\n");
    bool good = true, bad = true; double worst = 0, slow = 0;
    for (int rate : {5, 10, 30, 50})
        for (int duty : {5, 25, 50})
            for (double lag : {0.0, 3.0, 9.0}) {
                TunePulse p; p.on = true; p.rate = rate; p.duty = duty;
                p = p.fitted();
                good &= tripsAt(p, 1.5, lag, 3.0, 0.1, &worst) < 0;
                const double t = tripsAt(p, 5.0, lag, 3.0, 0.1);
                bad &= t > 0; slow = std::max(slow, t);
            }
    std::printf("    1.5:1 read at most %.2f; 5:1 caught within %.0f ms\n", worst, slow);
    expect(good, "1.5:1 never trips a 3:1 limit");
    expect(bad, "5:1 always trips it");
    expect(slow < 900, "within a second");
    PulseSwr m; m.start(TunePulse{true, 30, 25, 6});
    double s = 0;
    for (int i = 0; i < 100; ++i) m.add(i * 7.0, 0.0, 0.0);
    expect(!m.swr(0.2, 0.05, &s), "no power: no reading");
}

static void testEngine(const QString &dir) {
    std::printf("the engine in %s\n", qPrintable(dir));
    qputenv("PATH", (QDir::toNativeSeparators(dir) + ";").toLocal8Bit() + qgetenv("PATH"));
    QLibrary lib(dir + "/wdsp.dll");
    if (!lib.load()) { expect(false, "wdsp.dll loads"); return; }
#define FN(name, ...) auto name = reinterpret_cast<void (*)(__VA_ARGS__)>(lib.resolve(#name)); \
    if (!name) { expect(false, #name); return; }
    FN(OpenChannel, int, int, int, int, int, int, int, int, double, double, double, double, int)
    FN(CloseChannel, int)
    FN(SetChannelState, int, int, int)
    FN(fexchange0, int, double *, double *, int *)
    FN(SetTXAMode, int, int)
    FN(SetTXAPostGenRun, int, int)
    FN(SetTXAPostGenMode, int, int)
    FN(SetTXAPostGenPulseMag, int, double)
    FN(SetTXAPostGenPulseIQout, int, int)
    FN(SetTXAPostGenPulseToneFreq, int, double)
    FN(SetTXAPostGenPulseTransition, int, double)
    FN(SetTXAPostGenPulseDutyCycle, int, double)
    FN(SetTXAPostGenPulseFreq, int, double)
#undef FN
    const int ch = 1, n = 64, rate = 48000;
    OpenChannel(ch, n, 64, rate, 48000, rate, 1, 1, 0.0, 0.0, 0.0, 0.0, 1);
    SetTXAMode(ch, 1);
    for (TunePulse p : {TunePulse{true, 30, 25, 6}, TunePulse{true, 10, 25, 9},
                        TunePulse{true, 50, 80, 20}}) {
        p = p.fitted();
        SetTXAPostGenPulseMag(ch, 0.99999);
        SetTXAPostGenPulseIQout(ch, 1);
        SetTXAPostGenPulseToneFreq(ch, 600.0);
        SetTXAPostGenPulseTransition(ch, p.rampMs / 1000.0);
        SetTXAPostGenPulseDutyCycle(ch, p.duty / 100.0);
        SetTXAPostGenPulseFreq(ch, p.rate);
        SetTXAPostGenMode(ch, 6);
        SetTXAPostGenRun(ch, 1);
        SetChannelState(ch, 1, 0);
        std::vector<double> in(2 * n, 0.0), out(2 * n), env;
        for (int b = 0; b < 2 * rate / n; ++b) {
            int err = 0;
            fexchange0(ch, in.data(), out.data(), &err);
            for (int i = 0; i < n; ++i)
                env.push_back(std::hypot(out[2 * i], out[2 * i + 1]));
        }
        // The second second: whole pulses, settled.
        double peak = 0, step = 0, sum = 0; int rises = 0, full = 0, any = 0;
        const std::size_t from = rate;
        for (std::size_t i = from; i < env.size(); ++i) {
            peak = std::max(peak, env[i]);
            step = std::max(step, std::fabs(env[i] - env[i - 1]));
            sum += env[i] * env[i];
            rises += env[i] >= 0.5 && env[i - 1] < 0.5;
            full += env[i] > 0.9999; any += env[i] > 1e-6;
        }
        const double N = double(env.size() - from), share = sum / N;
        std::printf("    %d/s %d %% %d ms: %d pulses, peak %.4f, full %.1f ms, "
                    "whole pulse %.1f ms, average power %.1f %% (said %.1f %%), "
                    "largest step %.4f\n", p.rate, p.duty, p.rampMs, rises, peak,
                    full / 48.0 / rises, any / 48.0 / rises, share * 100,
                    p.powerShare() * 100, step);
        expect(std::abs(rises - p.rate) <= 1, "right number of pulses");
        expect(peak > 0.999 && peak <= 1.0001, "full power at the top");
        expect(std::fabs(any / 48.0 / rises - p.pulseMs()) < 0.7, "right length");
        expect(std::fabs(share - p.powerShare()) < 0.02, "average as the panel says");
        expect(step < 1.1 * 1.5708 / (p.rampMs * 48.0), "soft edges, no jump");
        SetChannelState(ch, 0, 1);
    }
    CloseChannel(ch);
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    testSettings();
    testSwr();
    testEngine(QDir(argc > 1 ? QString::fromLocal8Bit(argv[1])
                             : QStringLiteral("_native")).absolutePath());
    std::printf(fails ? "%d FAILED\n" : "ALL PASS\n", fails);
    return fails ? 1 : 0;
}
