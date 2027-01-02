# Test builds

One line of test builds, one list. Update this file in the same commit as the
version number.

**Rules**

1. All new work goes into this branch, `feature/wdsp-2.2-test`. Nowhere else.
2. Every build gets the next number, also one that only the developer runs.
   A number is never used twice.
3. A build that is given to anyone is committed first.
4. Only one test build is offered at a time. Older pages say "Replaced".
5. Release tags contain no version number, or the update check offers them to
   everyone.
6. Before a build, this must print nothing:
   `git log --oneline feature/wdsp-2.2-test..feature/wdsp-2.10`

**Current**

- Offered to testers: **0.25.57.11**
- Newest, not offered yet: **0.25.57.12**
- Public: **v0.25.57**

| Version | Date | Status | New in it | Tried on a radio |
|---|---|---|---|---|
| 0.25.57.12 | 2027-01-02 | Not offered yet | Mouse wheel on AF, Bal, SQ, NR Mode, NNR Mask, LMS, NB, APF, BIN. PureSignal correction in numbers in Amp View. Cyan correction curve drawn right. Guide links | Brick3SDR: wheel, numbers and curve good |
| 0.25.57.11 | 2027-01-01 | **Testers** (`wdsp22-beta-2`) | Everything in one: 0.25.57.10 + the WDSP 2.2 line. AGC gain slider, better Auto, PTT at connect, what keyed the radio, TCI program that freezes, copy settings from normal Lyra | Brick3SDR |
| 0.25.57.10 | 2027-01-01 | Replaced (`features-beta-1`) | Power curve, Drive and Tune in watts, pulsed tune, AGC per band and mode, Learn my voice. WDSP 2.11 | Brick3SDR |
| 0.25.57.9 | 2026-12-31 | Never offered | Pulsed tune in the WDSP 2.2 line | No |
| 0.25.57.8 | 2026-12-31 | Replaced (`wdsp22-beta-1`) | First offered WDSP 2.2 test: new PureSignal, DIV AUTO | Brick3SDR |
| 0.25.57.3 to .7 | 2026-12-30 | Developer only | Steps towards 0.25.57.8 | Brick3SDR |
| 0.25.57.2 | 2026-12-30 | Replaced (`tools-beta-1`) | VOX, paddle, KiwiSDR, Send on air, Audio Scope, SWR Sweep | Brick3SDR |
| 0.25.57.1 | 2026-12-29 | Replaced (`monitor-beta-1`) | Quick TX monitor, keyboard shortcuts | Brick3SDR |

**Reports from testers**

- Pulsed tune: works on an ANAN-7000 class radio with a Ten-Tec Titan III
  (2027-01-02).

**Still to be tried by anyone:** Hermes Lite 2 and ANAN for nearly everything
else.
