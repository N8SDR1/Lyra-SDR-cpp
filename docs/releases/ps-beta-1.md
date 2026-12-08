# Lyra 0.25.49.1 — PureSignal BETA 1 (testers only)

**This is a test build, not a public release.** It is only for the testers
we have asked to try it. Lyra's update check does not offer it.

Built on **v0.25.49 Double Double**. Everything else is the same as 0.25.49;
only PureSignal behaviour changes.

## Before you install

1. In Lyra, make a **backup** (Settings → Backup & Restore) and keep the file.
2. Note your current PureSignal settings (pad / attenuator, Set Pk).

## What changed

- **Live feedback level (FB).** The PureSignal engine only updates its FB
  number when a calibration pass succeeds, so after a power or sampler pad
  change it could stay frozen and the auto-attenuator would not react. Lyra
  now works out FB itself from the sampler and transmit levels it already
  measures, and the auto-attenuator uses that. A drive or pad change should
  now show in FB at once; if FB leaves its target range the attenuator
  steps and PureSignal re-calibrates.
- **Faster check.** FB and the auto-attenuator are checked every 100 ms
  (was 250 ms).
- **PureSignal diagnostic log (optional, off by default).**
  Settings → Hardware → Transmit, *PureSignal diagnostic log*. While you
  transmit with PureSignal on, Lyra writes one `[PS]` line a second to `lyra-log.txt`, plus
  a line for every attenuator step and engine reset. Help → Show Log opens
  the log.

No change to the PureSignal engine (WDSP) itself.

## What we would like from you

1. Install, turn on **PureSignal diagnostic log**.
2. Transmit as you normally would with PureSignal. Try a power change and,
   if you can, a sampler pad change.
3. Tell us: does FB now follow power/pad changes? Does the signal look
   cleaner to other stations than on 0.25.49?
4. Send `lyra-log.txt` (and `lyra-log.prev.txt` if Lyra was restarted).
   Help → Show Log shows where it is.

## Going back to 0.25.49

Download **Lyra-Setup-0.25.49.exe** from the
[v0.25.49 release](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/tag/v0.25.49)
and install it over the beta. Settings stay. If anything looks off, restore
the backup you made before installing.

## Install

Download **Lyra-Setup-0.25.49.1.exe** below and run it. Installs over
0.25.49; settings stay.

SHA256 `Lyra-Setup-0.25.49.1.exe`:
`036AC95D81223CD4B8EC51184E3F42E4A534159EBBBF37D73C1835A269F39175`
