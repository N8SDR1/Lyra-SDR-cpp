# Lyra 0.25.56.1 — Power meter fix (testers only)

Pre-release for testing; not the public build. **v0.25.56** stays the
latest release and the in-app updater does not offer this one.

## What changed

- **Forward power read far too low** on the **ANAN-7000DLE, ANAN-8000DLE, Orion MkII, Anvelina-Pro3** and **Red Pitaya**. Lyra used the power sensor values of a smaller radio. On a 7000DLE, a reading of 72 W should have been about 129 W.
- **The PWR meter ignored "Calibrate this band"** on every Protocol 2 radio, both Bricks included. The correction was saved but not shown.
- **One-time reset on those five models.** The first time you connect, Lyra clears the old meter corrections and learned amp-cap levels, because they no longer fit. PA Gain, Full Output and your cap setting stay as they are.

Your transmit power does not change; only the reading does. The one
exception is an armed Max cap, which now works from the correct watts.

The math is tested. It has not been tried on any of those five radios yet.

## Test it — dummy load, amplifier OFF and out of line

Use a dummy load rated for your full power, and keep each TUN short.

1. Install over your current version. Settings stay. Connect the radio.
2. Open **Settings → PA Gain**. The meter corrections should all show **—**.
3. If **Enable Max cap (arm)** is ticked, untick it. Leave PA Gain at 100.
4. Use USB or LSB, not CW. TUN at **100% drive** and compare Lyra's PWR with your external meter **before** you calibrate. Write both down.
5. Type your meter's reading into **"Your watt-meter reads:"** and press **Calibrate this band**. TUN again: Lyra should now match your meter.
6. Repeat for each band you use.
7. If you use the Max cap, arm it again and TUN once on each band.

## Please report

- Your radio, and for each band: Lyra's watts before calibrating, your meter's watts, and Lyra's watts after calibrating.
- Whether SWR still looks right.

**Brick users:** nothing is cleared. A correction you saved earlier will now
show on the meter. If a band looks wrong, press **Clear** beside it and
calibrate again.

## Going back

Reinstall **v0.25.56** from GitHub. On the five models above, the older
version will read too low again, with no corrections.

SHA256 `Lyra-Setup-0.25.56.1.exe`:
`9373335E0E78B6334847044E7507040AEBE5A922226C70BC1FC804EB80553133`
