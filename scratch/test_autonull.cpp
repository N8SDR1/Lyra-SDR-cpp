// Automatic diversity: Lyra's own DivExt + AutoNull on the shipped wdsp.dll,
// fed with made-up signals.  Second antenna = the same noise, 3 dB weaker and
// turned 70 degrees, plus its own receiver noise.
#include "dsp/Diversity.h"
#include "wdsp_native.h"

#include <QCoreApplication>

#include <chrono>
#include <cmath>
#include <complex>
#include <cstdio>
#include <random>
#include <thread>
#include <vector>

using lyra::dsp::AutoNull;
using lyra::dsp::DivExt;
using cd = std::complex<double>;

static int fails = 0;
static void expect(bool ok, const char *what) {
    std::printf("  %s: %s\n", ok ? "pass" : "FAIL", what);
    if (!ok) ++fails;
}

struct Air {
    int rate = 192000;
    double toneHz = 0.0, toneAmp = 0.0;    // interferer at one baseband Hz
    double noiseAmp = 0.05;                // band noise both antennas hear
    double wantHz = 0.0, wantAmp = 0.0;    // station, other direction
    cd h = std::polar(0.7079, 70.0 * 3.14159265358979 / 180.0);
    std::mt19937 rng{7};
    std::normal_distribution<double> g{0.0, 1.0};
    double t = 0.0;
};

// Runs `sec` of signal through the combiner; returns out/main power, dB.
static double run(DivExt &d, Air &a, double sec) {
    constexpr int kN = 120;
    std::vector<double> s0(2 * kN), s1(2 * kN), out(2 * kN);
    double pin = 0.0, pout = 0.0;
    const long blocks = static_cast<long>(sec * a.rate / kN);
    for (long b = 0; b < blocks; ++b) {
        for (int i = 0; i < kN; ++i, a.t += 1.0 / a.rate) {
            const double w = 2.0 * 3.14159265358979 * a.t;
            const cd hum = a.noiseAmp * cd(a.g(a.rng), a.g(a.rng))
                + std::polar(a.toneAmp, w * a.toneHz);
            const cd want = std::polar(a.wantAmp, w * a.wantHz);
            const cd x0 = hum + want + 1e-4 * cd(a.g(a.rng), a.g(a.rng));
            const cd x1 = a.h * hum + std::polar(1.0, 2.0) * want
                + 1e-4 * cd(a.g(a.rng), a.g(a.rng));
            s0[2 * i] = x0.real(); s0[2 * i + 1] = x0.imag();
            s1[2 * i] = x1.real(); s1[2 * i + 1] = x1.imag();
        }
        d.process(kN, s0.data(), s1.data(), out.data());
        if (b > blocks / 2)
            for (int i = 0; i < 2 * kN; ++i) {
                pin += s0[i] * s0[i];
                pout += out[i] * out[i];
            }
        // The estimator drops frames it has no time for; do not outrun it.
        if (b % 16 == 0)
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return 10.0 * std::log10(pout / pin);
}

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    lyra::dsp::WdspNative wdsp;
    if (!wdsp.load()) {
        std::printf("FAIL: wdsp.dll did not load\n");
        return 1;
    }
    expect(AutoNull::available(&wdsp), "WDSP 2.2 has the nuller");

    DivExt d;
    expect(d.ensure(&wdsp), "combiner opens");
    d.setMix(0.0, 0.0);
    d.setRunning(true);

    AutoNull n;
    AutoNull::Config c;
    c.lo = 200.0;
    c.hi = 2700.0;
    n.apply(&wdsp, c);
    expect(n.status().state == AutoNull::Off, "off until asked");
    {
        Air a;
        const double db = run(d, a, 0.3);
        const double sum = 20.0 * std::log10(std::abs(cd(1.0) + a.h));
        expect(std::abs(db - sum) < 0.2, "manual pair in use while Auto is off");
    }

    std::printf("wideband\n");
    c.on = true;
    n.apply(&wdsp, c);
    Air a;
    double db = run(d, a, 1.5);
    auto st = n.status();
    const cd want = -1.0 / a.h;            // the answer
    std::printf("  %.1f dB, uses %.2f dB %.1f deg, filter %.1f dB\n",
                db, st.gainDb, st.phaseDeg, st.filterDb);
    expect(db < -25.0, "shared noise drops by more than 25 dB");
    expect(st.state == AutoNull::Nulling && st.usable, "says Nulling");
    expect(std::abs(st.gainDb - 20.0 * std::log10(std::abs(want))) < 0.3 &&
               std::abs(st.phaseDeg - std::arg(want) * 57.2957795) < 2.0,
           "reports the right gain and phase");
    expect(st.filterDb < -20.0, "reports the drop in the filter");

    // "Copy to manual": same numbers by hand must do the same job.
    d.setMix(st.gainDb, st.phaseDeg);
    c.on = false;
    n.apply(&wdsp, c);
    expect(run(d, a, 0.3) < -25.0, "the same pair by hand nulls as well");
    d.setMix(0.0, 0.0);

    std::printf("hold\n");
    c.on = true;
    n.apply(&wdsp, c);
    run(d, a, 1.0);
    c.hold = true;
    n.apply(&wdsp, c);
    run(d, a, 0.3);
    const auto h0 = n.status();
    a.h *= std::polar(1.0, 1.0);           // wind moved the antenna
    run(d, a, 1.0);
    const auto h1 = n.status();
    expect(h1.state == AutoNull::Held && h0.phaseDeg == h1.phaseDeg &&
               h0.gainDb == h1.gainDb, "hold keeps the numbers");
    c.hold = false;
    n.apply(&wdsp, c);
    expect(run(d, a, 2.0) < -20.0, "letting go finds the new null");

    std::printf("nothing in common\n");
    a.h = 0.0;
    run(d, a, 1.0);
    n.restart();
    db = run(d, a, 1.5);
    st = n.status();
    expect(!st.usable && std::abs(db) < 0.1,
           "no shared noise leaves the main antenna untouched");

    // Direction and sign: USB filter 200..2700 with CTUN +20 kHz.  The
    // receiver hears baseband -(20000 + audio).  The interferer sits there;
    // a mirror-image filter would never see it.
    std::printf("passband, CTUN shift\n");
    Air p;
    p.noiseAmp = 1e-4;
    p.toneHz = -21500.0;
    p.toneAmp = 0.2;
    c.mode = 1;
    c.shift = 20000.0;
    n.apply(&wdsp, c);
    n.restart();
    run(d, p, 0.5);
    expect(n.status().state == AutoNull::Unacquired, "waits for Acquire");
    n.acquire();
    db = run(d, p, 2.0);
    st = n.status();
    std::printf("  %.1f dB, state %d\n", db, st.state);
    expect(st.state == AutoNull::Nulling && db < -25.0,
           "Acquire nulls the signal in the shifted filter");

    std::printf("mirror image\n");
    p.toneHz = +21500.0;
    n.restart();
    run(d, p, 0.3);
    n.acquire();
    db = run(d, p, 1.0);
    expect(!n.status().usable && std::abs(db) < 0.2,
           "and leaves the mirror frequency alone");

    std::printf("sample rate and network mode\n");
    c.shift = 0.0;
    c.mode = 0;
    for (int rate : {48000, 384000}) {
        c.rate = rate;
        n.apply(&wdsp, c);
        Air r;
        r.rate = rate;
        db = run(d, r, 1.2);
        std::printf("  %d: %.1f dB\n", rate, db);
        expect(db < -20.0, "nulls after a rate change");
    }
    c.rate = 192000;
    c.mode = 2;
    n.apply(&wdsp, c);
    Air v;
    db = run(d, v, 3.0);
    st = n.status();
    std::printf("  network: %.1f dB, state %d\n", db, st.state);
    expect(st.state != AutoNull::Unacquired, "network model loads");
    expect(db < -15.0, "network mode nulls plain noise by itself");

    n.shutdown();
    Air e;
    db = run(d, e, 0.2);
    expect(std::abs(db - 20.0 * std::log10(std::abs(cd(1.0) + e.h))) < 0.3,
           "back to the manual pair after shutdown");
    n.apply(&wdsp, c);
    expect(n.status().state == AutoNull::Acquiring, "starts again after that");
    n.shutdown();

    std::printf(fails ? "%d FAIL\n" : "ALL PASS\n", fails);
    return fails ? 1 : 0;
}
