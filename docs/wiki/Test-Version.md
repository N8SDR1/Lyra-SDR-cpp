# Test version — Lyra WDSP 2.2 Test 0.25.57.8

New features go to testers first. This copy installs **next to** your normal
Lyra and does not change it. The public version is still
**[v0.25.57](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/latest)**, and
Lyra's update message does not offer the test version.

> ### ⬇️ [**Download the test version →**](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/tag/wdsp22-beta-1)
> Get **`Lyra-WDSP22-Test-Setup-0.25.57.8.exe`** from that page.

## First start

1. Close your normal Lyra. Only one can run at a time.
2. Start **Lyra WDSP 2.2 Test**. The first start takes several minutes.
3. Your normal settings come along. Press **Start** to connect.
4. PureSignal starts OFF. Use a dummy load first, with any amplifier out of line.

## What's new, and which radios it is for

| Feature | HL2 / HL2+ | BrickSDR2, ANAN-10 to 100B | Brick3SDR, ANAN-100D / 200D, 7000 / 8000DLE, Orion MkII, Anvelina-Pro3 |
|---|:---:|:---:|:---:|
| **SWR Sweep** (transmits by itself) | ✅ | ✅ | ✅ |
| **Listen on a KiwiSDR** inside Lyra | ✅ | ✅ | ✅ |
| **Send on air:** play a recording back on the air | ✅ | ✅ | ✅ |
| **Audio Scope** | ✅ | ✅ | ✅ |
| **VOX** and **voice keyer** on every radio and mic | ✅ | ✅ | ✅ |
| **WDSP 2.2** with the new PureSignal | ✅ | ✅ | ✅ |
| **Replay on / off**, keyboard shortcuts, shorter top row | ✅ | ✅ | ✅ |
| **Paddle in the radio's jack** with the radio's sidetone | already had it | ✅ | ✅ |
| **PA OFF** warning when Enable PA is off | — | ✅ | ✅ |
| **DIV AUTO:** cancels noise with a second antenna | — | — | ✅ (not Orion MkII) |

PureSignal still needs the hardware it needed before. **Almost everything here
has been tried on a Brick3SDR only**, so reports from a Hermes Lite 2 and from
ANAN radios help the most.

## Known in WDSP 2.2.0

The auto notch (ANF) and LMS can misbehave with the Low Latency receive
filters. If they do, try the other filter type.

## Reporting

Say which radio, mic (radio or PC), band and drive in percent. If something
went wrong, add the file from **Help → Show Log… → Save**. Post in the
[Lyra Discord](https://discord.gg/BwjsQvjcSc) or on
[GitHub Issues](https://github.com/N8SDR1/Lyra-SDR-cpp/issues).

## Going back

Start your normal Lyra. To remove the test copy: **Windows Settings → Apps →
Lyra WDSP 2.2 Test → Uninstall**.
