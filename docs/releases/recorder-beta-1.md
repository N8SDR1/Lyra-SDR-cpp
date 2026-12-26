# Lyra 0.25.56.2 — Recorder playback and fixes (testers only)

Pre-release for testing; not the public build. **v0.25.56** stays the
latest release and the in-app updater does not offer this one. It includes
everything in the 0.25.56.1 power meter test build.

## New

- **Play your recordings in Lyra.** **▶ Play…** on the Recorder panel. Pause, skip, or click anywhere on the slider; the panadapter pictures follow along. Plays on a PC sound device only, and stops when you transmit.
- **Record your own TX audio.** Tick **My TX audio** on the Recorder panel (off by default) and a contact plays back with both sides. It is a copy: your signal on the air is not changed. Tune, two-tone and CW are recorded as silence.
- **Power settings go up to 1500 W** (was 200 W), so radios over 200 W can be calibrated.

## Fixed

- **PureSignal:** Reset and Off now really clear the correction, and so does a TX band change.
- **TX Inhibit** also blocks CW. A Tune or two-tone that was refused no longer stays armed.
- **CAT:** if a program keys the radio and then disconnects, Lyra stops transmitting. On a serial port the program must hold DTR while the port is open.
- **CAT and TCI** ignore impossible frequencies and levels.
- **Closing Lyra while recording** finishes the recording first.
- **Restoring a backup:** "Restart now" reopens Lyra, and your restored panel layout is kept.
- **Memory import** keeps your list if the file has nothing usable, and keeps quotes in names and notes.
- **Log window:** no more crash on exit after opening it.
- **DX cluster** notices a dead connection and reconnects.
- **PC clock check** now says ahead or behind the right way round.
- **SpotHole** spots no longer come back after you switch it off.
- Drive % help and the Diversity star background work again.

## Please test

Use a dummy load first. Then use Lyra as you normally do.

1. **Everyone:** your normal receive and transmit. Does anything act differently from before?
2. **Recorder:** record a minute or two with **My TX audio** on, then play it. Are both sides there, in order, at about the same loudness? Ask someone whether your on-air audio is unchanged.
3. **Hermes Lite 2 / 2+:** these changes have **not been tried on an HL2 yet**. Try SSB, CW, Tune, and **TX Inhibit** with CW.
4. **Loggers and CAT / TCI programs:** click spots, change band and mode, and key through the program if you use that.
5. **PureSignal:** normal use, then **Reset**, then a band change.
6. **Backup:** restore a snapshot, choose **Restart now**, and check that your layout came back.
7. **ANAN-7000DLE, 8000DLE, Orion MkII, Anvelina-Pro3, Red Pitaya:** see below.

**Those five models:** coming from 0.25.56 or older, Lyra clears the old
meter corrections once, because they no longer fit. TUN into a dummy load
with the amplifier off, compare Lyra's watts with your meter, then use
**Settings → PA Gain → Calibrate this band** on each band you use. If you
already did this in 0.25.56.1 it is kept.

## Please report

- Your radio, and which of the tests you did.
- What went wrong and what you were doing. **Help → Show Log… → Save** gives you a file to send.

## Good to know

- With **My TX audio** off, a recording on a Protocol 2 radio skips your overs. In an **MP4** made from such a recording, the pictures can run late. The player in Lyra stays in step.

## Going back

Reinstall **v0.25.56** from GitHub. Your settings stay. On the five models
above, the older version will read too few watts again.

SHA256 `Lyra-Setup-0.25.56.2.exe`:
`81CC955924F739600138DACD22581D5A4279D68255DF6E10DAAD8D82BD6FE709`
