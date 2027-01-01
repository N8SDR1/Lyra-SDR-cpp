# Test versions

New features go to testers first. The public version is still
**[v0.25.57](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/latest)**, and
Lyra's update message does not offer the test versions. There are two:

| | **Lyra 0.25.57.10** | **Lyra WDSP 2.2 Test 0.25.57.8** |
|---|---|---|
| For | Testing the **new features** | Testing the **new WDSP 2.2 engine** and its PureSignal |
| Installs | **Over** your normal Lyra | **Next to** your normal Lyra |
| Your settings | Kept | Copied at the first start |
| Download | ⬇️ [**Get 0.25.57.10**](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/tag/features-beta-1) | ⬇️ [**Get 0.25.57.8**](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/tag/wdsp22-beta-1) |

Not sure? Take **0.25.57.10**.

## What's in them, and which radios it is for

| Feature | In 0.25.57.10 | In 0.25.57.8 | Radios |
|---|:---:|:---:|---|
| **Power curve** and **Drive and Tune in watts** (the measuring transmits by itself) | ✅ | — | All |
| **Pulsed tune** for loading an amplifier | ✅ | — | All |
| **AGC remembered for each band and mode** | ✅ | — | All |
| **Learn my voice** for the phase rotator | ✅ | — | All |
| **SWR Sweep** (transmits by itself) | ✅ | ✅ | All |
| **Listen on a KiwiSDR** inside Lyra | ✅ | ✅ | All |
| **Send on air:** play a recording back on the air | ✅ | ✅ | All |
| **Audio Scope** | ✅ | ✅ | All |
| **VOX** and **voice keyer** on every radio and mic | ✅ | ✅ | All |
| **Replay on / off**, keyboard shortcuts, shorter top row | ✅ | ✅ | All |
| **Paddle in the radio's jack** with the radio's sidetone | ✅ | ✅ | Protocol 2 (Hermes Lite 2 already had it) |
| **PA OFF** warning when Enable PA is off | ✅ | ✅ | Protocol 2 |
| **WDSP 2.2** with the new PureSignal | — | ✅ | All |
| **DIV AUTO:** cancels noise with a second antenna | — | ✅ | Brick3SDR, ANAN-100D / 200D, 7000 / 8000DLE, Anvelina-Pro3 |

PureSignal still needs the hardware it needed before. **Almost everything here
has been tried on a Brick3SDR only**, so reports from a Hermes Lite 2 and from
ANAN radios help the most.

The new features stay off until you turn them on. How each one works is in the
[User Guide](User-Guide).

## Coming in the next test version

Finished, but **not in 0.25.57.10 yet**:

- **AGC gain slider** on the DSP + Audio panel, and an **Auto** that starts
  with less hiss. Dragging the slider keeps Auto on.
- **A PTT that is already on when Lyra connects no longer transmits.** Let go
  and press again. All radios.
- **The log says what keyed the radio:** foot switch, space bar, paddle, VOX,
  MIDI, TCI and so on.

**Too much hiss with Auto AGC today?** Right-click the AGC cell, turn **Auto**
on and set **off** to about **25**. Higher = less hiss.

## First start of 0.25.57.10

1. Close Lyra and install over it. Your settings stay.
2. Coming from 0.25.57 or older, **VOX is off**. Turn it back on if you use it.
3. The **power curve** goes up to full power: dummy load, amplifier out of line.

## First start of the WDSP 2.2 test

1. Close your normal Lyra. Only one can run at a time.
2. Start **Lyra WDSP 2.2 Test**. The first start takes several minutes.
3. Your normal settings come along. Press **Start** to connect.
4. PureSignal starts OFF. Use a dummy load first, with any amplifier out of line.

**Known in WDSP 2.2.0:** the auto notch (ANF) and LMS can misbehave with the
Low Latency receive filters. If they do, try the other filter type.

## Reporting

Say which version, radio, mic (radio or PC), band and drive in percent. If
something went wrong, add the file from **Help → Show Log… → Save**. Post in
the [Lyra Discord](https://discord.gg/BwjsQvjcSc) or on
[GitHub Issues](https://github.com/N8SDR1/Lyra-SDR-cpp/issues).

## Going back

- **0.25.57.10:** reinstall
  [v0.25.57](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/latest). Your
  settings stay.
- **WDSP 2.2 test:** start your normal Lyra. To remove the copy: **Windows
  Settings → Apps → Lyra WDSP 2.2 Test → Uninstall**.
