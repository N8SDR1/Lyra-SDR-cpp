# Lyra 0.25.57.10 — Drive in watts, pulsed tune, AGC memory and Learn my voice (testers only)

Pre-release for testing; not the public build. **v0.25.57** stays the
latest release and the in-app updater does not offer this one. It includes
everything from 0.25.57.1 and
[0.25.57.2](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/tag/tools-beta-1).

This is normal Lyra and it installs over the one you have. It is **not** the
separate WDSP 2.2 test copy.

**First**

- **The new features do nothing until you turn them on.** Lyra works as before until then.
- **Coming from 0.25.57 or older? VOX is off after this update.** Turn it back on if you use it.
- **The power curve transmits by itself, up to full power.** Use a dummy load and take any amplifier out of line.

## New

- **Power curve.** **Settings → PA Gain**, at the bottom. Lyra steps a carrier from low to full drive into your dummy load and draws how many watts each Drive setting makes on that band.
- **Drive and Tune in watts.** On the bands you have measured, the two sliders can read in watts, up to a top you choose. Your settings and your power stay as they are. Percent stays the default.
- **Pulsed tune.** The **TUN** button can send short pulses for loading an amplifier: full peak power with a low average. **Settings → TX → Tune**, set **Tune button sends** to **Pulses**. Rate, on time and ramp are yours to set.
- **AGC for each band and mode.** Each band keeps its own AGC speed, threshold and Auto for SSB, CW, digital and AM. Right-click **AGC** to switch it on.
- **Learn my voice.** The phase rotator can find the best setting for your voice. **Settings → TX → Phase Rotator**, click **Learn my voice** and talk for about a minute. Nothing is transmitted.
- **Replay can be switched off.** **Settings → Recording → Keep the last 2 minutes for Replay**.
- **PA OFF warning** on Protocol 2 radios: the **P2** box turns orange if you transmit with **Enable PA** off.

## Fixed

- **Brick3SDR:** choosing **RX2** as the RX input now uses the RX2 jack.
- **ANAN-10 to 200D:** choosing **Ext1** or **XVTR** now also switches the relay for that jack.
- **Less CPU** while the Diversity panel is open.

## Please test

All of this was tried on a Brick3SDR only. **None of it has been tried on a
Hermes Lite 2 or an ANAN**, so those reports help the most.

1. **Power curve (dummy load, amplifier out of line):** calibrate the PWR meter for the band first, on the same page. Then click **Measure ...** and **Transmit**. Is the line smooth? Does **Stop** end it at once? Hermes Lite 2: small steps in the line are normal, a picture of it would help.
2. **Watts:** tick **Show the Drive and Tune sliders in watts**. Set about 5 W on two bands and compare with your own watt meter. Untick it: are your percents the same as before?
3. **Pulsed tune (dummy load first):** does it key, pulse and stop cleanly? Then press TUN with **Steady carrier** again: is it as before?
4. **AGC for each band and mode:** set different speeds on two bands and in SSB and CW. Do they come back when you return?
5. **Learn my voice:** which frequency did it find, and can anyone hear a difference? "Already right" is a normal answer; the gain is small.
6. **Everyday use:** is anything worse than in your last version?

Tests from 0.25.57.2 that nobody has done yet on a Hermes Lite 2 or an ANAN
are still welcome: VOX, Send on air, Audio Scope and SWR Sweep.

## Please report

- Your radio, amplifier, band and drive in percent, and which tests you did.
- What went wrong and what you were doing. **Help → Show Log… → Save** gives you a file to send.
- "Works fine on my ..." is a useful report too.
- Post in the Lyra Discord channel or on [GitHub Issues](https://github.com/N8SDR1/Lyra-SDR-cpp/issues).

## Going back

Reinstall **v0.25.57** from GitHub. Your settings stay.

SHA256 `Lyra-Setup-0.25.57.10.exe`:
`C98B44F59715217169AD36A25835B630E1A260E6D2389EA11D11AEC76DDBCB84`
