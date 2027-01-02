# Lyra WDSP 2.2 Test 0.25.57.11 — everything in one (testers only)

**This is now the only test version you need.** It has everything from
[0.25.57.10](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/tag/features-beta-1)
and from the earlier
[WDSP 2.2 test](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/tag/wdsp22-beta-1),
plus the new items below.

Pre-release for testing; not the public build. **v0.25.57** stays the latest
release and the in-app updater does not offer this one.

It is a **separate copy of Lyra**. It installs next to your normal Lyra and
does not change it.

## Your settings

- **First time with a WDSP 2.2 test?** Nothing to do. The first start copies the settings from your normal Lyra.
- **Already had an older WDSP 2.2 test?** It still has your old settings. To bring over what you changed since:
  1. Open **Settings → Backup & Restore**.
  2. Click **Copy settings from normal Lyra…** and answer **Yes**. A snapshot is saved first, so you can go back.
  3. Close Lyra and open it again.

After that, the two Lyras keep separate settings.

**Before you transmit, check Drive, Tune and Enable PA.** PureSignal starts
off, and Lyra waits until you press **Start**.

## First start

- **Close your normal Lyra first.** Only one can run at a time.
- **The very first start takes several minutes** while it optimizes FFT plans. That happens once.
- The title bar shows **[Lyra-WDSP22-Test]**, so you can tell them apart.
- **Use a dummy load first, with any amplifier out of line.**

## New in this version

- **AGC gain slider** beside the AGC cell, and an **Auto** that starts with less hiss. With Auto on, the slider follows the band noise. Drag it for a little more or less gain, and Auto stays on.
- **A PTT that is already on when Lyra connects no longer transmits.** Let go and press again.
- **A TCI program that freezes while it transmits no longer keeps you on the air.** Lyra lets go after 15 to 30 seconds without an answer: **Settings → Network → Drop TX if the program freezes**.
- **The log says what keyed the radio**, for example *TX: keyed by the space bar*.
- **Copy settings from normal Lyra**, as above.

## Also in it

- **WDSP 2.2.0** with the new PureSignal. Timing is in **Settings → Hardware → Transmit**.
- **Automatic diversity nulling.** For radios with two receivers: Brick3SDR, ANAN-100D / 200D, 7000DLE / 8000DLE and Anvelina-Pro3. **DIV** is under **Tools** and only shows **after the radio has connected**. Press **ON**, then **AUTO**. The second antenna goes on the **RX2** jack.
- **Power curve**, and **Drive and Tune in watts**: **Settings → PA Gain**. Measuring transmits by itself, up to full power.
- **Pulsed tune** for loading an amplifier: **Settings → TX → Tune**.
- **AGC for each band and mode:** right-click **AGC**.
- **Learn my voice** for the phase rotator: **Settings → TX → Phase Rotator**. Nothing is transmitted.
- **SWR Sweep**, **Audio Scope**, **KiwiSDR inside Lyra**, **Send on air**, **VOX** and the **voice keyer** on every radio, and a **paddle in the radio's jack** on Protocol 2.

## Please test

Nearly all of this was tried on a Brick3SDR only. **Hermes Lite 2 and ANAN
reports help the most.**

1. **Everyday use:** is anything worse than in your normal Lyra? Receive, transmit, CW, digital.
2. **AGC slider and Auto:** does Auto sound right on a quiet band and on a noisy one?
3. **TCI:** run WSJT-X or your logger as usual. Is any normal transmission cut off? It should not be.
4. **PureSignal:** same band, amp, drive and mic in both Lyras. Which one locks faster and stays steadier?
5. **Power curve** (dummy load, amp out of line): is the line smooth, and do the watts agree with your own meter?
6. **DIV AUTO:** does the station get easier to copy, not only quieter?

## Please report

- Your radio, amp, band and drive, and which tests you did.
- What went wrong and what you were doing. **Help → Show Log… → Save** gives you a file to send.
- "Works fine on my ..." is a useful report too.
- Post in the Lyra Discord channel or on [GitHub Issues](https://github.com/N8SDR1/Lyra-SDR-cpp/issues).

## Going back

Just start your normal Lyra. To remove the test copy: **Windows Settings → Apps → Lyra WDSP 2.2 Test → Uninstall**.

The source code, with the modified WDSP 2.2.0, is in `Lyra-WDSP22-Test-Source-0.25.57.11.zip` below.

SHA256 `Lyra-WDSP22-Test-Setup-0.25.57.11.exe`:
`38FCEA084D34A8C81870813DA3287C9DB19FB4D85CCF12C385882650C155366E`
