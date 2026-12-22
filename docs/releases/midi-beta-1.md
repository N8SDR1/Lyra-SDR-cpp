# Lyra 0.25.54.1 — MIDI controller beta (testers only)

Pre-release for testing; not the public build. **v0.25.54** stays the
latest release and the in-app updater does not offer this one.

## What changed

- **MIDI controllers work in Lyra directly.** Settings → **MIDI**: no
  helper program and no TCI setup. Wheels, knobs, faders and buttons, with
  **Learn**, a live **Monitor**, and import / export to share layouts.
  Based on **TciMidi** by Anthony, KG4WQP, and reads its mapping files.
- **Layouts included:** **CTR2-Max** (Anthony's) and a starter layout for
  the **Hercules DJControl Compact**.
- **Transmit safety.** If the controller is unplugged while one of its
  buttons is transmitting, Lyra drops transmit. Lyra also drops transmit
  if a TCI program keys the radio and then crashes or disconnects.

Everything else is v0.25.54. Lyra does not drive controller lights yet.

**This has not been tried on a real controller yet. Use a dummy load, with
the amplifier off, until the transmit test below passes.**

## Test

1. Install over 0.25.54 (settings stay). Close TciMidi or any other MIDI
   program: only one program can use the controller at a time.
2. Settings → **MIDI**: choose your controller and tick **Use a MIDI
   controller**. The status should turn green.
3. Click **Layouts** and load the one for your controller.
4. On receive, try every control. Watch the **Monitor** box: it shows what
   each control sends and what Lyra does with it.
   - A wheel that only tunes one way: change its **Wheel** setting.
   - A control that says *not assigned*: use **Learn** to set it up.
5. **Transmit test, dummy load only.** Hold or press your transmit button,
   then unplug the controller's USB cable. Lyra should drop back to receive
   within about a second. Plug it back in: it should reconnect by itself
   and stay in receive. If Lyra stays in transmit, click **MOX** to stop
   it and report it.

**Transmit buttons in the included layouts**

| Controller | Transmit | Tune |
|---|---|---|
| CTR2-Max | MOX On/Off (#99): press on, press off | Tune (#52): press on, press off |
| DJControl Compact | Left Play: while held | Right Play: while held |

## Please report

- Your controller and radio.
- Anything wrong or missing, with the matching **Monitor** lines.
- Whether the unplug test passed.
- If you changed the layout, **Layouts → Export to file** and send it, so
  it can ship with Lyra.

To go back: reinstall **v0.25.54**.

SHA256 `Lyra-Setup-0.25.54.1.exe`: `C5207E2B5107722CC79336C98EDB281F4E1BCEA658307AB655FBDA3FD5B87BC2`
