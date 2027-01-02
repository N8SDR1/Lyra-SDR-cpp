// Standalone unit test for lyra::tx::VoxDetector (#91).
//
// Build (from repo root, in an MSVC env):
//   cl /std:c++20 /EHsc /I src scratch\test_vox_detector.cpp ^
//      src\tx\VoxDetector.cpp /Fe:build\test_vox.exe && build\test_vox.exe
//
// Pure class, no Qt/WDSP deps — links only VoxDetector.cpp.

#include "tx/VoxDetector.h"
#include "tx/VoxKeyGate.h"
#include "tx/MicLevelMeter.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

using lyra::tx::VoxDetector;

static int g_fail = 0;
#define CHECK(cond, msg)                                                    \
    do {                                                                    \
        if (!(cond)) { std::printf("FAIL: %s\n", msg); ++g_fail; }          \
        else         { std::printf("ok  : %s\n", msg); }                    \
    } while (0)

// dBFS → linear RMS.
static double db(double dbfs) { return std::pow(10.0, dbfs / 20.0); }

// The key as Lyra sees it: requests take effect on the air 3 ticks later,
// like a 150 ms MOX delay.
static bool step(VoxDetector &v, double mic, double spk, double ms) {
    v.observeSpeaker(spk, ms);
    return v.tick(mic, ms);
}

struct Rig {
    lyra::tx::VoxKeyGate g;
    bool req = false, vox = false, air = false;
    int lag = 0, presses = 0;
    void tick(bool want) {
        if (req != air) { if (++lag >= 3) { air = req; lag = 0; } } else lag = 0;
        const auto a = g.tick(want, req, vox, air);
        if (a == lyra::tx::VoxKeyGate::Act::Press)   { req = true; vox = true; ++presses; }
        if (a == lyra::tx::VoxKeyGate::Act::Release) req = false;
    }
    void run(bool want, int n) { for (int i = 0; i < n; ++i) tick(want); }
    void manual(bool on) { req = on; if (on) vox = false; }
};

static void gateTests() {
    { Rig r; r.run(true, 10);
      CHECK(r.presses == 1 && r.g.owns() && r.air, "long MOX delay: VOX keeps its key");
      r.run(false, 5);
      CHECK(!r.req && !r.air, "long MOX delay: VOX lets go when speech ends");
      r.run(true, 5);
      CHECK(r.presses == 2, "keys again for the next words"); }
    { Rig r; r.run(true, 10); r.tick(false); r.run(true, 8);
      CHECK(r.presses == 2 && r.req, "speech during its own release keys again"); }
    { Rig r; r.manual(true); r.run(true, 10); r.run(false, 5);
      CHECK(r.req, "never releases a manual key");
      r.run(true, 3); r.manual(false); r.run(true, 20);
      CHECK(r.presses == 0, "still talking after MOX off: does not key");
      r.run(false, 1); r.run(true, 3);
      CHECK(r.presses == 1, "keys after a pause"); }
    { Rig r; r.run(true, 10); r.manual(true); r.run(false, 5);
      CHECK(r.req && !r.g.owns(), "MOX pressed over VOX takes the key"); }
    { Rig r; r.run(true, 10); r.req = false; r.run(true, 20);
      CHECK(r.presses == 1, "key cut while talking: waits for a pause"); }
}

static void meterTests() {
    using lyra::tx::MicLevelMeter;
    std::vector<double> loud(128), copy;
    for (int i = 0; i < 64; ++i) { loud[2*i] = (i & 1) ? 0.1 : -0.1; loud[2*i+1] = 0.0; }
    copy = loud;
    MicLevelMeter m;
    CHECK(m.read() == 0.0, "no audio reads zero");
    for (int i = 0; i < 38; ++i) m.feed(loud.data(), 64);     // 50 ms
    const double v = m.read();
    CHECK(v > 0.095 && v < 0.101, "50 ms of -20 dBFS reads -20 dBFS");
    CHECK(loud == copy, "the audio is not changed");
    CHECK(m.read() == 0.0, "stopped stream reads zero");
    m.hold();
    CHECK(m.read() == v, "mic hold keeps the level");
    m.feedSilence();
    CHECK(m.read() == 0.0, "TCI audio reads zero");
}

int main() {
    gateTests();
    meterTests();
    const double MIC_LOUD  = db(-20.0);   // well above the -35 threshold
    const double MIC_QUIET = db(-60.0);   // well below
    const double RX_LOUD   = db(-2.0);    // speakers near full level: limit -17
    const double RX_QUIET  = db(-60.0);   // below

    VoxDetector::Params p;                 // defaults: -35 / -15 / 10 ms / 300 ms / anti ON
    p.openMs = 10; p.hangMs = 300;

    // 1. Silence never keys.
    {
        VoxDetector v; v.setParams(p);
        bool k = false;
        for (int i = 0; i < 100; ++i) k = step(v, MIC_QUIET, RX_QUIET, 5.0);
        CHECK(!k, "silence never keys");
    }

    // 2. Open-delay: loud mic for < openMs does NOT open (1 tick of 5 ms).
    {
        VoxDetector v; v.setParams(p);
        bool k = step(v, MIC_LOUD, RX_QUIET, 5.0);   // 5 ms < 10 ms openMs
        CHECK(!k, "open-delay: single 5 ms tick does not open");
        k = step(v, MIC_LOUD, RX_QUIET, 5.0);        // now 10 ms total
        CHECK(k, "open-delay: opens once openMs is reached");
    }

    // 3. Hang: after opening, mic drops → holds for hangMs then closes.
    {
        VoxDetector v; v.setParams(p);
        step(v, MIC_LOUD, RX_QUIET, 10.0);           // open
        CHECK(v.keyed(), "keyed after open");
        bool stillKeyedAt250 = true;
        for (int t = 0; t < 50; ++t)                // 50 * 5 ms = 250 ms < 300
            stillKeyedAt250 = step(v, MIC_QUIET, RX_QUIET, 5.0);
        CHECK(stillKeyedAt250, "held through the hang (250 ms < 300 ms)");
        bool k = true;
        for (int t = 0; t < 20; ++t)                // +100 ms → past 300 ms
            k = step(v, MIC_QUIET, RX_QUIET, 5.0);
        CHECK(!k, "closes after the hang expires");
    }

    // 4a. Anti-VOX suppresses opening when RX audio is loud.
    {
        VoxDetector v; v.setParams(p);
        bool k = false;
        for (int i = 0; i < 100; ++i) k = step(v, MIC_LOUD, RX_LOUD, 5.0);
        CHECK(!k, "anti-VOX blocks opening while RX audio is loud");
    }
    // 4a2. Turned down, the same band noise never blocks; and a voice
    //      beats speakers at a normal level, while their bleed does not.
    {
        VoxDetector v; v.setParams(p);
        step(v, MIC_LOUD, db(-59.0), 10.0);
        CHECK(v.keyed(), "speakers turned down do not block");
        VoxDetector w; w.setParams(p);
        bool k = false;
        for (int i = 0; i < 40; ++i) k = step(w, db(-33.0), db(-10.0), 50.0);
        CHECK(!k, "bleed above the threshold does not key");
        CHECK(step(w, db(-18.0), db(-10.0), 50.0), "talking over the speakers keys");
    }
    // 4a3. The speakers lag: bleed that arrives late is still blocked.
    {
        VoxDetector v; v.setParams(p);
        step(v, MIC_QUIET, db(-5.0), 50.0);
        bool k = false;
        for (int i = 0; i < 8; ++i) k = step(v, db(-25.0), 0.0, 50.0);
        CHECK(!k, "late bleed (400 ms) does not key");
        for (int i = 0; i < 6; ++i) k = step(v, db(-25.0), 0.0, 50.0);
        CHECK(k, "the hold ends");
    }
    // 4b. …but opens fine when RX is quiet.
    {
        VoxDetector v; v.setParams(p);
        step(v, MIC_LOUD, RX_QUIET, 10.0);
        CHECK(v.keyed(), "opens with mic loud + RX quiet");
    }
    // 4c. Anti-VOX OFF → RX loud no longer blocks.
    {
        VoxDetector::Params np = p; np.antiVoxOn = false;
        VoxDetector v; v.setParams(np);
        step(v, MIC_LOUD, RX_LOUD, 10.0);
        CHECK(v.keyed(), "anti-VOX disabled: opens even with RX loud");
    }

    // 5. Anti-VOX does NOT drop an already-open key (RX goes loud mid-TX).
    {
        VoxDetector v; v.setParams(p);
        step(v, MIC_LOUD, RX_QUIET, 10.0);           // open (RX quiet)
        CHECK(v.keyed(), "open before RX rises");
        bool k = step(v, MIC_LOUD, RX_LOUD, 5.0);    // RX now loud, mic still loud
        CHECK(k, "already-open key is not dropped by anti-VOX");
    }

    // 6. reset() forces closed + clears accumulators.
    {
        VoxDetector v; v.setParams(p);
        step(v, MIC_LOUD, RX_QUIET, 10.0);
        CHECK(v.keyed(), "keyed before reset");
        v.reset();
        CHECK(!v.keyed(), "reset closes the gate");
        bool k = step(v, MIC_LOUD, RX_QUIET, 5.0);   // must re-earn the open-delay
        CHECK(!k, "reset cleared the open accumulator");
    }

    std::printf("\n%s (%d failures)\n", g_fail ? "TEST FAILED" : "ALL PASS", g_fail);
    return g_fail ? 1 : 0;
}
