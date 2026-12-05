# Lyra 0.25.49.2 — PureSignal BETA 2 (testers only)

**This is a test build, not a public release.** It is only for the testers
we have asked to try it. Lyra's update check does not offer it.

Built on **v0.25.49 Double Double** plus PureSignal beta 1. Only PureSignal
behaviour changes.

## Before you install

1. In Lyra, make a **backup** (Settings → Backup & Restore) and keep the file.
2. Note your current PureSignal settings (pad / attenuator, SetPk).

## What changed

- **New: PureSignal feedback from an external sampler.**
  Settings → Hardware → Transmit → *PureSignal feedback from external sampler
  (RX BYPASS jack)*. Until now Lyra always took the PureSignal feedback from
  the radio's internal coupler. If your sampler sits after a linear amplifier
  and is cabled to the **RX BYPASS** jack, tick this box: PureSignal then
  measures and corrects the whole chain, amplifier included. This is the same
  as Thetis "RX1 out on TX" and Zeus "External (bypass)". Leave it off if you
  use the internal coupler. Saved per radio.
- **Steadier attenuator at key-up.** For the first half second after key-up
  the radio is still switching the feedback routing; Lyra now ignores those
  readings, rejects impossible ones, and only steps the attenuator when two
  readings in a row agree.
- **More detail in the PureSignal diagnostic log.** Each second while
  transmitting it now also records the correction PureSignal is applying, the
  amplifier compression it measures, and the transmit level before and after
  the PureSignal stage.
- Everything from beta 1 stays: live feedback level, 100 ms check, optional
  diagnostic log.

No change to the PureSignal engine (WDSP) itself.

## What we would like from you

1. Install. Turn on **PureSignal diagnostic log** (Settings → Hardware →
   Transmit).
2. If your sampler is on the RX BYPASS jack, tick **PureSignal feedback from
   external sampler**.
3. Press **Reset** on the PureSignal panel, then run a **two-tone for about
   30 seconds**.
4. Take a screenshot of the two-tone on a receiving station after at least 15
   seconds, with PureSignal on and with it off.
5. Send `lyra-log.txt` (Help → Show Log → Save…).

## Going back to 0.25.49

Download **Lyra-Setup-0.25.49.exe** from the
[v0.25.49 release](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/tag/v0.25.49)
and install it over the beta. Settings stay. If anything looks off, restore
the backup you made before installing.

## Install

Download **Lyra-Setup-0.25.49.2.exe** below and run it. Installs over
0.25.49 or beta 1; settings stay.

SHA256 `Lyra-Setup-0.25.49.2.exe`:
`7180FCF0B1EBE980F61E2F2E7F64BEF8FE68D447560F77B6FFF5709F329C3EDB`
