**Lyra test version 0.25.57.8: testers wanted, all radios**

A separate copy with WDSP 2.2. It installs next to your normal Lyra. Close your normal Lyra first; the first start takes several minutes. **Dummy load first, amp out of line.**
<https://github.com/N8SDR1/Lyra-SDR-cpp/releases/tag/wdsp22-beta-1>

**All radios (HL2 / HL2+, Brick, ANAN)**
1. **SWR Sweep** (Tools). It transmits by itself, so start at low power.
2. **KiwiSDR** (Settings > Apps, then Apps). Does it follow your dial?
3. **Send on air** (Recorder > Play). Clean audio? Does your mic come back?
4. **VOX** and **Voice Keyer**, with a radio mic or a PC mic.
5. **Audio Scope** (Audio).
6. **PureSignal**, if you have it: does it lock faster than in your normal Lyra?
7. **Replay on / off** (Settings > Recording). Any change in CPU or temperature?

**Protocol 2 (BrickSDR2, Brick3, ANAN, Anvelina)**
8. **Paddle** in the radio's jack: first dit complete? Sidetone OK?

**Two receivers (Brick3, 100D / 200D, 7000 / 8000DLE, Anvelina-Pro3)**
9. **DIV > ON > AUTO** with a second receive antenna on RX2. Is the station easier to copy?

So far only my Brick3 has run most of this. **HL2 and ANAN reports help the most.**

Please post your radio, mic, band, drive in % and what you saw. If something went wrong, add Help > Show Log > Save.
Details: <https://github.com/N8SDR1/Lyra-SDR-cpp/wiki/Test-Version>
