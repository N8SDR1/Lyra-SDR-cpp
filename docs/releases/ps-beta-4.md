# Lyra 0.25.49.4 — PureSignal BETA 4 (testers only)

**This is a test build, not a public release.** It is only for the testers
we have asked to try it. Lyra's update check does not offer it.

Built on **v0.25.49 Double Double** plus PureSignal betas 1–3. Only
PureSignal behaviour changes.

## Before you install

1. In Lyra, make a **backup** (Settings → Backup & Restore) and keep the file.
2. Note your current PureSignal settings (attenuator, SetPk, feedback input).

## What changed

- **PureSignal no longer drops its correction when it has to work hard.**
  Lyra was meant to use a relaxed setting for the check PureSignal does
  before it keeps a correction (the same 0.02 that deskHPSDR uses), but the
  stock WDSP 2.11 engine had no way to accept it, so the strict 0.06 stayed
  in force. With low feedback or a lot of correction to apply, PureSignal
  kept resetting and starting over, which showed as the correction
  switching off and on and the PEP meter bouncing. Lyra's WDSP engine now
  accepts the setting, and on our bench the correction stays on and the
  meter is steady.
- **No attenuator dip on the first key-down.** The PureSignal
  auto-attenuator no longer drops to 0 dB for a moment before the first
  feedback reading arrives.
- The diagnostic log now shows which PureSignal engine is loaded and the
  threshold in use (`[PS] deadlock threshold: 0.02 (set)`).
- Everything from betas 1–3 stays (band-pass bypass during PureSignal on
  7000/8000/Orion MkII/G2, feedback input choice, live FB, diagnostic log).

The WDSP change is published with the source as
`third_party/wdsp-patches/0001-ps-deadlock-min-frac-setter.patch`. Noise
reduction and everything else in WDSP are unchanged.

## What we would like from you

Please repeat the test you did before, as close to the same as you can:
same band, same power, same amplifier, same sampler cabling.

1. Install. Check **PureSignal feedback input** still matches where your
   sampler is cabled.
2. Turn on **PureSignal diagnostic log** (Settings → Hardware → Transmit).
3. Press **Reset** on the PureSignal panel, then run a **two-tone for about
   30 seconds**.
4. Watch the **PEP meter**: does it hold steady, or bounce?
5. Judge the signal **on another receiver**: a WebSDR, a second station, or a
   spectrum analyzer. Lyra's own panadapter shows the signal before the
   amplifier while you transmit, so it cannot show this distortion.
   Screenshots with PureSignal **on** and **off** please.
6. Send `lyra-log.txt` (Help → Show Log → Save…) and the screenshots.

PureSignal works best a little below the point where the radio or amplifier
runs out of power. If you can, also try a run 2–3 dB below your usual
output.

## Going back

Download **Lyra-Setup-0.25.49.exe** from the
[v0.25.49 release](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/tag/v0.25.49)
and install it over the beta. Settings stay. If anything looks off, restore
the backup you made before installing.

## Install

Download **Lyra-Setup-0.25.49.4.exe** below and run it. Installs over
0.25.49 or an earlier beta; settings stay.

SHA256 `Lyra-Setup-0.25.49.4.exe`:
`e4d2793cdc148048eaa0b96196bd1dcd60155464fb864eaa590a140ce4a3ad54`
