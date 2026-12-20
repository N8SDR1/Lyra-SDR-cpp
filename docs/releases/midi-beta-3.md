# Lyra 0.25.54.3 — MIDI controller beta 3 (testers only)

Pre-release for testing; not the public build. **v0.25.54** stays the
latest release and the in-app updater does not offer this one. It replaces
midi-beta-1 and midi-beta-2.

## New since beta 2

- **Panadapter zoom:** by knob, by wheel, in / out through the presets, or
  straight to a set zoom.
- **NNR** (neural noise reduction) on / off, and its model: Standard or
  Premium.

## Added in beta 2

MIDI buttons can now reach many more Lyra functions (Settings → **MIDI** →
**What it does**):

- **Messages:** waterfall ID, CW macros and voice clips (by F-key number),
  and Stop message.
- **Transmit:** 2-tone, VOX, PureSignal, TX profiles, mic gain (knob), and
  TX EQ, Combinator and Plate on / off.
- **Receive and tuning:** memories, GEN 1–3, CTUNE, NR mode, Auto AGC, Auto
  LNA / attenuator and Diversity.
- **Panels:** open or close Recorder, Tuner, CW, CW Decoder, Voice Keyer,
  Freq Cal, PureSignal, Amp View, Diversity, QRV and the EQ, Speech,
  Combinator and Plate panels.
- **Other:** start / stop recording, clear peak hold.

Buttons follow the same rules as the ones on screen. If Lyra refuses, the
status bar usually says why. Turn PureSignal on once from its own panel
before using a MIDI button for it.

**Transmit safety:** unplugging the controller also stops 2-tone, CW
macros, voice clips and the waterfall ID if the controller started them.

Beta 1 was confirmed working on a **CTR2-Max** (Anthony, KG4WQP). The new
functions have not been tried on a controller yet.

## Put a function on a button

1. Install over your current version. Your MIDI setup stays.
2. Settings → **MIDI** → click **Learn**, then press the button.
3. Choose **What it does**. If the button is already in the list, select it
   there and click **Save changes to selected**. Otherwise click **Add as
   new**.

**Waterfall ID:** press once to arm and send, press again to turn it off.
It needs USB or LSB in a ham band and your callsign in Settings. It
**transmits**, and repeats if a repeat time is set.

## Test — dummy load, amplifier off

1. Try the new functions you would use. The **Monitor** box shows what each
   button sends and what Lyra does with it.
2. **Unplug test.** Transmit from the controller, then pull its USB cable.
   Lyra should drop to receive within about a second, reconnect when you
   plug it back in, and stay in receive. If it stays in transmit, click
   **MOX** to stop it and report it.

## Please report

- Your controller and radio.
- **Whether the unplug test passed.**
- Anything wrong or missing, with the matching **Monitor** lines.
- If you changed the layout, **Layouts → Export to file** and send it, so
  it can ship with Lyra.

To go back: reinstall **v0.25.54**.

SHA256 `Lyra-Setup-0.25.54.3.exe`: `FFA5F1A010E5FB369A41E8E65C352ACE8F4FC637E46E0712AFB2EF310CC0923A`
