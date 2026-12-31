// Greg VK3KV deadlock: pad 31, FB 0, cal never completes.
// DeskHPSDR hunts ATT from FB; Thetis-style cal-count hunt does not.

#include "ps/PsAutoAtt.h"
#include "ps/PsTuning.h"

#include <cstdio>

int main() {
    using lyra::ps::autoAttDeltaDb;
    using lyra::ps::autoAttNeedsStep;

    int fails = 0;
    auto expect = [&](bool ok, const char *msg) {
        if (!ok) {
            std::fprintf(stderr, "FAIL: %s\n", msg);
            ++fails;
        }
    };

    expect(autoAttNeedsStep(0, 31, 0, 31), "P2 FB=0 at pad 31 must hunt");
    expect(autoAttDeltaDb(0) == -15, "starved FB steps −15 dB");
    expect(autoAttNeedsStep(0, 0, 0, 31) == false,
           "P2 already at 0 dB, nowhere to go");
    expect(autoAttNeedsStep(152, 16, 0, 31) == false,
           "in-window FB must not hunt");
    expect(autoAttNeedsStep(200, 0, 0, 31), "hot FB must hunt up");
    expect(autoAttNeedsStep(0, 31, -28, 31), "HL2 FB=0 at 31 must hunt");
    expect(autoAttDeltaDb(24) == -15, "FB<25 is the coarse −15 step");

    using lyra::ps::voicePadNeedsStep;
    // Older engine: exactly as before.
    expect(voicePadNeedsStep(100, 0, 10, 0, false), "low FB steps down");
    expect(voicePadNeedsStep(0, 0, 10, 0, false), "old engine: FB 0 steps");
    expect(!voicePadNeedsStep(150, 0, 10, 0, false), "in window: no step");
    // 2.2: a rejected attempt never lowers the pad, but hot feedback raises it.
    expect(voicePadNeedsStep(100, 0, 10, 0, true), "2.2: good low FB steps");
    expect(!voicePadNeedsStep(100, 2, 10, 0, true), "2.2: rejected, no step down");
    expect(!voicePadNeedsStep(0, 0, 10, 0, true), "2.2: FB 0 is no reading");
    expect(voicePadNeedsStep(300, 2, 0, 0, true), "2.2: hot and rejected goes up");
    expect(!voicePadNeedsStep(100, 0, 0, 0, true), "2.2: already at the bottom");

    lyra::ps::OverdriveStop od;
    expect(!od.attempt(150, 2) && !od.attempt(150, 2), "two in a row: stay on");
    expect(od.attempt(150, 2), "third in a row: off");
    expect(!od.attempt(150, 2), "fires once");
    od.reset();
    od.attempt(150, 2); od.attempt(150, 2);
    expect(!od.attempt(150, 0), "a good one clears it");
    expect(!od.attempt(150, 2) && !od.attempt(150, 2), "count starts over");
    od.reset();
    for (int i = 0; i < 6; ++i)
        expect(!od.attempt(300, 2), "too hot is the pad's job, never off");

    using lyra::ps::PsTuning;
    using lyra::ps::clampPsTuning;
    const PsTuning d;
    expect(d.moxWaitS == 0.2 && d.calWaitS == 0.0 && d.ampDelayNs == 150,
           "timing defaults are what Lyra always used");
    expect(clampPsTuning(d) == d, "defaults pass unchanged");
    PsTuning t{9.0, -3.0, 999999};
    t = clampPsTuning(t);
    expect(t.moxWaitS == 1.0 && t.calWaitS == 0.0 && t.ampDelayNs == 20000,
           "too large or negative waits are limited");
    t = clampPsTuning(PsTuning{0.0, 99.0, -999999});
    expect(t.moxWaitS == 0.1 && t.calWaitS == 10.0 && t.ampDelayNs == -20000,
           "the other ends are limited");
    t = clampPsTuning(PsTuning{std::nan(""), std::nan(""), -300});
    expect(t.moxWaitS == 0.2 && t.calWaitS == 0.0 && t.ampDelayNs == -300,
           "a broken saved value falls back; a negative delay is kept");

    if (fails) {
        std::fprintf(stderr, "%d fail(s)\n", fails);
        return 1;
    }
    std::puts("test_ps_att_hunt: ok");
    return 0;
}
