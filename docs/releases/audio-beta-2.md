# Lyra 0.25.54.5 — TX monitor fix + MIDI beta (testers only)

Pre-release for testing; not the public build. **v0.25.54** stays the
latest release and the in-app updater does not offer this one. It replaces
audio beta 1 (0.25.54.4) and includes everything in it and in the MIDI
betas.

**Start with Monitor turned down.** MON TX is much louder than before.

## What changed

- **MON TX was silent unless a VAC had been running.** If you heard
  nothing with MON TX on and you do not use VAC, this may be why. It now
  works with VAC off.
- **MON TX now plays your finished transmit audio:** after the DSP rack,
  mic gain, leveler, TX filter and ALC. You hear yourself about a tenth of
  a second late. To go back to the mic with no delay, use **Settings →
  Audio → TX monitor hears**. AM, FM and CW still use the mic, and TUN and
  two-tone are not played.
- **Closing Lyra with unsaved profile changes** now asks whether to save
  them, and lists what you changed.

The monitor was tried on a Brick3SDR, with VAC on and off. The Hermes
Lite 2 has not been re-tested with this build.

## Test MON TX — dummy load, amplifier off

1. Install over your current version. Settings stay.
2. Leave VAC1 and VAC2 off. Start the radio in USB or LSB.
3. Set **RX Out** to where you listen. For headphones plugged into a
   Protocol 2 radio, pick **Radio headphones / speaker**. Leave **Mon Out**
   on **Same as receive audio**.
4. Turn **MON TX** on and **Monitor** down. Key up, talk, and raise
   **Monitor** slowly. You should hear yourself.
5. Unkey and listen for any blip of your own voice.

## Please report

- Your radio, and whether the headphones are in the radio or the PC.
- Whether you hear yourself, and whether there is a blip after you unkey.
- Whether others say your transmit audio sounds the same as before.
- If you hear nothing: **Help → Show Log**, tick **Verbose debug
  logging**, Stop and Start the radio, key and talk for 15 seconds, then
  **Save** and send the file.

To go back: reinstall **v0.25.54**.

SHA256 `Lyra-Setup-0.25.54.5.exe`: `B31A68D0C89FA7BB400FE36ADA88C9108204303278B8CCD4D6E157A0138D2E64`
