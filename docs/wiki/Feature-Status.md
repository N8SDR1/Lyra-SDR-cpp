# Feature Status

Where Lyra stands today. Everything marked ✅ is shipped and working in
**v0.25.57 M56** on the **Hermes Lite 2 / 2+** (Protocol 1) and
**BrickSDR2 / Brick3SDR** (Protocol 2), unless a row says otherwise.
**v0.25.57** adds **instant replay** with **Save 2 min**, plays recordings
inside Lyra, can record your own TX audio, reads the right watts on
ANAN-7000DLE / 8000DLE class radios, and fixes many small things.
**v0.25.56** fixes a crash when changing the Rate, shows finer panadapter
and waterfall detail as you zoom, and stops the mouse wheel from changing
settings by accident.
**v0.25.55** adds built-in **MIDI controller** support, a **TX monitor** that
plays your finished transmit audio and works without a VAC, and separate
outputs for receive audio and the monitor.
**v0.25.54** makes PureSignal work on the **Anvelina-Pro3** with an
external sampler (**Ext2** feedback input) and applies receive DSP
commands from MIDI / TCI controllers.
**v0.25.53** makes **MON TX** work on Protocol 2 radios (hear yourself
while keyed) and offers **Radio speaker** on every Protocol 2 radio.
**v0.25.52** removes the burst of receive audio at the start of each
over on Protocol 2, adds Mic Hold and Line In (ANAN / Orion), and makes
Mic Boost reach the radio.
**v0.25.51** fixes the session recorder: no stutter while snapshots
save, recordings no longer include the AF gain, a record gain and level
meter, and snapshots up to 60 a minute.
**v0.25.50** makes PureSignal work with an external amplifier sampler on
Protocol 2 radios (feedback input choice, band-pass bypass, correction
hold, calibration in voice) and fades the carrier out before transmit
drops on a Protocol 2 key-up.
**v0.25.49** notices a radio that stops talking mid-session (amber at
15 s, lost at a 20–60 s timeout), answers CAT `PS0;` while it is lost,
and lets a Lyra-to-Lyra desk ask the shack to reconnect the radio.
**v0.25.48** polls HamQSL hourly, shows PROP for 80–10 m only, and builds
Settings tabs on first visit so the dialog does not stall the radio.
**v0.25.47** takes TCI audio before the AF slider (so AF no longer
overdrives WSJT-X / JTDX / STD), lets VAC run with only an output or
only an input device, and adds a search box to the User Guide.
**v0.25.46** stopped a TCI/CAT start (SDRLogger+ on connect) from stopping
a running Protocol 2 radio, fixes a startup and an exit crash, and
rewords the Mouse wheel / USB tuning knob settings. **v0.25.45** restored
the mouse wheel after a drop-down and Mode list close. **v0.25.44** added **QRV double-click to tune** (Lyra rows that
show Hz).
**v0.25.43** shipped the **QRV board** (opt-in; default off).
**v0.25.42** shipped **WDSP 2.11** (CW-trained NNR models in CWU/CWL).
**ASIO for VAC remains in test stage** (opt-in, default off; Qt Out
and the HL2 jack unchanged; not CMASIO / not WING as the radio mixer).
**v0.25.49** is the previous public build (radio lost / CAT `PS0;` / desk Reconnect radio).
**ANAN / Brick3 filters on Filters / BCD** already shipped in
**v0.25.40**. **HiDPI display**, **ANAN blank model → filter profile**,
and **Log window on-screen** already shipped in **v0.25.39**.
**DeepFist pitch lock** already shipped in **v0.25.38**. **Classic** is
unchanged. Original decoder: **Brent Crier (N9BC)**. **G2 / G2-1K** still
use the dummy-load arm. Coming from ≤0.25.31, **turn Drive down and walk
it up before your first TX on a P2 radio**. **v0.25.22** remains the
long return point.

> **Legend:** ✅ working now · 🚧 in progress · 🗺️ planned (see [Roadmap](Roadmap))

### Last several builds (0.25.16 → 0.25.57)

| Build | What landed |
|---|---|
| **Next test version** | 🚧 **Finished, not in any download yet.** AGC gain slider and an Auto AGC that starts with less hiss; a PTT that is already on at connect no longer transmits; the log says what keyed the radio |
| **Test 0.25.57.10** | 🚧 **Testers only, not in the public build.** Power curve per band, Drive and Tune in watts, pulsed tune, AGC for each band and mode, Learn my voice (phase rotator), plus SWR Sweep, KiwiSDR inside Lyra, Send on air, Audio Scope, VOX and voice keyer on every radio, paddle on Protocol 2. See **[Test Versions](Test-Version)** |
| **Test 0.25.57.8** | 🚧 **Testers only, not in the public build.** SWR Sweep, KiwiSDR inside Lyra, Send on air, Audio Scope, VOX and voice keyer on every radio, paddle in the radio's jack on Protocol 2, WDSP 2.2 with its new PureSignal and DIV AUTO. See **[Test Version](Test-Version)** |
| **0.25.57** | **Instant replay:** hear the last 15 seconds of receive audio again, up to a minute; **Save 2 min** keeps the last two minutes as a recording (from Lyra Glass by N9BC). **Recorder:** play recordings inside Lyra, optionally record your own TX audio, snapshots up to 120 a minute. **Power meter:** correct watts on ANAN-7000DLE / 8000DLE, Orion MkII, Anvelina-Pro3 and Red Pitaya; the meter follows **Calibrate this band** on every Protocol 2 radio; settings go up to 1500 W. **Fixes:** PureSignal Reset clears, TX Inhibit covers CW, CAT releases transmit when its program disconnects, and more. New features not tried on a Hermes Lite 2 yet. **v0.25.56** is the previous public build |
| **0.25.56** | **Crash when changing the Rate fixed**: switching the sample rate could close Lyra without warning on any radio; rare, and present in earlier builds. **Finer detail as you zoom** on the receive panadapter and waterfall, down to about 6 Hz per point (main receiver; RX2 and the Lyra-to-Lyra laptop view are unchanged). **Mouse wheel in Settings** scrolls the page and no longer changes a setting under the pointer. **v0.25.55** is the previous public build |
| **0.25.55** | **MIDI controllers built in** (Settings → MIDI): wheels, knobs, faders and buttons, Learn, live monitor, CTR2-Max layout and a Hercules DJControl Compact starter; unplugging a controller that has the radio keyed drops transmit (tested on both). **MON TX** works without a VAC and plays the finished transmit audio (or the mic with no delay). **RX Out / Mon Out**; the radio jack is about 10 dB louder on Protocol 2. **Save question on exit** for unsaved profile changes. **TCI:** transmit drops if the program that keyed it goes away. |
| **0.25.54** | **PureSignal feedback input Ext2** (Settings → Hardware → Transmit) for the **Anvelina-Pro3** with an external sampler; confirmed by a tester, feedback 161. Other choices unchanged. **Receive DSP over TCI:** NR, NB, ANF, LMS (ANC), APF, BIN, notches, squelch, AGC mode and gain, and balance now act when a controller or other TCI program sends them, and Lyra sends its changes back. **midi2tci** no longer recommended |
| **0.25.53** | **MON TX on Protocol 2:** Brick and ANAN radios stop sending receive audio while transmitting, and the monitor depended on it, so MON TX was silent while keyed (a short blip of your own audio after unkey). Lyra now plays the monitor from the transmit side when receive audio has stopped: radio speaker, PC sound card and TCI (not yet VAC while keyed). HL2 unchanged. **Radio speaker on every Protocol 2 radio** (Settings → Hardware → Radio → Audio), not just G2-class; confirmed on an ANAN-200D. **Line In** confirmed on an ANAN-200D. Star name **Ring Nebula** (M57). **v0.25.52** is the previous public build |
| **0.25.52** | **Clean key-down (Protocol 2):** the transmit chain no longer sends the mic audio captured just before the key, so the first moment of an over no longer carries receive audio the mic picked up from the speakers. **Mic Hold** (Settings → TX → Mic + ALC, default Off) silences the mic for a set time after each voice key-down, for speakers that keep playing after the mute. **Line In** for ANAN / Orion: Radio input Mic In / Line In and Line In Gain (−34.5 to +12 dB); new, awaiting on-air confirmation. **Mic Boost** now reaches the radio on Protocol 1 and 2 (it was saved but never sent; off by default). |
| **0.25.51** | **Session recorder:** snapshots save in the background, so recording no longer stutters live or in the file. Recordings leave out the **AF gain** and **Volume** sliders; a **record gain** (default −3 dB) on the Recorder panel and Settings → Recording sets the level. Recorder panel **level meter** with a **CLIP** light. Snapshots **up to 60 a minute** (a snapshot still saving skips the next). Convert to MP4 limits the audio at −1 dBFS. **Anvelina-Pro3** transmit confirmed on the air by an owner. |
| **0.25.50** | **PureSignal, Protocol 2 and external amplifiers:** feedback input **Internal coupler / Ext1 / ByPass** (Settings → Hardware → Transmit) for a sampler after an amplifier; receive band-pass filter bypassed during PureSignal on ANAN-7000DLE / 8000DLE / Orion MkII / G2; **correction hold** (Lenient / Standard / Off) so correction does not drop out when the amplifier works hard; **OVER-DRIVE** chip; live **FB** level and a **PureSignal diagnostic log**. **Calibrates in voice:** the auto-attenuator steps only after a calibration (engine FB window 128–181) and follows live FB only during 2-tone. **Protocol 2 key-up:** TX fades in and out over 10 ms and transmit is held until the tail has reached the radio, so Tune / 2-tone no longer cut at full power into an amplifier. HL2 key-up unchanged. Star name **Double Double**. **v0.25.49** is the previous public build |
| **0.25.49** | **Radio lost detection:** if a connected radio stops sending, the status bar turns amber after 15 s and Lyra declares it **lost** at Settings → Hardware → **Radio lost after** (20–60 s, default 30): session closed, transmission dropped. **CAT `PS`** answers on Protocol 1 and 2; while lost it answers only `PS0;` like a switched-off rig, and auto-info clients get `PS0;` / `PS1;`. **Lyra to Lyra:** the desk shows *not responding / lost / stopped*, and **↻ Reconnect radio** asks the shack to press Start (receive only; both PCs need 0.25.49). Full install over 0.25.48; Lyra-cpp settings stay. **v0.25.48** is the previous public build |
| **0.25.48** | **HamQSL hourly:** Solar / PROP fetches N0NBH about every 60 minutes. **PROP 80–10 m:** heat-map chips skip 160 m and 6 m (HamQSL has no rating). **Settings first-open:** tabs build on first visit instead of all at startup, so opening Settings does not stall the radio (~2.5 s hitch gone). Star name **Double Double** (ε Lyrae). Full install over 0.25.47; Lyra-cpp settings stay. **v0.25.47** is the previous public build |
| **0.25.47** | **TCI audio and the AF slider:** TCI audio is now taken before AF gain, so turning AF up only changes your listening level and no longer overdrives WSJT-X, JTDX, STD or other TCI programs. **If you had lowered Settings → Network → TCI RX-out gain to compensate (often around −20 dB), set it back to 0.0 dB** and set the level in the program. **VAC with one device:** VAC1 / VAC2 now start with only an Output device or only an Input device (the other set to **(none)**); before, a missing Input device stopped the whole cable. **User Guide search:** a search box above the contents (Ctrl+F) lists the sections containing your words and highlights them; Enter / F3 steps through. Full install over 0.25.46; Lyra-cpp settings stay. **v0.25.46** is the previous public build |
| **0.25.46** | **SDRLogger+ / TCI start:** a TCI or CAT "start" (SDRLogger+ sends one on connect) no longer stops a running **Protocol 2** radio. **Startup crash** with a profile that sets VAC buffer/latency (Lyra closing a few times before it opened) and a **crash on exit** fixed. Settings → Hardware **Navigation** split into **Mouse wheel** and **USB tuning knob (optional)**, with clearer names and a warning not to pick your everyday mouse as the knob. Full install over 0.25.45; Lyra-cpp settings stay. **v0.25.45** is the previous public build |
| **0.25.45** | **Mouse wheel after a drop-down:** after picking from a Lyra list, the wheel (VFO, spectrum / waterfall) could stop until another program was clicked; once the **Mode** list went dead until Alt-Tab. Focus returns to the main window when a list closes without doing so (only while Lyra is in use). A list left open off screen closes on the next wheel over its drop-down. Mode applies after the list closes. Settings → Visuals → **Draw drop-down lists inside the panel** (off by default). Star name **Jugum**. Full install over Alathfar; Lyra-cpp settings stay. **v0.25.44** is the previous public build |
| **0.25.44** | **QRV double-click to tune:** a **Lyra** row that **shows Hz** retunes the focused VFO (green-border RX1 or RX2) like a TCI / panadapter spot. Single-click highlights only. STD, Logger, and no-Hz rows do not tune. Star name **Alathfar**. Full install over Alya; Lyra-cpp settings stay. **v0.25.43** is the previous public build |
| **0.25.43** | **QRV board** (opt-in, default **off**): Settings → Network, toolbar **QRV** chip after Apps, **View → QRV** floating roster. Heartbeat / QRT / roster to **https://qrvsdr.cc**. Exact Hz optional (default off). Install key issued by the service. Discord **#qrv** is Hostinger cron from the same roster — Lyra never talks to Discord. Star name **Alya**. Full install over Aladfar; Lyra-cpp settings stay. **v0.25.42** is the previous public build |
| **0.25.42** | **WDSP 2.11** (NR0V, official TAPR, 2026-10-15; `GetWDSPVersion` 211): AGC, EMNR, ANF, FM demod, PureSignal calibration updates, plus **CW-trained NNR models**. NNR still offers Standard / Premium; in **CWU / CWL** Lyra uses the CW pair automatically (per RX1 / RX2) and returns to voice models on a mode change. First launch after the update rebuilds the FFT cache (**Optimizing FFT plans** splash). Star name **Aladfar**. Full install over Sulafat; Lyra-cpp settings stay. **ASIO for VAC remains in test** (v0.25.41). **v0.25.41** is the previous public build |
| **0.25.41** | **ASIO for VAC (test stage):** Settings → Audio → **Enable ASIO devices for VAC**, restart; VAC Driver **ASIO** on one full-duplex driver (mic in + RX out); channel / block / Hold rate ratio at 1.0; crash guard if last start failed. Default off. Qt speaker Out and HL2 jack unchanged. **Not** Thetis CMASIO and **not** a 48-channel WING mixer. Star name **Sulafat**. Full install over Sheliak; Lyra-cpp settings stay. **v0.25.40** is the previous public build |
| **0.25.40** | **ANAN / Brick3 filters on Filters / BCD:** read-only lamps under Live pins and ticked per-band columns for the radio's own Alex HPF or BPF, TX LPF, and antenna (decoded from the same words sent on the wire). Hidden on HL2 / BrickSDR. Orion MkII also sends the Alex1 TX image in receive (deskHPSDR parity; transmit unchanged). **v0.25.39** is the previous public build |
| **0.25.39** | **HiDPI display:** spectrum / peak-hold as a 1-logical-pixel ribbon (was one screen pixel, faint at 4K @ 150%); waterfall history grows 512 → pane height, cap 1024. Use **Windows Display scale**; do not set `QT_SCALE_FACTOR`. **Auto-fit** is the waterfall dB colour map, not DPI. **ANAN blank model → filter profile** (Orion → ANAN-200D). **Log window** keeps Copy all / Save on screen. DeepFist already in 0.25.38. **v0.25.38** is the previous public build |
| **0.25.38** | **DeepFist locks to the operator CW pitch** (±80 Hz) so a louder neighbour is not copied instead. **Earlier character commit:** a letter prints once two consecutive decodes agree, still capped at the old delay. **Classic** (fldigi) unchanged. Original decoder: **Brent Crier (N9BC)**. No Protocol 2 / HL2 wire change. **v0.25.37** is the previous public build |
| **0.25.37** | **7000DLE / 8000DLE / Orion MkII / Anvelina-Pro3 transmit** without **Arm Protocol 2 TX** — same Enable PA + MOX + Drive path as Brick3 / 100D. **Xvtr hops send on-air RF on BYTE0–4** (was last HF; analog J4 / GPA100 / XPA125). **HL2 Stop** sends Metis STOP before the socket closes (Start should not wait ~13 s). **G2 / G2-1K** still dummy-load arm. Red Pitaya still no P2 TX profile. Protocol 1 ANAN still refused. FAQ: Lyra is not Thetis-CMASIO; RX is WDSP into a simple stereo Windows path (or the HL2 jack). **v0.25.36** is the previous public build |
| **0.25.36** | **Eight transverter slots** (was four; slots 5–8 start disabled and empty, slots 1–4 read unchanged; one row of eight on HL2, wraps 2 × 4 beside the ANT / RX chips). **SWL broadcast rows on J16**: a folded **SWL broadcast rows** section in Settings → Filters / BCD, one row per broadcast band 120 m … 13 m; order Xvtr → ham → broadcast → none, ham wins on overlap (7.200–7.300 is 40 m); CB / GEN still no row. Rows stay empty until you pick **N2ADR** or press **Reload N2ADR HF**, which seeds the RX LPF of the ham band above each (41 m → 40 m, 13 m → 15 m, 120 m no HPF), **TX unticked**; `[oc] SWL rows seeded from N2ADR (12 rows, TX off)`. **DIGU / DIGL: ALC max gain capped at 1.0 (limiter only), Leveler held off** regardless of the toggle — RADE / PSK / OFDM digital waveforms no longer reshaped; voice modes keep operator values. TCI **TX-in gain** control removed (no-op since June). **v0.25.35** is the previous public build |
| **0.25.35** | **GEN1 / GEN2 / GEN3 remember RF1 / Alt + LNA / Auto-LNA per slot** (GitHub #24; general-coverage frequencies sit outside the per-band memory's tables, so the slot keeps them itself like an Xvtr chip; RF1 default, LNA / Auto remembered once touched; right-click reset clears them). **FM RPT offset drops on a band change**: RPT / SPLIT off, VFO B ← RX1, status bar `RPT off — left ‹band›`, log line; operator **SPLIT** still persists across bands (Thetis / deskHPSDR default). A split left armed by an older RPT session loads as operator split — click SPLIT off once. One-shot `[iob] TX regs follow VFO B (SPLIT on)` verbose-log line; forced-present status line shows TX Hz / REG 11. No wire or DSP changes. **v0.25.34** is the previous public build |
| **0.25.34** | **HL2 IO board sequencer** (Protocol 1). Registers 0–4 / 11 / 13 / 14 re-sent from one latched snapshot every ~0.35 s (11 slots × 12 EP2 datagrams, deskHPSDR model); IO frames in the second USB frame, slip one datagram next to gateware case 0 / 10. Band hop → reg-4 commit ≈ 0.2 s. **Detection** via PCA9536 at 0x41 (10 × ~1.7 s, then ~30 s); 0x1D written only once it answers. Settings → Filters / BCD → **IO board**: Status, **Transverter bands send** (Hold last HF / On-air RF), **Send RX frequency codes (13 / 14)** (replaces `LYRA_NO_IOBOARD_FCODE`), **Force IO board present**. REG 11 only 0 / 2; never 0 Hz. Verbose `[iob]` log. Fixes mixed-byte TX Hz, REG 11 stuck after 2 m → HF, RF1 / Alt not sticking, J4 not following. Transverter slot count 4 → 8 and OC Control rows for the broadcast (SWL) bands followed in 0.25.36 (per-slot Xvtr OC rows shipped in 0.25.29). **v0.25.33** is the previous public build |
| **0.25.33** | **Stability upgrade — recommended for all Protocol 2 radios.** P2 TX IQ back at unity (Drive was applied twice since 0.25.16; PureSignal now calibrates at normal drive on Brick2 / Brick3; **same Drive slider = more RF, about +8 dB at 40 % — turn Drive down and walk it up, re-run TUN per band**). CTUN on P2 locks the pan like P1. J4 analog-first (BYTE0 before fcodes; no analog want >54 MHz). PS at 48 kHz on P2. Settings → Apps recommended: **STD**. Experimental PS host-reference path removed. HL2 / P1 unchanged. **v0.25.31** is the previous public build |
| 0.25.32 | *Tagged, never released* (PureSignal host-replica regression). Its J4 analog-first and STD items shipped in 0.25.33 |
| **0.25.31** | Minor PureSignal changes for Protocol 2 (FB auto-att; PS ON turns ATT-on-TX on). **v0.25.30** is the previous public build |
| **0.25.30** | Pico **J4** band volts for Xiegu / XPA125 / Micro PA50. J3 Band Volts stays off. **`LYRA_NO_IOBOARD_FCODE=1`** how-to (set and delete). CW keyer = KEY jack + COM CWX. **v0.25.29** is the previous public build |
| **0.25.29** | **OC on P2 `[1401]`**, per-rig Off/N2ADR/Custom, empty Xvtr OC rows. No auto Yaesu on the radio DB9. USB-BCD FTDI unchanged. Parked Help balloon. P1 6 m hide. PS/Amp View float size. **v0.25.28** is the previous public build |
| **0.25.28** | Pico **RX fcodes** 13/14 from the dial (GitHub #23). PureSignal dock **ON** like Thetis. Analog BYTE0–4 and RF1/Alt unchanged. **`LYRA_NO_IOBOARD_FCODE=1`** skips 13/14. **v0.25.27** is the return installer |
| **0.25.27** | **VFO LED** digit place vs empty-LED **Step** (GitHub #22). **Helios TX SWR** after watts. **View → Freq Cal** float (GitHub #21). **v0.25.26** remains the previous public build. **v0.25.22** remains the return point |
| **0.25.26** | **Layouts (GitHub #20).** Factory recall survives restart until you move a panel; named slots remember open docks. **Snap VFO wheel to Step** (Settings → Hardware → Navigation, default off). Laptop Tuning logo matches the VFO boxes. **v0.25.22** remains the return point |
| **0.25.25** | **Lyra to Lyra: desk RX2 and CW.** Second-receiver picture and audio when the host SUB is on and the radio has a second converter. CW decoder, host pitch on the desk, and CW chip Send that makes RF on a Protocol 2 Brick. In CW, transmit stays off at 150 ms or more. Outside CW, voice, MOX, Tune, and 2-tone stay off at 200 ms or more. Away picture stays about 60 Hz. **v0.25.22** remains the return point |
| **0.25.24** | HL2 **RF1 / Alt RX** per Xvtr (and ham) chip — I2C 0x1D register 11; GPA100 analog BYTE0–4 unchanged. Protocol 2 **DUC-IQ** on its own native pump (keyed / no-RF after a long session). Lyra-to-Lyra from 0.25.23 stays in the tree |
| **0.25.23** | **Beta of Lyra-to-Lyra.** Second Lyra on the laptop; shack stays on the radio. [User Guide → Lyra to Lyra](User-Guide#lyra-to-lyra). **v0.25.22** remains the return point |
| **0.25.22** | **Helios / Sonar / Cluster** meter faces · **TX band-jump ignore** (stay keyed) · Xvtr per-chip LNA (HL2) / ATT (P2) · listen-password box disabled until a real RX lock |
| **0.25.21** | **[Lyra Remote](Lyra-Remote)** voice session (separate browser desk) · Brick3 holds the first key until PA enable is already in receive · TCI meter line carries ALC headroom |
| **0.25.20** | **Diversity** (Brick3 / 100D / 200D) · **band stack** (three frequencies per chip) · **separate RX and TX filter lows** · filter-board voltage follows a return to a band already on the dial (Issue #17) |
| **0.25.19** | IQ backlog cap · PC-ring underrun fade · NB/AF atomics |
| **0.25.18** | HL2 analog J4 / Pico **BYTE0** latch (no leftover-band voltage) · **RX2 jack isolate on TX** (two-converter) · **11 m / CB chips on the SUB pane** (mode follows Hardware Region) |
| **0.25.17** | Dual-ADC **SUB second panadapter** (Brick3 / 100D / 200D) · Brick3 TX like Brick2 (no dummy-load arm) · ANAN-10 = Brick2 TX, 100-series = Brick3 TX · PureSignal **Voice** + engine chips on Amp View · Windows mixer volume remembered (Issue #18) |
| **0.25.16** | **Brick3 Beta Testing** · **MAP** ANT / RX chips · Protocol 2 **Auto Step** 0–31 · per-band PureSignal pad · PS Reset |
| **0.25.15** | Protocol 2 **TX DUC follows the VFO** after retune · keyboard VFO · startup profile (mode binding → last-used) · Tuning Mem left-click after idle |

## Radio &amp; connection

- ✅ HPSDR **Protocol 1** discovery (multi-NIC, subnet-directed broadcast) + **Add by IP** for fixed-IP / cross-subnet radios
- ✅ HPSDR **Protocol 2** discovery + live RX/TX on **BrickSDR2** and **Brick3SDR** (DUC I/Q, analog drive, ATT-on-TX, radio mic → modulator); discovery firmware shown as **v10.6**-style, not “fw v0”. **TX DUC follows the VFO after retune** (v0.25.15). **v0.25.24:** DUC I/Q (UDP 1029) on its own native pump, not the session thread. **Brick3 Beta Testing** (v0.25.16–0.25.20): MAP ANT/RX chips, Auto Step 0–31, per-band PS pad, TX like BrickSDR2 (no dummy-load arm), **SUB second pan**, **RX2 jack isolate on TX**. **P1 Brick / P1 ANAN: Discover lists, Open refuses** (HL2 TX layout) — flash P2; Brick FPGA help: Anton (linoobs)
- ✅ **Keyboard VFO** (global arrows: 1 kHz / 10 Hz), **startup profile** (mode binding → last-used → Default), **Tuning Mem** left-click after idle (v0.25.15)
- 🚧 **ANAN-10 / 10E** Protocol 2 — classic Alex; **BrickSDR2 TX** (on-air, no dummy-load arm). Pick marketed model in Settings (Hermes discovery still defaults to Brick). Boxes that shipped P1 should use a P2 FPGA when they can.
- 🚧 **ANAN-100 / 100B / 100D / 200D** Protocol 2 — **Brick3SDR TX** (on-air, independent Enable PA). **100D / 200D**: two converters, **SUB** opens a second panadapter.
- ✅ **SUB / RX2 on HL2, BrickSDR2, Brick3SDR, and P2 ANAN** — second DDC; orange **TUNE A** / cyan RX1 vs lime **TUNE B** / green RX2 overlay; band chips **red** (RX1) vs **green** (SUB); **Shift+click / right-click** hops SUB; off-span **◀ RX2** / **RX2 ▶**. One ADC (HL2 / Brick2 / 10 / 100): overlay + N2ADR follows RX1. Two ADC (Brick3 / 100D / 200D): **SUB pane** with own waterfall, band-plan, click-tune, **Visuals SUB floor/ceiling** (per RX2 band), optional **SUB layout** recall. **SUB and SPLIT are independent**. SUB + SPLIT click-tune on the SUB pane moves **VFO B** only. Diversity is a different mode (below) and turns SUB off.
- ✅ **Diversity** — two converters, **same frequency**, phase/gain combine. Not SUB. **DIV** chip opens the dock; **ON** arms the mix. Second RF is the **RX2 jack** (Ext1), not ANT2. Gain **−27…+27 dB**, phase **−180…+180°**. Per-band pair (unset band starts at 0 dB / 0°); master on/off is global. Drops while transmitting or while PureSignal is live, and returns on unkey. Confirmed on **Brick3SDR**; same path on **ANAN-100D / 200D**. HL2 and BrickSDR2 do not show the chip (one ADC).
- ✅ **Band stack** — each Ham / BC / 11m chip stores **three** frequencies. Corner digit **1 / 2 / 3**. A click from another band returns the last-used slot and does not skip. Click the band you are already on to step. SUB has its own three. Shift+click and right-click still hop SUB. Solar chips tune VFO A to the current slot and do not step it.
- ✅ **Protocol 2 Auto Step** — DSP+Audio **Step** walks ADC pad 0–31 (clip +3 / unwind −1), frozen while keyed. Default off. Brick3 **MAP** ANT / RX jack chips.
- ✅ **SPLIT** pile-up — TX on VFO B independent of SUB; gray TX pips; right-click SPLIT 1/5/10 kHz shift; lime TX marker (red on key); **◀ TX** / **TX ▶** when TX is off-span
- ✅ Multi-radio list, auto-connect to the last radio, installer firewall rules (connect without admin rights)
- ✅ **Stale-IP** guard (won't freeze trying to reach a radio that moved)
- ✅ Graphics **crash ladder** (OpenGL → software, MSAA off on software) so a bad GPU driver does not leave Lyra with no window
- ✅ **MSAA** picker **Off / 2× / 4× / 8×** (Settings → Visuals; default 4×; restart)
- ✅ **Xvtr** band chips — **eight slots** since v0.25.36 (slots 5–8 start disabled; one row of eight on HL2, 2 × 4 beside the ANT / RX chips); RF dial (ten-digit LED, ~2.147 GHz), IF NCO, Disable PA default on; Shift+click SUB hop; right-click slot editor. Per-chip LNA (HL2) / ATT (P2) / last mode. Protocol 1 **RF1 vs Alt RX** per chip (I2C 0x1D register 11; analog BYTE0–4 unchanged for GPA100). Band-plan **region does not rewrite** slot MHz — set RF low/high/LO for your allocation. Station table: [User Guide → Which Hermes Lite station is mine?](User-Guide#which-hermes-lite-station-is-mine).
- ✅ HL2 **N2ADR / IO board** — OC LPF (I2C **0x20**) is the **Enable N2ADR / IO board** checkbox. The Pico **IO board** (I2C **0x1D**: TX Hz regs 0–4 for J4 band volts, REG 11 RF1 / Alt, RX codes 13 / 14) is **not** gated on that box: since **v0.25.34** it is written every ~0.35 s from a latched snapshot (deskHPSDR model) **once the board is detected at 0x41**, or when **Force IO board present** is ticked (DIY Pico without PCA9536). **Transverter bands send** holds the last HF frequency by default so a J4 band-volts amp does not hop on a 2 m chip. Settings → Filters / BCD → IO board; [User Guide → HL2 IO board](User-Guide#hl2-io-board-hl2ioboard-pico-i2c-0x1d). Leave **Band Volts on J3** off unless the amp is on the fan header.
- ✅ **OC Control** — Settings → **Filters / BCD**: HF J16 RX/TX pins (Thetis/DeskHPSDR: emit the ticks you set; no auto Yaesu on the radio DB9), named Xvtr rows (empty = pins off), and since **v0.25.36** a folded **SWL broadcast rows** section (120 m … 13 m; Xvtr → ham → broadcast → none, ham wins on overlap; CB / GEN no row; empty until **Reload N2ADR HF** / N2ADR pick seeds them **RX-only** from the ham LPF above each band). Since **v0.25.40**, Protocol 2 **ANAN / Brick3** also show the radio's own Alex HPF or BPF, TX LPF, and antenna as **read-only** lamps and grid ticks (hidden on HL2 / BrickSDR). Optional USB-BCD FTDI, J3 fan vs analog. Analog BYTE0–4 / REG 11 untouched. Do not add a second tab.

## Receive (RX)

- ✅ Full WDSP receive chain — **USB / LSB / CW / AM / SAM / DSB / FM / DIGU / DIGL / SPEC**
- ✅ Per-mode filters, AGC (Fast/Med/Slow/Long/Auto), **NR** (EMNR 1–4) **or**
  **NNR** (WDSP 2.11 neural; Standard default, Premium optional, CW-trained models in CW modes, mask −10…−50 dB, default −40), exclusive
  vs each other; noise blanker, **auto-notch (ANF)**, **LMS**, all-mode **squelch**
- ✅ **8-band RX parametric EQ** (draggable curve)
- ✅ **Captured-noise profile (NR-C)** — grab your band noise and subtract it
  (IQ-domain; panadapter stays on uncleaned IQ so a strong station stays
  rectangular; Floor default **−24 dB**; can run with NR or NNR; last
  profile restores on restart)
- ✅ **Centre-tune (CTUN)** — drag the marker onto a signal while the LO stays put
- ✅ **RIT** and **XIT** (receiver / transmitter incremental tuning)
- ✅ **Zero-beat markers** — Kenwood-style ± needle to dead-tune a CW / AM / SAM / FM carrier by eye
- ✅ Audio out the **HL2 codec jack (AK4951)** or a **PC sound device**

## Transmit (TX)

- ✅ **SSB** (USB / LSB), **AM** (proper carrier + both sidebands), **SAM**, **DSB** (suppressed carrier), **FM** (deviation / pre-emphasis / CTCSS / Region-1 **1750 Hz** TX burst while keyed)
- ✅ **CW** — internal iambic keyer (paddle / straight key), keyboard send, **CWX**, contest **macro bank** ({CALL}/{RST}/{NAME}…), QSK / semi / manual break-in, adjustable sidetone
- ✅ **Digital** via **TCI** and **VAC1 / VAC2** — WSJT-X / MSHV / JTDX / FLDigi / VarAC, or a logger on a second cable. VAC **Enable** is RX; **Mic source = VAC1 or VAC2** is TX. VAC2 carries **RX2** (turn **SUB** on). TCI audio and VAC TX are mutually exclusive. **v0.25.41 (test):** VAC can use an **ASIO** driver (opt-in; default off).
- ✅ TX power / drive, separate **tune drive**, AM carrier level, mic gain + **20 dB mic boost**; Protocol 2 uses analog drive (HP [345]) plus per-band **PA Gain / Full Output / CAP**, including a dedicated **11m** slot
- ✅ **Separate RX and TX filter lows** (current build) — **RX lo** under **RX BW**, **TX lo** under **TX BW** on the Filters dock (also Settings → Audio). **0–500 Hz**. The lock keeps them equal; unlock and a profile can hold different lows. Older profiles copy the old shared low onto both sides.
- ✅ Always-on **ALC** + operator **Leveler**, **PHROT** phase rotator. Since **v0.25.36**, in **DIGU / DIGL** the ALC is a peak limiter only (max gain 1.0) and the Leveler is held off automatically — digital waveforms (RADE, PSK, FT8) go out unshaped; voice modes keep your settings
- ✅ **PureSignal** — adaptive TX predistortion (HL2 / HL2+ coupler mod; BrickSDR2 ADC0 pad; Brick3 rear **PS** jack). Compact dock: ON / 2-tone / **Voice** / ATT / FB / Reset. Engine chips (st / cal / D0 / D1) on **Amp View**. Auto-att persisted **per TX band** (v0.25.16). Attestation in Settings → TX (default off). **v0.25.33**: Protocol 2 TX IQ stays at unity (watts on the analog drive byte only), so PureSignal calibrates at normal operating drive on Brick2 / Brick3; the reference is the radio's own TX-DAC replica. Same Drive slider now makes more RF on P2 than 0.25.16–0.25.31 — turn Drive down and walk it up.
- ✅ **Waterfall callsign ID** — paints your call in the SSB passband (ham bands only)

### Native TX audio rack (studio-in-the-radio)

- ✅ **8-band parametric EQ** with draggable curve + live RTA
- ✅ **5-band Combinator** (multiband compressor — Lyra’s CFC equivalent)
- ✅ **Plate reverb** for ESSB "air"
- ✅ **Speech processing** — formant boost, sibilance/consonant emphasis, DX cut-through, de-esser, auto-AGC
- ✅ **Voice keyer** (message memory) + **VOX** (with anti-VOX). **Parked:** REC / OTA still use the HL2 EP6 jack, not VAC/TCI mic — fix on a dedicated Windows pass, not the macOS branch.
- ✅ **TX profiles** — save/recall the whole chain (including VAC1 **and VAC2** knobs; audio device names stay global); a profile can even launch its companion app (VarAC / MSHV / WSJT-X). Startup: mode-family binding → last-used → Default (v0.25.15). How to build one: in-app **Help → How to create a profile**.
- ✅ **Hot-mic monitor** / SSB sidetone, separate monitor output device

### Metering &amp; TX safety

- ✅ Multimeter — **PO / SWR / MIC / COMP / ALC / PA current**. The **PWR** needle keeps the loudest coupler sample between ticks so voice peaks land on the scale (factory peak-hold 700 ms if you have not saved your own). Optional **Sonar** (PPI + compass; replaces Radar), **Helios** (sun + planets; TX readout is watts then **SWR** then the planet name, plus MIC / ALC / GAIN chips), and **Cluster** (arc + segmented bars) — same cal as Arc.
- ✅ **TX band-jump ignore** — while keyed, a VFO write that would change amateur-band region is refused; transmit stays up. Status: *Frequency change ignored while transmitting.*
- ✅ **ATT-on-TX** RX-front-end protection · **RX2 jack isolate on TX** (two-converter radios, default on) · **TR-sequencing** for amp hot-switch safety
- ✅ **SWR protection** (auto-cut above threshold) · **max power / drive cap** for low-drive amps
- ✅ **TX time-out** · hard **External TX Inhibit**

## Panadapter, waterfall &amp; UI

- ✅ **Vulkan / RHI** scene-graph spectrum — glassy fill/glow, peak-hold, noise-floor line, palettes. Since **v0.25.39** the trace is a 1-logical-pixel ribbon and the waterfall history matches the pane height (512…1024) so 4K @ 150% stays sharp. Use Windows Display scale; do not set `QT_SCALE_FACTOR`.
- ✅ Click / drag / wheel tuning; draggable passband edges; **click-to-tune on the waterfall**; collapsible waterfall. Display **Panafall** is the pan wheel step; **Exact / 100 Hz** is how a pan click/drag lands. Tuning **Step** is the VFO LED (empty of a digit) and USB encoder. Wheel on a LED **digit** is that place. **Snap VFO wheel to Step** (Settings → Hardware → Navigation) lands empty-LED / encoder / pan wheel on that surface's grid.
- ✅ **Dockable UI** — snap to edge / split / tab / float, four named layout slots + factory default, lock panels; optional **SUB layout** recall (Visuals) that restores the pre-SUB arrangement when SUB goes off
- ✅ **Windows per-app mixer** volume remembered across Stop / Start
  (v0.25.17; Issue #18 — Stop no longer slams the mixer to 100 % / unmute)
- ✅ **11 m / CB channel chips on the SUB pane** — click-tune mode follows Hardware **Region** (v0.25.18)
- ✅ **Crash-safe graphics** — auto-steps down to a safer backend if a launch ever fails; an **operator-pinned** Vulkan/D3D/OpenGL choice in Settings is not overridden by that ladder (v0.24.5)
- ✅ Band switching + **per-band memory**; GEN / time-station / 20-slot memory bank; **EiBi** shortwave overlay. Since **v0.25.35** each **GEN** slot also keeps its own **RF1 / Alt** and **LNA / Auto-LNA** (GitHub #24)

## Tools &amp; extras

- ✅ **RX CW decoder** — **Classic** (fldigi) and **DeepFist** (neural; original decoder **N9BC**). Since **v0.25.38** DeepFist locks to the operator **CW pitch** (±80 Hz) and commits a character on two agreeing decodes (or the old delay). Classic unchanged.
- ✅ **DX spots** — cluster / RBN / TCI sources, filters, panadapter overlay, click-to-tune
- ✅ **Tuner memory** — manual-ATU settings per band and per antenna
- ✅ **Frequency calibration** against WWV / time stations
- ✅ **Session recorder** — RX audio on Protocol 1 and Protocol 2 + timed
  panadapter snapshots (Vulkan-safe, up to 120 a minute) → a synced
  **MP4**; plays inside Lyra, and can include your own TX audio (v0.25.57); record gain + level meter with CLIP light (v0.25.51); default
  folder `%USERPROFILE%\Lyra\Recordings` (v0.25.12, never Program Files)
- ✅ **Instant replay** — last 15 s to a minute of receive audio again; **Save 2 min** as a recording (v0.25.57)
- ✅ **CAT / Serial** — Kenwood TS-480/2000 CAT over COM/TCP, serial PTT, serial CW key (CTS/DSR). A Winkeyer keys the **radio KEY jack** (Iambic off) or that serial key line — Lyra does not own the Winkeyer USB protocol.
- ✅ **QRV board** (v0.25.43; double-click tune v0.25.44) — opt-in presence roster at **https://qrvsdr.cc** (call, band, mode, app). Default **off**. Toolbar **QRV** after Apps; **View → QRV**. **QRT** on disable / disconnect / quit. Exact Hz optional. **Double-click** a Lyra+Hz row to tune the focused VFO; single-click highlights only. Discord **#qrv** is server cron, not a Lyra connection. [User Guide](User-Guide#qrv-board)
- ✅ **TCI server** — two channels; `vfo:0,1` = SPLIT VFO B, `vfo:1,0` / `dds:1` = SUB; RX1 + RX2 S-meter sensors; **CW terminal** (key line stays up between letters; callsign correct mid-send) and **TX sensors** that keep reporting at receive; handshake sends `start` only when the radio session is running (otherwise `stop` then `ready`); **STOP** never closes the radio and never drops MOX (echoes `start` while live so WSJT-X / JTDX stay attached and can key); **TUNE** keys the host TUN path, **TRX** keys MOX, **CHRONO** TX-audio headers use the negotiated rate / samples / format / channels (v0.25.14; MSHV / WSJT-X / JTDX / SDRLogger+); **[SDRLogger+ Combo](SDRLogger-Plus-Combo)** (call/name/RST from **RX1** + one-click log); **[Lyra Remote](Lyra-Remote)** voice session (password proof, then that browser's microphone) and a fifth TX-sensor number, ALC headroom (v0.25.21)
- ✅ **USB-BCD** band data for linear-amp band switching
- ✅ **Backup &amp; Restore** — export config, dated snapshots (survive reinstall), selective restore
- ✅ Solar / propagation panel (band chips tune VFO A to that band's current stored frequency; they do not step the 1 / 2 / 3 stack), weather alerts
- ✅ **Apps** — named shortcuts for third-party programs; **Tested with and recommended** links (STD, Open SSTV, MSHV / WSJT-X, VarAC); auto-start after Hardware Startup (default off)
- ✅ **USB encoder (HID wheel)** — Settings → Hardware → Navigation (Windows); tunes the focused VFO by the Tuning **Step**
- ✅ **MIDI controllers** (v0.25.55) — built in, no helper program: Settings → MIDI, with Learn, a live monitor, import / export, a **CTR2-Max** layout and a **Hercules DJControl Compact** starter. Based on TciMidi by Anthony (KG4WQP). Controller lights are not driven yet

## What Lyra does not do

- **No CMASIO / no WING-as-mixer** — Qt speaker **Out** is ordinary Windows audio (WASAPI, stereo 48 kHz). **ASIO for VAC is in test** (v0.25.41, default off) and is not Thetis ChannelMaster ASIO. A Scarlett-style USB interface still works by Windows names or, in this test, as a VAC ASIO device. A Behringer WING / X32 used as Thetis's 48-channel radio mixer still does not. See **[FAQ](FAQ-and-Troubleshooting#can-i-use-cmasio-or-a-behringer-wing--x32-with-lyra)**.
- **No in-radio DIGI menu** — digital modes live in **STD** (or WSJT-X, MSHV, VarAC, …) over **TCI** or a **VAC** stereo pipe, not inside the radio.
- **No parking RX and TX on arbitrary mixer buses** — Lyra cannot put RX on WING channel 17 and TX from a chosen bus.
- **No in-app gateware flasher** — flash Protocol 2 / FPGA with the vendor tools (Brick: **Anton (linoobs)** on Discord).

## Not yet — see the Roadmap 🗺️

- 🚧 **ANAN-G2 / G2-1K** — Saturn BPF; TX still dummy-load arm until on-air validated. **ANAN-10…200D** already use Brick2 / Brick3 TX (see above).
- ✅ **ANAN-7000DLE / 8000DLE / Orion MkII / Anvelina-Pro3** — Protocol 2 TX like Brick3 / 100D (Enable PA + MOX + Drive; no Arm Protocol 2 TX). Pick the marketed model in Settings → Hardware. Dummy load on first TX. G2 / G2-1K still dummy-load arm.
- 🗺️ **Linux, then macOS** — **hold** (radios first; no Mac bench)

---

**See also:** [Roadmap](Roadmap) · [User Guide](User-Guide) · [Supported Radios](Supported-Radios)
