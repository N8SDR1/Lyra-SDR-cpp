# Lyra 0.25.54.4 — Audio outputs + MIDI beta (testers only)

Pre-release for testing; not the public build. **v0.25.54** stays the
latest release and the in-app updater does not offer this one. It replaces
the MIDI betas and includes everything in them.

**Start with Vol and Monitor turned down.** On Protocol 2 radios (Brick,
ANAN) the radio's own headphone jack is about **10 dB louder** than before.

## What changed

- **RX Out** (was **Out**) on the Audio panel: on a Protocol 2 radio the
  first entry is now **Radio headphones / speaker** and works at once, with
  no Stop / Start. Before, picking the first entry silenced all audio. Lyra
  remembers the choice for each radio.
- **Mon Out** (new), next to the Monitor slider: where **MON TX** plays.
  **Same as receive audio** is the default. Or pick the radio's own jack or
  any PC device, for example receive on speakers and yourself in headphones.
  It never moves receive audio. The button is orange when it is set.
- **Radio headphone jack level:** a level cut meant only for the Hermes
  Lite 2 was applied to every radio. It is gone on Protocol 2 radios.
- Both outputs are also in **Settings → Audio**.

RX Out and Mon Out were tried on a Brick3SDR. The Hermes Lite 2 has not
been re-tested with this build.

## Test MON TX — dummy load, amplifier off

1. Install over your current version. Settings stay.
2. Start the radio and plug your headphones into it. Click **RX Out** and
   pick **Radio headphones / speaker**. You should hear receive audio.
3. Leave **Mon Out** on **Same as receive audio** and turn **MON TX** on.
4. Key up, talk, and raise **Monitor** slowly. You should hear yourself.
5. Optional: set **RX Out** to a PC device and **Mon Out** to **Radio
   headphones / speaker**. Receive should play on the PC, and only your own
   voice in the radio's headphones.

## Please report

- Your radio, and whether the headphones are in the radio or the PC.
- Whether you hear yourself, and how high **Monitor** has to be.
- If you hear nothing: **Help → Show Log**, tick **Verbose debug
  logging**, Stop and Start the radio, key and talk for 15 seconds, then
  **Save** and send the file.
- MIDI users: the tests in the MIDI beta 3 notes still apply, above all
  unplugging the controller while it transmits into a dummy load.

To go back: reinstall **v0.25.54**.

SHA256 `Lyra-Setup-0.25.54.4.exe`: `597E8031B43035859808763E436C52B9F22C8C4044823EA3D7EDE5F240C5D7EE`
