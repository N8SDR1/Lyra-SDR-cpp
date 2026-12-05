# Lyra 0.25.49.3 — PureSignal BETA 3 (testers only)

**This is a test build, not a public release.** It is only for the testers
we have asked to try it. Lyra's update check does not offer it.

Built on **v0.25.49 Double Double** plus PureSignal betas 1 and 2. Only
PureSignal behaviour changes.

## Before you install

1. In Lyra, make a **backup** (Settings → Backup & Restore) and keep the file.
2. Note your current PureSignal settings (attenuator, SetPk, feedback input).

## What changed

- **Band-pass filters bypassed during PureSignal (ANAN-7000DLE, 8000DLE,
  Orion MkII, G2 and other radios with the same filter board).** While
  PureSignal is on and you transmit, Lyra now takes the receive band-pass
  filter out of the feedback path, the same as Thetis's default "BPF ByPass
  on PS". With the filter left in, its inductors can add a little
  distortion of their own; PureSignal then corrects for distortion that is
  not in the transmitted signal and adds it to the real output. That would
  not show on Lyra's panadapter, only on another receiver or an analyzer.
  Receive, and transmit without PureSignal, use the filters as before. Other
  radios (ANAN-100/200, Brick, Hermes Lite 2) are unchanged.
- **PureSignal feedback input is now a choice:** Settings → Hardware →
  Transmit → *PureSignal feedback input*: **Internal coupler**, **Ext1** or
  **ByPass (RX BYPASS jack)**. Beta 2's checkbox becomes *ByPass*
  automatically. On the ANAN-7000/8000 and G2, Ext1 and ByPass use the same
  route, so either works there. Saved per radio.
- Everything from betas 1 and 2 stays.

No change to the PureSignal engine (WDSP) itself.

## What we would like from you

Please repeat the test you did before, as close to the same as you can:
same band, same power, same amplifier, same sampler cabling.

1. Install. Check **PureSignal feedback input** matches where your sampler
   is cabled (Internal coupler if you use the radio's own coupler).
2. Turn on **PureSignal diagnostic log** (Settings → Hardware → Transmit).
3. Press **Reset** on the PureSignal panel, then run a **two-tone for about
   30 seconds**.
4. Judge the signal **on another receiver**: a WebSDR, a second station, or a
   spectrum analyzer. Lyra's own panadapter shows the signal before the
   amplifier while you transmit, so it cannot show this distortion.
   Screenshots with PureSignal **on** and **off** please.
5. If you still have Thetis installed, the same two-tone in Thetis straight
   afterwards, on the same receiver, makes the best comparison.
6. Send `lyra-log.txt` (Help → Show Log → Save…) and the screenshots.

## Going back to 0.25.49

Download **Lyra-Setup-0.25.49.exe** from the
[v0.25.49 release](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/tag/v0.25.49)
and install it over the beta. Settings stay. If anything looks off, restore
the backup you made before installing.

## Install

Download **Lyra-Setup-0.25.49.3.exe** below and run it. Installs over
0.25.49 or an earlier beta; settings stay.

SHA256 `Lyra-Setup-0.25.49.3.exe`:
`3568697a1fbd5c44125c31103606024d8695b8c543099d0312059482ee69a6ce`
