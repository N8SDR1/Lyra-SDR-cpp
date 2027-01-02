# WDSP patches

Lyra's bundled `_native/wdsp.dll` is built from WDSP 2.2.0
(https://github.com/TAPR/OpenHPSDR-wdsp) with `2.2.0-lyra.patch` applied. WDSP
sources use CRLF line endings; `patch -p1 -l` ignores the difference. The full
modified source is attached to each Lyra release.

`2.2.0-lyra.patch` changes `calcc.c` only:

- PureSignal's top-bucket deadlock threshold (`DEADLOCK_MIN_FRAC`, 0.06)
  becomes a per-channel setting, exported as
  `SetPSDeadlockMinFrac(channel, frac)`. The default stays 0.06; Lyra sets
  0.02 when PureSignal is armed.
- Two limits for the low-level correction are raised from 1.8 to 4.0.

`0001-ps-deadlock-min-frac-setter.patch` belongs to WDSP 2.11, which Lyra used
from v0.25.42 to v0.25.57.
