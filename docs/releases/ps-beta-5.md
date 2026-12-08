# Lyra 0.25.49.5 — PureSignal BETA 5 (testers only)

**This is a test build, not a public release.** It is only for the testers
we have asked to try it. Lyra's update check does not offer it.

Built on **v0.25.49 Double Double** plus PureSignal betas 1–4. Only
PureSignal behaviour changes. If this beta tests well it becomes the next
full release in a few days.

**Hermes Lite 2 users with PureSignal wanted.** None of the PureSignal
betas has been tried on an HL2 yet. If you run PS on an HL2, a short
two-tone test and your log would help a great deal.

## Before you install

1. In Lyra, make a **backup** (Settings → Backup & Restore) and keep the file.
2. Note your current PureSignal settings (attenuator, SetPk, feedback input).

## What changed since beta 4

- **New setting: PureSignal correction hold** (Settings → Hardware →
  Transmit). It sets how far into over-drive PureSignal keeps correcting
  before it stops and starts again:
  - **Normal (engine standard)** — the WDSP engine's own setting. Stops
    as soon as the amplifier is over-driven.
  - **Lenient (recommended)** — the new default. Keeps correcting a little
    further, closest to the PureSignal of earlier WDSP versions.
  - **Most lenient** — what beta 4 used. Keeps correcting well into
    saturation, but cannot fully clean up a saturated amplifier.
- **New: over-drive warning.** When PureSignal stops correcting because the
  amplifier is over-driven, the PureSignal panel shows a red
  **OVER-DRIVE** for a few seconds. That means: reduce drive. You can turn
  it off with the tick box under the correction hold setting.

## Everything from earlier betas

- PureSignal holds its correction instead of dropping out and bouncing the
  PEP meter when it has to work hard (beta 4).
- No attenuator dip on the first key-down (beta 4).
- Band-pass filter bypass during PureSignal on ANAN-7000DLE / 8000DLE /
  Orion MkII / G2 (beta 3).
- PureSignal feedback input choice: Internal coupler / Ext1 / ByPass
  (betas 2–3).
- Live feedback level for the auto-attenuator and the PureSignal
  diagnostic log (beta 1).

## What we would like from you

1. Install. Check **PureSignal feedback input** matches where your sampler
   is cabled, and leave **correction hold** on **Lenient**.
2. Turn on **PureSignal diagnostic log** (Settings → Hardware → Transmit).
3. Set drive a little below where your radio or amplifier runs out of
   power. Press **Reset** on the PureSignal panel, then run a **two-tone
   for about 30 seconds**.
4. Note whether PureSignal locks and corrects, whether the **PEP meter**
   holds steady, and whether **OVER-DRIVE** appears.
5. If you can, turn the drive up until OVER-DRIVE appears, so we know the
   warning works on your radio.
6. Judge the signal **on another receiver** (WebSDR, second station or
   analyzer) with PureSignal **on** and **off**. Lyra's own panadapter
   cannot show amplifier distortion while you transmit.
7. Send `lyra-log.txt` (Help → Show Log → Save…), the radio model, and any
   screenshots.

**HL2 users:** please tell us whether PureSignal behaves the same as on
v0.25.49 (locks, corrects, auto-attenuator settles), better, or worse.

## Going back

Download **Lyra-Setup-0.25.49.exe** from the
[v0.25.49 release](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/tag/v0.25.49)
and install it over the beta. Settings stay. If anything looks off, restore
the backup you made before installing.

## Install

Download **Lyra-Setup-0.25.49.5.exe** below and run it. Installs over
0.25.49 or an earlier beta; settings stay.

SHA256 `Lyra-Setup-0.25.49.5.exe`:
`c260a607678ab5cc87cb1ec589995531d7d85d41890ba6c0dbe5aaaf72043093`
