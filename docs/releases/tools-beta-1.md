# Lyra 0.25.57.2 — VOX, paddle, KiwiSDR, Send on air, Audio Scope and SWR Sweep (testers only)

Pre-release for testing; not the public build. **v0.25.57** stays the
latest release and the in-app updater does not offer this one. It includes
everything from 0.25.57.1.

**Three things first**

- **VOX is off after this update.** Turn it back on if you use it.
- **SWR Sweep transmits by itself.** Try it on a dummy load first, with any amplifier in standby.
- **Paddle on a Protocol 2 radio:** keep an amplifier out of line for now.

## New

- **Listen on a KiwiSDR.** Add web receivers in **Settings → Apps**, then open one from **Apps** on the top row. A Kiwi plays inside Lyra and follows your frequency, mode and filter. It can mute while you transmit, or stay on so you can hear yourself. A WebSDR opens in your browser on your frequency.
- **Send on air.** Play a recording back over the air: **Recorder → ▶ Play…**, find the spot, tick **Enable TX** and press **Send on air**. It has its own level, and **Hear it here while sending**.
- **Audio Scope.** The waveform and spectrum of what you hear, and of your own finished audio while you transmit. It is in **DSP Rack**, or in **Audio ▾**.
- **SWR Sweep.** **Tools ▾ → SWR Sweep** plots your antenna's SWR across the range you pick, in green, amber and red. Sweeps can be saved and compared.
- **Shorter top row.** The panel buttons are now also in **Audio ▾** and **Tools ▾**. Everything still shows at first. Untick **On the row** for what you seldom use.

## Fixed

- **VOX** works on every radio and with a PC mic. It never worked on Protocol 2 radios (Brick, ANAN). **Anti-VOX** now follows your speakers.
- **Paddle and key on Protocol 2 radios:** a paddle in the radio's own jack works, with the radio's own sidetone.
- **Voice Keyer** clips go out on every radio and mic. They only worked on a Hermes Lite 2 with the radio's own mic.

## Please test

Use a dummy load first. All of this was tried on a Brick3 only. **None of it has been tried on a Hermes Lite 2 or an ANAN**, so those reports help the most.

1. **VOX:** turn it on and talk normally. Does it key on your first word and let go when you stop? Then play receive audio through your speakers: it should not key.
2. **Voice Keyer:** send a clip. Is it clean, and does your mic come back afterwards?
3. **Send on air:** send part of a recording, and press your foot switch partway. The recording should end and your mic take over.
4. **Paddle (Protocol 2):** plug it into the radio. Is the first dit complete, and do you hear the radio's sidetone? Try **CWU** and **CWL**, and turn on **TX Inhibit**: there should be no power out.
5. **KiwiSDR:** open one, then change band, mode and filter. Does it follow?
6. **Audio Scope:** watch it on receive and while you transmit. Ask someone whether your audio on the air is unchanged.
7. **SWR Sweep:** start with 80 m or 40 m, **Coarse** steps and low power. Is the line smooth? Does **Stop** end it at once?
8. **Top row:** untick a few names in **Tools ▾**, then open them from the menu.

## Please report

- Your radio, your mic (radio or PC), and which tests you did.
- What went wrong and what you were doing. **Help → Show Log… → Save** gives you a file to send.
- Post in the Lyra Discord channel or on [GitHub Issues](https://github.com/N8SDR1/Lyra-SDR-cpp/issues).

## Going back

Reinstall **v0.25.57** from GitHub. Your settings stay.

SHA256 `Lyra-Setup-0.25.57.2.exe`:
`28777257AAB2F9CBCF77167920C1867D2F2493199AB16FD1FF3C62EAAF91E322`
