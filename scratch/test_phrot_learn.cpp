// "Learn my voice": finds the best rotator frequency, agrees with the real
// engine, and leaves the engine exactly as it was when it is switched off.
#include "tx/PhrotLearn.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QLibrary>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <random>
#include <thread>
#include <vector>

using namespace lyra::tx;
static int fails = 0;
static void expect(bool ok, const char *what) {
    std::printf("  %s: %s\n", ok ? "ok" : "FAIL", what);
    if (!ok) ++fails;
}
using V = std::vector<float>;
constexpr double kPi = 3.14159265358979;

// Talking: pulses of the voice through three resonances, syllables, pauses.
static V speech(double pitch, double seconds, unsigned seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> u(0, 1);
    V out(std::size_t(seconds * 48000));
    double y[3][2] = {}, ph = 0, gain = 0, want = 0, f[3] = {600, 1400, 2600}, p = pitch;
    int left = 0;
    for (auto &o : out) {
        if (--left <= 0) {
            left = int(48000 * (0.08 + 0.2 * u(rng)));
            want = u(rng) < 0.2 ? 0.0 : 0.3 + 0.7 * u(rng);
            f[0] = 300 + 500 * u(rng); f[1] = 900 + 1200 * u(rng); f[2] = 2300 + 700 * u(rng);
            p = pitch * (0.85 + 0.3 * u(rng));
        }
        gain += (want - gain) * 0.0008;
        ph += p / 48000;
        if (ph >= 1) ph -= 1;
        double v = (ph < 0.6 ? std::sin(kPi * ph / 0.6) * (ph / 0.6) : 0.0) - 0.25;
        for (int k = 0; k < 3; ++k) {
            const double r = std::exp(-kPi * (60 + 50 * k) / 48000);
            const double w = v * (1 - r) * 3 + 2 * r * std::cos(2 * kPi * f[k] / 48000) * y[k][0] - r * r * y[k][1];
            y[k][1] = y[k][0]; y[k][0] = w; v = w;
        }
        o = float(gain * v);
    }
    float top = 0; for (float s : out) top = std::max(top, std::abs(s));
    for (float &s : out) s *= 0.5f / top;
    return out;
}

static V wav(const QString &path) {
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    const QByteArray b = f.readAll().mid(44);
    V v(std::size_t(b.size() / 2));
    for (std::size_t i = 0; i < v.size(); ++i)
        v[i] = reinterpret_cast<const qint16 *>(b.constData())[i] / 32768.0f;
    return v;
}

static void testLearn(const V &v, const char *name) {
    const auto t0 = std::chrono::steady_clock::now();
    const PhrotResult r = learnPhrot(v, 48000, kPhrotDefaultHz);
    const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("%s: best %.0f Hz, %.2f dB over 338 Hz, %.2f dB over off, uneven %.0f -> %.0f %%, "
                "%.0f s of audio in %.1f s\n", name, r.bestHz, r.gainDb(),
                measurePhrot(v, 48000, 0).crestDb - r.best.crestDb,
                r.now.uneven * 100, r.best.uneven * 100, v.size() / 48000.0, s);
    expect(r.ok && r.bestHz >= kPhrotMinHz && r.bestHz <= kPhrotMaxHz, "found one");
    bool top = true;
    for (double hz = 100; hz <= 2000; hz *= 1.3)
        top &= measurePhrot(v, 48000, hz).crestDb > r.best.crestDb - 0.03;
    expect(top, "no other frequency in the range is better");
    expect(r.gainDb() > -0.03, "never worse than the standard");
    expect(r.nowWave.size() == 2400 && r.bestWave.size() == 2400, "pictures");
}

// A few clicks louder than the voice: same answer, and not in the picture.
static void testClicks(const V &v) {
    std::printf("clicks\n");
    const PhrotResult r = learnPhrot(v, 48000, kPhrotDefaultHz);
    V w = v;
    for (std::size_t at = 24000; at + 100 < w.size(); at += 48000)
        for (int i = 0; i < 24; ++i) w[at + i] += float(0.8 * std::exp(-i / 5.0) * std::cos(i * 1.2));
    const PhrotResult c = learnPhrot(w, 48000, kPhrotDefaultHz);
    expect(std::abs(c.bestHz / r.bestHz - 1) < 0.05 && std::abs(c.gainDb() - r.gainDb()) < 0.1, "same answer");
    const auto crest = [](const V &x) {
        double s = 0, pk = 0;
        for (float f : x) { s += double(f) * f; pk = std::max(pk, std::abs(double(f))); }
        return s > 0 ? pk / std::sqrt(s / double(x.size())) : 99.0;
    };
    std::printf("    picture peak over average: %.1f without, %.1f with clicks\n", crest(r.nowWave), crest(c.nowWave));
    expect(crest(c.nowWave) < crest(r.nowWave) * 1.3, "the picture shows speech, not a click");
}

static void testCapture() {
    std::printf("listening\n");
    PhrotCapture c;
    std::vector<double> iq(128, 0.0);
    c.feed(iq.data(), 64);
    expect(c.blocks() == 0, "nothing is kept unless it is learning");
    const V v = speech(110, 60, 3);
    c.start();
    const auto push = [&](const V &x, double g) {
        for (std::size_t i = 0; i + 64 <= x.size() && !c.full(); i += 64) {
            for (int k = 0; k < 64; ++k) { iq[2 * k] = g * x[i + k]; iq[2 * k + 1] = 9; }
            c.feed(iq.data(), 64);
        }
    };
    push(V(48000 * 20, 0.0f), 1);
    expect(c.speechSeconds() == 0, "silence does not count");
    std::mt19937 rng(1); std::normal_distribution<float> n(0, 0.0003f);
    V hiss(48000 * 5); for (auto &h : hiss) h = n(rng);
    push(hiss, 1);
    expect(c.speechSeconds() == 0, "room hiss does not count");
    while (!c.full()) push(v, 0.6);
    expect(!c.clipped(), "no overload");
    const V got = c.stop();
    std::printf("    45 s of speech kept as %.0f s\n", got.size() / 48000.0);
    expect(!c.running() && got.size() >= 45 * 48000 && got.size() <= 90 * 48000, "speech handed over");
    expect(learnPhrot(got, 48000, 338).ok, "and it is enough to learn from");
    c.start(); push(v, 3.0); expect(c.clipped(), "overload is noticed"); c.stop();
    c.start();                               // stop while the pump is running
    std::atomic<bool> go{true};
    std::thread pump([&] { std::vector<double> b(128, 0.1); while (go) c.feed(b.data(), 64); });
    for (int i = 0; i < 200; ++i) { c.stop(); c.start(); }
    go = false; pump.join(); c.stop();
    expect(true, "start and stop under load");
    expect(!learnPhrot(V(48000, 0.1f), 48000, 338).ok, "one second is refused");
    std::atomic<bool> cancel{true};
    expect(!learnPhrot(got, 48000, 338, {}, &cancel).ok, "can be stopped");
}

static void testEngine(const QString &dir, const V &voice, bool power = false) {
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
    FN(SetTXABandpassFreqs, int, double, double)
    FN(SetTXAALCMaxGain, int, double)
    FN(SetTXAPHROTRun, int, int)
    FN(SetTXAPHROTCorner, int, double)
#undef FN
    // One channel, left open, as in Lyra.
    const int ch = 1, n = 1024;
    const auto open0 = std::chrono::steady_clock::now();
    OpenChannel(ch, n, 2048, 48000, 96000, 48000, 1, 1, 0.0, 0.0, 0.0, 0.0, 1);
    std::printf("    opened in %.1f s\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - open0).count());
    SetTXAMode(ch, 1);
    SetTXABandpassFreqs(ch, 50, 4000);
    SetTXAALCMaxGain(ch, 1.0);
    const auto run = [&](int on, std::vector<double> corners, double gain = 0.2) {
        for (double c : corners) SetTXAPHROTCorner(ch, c);
        SetTXAPHROTRun(ch, on);
        SetChannelState(ch, 1, 0);
        std::vector<double> in(2 * n), out(2 * n), all;
        for (std::size_t i = 0; i + n <= voice.size(); i += n) {
            int err = 0;
            for (int k = 0; k < n; ++k) { in[2 * k] = gain * voice[i + k]; in[2 * k + 1] = 0; }
            fexchange0(ch, in.data(), out.data(), &err);
            all.insert(all.end(), out.begin(), out.end());
        }
        // Transmit ends: run it out while the engine fades and clears.
        SetChannelState(ch, 0, 0);
        std::fill(in.begin(), in.end(), 0.0);
        for (int k = 0; k < 40; ++k) { int err = 0; fexchange0(ch, in.data(), out.data(), &err); }
        std::this_thread::sleep_for(std::chrono::milliseconds(300));
        return all;
    };
    const auto crest = [&](const std::vector<double> &o) {
        V x(o.size() / 2);
        for (std::size_t i = 0; i < x.size(); ++i) x[i] = float(o[2 * i]);
        return measurePhrot(x, 48000, 0).crestDb;
    };
    run(1, {});                                  // settle
    if (power) {     // average power out of the ALC, pushed hard
        const PhrotResult r = learnPhrot(voice, 48000, kPhrotDefaultHz);
        const auto dB = [&](const std::vector<double> &o) {
            double s = 0, pk = 0;
            for (std::size_t i = 0; i < o.size(); i += 2) { const double m = o[i] * o[i] + o[i + 1] * o[i + 1]; s += m; pk = std::max(pk, m); }
            return 10 * std::log10(s / (o.size() / 2) / pk);
        };
        for (double g : {1.0, 2.0, 5.0}) {
            const double a = dB(run(0, {}, g)), b = dB(run(1, {338}, g)), c = dB(run(1, {r.bestHz}, g));
            std::printf("    push %2.0f dB: off %.2f, 338 Hz %.2f, learned %.0f Hz %.2f  -> %+.2f dB (said %+.2f)\n",
                        20 * std::log10(g), a, b, r.bestHz, c, c - b, r.gainDb());
        }
        CloseChannel(ch);
        return;
    }
    const auto std338 = run(1, {}), std338b = run(1, {}), off = run(0, {});
    const auto voiceSet = run(1, {610}), offB = run(0, {}), std338c = run(1, {338});
    // Two runs start a moment apart inside the engine: line them up, skip
    // the soft start, then compare.
    const auto apart = [](const std::vector<double> &a, const std::vector<double> &b) {
        double best = 9.0; int at = 0;
        const int n = int(std::min(a.size(), b.size()) / 2), from = 24000;
        for (int lag = -1024; lag <= 1024; ++lag) {
            double d = 0.0;
            for (int k = from; k < n - 1100 && d < best; ++k)
                d = std::max(d, std::max(std::abs(a[2 * k] - b[2 * (k + lag)]),
                                         std::abs(a[2 * k + 1] - b[2 * (k + lag) + 1])));
            if (d < best) { best = d; at = lag; }
        }
        std::printf("      largest difference %.3g (shift %d)\n", best, at);
        return best;
    };
    std::printf("    the engine against itself\n");
    apart(std338b, std338);
    // On a busy computer the engine can still be clearing the last run when
    // the next begins.  That goes away when both are run again; a real
    // difference in the audio would not.
    const auto same = [&](std::vector<double> a, std::vector<double> b, int on, double other) {
        for (int k = 0; ; ++k) {
            if (apart(a, b) < 1e-9) return true;
            if (k == 3) return false;
            std::printf("      once more\n");
            a = run(on, {338}); b = run(on, {other, 338});
        }
    };
    expect(same(offB, off, 0, 610), "rotator off: the same output, learned or not");
    expect(same(std338c, std338, 1, 610), "my voice off: the standard 338 Hz again");
    CloseChannel(ch);
    expect(apart(voiceSet, std338) > 1e-3, "my voice on: a different setting runs");
    const double e1 = crest(std338) - crest(off), e2 = crest(voiceSet) - crest(off);
    const double m0 = measurePhrot(voice, 48000, 0).crestDb;
    const double m1 = measurePhrot(voice, 48000, 338).crestDb - m0, m2 = measurePhrot(voice, 48000, 610).crestDb - m0;
    std::printf("    change from off: 338 Hz engine %.2f / learned %.2f dB, 610 Hz engine %.2f / learned %.2f dB\n", e1, m1, e2, m2);
    expect(std::abs(e1 - m1) < 0.25 && std::abs(e2 - m2) < 0.25, "learning measures what the engine does");
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    const V low = speech(105, 15, 1);
    if (argc > 3 && QByteArray(argv[2]) == "power") {
        V v = wav(QString::fromLocal8Bit(argv[3])); v.resize(48000 * 12);
        float top = 0; for (float s : v) top = std::max(top, std::abs(s));
        for (float &s : v) s /= top;
        testEngine(QDir(QString::fromLocal8Bit(argv[1])).absolutePath(), v, true);
        return fails ? 1 : 0;
    }
    if (argc > 2 && QByteArray(argv[2]) == "engine") {
        testEngine(QDir(QString::fromLocal8Bit(argv[1])).absolutePath(), V(low.begin(), low.begin() + 48000 * 3));
        return fails ? 1 : 0;
    }
    testLearn(low, "low voice");
    testLearn(speech(210, 15, 2), "high voice");
    for (int i = 2; i < argc; ++i) testLearn(wav(QString::fromLocal8Bit(argv[i])), argv[i]);
    testClicks(low);
    testCapture();
    testEngine(QDir(argc > 1 ? QString::fromLocal8Bit(argv[1]) : QStringLiteral("_native")).absolutePath(),
               V(low.begin(), low.begin() + 48000 * 3));
    std::printf(fails ? "%d FAILED\n" : "ALL PASS\n", fails);
    return fails ? 1 : 0;
}
