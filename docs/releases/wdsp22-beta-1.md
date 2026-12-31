# Lyra WDSP 2.2 Test 0.25.57.8 (testers only)

Pre-release for testing; not the public build. **v0.25.57** stays the latest
release and the in-app updater does not offer this one.

This is a **separate copy of Lyra** with the new **WDSP 2.2.0** engine and its
new PureSignal. It installs next to your normal Lyra and does not change it.

**First things first**

- **Close your normal Lyra first.** Only one can run at a time.
- **The first start takes several minutes** while it optimizes FFT plans. That happens once. It also brings over your normal Lyra settings.
- It does not connect by itself: press **Start**. **PureSignal starts OFF.**
- The title bar shows **[Lyra-WDSP22-Test]**, so you can tell them apart.
- **Use a dummy load first, with any amplifier out of line.**

## What is different from 0.25.57.2

- **WDSP 2.2.0** with the new PureSignal and new messages on its panel. **MOX wait, CAL wait and Amp delay** are in **Settings → Hardware → Transmit**.
- **Automatic diversity nulling.** In the **DIV** panel press **ON**, then **AUTO**. For radios with two receivers: Brick3SDR, ANAN-100D / 200D, 7000DLE / 8000DLE and Anvelina-Pro3. The second antenna goes on the jack marked **RX2**.
- **Brick3SDR:** choosing **RX2** as the RX input now really uses the RX2 jack.
- **ANAN-10 to 200D:** choosing **Ext1** or **XVTR** now also switches the relay for that jack.
- **Replay can be switched off:** **Settings → Recording → Keep the last 2 minutes for Replay**.
- **PA OFF warning:** the **P2** box turns orange if you transmit with Enable PA off.
- **Less CPU** while the Diversity panel is open.

## Please test

1. **PureSignal:** same band, amp, drive and mic in both copies. Which one locks faster and stays steadier?
2. **Noise reduction:** compare NNR and NR2 with your normal Lyra.
3. **CPU and temperature:** run 10 minutes with Replay kept and 10 minutes with it off. Is there a difference?
4. **DIV AUTO:** does the station get easier to copy, not only quieter?

All of this was tried on a Brick3SDR only. **None of it has been tried on a Hermes Lite 2 or an ANAN in this version**, so those reports help the most.

## Please report

- Your radio, amp, band and drive in percent, and which tests you did.
- What went wrong and what you were doing. **Help → Show Log… → Save** gives you a file to send.
- Post in the Lyra Discord channel or on [GitHub Issues](https://github.com/N8SDR1/Lyra-SDR-cpp/issues).

## Going back

Just start your normal Lyra. To remove the test copy: **Windows Settings → Apps → Lyra WDSP 2.2 Test → Uninstall**.

The source code, with the modified WDSP 2.2.0, is in `Lyra-WDSP22-Test-Source-0.25.57.8.zip` below.

SHA256 `Lyra-WDSP22-Test-Setup-0.25.57.8.exe`:
`081069148AFB769D22D0DD9DAEE4F61B25A752343DD1D7B8CBFF8537864AB32C`
