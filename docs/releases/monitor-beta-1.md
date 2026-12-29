# Lyra 0.25.57.1 — Quick TX monitor and keyboard shortcuts (testers only)

Pre-release for testing; not the public build. **v0.25.57** stays the
latest release and the in-app updater does not offer this one.

## New

- **Hear yourself without the delay.** New choice in **Settings → Audio → TX monitor hears**: **Quick: mic with TX filter (no delay)**. It plays your mic after Lyra's DSP rack, with your mic gain and your TX filter width, but without the Leveler and ALC. It only feeds the monitor; your signal on the air is not changed.
- **Your own keyboard shortcuts.** **Settings → Keyboard** gives any key a job: bands, modes, volume, filters, NR, Replay and more. Shortcut pads that send keyboard keys work too.

## Fixed

- **CW with SPLIT** transmits on the VFO B frequency shown.
- **Hermes Lite 2 / 2+:** the TX timeout and SWR protection now cover CW, and **TX Inhibit** also stops a key plugged into the radio's own jack.
- **Recorder:** **Auto-delete oldest** now works. It moves old sessions to the Recycle Bin and leaves renamed ones alone.
- Recordings, voice clips and CW decoder files work when your Windows user name has accented letters.

## Please test

Use a dummy load first. Then use Lyra as you normally do.

1. **Monitor:** turn on **MON TX** and start with the **Monitor** slider low. Set **TX monitor hears** to **Quick: mic with TX filter (no delay)** and talk. Can you talk comfortably, with no echo?
2. **Monitor sound:** change your TX filter, for example 2K and then 10K. You should hear the difference. Then compare with **Transmitted audio (short delay)**: how close does Quick sound?
3. **On the air:** ask someone whether your audio is unchanged.
4. **Keyboard:** give a few keys a job and use them. If you set a **Transmit while held (PTT)** key, check that it lets go when you release it, and when you switch to another program.
5. **CW with SPLIT:** check on a second receiver that you transmit where VFO B says.
6. **Hermes Lite 2 / 2+:** the CW changes have **not been tried on an HL2 yet**. Into a dummy load, try normal CW, then turn on **TX Inhibit** and press the key: there should be no power out.

## Please report

- Your radio, how you listen (radio headphones, PC sound device or VAC), and which tests you did.
- What went wrong and what you were doing. **Help → Show Log… → Save** gives you a file to send.
- Post in the Lyra Discord channel or on [GitHub Issues](https://github.com/N8SDR1/Lyra-SDR-cpp/issues).

## Going back

Reinstall **v0.25.57** from GitHub. Your settings stay.

SHA256 `Lyra-Setup-0.25.57.1.exe`:
`5112A957EEB7E950A19C82CC30398328DFD2990EA4133EC45B675D77C4BFC861`
