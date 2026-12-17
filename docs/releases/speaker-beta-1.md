# Lyra 0.25.52.1 — Radio speaker beta (testers only)

Pre-release for testing; not the public build. **v0.25.52** stays the
latest release and the in-app updater does not offer this one.

## What changed

- **Radio speaker on every Protocol 2 radio.** Settings → Hardware →
  Radio → **Audio: Radio speaker** sends receive audio to the radio's
  own headphone / speaker output. It was only offered on radios with a
  built-in speaker amplifier (ANAN-7000DLE / 8000DLE, G2, Anvelina), so
  an ANAN-200D could not pick it. It is now offered on all Protocol 2
  models.

Everything else is v0.25.52.

## Test

1. Install over 0.25.52 (settings stay).
2. Settings → Hardware → Radio: select your radio's row, set **Audio**
   to **Radio speaker**, then Stop and Start the radio (applied at the
   next open).
3. Receive audio should come from the radio's speaker / phones jack and
   no longer from the PC output. Make sure the same audio is not also
   going out a VAC or PC device into your mixer, or you will hear it
   twice.

To go back: reinstall **v0.25.52**.

SHA256 `Lyra-Setup-0.25.52.1.exe`: `35839E68BB17AA647B5CE4B2D861A29EC375F0B198A4CA9830F3AF1634974DCD`
