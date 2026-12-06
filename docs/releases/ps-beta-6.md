# Lyra 0.25.49.6 — PureSignal BETA 6 (testers only)

**This is a test build, not a public release.** It is only for the testers
we have asked to try it. Lyra's update check does not offer it.

Built on **v0.25.49 Double Double** plus PureSignal betas 1–5. Only
PureSignal behaviour changes. If this beta tests well it becomes the next
full release in a few days.

**Hermes Lite 2 users with PureSignal wanted.** None of the PureSignal
betas has been tried on an HL2 yet. If you run PS on an HL2, a short
two-tone and some voice with your log would help a great deal.

## Before you install

1. In Lyra, make a **backup** (Settings → Backup & Restore) and keep the file.
2. Note your current PureSignal settings (attenuator, SetPk, feedback input,
   correction hold).

## What changed since beta 5

- **PureSignal now calibrates in voice.** In beta 5 the auto-attenuator
  followed the feedback level as it changed from syllable to syllable,
  moved the pad every second or two, and each move restarted PureSignal,
  so it never finished a calibration while you talked. On a pause in
  speech it could also drop the pad to 0 dB.
  - In voice the pad is now judged only after PureSignal finishes a
    calibration, using the engine's own feedback level (window 128–181),
    the same way Thetis does. The FB number still moves while you talk;
    the pad no longer chases it.
  - During a **2-tone** the pad still follows the live feedback level, so
    a short 2-tone remains the quickest way to set the pad on a band.
  - Applies to all radios, HL2 included.
- **Help guide:** the PureSignal section now covers the feedback input
  picker, correction hold, over-drive warning, diagnostic log, and how the
  auto-attenuator behaves in voice and 2-tone.

Bench result (BrickSDR3, 40 m, external amplifier sampler on Ext1): the pad
settled once at 4 dB, then 18 seconds of voice gave 4 calibrations with
correction on throughout and no pad moves.

## Everything from earlier betas

- PureSignal correction hold setting and OVER-DRIVE warning (beta 5).
- PureSignal holds its correction instead of dropping out and bouncing the
  PEP meter when it has to work hard (beta 4).
- No attenuator dip on the first key-down (beta 4).
- Band-pass filter bypass during PureSignal on ANAN-7000DLE / 8000DLE /
  Orion MkII / G2 (beta 3).
- PureSignal feedback input choice: Internal coupler / Ext1 / ByPass
  (betas 2–3).
- Live feedback level and the PureSignal diagnostic log (beta 1).

## What we would like from you

1. Install. Check **PureSignal feedback input** matches where your sampler
   is cabled (Settings → Hardware → Transmit), and leave **correction
   hold** on **Lenient**.
2. Turn on **PureSignal diagnostic log** (same place).
3. Set drive a little below where your radio or amplifier runs out of
   power. Run a **2-tone for about 10 seconds** to set the pad.
4. Then **talk continuously for 30 seconds or more** without dropping PTT.
   The first calibration in voice can take around 10 seconds.
5. Note whether PureSignal corrects in voice, whether the **ATT** value
   stays put while you talk, and whether **OVER-DRIVE** appears.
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

Download **Lyra-Setup-0.25.49.6.exe** below and run it. Installs over
0.25.49 or an earlier beta; settings stay.

SHA256 `Lyra-Setup-0.25.49.6.exe`:
`f4f1dc240a6e6ea5b0f87efbb9ab3cac4d28054c7bc07c3975d221d6ba3b9786`
