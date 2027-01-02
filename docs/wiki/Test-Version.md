# Test version

New features go to testers first. The public version is still
**[v0.25.57](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/latest)**, and
Lyra's update message does not offer the test version.

**There is now one test version, with everything in it:**

## ⬇️ [Get 0.25.57.11](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/tag/wdsp22-beta-2)

It is a separate copy called **Lyra WDSP 2.2 Test**. It installs **next to**
your normal Lyra and does not change it. It replaces 0.25.57.10 and the
earlier WDSP 2.2 test (0.25.57.8).

## Your settings

- **First time with a WDSP 2.2 test?** Nothing to do. The first start copies
  the settings from your normal Lyra.
- **Already had an older WDSP 2.2 test?** It still has your old settings. To
  bring over what you changed since:
  1. Open **Settings → Backup & Restore**.
  2. Click **Copy settings from normal Lyra…** and answer **Yes**. A snapshot
     is saved first, so you can go back.
  3. Close Lyra and open it again.

After that, the two Lyras keep separate settings.

## First start

1. Close your normal Lyra. Only one can run at a time.
2. Start **Lyra WDSP 2.2 Test**. The very first start takes several minutes.
3. Check **Drive**, **Tune** and **Enable PA**. PureSignal starts off.
4. Press **Start** to connect.
5. Use a dummy load first, with any amplifier out of line.

## What's in it, and which radios it is for

| Feature | Radios |
|---|---|
| 🆕 **AGC gain slider**, and an **Auto** that starts with less hiss | All |
| 🆕 **A TCI program that freezes while it transmits** no longer keeps you on the air | All |
| 🆕 **A PTT that is already on when Lyra connects** no longer transmits | All |
| 🆕 **The log says what keyed the radio:** foot switch, space bar, VOX, TCI and so on | All |
| **WDSP 2.2** with the new PureSignal | All |
| **DIV AUTO:** cancels noise with a second antenna. **Tools → DIV**, shown after the radio connects | Brick3SDR, ANAN-100D / 200D, 7000 / 8000DLE, Anvelina-Pro3 |
| **Power curve** and **Drive and Tune in watts** (the measuring transmits by itself, up to full power) | All |
| **Pulsed tune** for loading an amplifier | All |
| **AGC remembered for each band and mode** | All |
| **Learn my voice** for the phase rotator | All |
| **SWR Sweep** (transmits by itself) | All |
| **Listen on a KiwiSDR** inside Lyra | All |
| **Send on air:** play a recording back on the air | All |
| **Audio Scope** | All |
| **VOX** and **voice keyer** on every radio and mic | All |
| **Replay on / off**, keyboard shortcuts, shorter top row | All |
| **Paddle in the radio's jack** with the radio's sidetone | Protocol 2 (Hermes Lite 2 already had it) |
| **PA OFF** warning when Enable PA is off | Protocol 2 |

🆕 = new since 0.25.57.10.

PureSignal still needs the hardware it needed before. **Almost everything here
has been tried on a Brick3SDR only**, so reports from a Hermes Lite 2 and from
ANAN radios help the most. How each one works is in the
[User Guide](User-Guide).

**Known in WDSP 2.2.0:** the auto notch (ANF) and LMS can misbehave with the
Low Latency receive filters. If they do, try the other filter type.

## Please test

1. **Everyday use:** is anything worse than in your normal Lyra?
2. **TCI:** run WSJT-X or your logger as usual. Is any normal transmission cut
   off? It should not be.
3. **AGC Auto and the slider**, on a quiet band and a noisy one.
4. **PureSignal:** same band, amp, drive and mic in both Lyras. Which one locks
   faster and stays steadier?

## Reporting

Say which version, radio, mic (radio or PC), band and drive. If something went
wrong, add the file from **Help → Show Log… → Save**. "Works fine on my ..." is
a useful report too. Post in the
[Lyra Discord](https://discord.gg/BwjsQvjcSc) or on
[GitHub Issues](https://github.com/N8SDR1/Lyra-SDR-cpp/issues).

## Going back

Start your normal Lyra. To remove the test copy: **Windows Settings → Apps →
Lyra WDSP 2.2 Test → Uninstall**.

Have **0.25.57.10** as your normal Lyra? You can keep it, or reinstall
[v0.25.57](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/latest). Your
settings stay.
