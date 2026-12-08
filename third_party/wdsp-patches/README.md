# WDSP patches

Lyra's bundled `_native/wdsp.dll` is built from TAPR OpenHPSDR-wdsp 2.11
(https://github.com/TAPR/OpenHPSDR-wdsp) with the patches in this folder
applied. Apply with `patch -p1 -l` inside the WDSP source tree (WDSP sources use
CRLF line endings; `-l` ignores the difference).

- `0001-ps-deadlock-min-frac-setter.patch` — makes PureSignal's top-bucket
  deadlock threshold (`DEADLOCK_MIN_FRAC`, 0.06) a per-channel setting and
  exports `SetPSDeadlockMinFrac(channel, frac)`, the same entry point
  deskHPSDR's WDSP build provides. The default stays 0.06; Lyra sets 0.02
  when PureSignal is armed.
