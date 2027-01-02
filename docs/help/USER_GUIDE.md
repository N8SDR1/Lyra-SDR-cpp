# Lyra — User Guide

A friendly, plain-language guide to operating Lyra. Written for hams,
not programmers — if you can click a menu, you can use this.

> **About this guide.** It grows feature-by-feature as Lyra is built.
> Each section describes what a control does, where to find it, and the
> sensible defaults — so nothing ships undocumented. This file is also
> the source for Lyra's in-app **Help** section.
>
> **Maintainers:** when a user-facing feature lands, add or update its
> section here in the same change. A feature isn't "done" until it's in
> this guide.

---

> **Tip — the "?" badge.** Every panel has a small cyan **?** at the
> far-right of its title bar (the panel's name is on the far left). Click
> it for a tiny menu: **Help guide** jumps this guide to that panel's
> section, **Settings…** opens the matching Settings tab. Quick way to
> learn or adjust any panel.

> **Tip — searching this guide.** Type words in the **Search the guide**
> box above the contents (Ctrl+F jumps there). The list narrows to the
> sections that contain all of your words, with the number of matches;
> sections whose heading matches come first. Click one to jump to it.
> Every match is highlighted in the guide: **Enter** or **F3** goes to the
> next one, **Shift+Enter** or **Shift+F3** to the previous one, and
> **Esc** clears the search.

## Current build

**v0.26.0 RR Lyrae** — the **WDSP 2.2** engine with faster,
steadier **PureSignal (PS 3.0)**,
**Drive and Tune in watts**, **pulsed tune**, an **AGC gain slider**, **SWR
Sweep**, a **KiwiSDR** inside Lyra and much more. Star name **RR Lyrae**, a
star in Lyra that swells and fades every 13½ hours. Full installer over
0.25.57: **Lyra-cpp** settings stay. **v0.25.57** is the previous public
build. See [What's new in 0.26.0](#whats-new-in-0260).

## What's new in 0.26.0

**Before your first transmission:** the first start takes several minutes
while Lyra optimizes its FFT plans for the new engine. That happens once. Then
use a dummy load first, with any amplifier out of line, and check **Drive**,
**Tune**, **Enable PA** and PureSignal.

**WDSP 2.2 and PureSignal (PS 3.0)**

- **PureSignal** calibrates faster and holds steadier, with more messages and
  timing settings. See [PureSignal](#puresignal).
- **AUTO in the DIV panel** (radios with two receivers) finds the gain and
  phase that cancel noise. See
  [Auto](#auto-let-lyra-find-the-gain-and-phase). DIV shows under
  **Tools ▾** after the radio has connected.

**Transmit**

- **Power curve** and **Drive and Tune in watts.** Measure how many watts each
  Drive setting makes on a band, then let the sliders read in watts. See
  [Settings → PA Gain](#settings--pa-gain).
- **Pulsed tune** for loading an amplifier. See
  [Pulsed tune](#pulsed-tune-for-loading-an-amplifier).
- **SWR Sweep** plots your antenna's SWR across a band. It transmits by
  itself. See [SWR Sweep](#swr-sweep).
- **Learn my voice** finds the phase-rotator setting for your voice, without
  transmitting. Settings → TX → Phase Rotator.
- **Send a recording on the air.** See
  [Sending a recording on the air](#sending-a-recording-on-the-air).
- **VOX** and the **voice keyer** work on every radio, also with a PC mic.
- **Paddle in the radio's own key jack** on Protocol 2 radios, with the
  radio's own sidetone. See
  [CW operating](#cw-operating-paddle-keyboard-tci).
- **PA OFF warning** if you transmit on a Protocol 2 radio with Enable PA off.

**Receive and the rest**

- **AGC remembered for each band and mode.** Right-click the AGC cell to switch
  it on.
- **Listen on a KiwiSDR** inside Lyra. See
  [Web receivers](#web-receivers-kiwisdr--websdr).
- **Audio Scope** shows your receive and transmit audio. See
  [Audio Scope](#audio-scope).
- **Quick TX monitor** with no delay, **your own keyboard shortcuts**, and a
  shorter top row with **Audio ▾** and **Tools ▾** menus.
- **Replay can be switched off** in **Settings → Recording**.
- **RX input:** RX2 on a Brick3SDR, and Ext1 / XVTR on an ANAN-10 to 200D,
  now switch to that jack. The ANAN part has not been tried yet.

**AGC, safety, MIDI and the mouse wheel**

- **AGC gain slider** beside the AGC cell on the DSP + Audio panel, and an
  **Auto** that starts with less hiss. With Auto on, the slider follows the
  band noise; drag it for a little more or a little less gain and Auto stays
  on. Each band and mode can keep its own.
- **A PTT that is already on when Lyra connects no longer transmits.** Foot
  on the switch, a stuck switch or a wiring fault: Lyra stays in receive
  until you let go and press again.
- **The log says what keyed the radio**, for example *TX: keyed by the space
  bar*. See **Help → Show Log…**
- **A TCI program that freezes while it transmits** no longer leaves you on
  the air. **Settings → Network → Drop TX if the program freezes**.
- **Lights in the buttons of a MIDI controller** follow Lyra. Settings → MIDI. See
  [MIDI controllers](#midi-controllers).
- **True Peak ALC** catches transmit peaks between the samples. Settings → TX,
  off until you tick it.
- **Settings → MIDI no longer freezes Lyra** while Windows starts its MIDI
  service, which could take ten seconds.
- **Mouse wheel on more sliders:** AF, Bal, SQ, NR Mode, NNR Mask, LMS, NB,
  APF and BIN now follow the wheel, like Vol and Drive.
- **Correction in numbers in Amp View:** how much PureSignal changes gain and
  phase, and your amplifier's compression. See [Amp View](#amp-view).

**Good to know**

- The auto notch (**ANF**) and **LMS** can misbehave with the **Low Latency**
  receive filters in WDSP 2.2. If they do, try the other filter type.
- **NR2** is about 1 dB quieter than before.
- **Did you use the WDSP 2.2 test copy?** Its settings are separate. Export a
  backup there in **Settings → Backup & Restore**, restore that file here, and
  restart Lyra. Voice keyer clips stay with the copy that recorded them.

Nearly all of this was tried on a **Brick3SDR**. If something does not work on
your radio, please report it on
[GitHub issues](https://github.com/N8SDR1/Lyra-SDR-cpp/issues) or the
[Lyra Discord](https://discord.gg/BwjsQvjcSc). Reports from a **Hermes Lite 2**
and from **ANAN** radios help the most.

## What's new in 0.25.57

- **Instant replay.** **↺ Replay** on the top row plays the last 15 seconds
  of receive audio again; press again to go back further, up to a minute.
  **⤓ Save 2 min** keeps the last two minutes as a recording. From Lyra
  Glass by Brent Crier (N9BC). See [Instant replay](#instant-replay).
- **Play your recordings in Lyra.** **▶ Play…** on the Recorder panel. The
  panadapter pictures follow along. See
  [Playing a recording](#playing-a-recording).
- **Record your own TX audio.** Tick **My TX audio** on the Recorder panel
  (off by default) and a contact plays back with both sides. Your signal on
  the air is not changed.
- **Snapshots up to 120 a minute** (was 60).
- **Power meter.** The **ANAN-7000DLE, ANAN-8000DLE, Orion MkII,
  Anvelina-Pro3** and **Red Pitaya** showed far too few watts. That is
  fixed, and Lyra clears their old corrections once, so **calibrate each
  band again**. On every Protocol 2 radio the PWR meter now follows
  **Calibrate this band**. Power settings go up to 1500 W.
- **PureSignal:** Reset and Off really clear the correction, and so does a
  TX band change.
- **TX Inhibit** also blocks CW.
- **CAT:** if a program keys the radio and then disconnects, Lyra stops
  transmitting. On a serial port the program must hold DTR while the port
  is open.
- **Closing Lyra while recording** finishes the recording first. Restoring
  a backup restarts Lyra and keeps your panel layout.
- **Smaller fixes** to memory import, the log window, the DX cluster, the PC
  clock check and SpotHole.

**The new features have not been tried on a Hermes Lite 2 / 2+ yet.** If
something does not work on any radio, please report it on
[GitHub issues](https://github.com/N8SDR1/Lyra-SDR-cpp/issues) or the
[Lyra Discord](https://discord.gg/BwjsQvjcSc).

## What's new in 0.25.56

- **Crash when changing the Rate fixed.** Switching the sample rate on the
  Filters panel could close Lyra without warning, on any radio. It was rare
  and depended on timing.
- **More detail when you zoom.** The receive panadapter and waterfall get
  finer as you zoom in, instead of stretching the same picture. At 8× and
  192k, two carriers 30 Hz apart now show as two. The noise floor drops as
  you zoom in while signals keep their level, which is normal. See
  [Display panel](#display-panel).
- **Mouse wheel in Settings** scrolls the page. It no longer changes a
  drop-down, number box or slider that the pointer happens to be over.

## What's new in 0.25.55

**Turn Vol and Monitor down before you start.** On Protocol 2 radios the
radio's own headphone jack is about 10 dB louder than before, and the TX
monitor is louder on every radio.

- **MIDI controllers, built in.** Wheels, knobs, faders and buttons can
  work Lyra with no helper program. **Settings → MIDI** has **Learn**, a
  live monitor and layouts for the **CTR2-Max** and the **Hercules
  DJControl Compact**. If the controller is unplugged while one of its
  buttons has the radio transmitting, Lyra drops transmit. Based on
  TciMidi by Anthony, KG4WQP. See [MIDI controllers](#midi-controllers).
- **MON TX works without a VAC.** It was silent unless a VAC had been
  running since Lyra was opened.
- **MON TX plays your finished transmit audio,** after mic gain, leveler,
  TX filter and ALC. You hear yourself about a tenth of a second late.
  **Settings → Audio → TX monitor hears** goes back to the mic with no
  delay. See [Hearing your own transmit](#hearing-your-own-transmit).
- **RX Out and Mon Out** on the Audio panel. On Protocol 2 radios **RX
  Out** switches to the radio's own headphone jack at once, and Lyra
  remembers it for each radio. **Mon Out** sends only the TX monitor to
  its own output.
- **Closing Lyra with unsaved profile changes** asks whether to save them
  and lists each change. The orange light on the Profile panel shows the
  same list when you point at it.
- **RX-out gain** (**Settings → Network**) now says that it is saved in
  your TX profile.
- **TCI safety:** if a program keys the radio and then closes or crashes,
  Lyra drops transmit.

## What's new in 0.25.54

- **PureSignal on the Anvelina-Pro3 with an external sampler.**
  **Settings → Hardware → Transmit → PureSignal feedback input** has a
  new choice, **Ext2**. The Anvelina-Pro3 brings its sampler in on the
  EXT2 input; with the other choices Lyra never connected it, so
  feedback stayed low and PureSignal did not correct the amplifier. The
  other choices are unchanged. See [PureSignal](#puresignal).
- **Receive DSP over TCI.** Controllers and other TCI programs can now
  work **NR, NB, ANF, LMS** (sent as ANC), **APF, BIN**, notches,
  **squelch** on/off and level, **AGC mode** and gain, and **balance**.
  Lyra used to accept these commands without acting on them. Changes you
  make in Lyra are sent back, so controller lights stay in step. RIT /
  XIT and VFO lock are not applied yet. See
  [MIDI controllers](#midi-controllers).
- **midi2tci is no longer recommended.** Testers found it did not work
  well with Lyra. A MIDI helper tested with Lyra is being prepared.

## What's new in 0.25.53

- **MON TX works on Protocol 2 radios.** On Brick and ANAN radios the
  transmit monitor was silent while keyed, with only a short blip of your
  own audio after unkey. These radios stop sending receive audio while
  transmitting, and the monitor depended on it. Lyra now plays the
  monitor from the transmit side whenever receive audio has stopped. It
  goes to the radio speaker, the PC sound card and TCI clients. The HL2
  is unchanged. Not yet on a VAC device while keyed on Protocol 2.
- **Radio speaker on every Protocol 2 radio.** **Settings → Hardware →
  Radio → Audio: Radio speaker** was only offered on G2-class radios. It
  is now offered on all Protocol 2 radios (ANAN-100 / 200, 7000 / 8000,
  Brick and others), so receive audio and the monitor can play out the
  radio's PHONES / speaker jack. See
  [Radio speaker (Protocol 2)](#radio-speaker-protocol-2).
- **Line In confirmed** on an ANAN-200D on the air.

## What's new in 0.25.52

- **No burst of receive audio at key-down (Protocol 2).** The transmit
  chain still held about a tenth of a second of mic audio from before the
  key, so the first moment of each over could carry receive audio the
  mic had picked up from the speakers. Lyra now drops that audio: the
  transmitted audio starts clean, at the same moment as before. Tune,
  two-tone and CW are unchanged.
- **Mic Hold (Protocol 2).** **Settings → TX → Mic + ALC → Mic Hold**
  silences the mic for a set time after each voice key-down (default
  Off). Use it if your speakers keep playing after receive audio is
  muted, which is common with optical or digital speaker inputs. See
  [Burst of receive audio at the start of each over](#burst-of-receive-audio-at-the-start-of-each-over-protocol-2).
- **Line In (ANAN / Orion).** Radios with a rear LINE IN jack get
  **Radio input → Mic In / Line In** and a **Line In Gain** (−34.5 to
  +12 dB) in **Settings → TX → Mic + ALC**. See
  [Line In](#line-in-anan--orion-rear-line-input). New; awaiting
  confirmation on the air.
- **Mic Boost now reaches the radio.** Until now the Mic Boost box was
  saved but never sent to the radio, on either protocol. If you had it
  ticked, your mic level is now 20 dB higher; untick it or lower Mic
  Gain. It is off by default.

## What's new in 0.25.51

- **Session recorder: no stutter.** Saving a panadapter snapshot used
  to pause Lyra for about a quarter of a second each time, which you
  could hear live and in the recording. Snapshots now save in the
  background.
- **Session recorder: level.** Recordings used to include the **AF
  gain**, so a raised AF slider pushed them past full scale and the MP4
  distorted. The AF gain and Volume sliders are now left out of the
  recording. A new **record gain** (default −3 dB) sets the level
  instead, on the Recorder panel and in **Settings → Recording**. See
  [Session recorder](#session-recorder-rx-audio--snapshots--mp4).
- **Level meter.** The Recorder panel shows the recorded peak level and
  a **CLIP** light. Lower the record gain if CLIP comes on.
- **Snapshots up to 60 a minute.** One a second is about 87 MB of
  pictures per minute. If a snapshot is still saving when the next is
  due, Lyra skips that one rather than queue it.
- **MP4 limiter.** Convert to MP4 limits the audio at −1 dBFS so the
  AAC soundtrack cannot clip. The WAV files are not changed.
- **Anvelina-Pro3.** An owner has confirmed transmit on the air (Enable
  PA ticked in Settings, as on every radio).

## What's new in 0.25.50

- **PureSignal feedback input (Protocol 2).** **Settings → Hardware →
  Transmit → PureSignal feedback input** chooses where the feedback
  sample comes from while you transmit: **Internal coupler**, **Ext1**
  or **ByPass**. Use Ext1 or ByPass when your sampler sits after an
  external amplifier. On ANAN-7000DLE / 8000DLE / Orion MkII / G2 the
  receive band-pass filter is bypassed while PureSignal is live, so the
  filter does not colour the feedback. See
  [PureSignal](#puresignal).
- **PureSignal calibrates in voice.** The auto-attenuator no longer
  follows the feedback level from syllable to syllable. In voice it
  steps only after PureSignal finishes a calibration, and only if the
  engine's feedback level is outside 128–181. During a **2-tone** it
  still follows the live level, so a short 2-tone remains the quickest
  way to set the pad on a band. The correction carries over from one
  transmission to the next.
- **Correction hold.** **Settings → Hardware → Transmit → PureSignal
  correction hold** (Lenient / Standard / Off) decides how readily
  PureSignal drops a correction it judges poor. **Lenient** is the
  default and stops the correction dropping out, and the PEP meter
  bouncing, when an amplifier is driven hard.
- **OVER-DRIVE chip.** The PureSignal panel shows **OVER-DRIVE** when
  the amplifier is past the point PureSignal can correct. Turn Drive
  down until it clears.
- **Live FB and a diagnostic log.** The **FB** chip shows the live
  feedback level. **PureSignal diagnostic log** (same Settings page)
  writes calibration events to the log for a bug report.
- **Protocol 2 key-up and key-down.** Transmit now fades in over 10 ms
  after the RF delay and fades out over 10 ms on release, and Lyra
  holds transmit until that tail has reached the radio. Before, a Tune
  or 2-tone carrier was cut at full power when you un-keyed, which an
  external amplifier could see as RF present while its relay opened.
  Un-key on a Protocol 2 radio takes about 50–70 ms longer. Hermes
  Lite 2 is unchanged.
- **Not re-tested: PureSignal on Hermes Lite 2.** The voice
  auto-attenuator change applies to the HL2 as well and no HL2 owner
  has reported on it yet. If PureSignal behaves worse than in 0.25.49,
  reinstall 0.25.49 and tell us.

## What's new in 0.25.49

- **Radio not responding / Radio lost.** If the radio stops sending
  (powered off, network cable pulled, switch or router down) while it is
  connected, the bottom status bar turns amber after **15 s** — *Radio
  not responding (N s)…* — and red at the **Radio lost** timeout —
  *Radio lost — press Start to reconnect*. At that point Lyra closes the
  session and drops any transmission. The timeout is on **Settings →
  Hardware → Radio lost after** (20–60 s, default **30 s**). See
  [Radio not responding / radio lost](#radio-not-responding--radio-lost).
- **CAT sees a lost radio as switched off.** The Kenwood CAT servers now
  answer **`PS;`** on Protocol 1 **and** Protocol 2 radios. While the
  radio is lost they answer `PS0;` and nothing else, the way a powered-
  off rig behaves, so an amplifier or logger stops acting on a stale
  frequency. Auto-information clients get `PS0;` / `PS1;` pushed when it
  changes. See [Kenwood CAT server](#kenwood-cat-server-two-instances).
- **Lyra to Lyra: radio status and Reconnect radio.** The desk's status
  line shows when the shack radio is *not responding*, *lost*, or
  *stopped*. While it is lost or stopped, the desk shows **↻ Reconnect
  radio**, which asks the shack PC to press Start. It only starts
  receive — it never transmits. Both PCs need 0.25.49. See
  [When the shack radio goes quiet](#when-the-shack-radio-goes-quiet).

## What's new in 0.25.48

- **HamQSL hourly.** The Solar / Propagation strip fetches N0NBH's
  HamQSL feed when Lyra starts and about every **60 minutes** after that
  (matching how often HamQSL itself updates). The day/night split still
  follows your grid square.
- **PROP 80–10 m.** The heat-map chips are **80 through 10** m. HamQSL
  has no rating for **160 m** or **6 m**, so those bands stay on the Band
  panel and are not shown on PROP.
- **Settings opens without stalling the radio.** The first time you open
  Settings, Lyra used to build every tab at once (~2.5 s hitch). Tabs
  are now built on first visit, so the radio keeps running while you
  open the dialog.

## What's new in 0.25.47

- **TCI audio no longer follows the AF slider.** AF now only sets your
  own listening level, so turning it up no longer overdrives WSJT-X,
  JTDX, STD or other TCI programs. **If you had lowered Settings →
  Network → TCI RX-out gain to make up for AF (often around −20 dB), set
  it back to 0.0 dB** and set the level in your program's own RX / input
  gain. Expect to readjust once. See
  [Digital modes over TCI](#digital-modes-over-tci-ft8--ft4--msk144--q65--etc).
- **VAC with only one device.** VAC1 and VAC2 now start with only an
  **Output** device (RX to a digital program) or only an **Input**
  device (a PC mic for transmit), with the other set to **(none)**.
  Before, leaving the Input device at (none) stopped the whole cable,
  so no RX audio reached the program either.
- **Search this guide.** A **Search the guide** box sits above the
  contents (Ctrl+F). Type one or more words: the list shows the sections
  that contain all of them, with a match count, and every match is
  highlighted. **Enter** / **F3** goes to the next match, **Shift+Enter**
  / **Shift+F3** to the previous one, **Esc** clears.

## What's new in 0.25.46

- **SDRLogger+ no longer stops the radio.** A TCI client that sends
  `start;` when it connects (SDRLogger+ does) stopped a running
  **Protocol 2** radio (Brick, ANAN), so you had to press Start again.
  A TCI or CAT start now only starts a radio that is stopped, on either
  protocol. A CAT stop now works on Protocol 2 too.
- **Startup crash fixed.** With a TX/RX profile that sets VAC buffer
  size or latency (a VarAC-style profile, for example), Lyra could close
  a few times before it opened. It applied the profile's VAC settings
  before the DSP engine had loaded.
- **Crash on exit fixed.** Lyra could crash as it closed. Nothing was
  lost, but Windows logged it each time.
- **Mouse wheel and USB tuning knob settings.** Settings → Hardware
  **Navigation** is now two groups: **Mouse wheel** (Snap wheel tuning to
  the Step grid) and **USB tuning knob (optional)**, with plain names and
  a warning not to pick your everyday mouse as the knob — doing that made
  the mouse wheel seem to stop working. Behaviour is unchanged. See
  [Mouse wheel and USB tuning knob](#mouse-wheel-and-usb-tuning-knob).

## What's new in 0.25.45

- **Mouse wheel stopping after a drop-down.** Some operators found the
  wheel (VFO tuning, spectrum / waterfall) stopped working after picking
  from a Lyra drop-down list, until they clicked another program and came
  back. Once, the **Mode** drop-down itself went dead to clicks and the
  wheel until Alt-Tab. Lyra now gives focus back to its main window when a
  list closes without doing so (only while Lyra is the program in use),
  and a list left "open" off screen closes itself the next time you roll
  the wheel over its drop-down. Both write a line to the log. How the
  wheel tunes and zooms is unchanged.
- **Mode switches just after its list closes** (VFO A and VFO B), so the
  panel re-arranging for the new mode can't catch the list mid-close.
- **New test switch:** Settings → Visuals → **Draw drop-down lists inside
  the panel**. Off by default. See
  [Drop-down lists](#drop-down-lists).
- **v0.25.44 Alathfar** is the previous public build. **v0.25.22** remains
  the long return point. Settings stay. If this build misbehaves,
  reinstall **v0.25.44**.

## What's new in 0.25.44

- **QRV double-click to tune.** On the floating QRV roster, **double-click**
  a **Lyra** row that **shows Hz**. The focused receiver (green border —
  RX1 or RX2) goes to that carrier and the posted Lyra mode, same path as
  a TCI / cluster / panadapter spot. **Single-click** only highlights the
  row. STD and Logger rows, and Lyra rows without Hz, do not retune.
  Discord and the public list at **https://qrvsdr.cc** are not tune
  surfaces.
- **QRV board** from **v0.25.43** is otherwise unchanged (opt-in, default
  off; heartbeats to qrvsdr.cc; Discord **#qrv** is server cron).
- **WDSP 2.11** and **ASIO for VAC (test)** from **v0.25.42 / 0.25.41**
  are unchanged.
- **v0.25.43 Alya** is the previous public build. **v0.25.22** remains
  the long return point. Settings stay. If this build misbehaves,
  reinstall **v0.25.43**.

## What's new in 0.25.43

- **QRV board.** Optional. Default **off**. Settings → Network → **Enable
  QRV board**. When you are on the air, Lyra can publish call, band, mode,
  and app to **https://qrvsdr.cc** so other operators can see who is QRV.
  Exact Hz is a second checkbox, also default **off**. The install key is
  issued by the service on first heartbeat — Lyra does not ship a secret.
- **Toolbar QRV chip** sits immediately after **Apps**. Click it (or
  **View → QRV**) for the floating roster panel, same idea as PureSignal.
  **QRV** on the panel publishes; **QRT** (or disable, disconnect, or
  quit) removes you from the board.
- **Not a Discord connection.** Lyra never talks to Discord. The public
  **#qrv** channel is updated by a Hostinger cron from the same roster
  people already see at qrvsdr.cc. Discord shows call, band, mode, and
  app — never Hz or your note.
- **WDSP 2.11** and **ASIO for VAC (test)** from **v0.25.42 / 0.25.41**
  are unchanged.
- **v0.25.42 Aladfar** is the previous public build. **v0.25.22** remains
  the long return point. Settings stay. If this build misbehaves,
  reinstall **v0.25.42**.

## What's new in 0.25.42

- **WDSP 2.11.** The bundled DSP engine is NR0V **2.11** (official
  release, October 2026; `GetWDSPVersion` 211). Besides the new neural
  models below, 2.11 updates AGC, classic NR (EMNR), the auto-notch
  (ANF), the FM demodulator and PureSignal calibration.
- **CW models for NNR.** 2.11 ships four neural models: **Standard** and
  **Premium** for voice, plus a Standard and Premium trained on CW. The
  NNR **Model** control still offers Standard / Premium. In **CWU / CWL**
  Lyra uses the CW version of the model you picked, separately on RX1
  and RX2, and goes back to the voice model when you change mode. See
  [Row 3 — Noise Reduction](#audio-panel).
- **One-time FFT optimization.** The first start after updating shows
  the **Optimizing FFT plans** splash for a few minutes while the FFT
  cache is rebuilt for the new engine. Later starts are normal.
- **ASIO for VAC (test stage)** from **v0.25.41** is unchanged. Keep
  **Hold the rate ratio at 1.0** on (the default); see
  [ASIO for VAC (test stage)](#asio-for-vac-test-stage).
- **v0.25.41 Sulafat** is the previous public build. **v0.25.22** remains
  the long return point. Settings stay. First launch after this update
  rebuilds the FFT cache (splash for a few minutes). If this build
  misbehaves, reinstall **v0.25.41**.

## What's new in 0.25.41

- **ASIO for VAC (test stage).** Optional. Default **off**. Settings →
  Audio → **Enable ASIO devices for VAC**, then **restart** Lyra. VAC
  Driver can then be **ASIO**: one driver for both Input and Output
  (full duplex — mic in + RX out). Pick mic/output channels, block
  size, and **Hold the rate ratio at 1.0** if the VAC rings wander.
  48 kHz. Brick / ANAN PC path; the **HL2 jack** is still the codec
  path. Qt speaker **Out** is unchanged.
- **Not CMASIO.** This does not port Thetis ChannelMaster ASIO, and it
  does not make a Behringer WING the radio mixer (no parking RX on
  channel 17 / TX from an arbitrary bus). You may try a mixer's USB
  ASIO driver as a VAC device and report what you hear.
- **Crash guard.** If Lyra did not finish starting while loading ASIO
  last time, ASIO is forced off until you tick Enable again.
- **Unchanged elsewhere:** ANAN / Brick3 filters on Filters / BCD
  (v0.25.40). HiDPI / Log-on-screen (v0.25.39). DeepFist pitch lock
  (v0.25.38). 7000DLE / 8000DLE TX, Xvtr BYTE0–4, Metis STOP, G2
  dummy-load arm, Protocol 1 ANAN refused.
- **v0.25.40 Sheliak** is the previous public build. **v0.25.22**
  remains the long return point. Settings stay. If this build
  misbehaves, reinstall **v0.25.40**.

## What's new in 0.25.40

- **The radio's own filters on Filters / BCD.** On Protocol 2 **ANAN**
  and **Brick3**, band filters (Alex high-pass or band-pass, TX
  low-pass, antenna) are switched by the per-packet Alex words, not
  the J16 OC pins — so **Live pins** used to stay dark while the
  relays clicked. Settings → **Filters / BCD** now shows them
  **read-only** next to the J16 pins: a lit lamp row under Live pins
  (RX HPF or BPF, TX LPF, ANT1/2/3) and ticked per-band columns in
  the OC grid. The lamps are decoded from the same functions that
  build the words sent to the radio, so the display cannot disagree
  with the wire. Display only — you still pick antenna and HPF bypass
  on the Band dock, not by ticking these columns.
- **Hidden on HL2 / BrickSDR.** Those radios have no Alex-driven
  front-end to show (BrickSDR: onboard filters, automatic).
- **Orion MkII receive packet.** The 7000DLE / 8000DLE profile now
  sends the Alex1 TX image (TX LPF + antenna, plus the T/R relay when
  the PA is on) in receive as well as transmit, matching deskHPSDR.
  Transmit is unchanged. This was not shown to be required on the
  Cyclone V 7000 that prompted it.
- **Unchanged elsewhere:** HiDPI display and Log-on-screen from
  **v0.25.39**. DeepFist pitch lock from **v0.25.38**. 7000DLE /
  8000DLE TX, Xvtr BYTE0–4, Metis STOP, G2 dummy-load arm, Protocol 1
  ANAN refused. J16 OC bits are the same as 0.25.39.
- **v0.25.39 Sheliak** is the previous public build. **v0.25.22**
  remains the long return point. Settings stay. If this build
  misbehaves, reinstall **v0.25.39**.

## What's new in 0.25.39

- **HiDPI display.** The spectrum trace and peak-hold line are a
  ribbon one **logical** pixel thick. GPU lines always draw one
  **screen** pixel wide, so at 150% / 4K the trace used to look
  thinner and fainter than on 1080p. Waterfall history grows from 512
  rows to the pane's on-screen height (capped at 1024), so a tall pane
  is no longer a 512-row image stretched into a soft blur.
- **4K / scaling.** Use **Windows Display scale** (Settings → System →
  Display). Do **not** set `QT_SCALE_FACTOR`. **Auto-fit the waterfall
  dB range** (Settings → Visuals / the Display panel) is the
  colour-map control — it does not replace Windows scale.
- **ANAN blank model → filter profile.** A Protocol 2 ANAN whose
  saved record had a blank model now fills one from the reported
  board (Orion → **ANAN-200D**) or from Settings, so BPF/LPF relays
  follow Lyra instead of the last program. Brick and any radio that
  already has a model are untouched.
- **Log window stays on screen.** **Help → Show Log…** shrinks and
  moves so **Copy all** / **Save** / **Open log folder** sit inside
  the visible area (inside the taskbar) at 4K @ 150%. A window that
  already fits is left alone.
- **DeepFist** pitch lock (±80 Hz) and earlier commit stay from
  **v0.25.38**. Original decoder: **Brent Crier (N9BC)**. **Classic**
  unchanged.
- **Unchanged elsewhere:** 7000DLE / 8000DLE / Orion MkII /
  Anvelina-Pro3 TX, Xvtr BYTE0–4, Metis STOP, G2 dummy-load arm,
  Protocol 1 ANAN refused. No Protocol 2 wire change.
- **v0.25.38 Sheliak** is the previous public build. **v0.25.22**
  remains the long return point. Settings stay. If this build
  misbehaves, reinstall **v0.25.38**.

## What's new in 0.25.38

- **DeepFist locks to your CW pitch.** The neural decoder searches
  only within **±80 Hz** of the operator **CW Pitch** (the same tone
  the rest of the radio uses). A louder station nearby is no longer
  copied instead. Put the beat note on your pitch, same as Classic.
- **Characters print sooner.** A letter is committed once **two
  consecutive decodes agree** on it, still capped at the old delay so
  a disagreement cannot stall the copy.
- **Classic unchanged.** The **Classic** chip is still the fldigi
  decoder. **DeepFist** and **Auto** sit beside it on the CW Decoder
  panel. Original DeepFist decoder: **Brent Crier (N9BC)**.
- **Unchanged elsewhere:** 7000DLE / 8000DLE / Orion MkII /
  Anvelina-Pro3 TX, Xvtr BYTE0–4, Metis STOP, G2 dummy-load arm,
  Protocol 1 ANAN refused. No Protocol 2 wire change.
- **v0.25.37 Sheliak** is the previous public build. **v0.25.22**
  remains the long return point. Settings stay. If this build
  misbehaves, reinstall **v0.25.37**.

## What's new in 0.25.37

- **7000DLE / 8000DLE / Orion MkII / Anvelina-Pro3 transmit.** Protocol
  2 TX on the Orion MkII board class keys like Brick3SDR / ANAN-100D:
  pick the **marketed model** in Settings → Hardware, run **Protocol 2**,
  tick **Enable PA**, set Drive above 0. You do **not** need
  **Settings → TX → Arm Protocol 2 TX**. First RF on a new box: dummy
  load. See [Supported radios](#supported-radios).
- **IO board: Xvtr hops send on-air RF on BYTE0–4** (was last HF). Analog
  J4 / GPA100 / XPA125 band volts follow the RF dial on a hop instead of
  leftover HF. Same registers on Randy’s analog path. Reported by Mike
  K7MDL on 0.25.36.
- **HL2 Stop sends Metis STOP before the socket closes.** Start after
  Stop should not wait on the ~13 s radio watchdog. Same report.
- **Unchanged:** **G2 / G2-1K** still use the dummy-load arm. Red
  Pitaya still has no Protocol 2 TX profile. A Brick or classic ANAN
  on Protocol 1 is still **refused on Open** — flash P2. HL2 / Brick /
  10 / 100-series TX posture is otherwise unchanged.
- **Docs:** FAQ now says Lyra is not Thetis-CMASIO (a Behringer WING /
  X32 over ASIO will not map the way it does there). Ordinary Windows
  audio still works. See [Audio devices](#setting-up-audio-output) and the wiki
  FAQ.
- **v0.25.36 Sheliak** is the previous public build. **v0.25.22**
  remains the long return point. Settings stay. If this build
  misbehaves, reinstall **v0.25.36**.

## What's new in 0.25.36

- **Eight transverter slots** (was four). Slots 5–8 start **disabled
  and empty**, exactly how the spare fourth slot has always shipped, so
  a station using one to four sees no change. One row of eight chips on
  an HL2; on a Protocol 2 / Alex rig that shares the row with the ANT /
  RX chips they wrap 2 × 4 so the Band dock keeps its width. Slots 1–4
  are read unchanged. The Filters / BCD Xvtr OC rows, Clear all and the
  live-row highlight follow the new count. See
  [Xvtr (transverters)](#xvtr-transverters).
- **SWL broadcast rows on J16.** A shortwave broadcast band used to
  resolve to "no row" = every J16 pin off, so an N2ADR board sat
  unfiltered on 49 m / 31 m / 19 m. Settings → **Filters / BCD** now has
  a fold-out **SWL broadcast rows** section under the ham and Xvtr rows
  — one row per broadcast band (**120 m … 13 m**, twelve rows) with the
  same RX / TX pin ticks. Precedence is **Xvtr slot → ham band →
  broadcast band → none**: where a broadcast band overlaps a ham band
  the ham row wins (7.200–7.300 is **40 m**, not 41 m). **CB and
  GEN1–3 still get no row** (pins off). The **Live J16** readout says
  `‹band› BC (SWL row)` or `none (GEN / CB / out of table)`.
- **SWL rows fill only when you ask.** Picking **N2ADR** in the OC
  accessory combo or pressing **Reload N2ADR HF** seeds the twelve rows
  with the RX LPF of the ham band just above each (41 m borrows 40 m,
  13 m borrows 15 m, 120 m has no 3 MHz HPF), **TX unticked** — they
  are receive filters. First run and a rig switch stay ham-only, so
  until you reload, the SWL rows are empty (pins off), as before. Log:
  `[oc] SWL rows seeded from N2ADR (12 rows, TX off)`. See
  [OC Control](#filter-board--oc-control-j16-pins).
- **Digital modes: ALC is a limiter only, Leveler held off.** In
  **DIGU / DIGL** the ALC max gain is capped at **1.0** (it only catches
  peaks over full scale) and the **Leveler** is held **off** whatever
  the toggle says. Voice modes keep your ALC / Leveler settings; nothing
  saved changes. Found while testing **RADE** digital voice through
  **STD** over TCI — the ALC was riding the gain of variable-envelope
  waveforms so others could not decode them, while FT8 got through.
  Confirmed on the air 2026-11-04. Applies to any TCI or VAC client
  keying DIGU / DIGL (MSHV, WSJT-X, JTDX, VarAC, STD, Open SSTV …) — you
  no longer need to turn the Leveler off by hand for digital. See
  [Leveler](#leveler-txa-pre-alc-amplifier-stage).
- **TCI TX-in gain control removed.** Settings → **Network** → TCI
  **TX-in gain** had done nothing since June. The level of TX audio
  Lyra receives from a TCI client is set by the client app's own drive,
  Lyra's **digital drive %** and the ALC. **RX-out gain** stays. See
  [Digital modes over TCI](#digital-modes-over-tci-ft8--ft4--msk144--q65--etc).
- Not in this build: an external **10 MHz reference on CL1 / CL2** is
  being scoped; a dedicated Xvtr settings page is undecided; native
  MIDI controllers are set up under **Settings → MIDI**.
- Reported by: Mike K7MDL (eight Xvtr slots, SWL rows).
- **v0.25.35 Sheliak** is the previous public build. **v0.25.22**
  remains the long return point. Settings stay.

## What's new in 0.25.35

- **GEN1 / GEN2 / GEN3 remember RF1 / Alt and LNA per slot** (GitHub
  #24). A GEN button used to recall only frequency + mode; **RF1 / Alt**
  and the **LNA** stayed at whatever the previous band left, because
  general-coverage frequencies sit outside the per-band memory's ham /
  broadcast / CB tables. Each GEN slot now keeps its own **RF1 / Alt**,
  **LNA** and **Auto-LNA**, like the Xvtr chips. Upgrade-neutral:
  RF1 / Alt defaults to **RF1**; LNA / Auto are remembered once you
  touch them while that slot is active. **Right-click → reset** clears
  them too. TX drive on GEN slots is unchanged. See
  [GEN1 / GEN2 / GEN3](#gen1--gen2--gen3--general-coverage-slots).
- **FM RPT offset drops when you leave the band.** With **RPT** armed
  (say on the 2 m transverter chip), hopping to an HF band used to drag
  VFO B along at RX1 − offset, leave **SPLIT** lit, and send an
  out-of-band TX frequency to the IO board / amplifier — and it
  survived restarts because split + VFO B persist. Now, when RX1
  crosses into a different band while RPT is active, RPT / SPLIT turn
  off, VFO B is set to the new RX1, the status bar shows **RPT off —
  left ‹band›** and the log records it. **Operator SPLIT** (set with
  the **SPLIT** button, CAT / TCI or the desk) is unchanged: it still
  persists across band changes with VFO B where you left it, as in
  Thetis / deskHPSDR. See [SPLIT](#split--receive-a-transmit-b).
- **Upgrade note:** a split left over from an RPT session on an older
  build loads as operator split (it is not inferred). If SPLIT comes up
  lit after installing, click **SPLIT** (or **RPT**) off once.
- **`[iob]` log:** one-shot `TX regs follow VFO B (SPLIT on): ‹hz› Hz`
  whenever the IO-board TX registers carry VFO B rather than the dial;
  the **forced present** status line now also shows TX Hz and REG 11.
  Log only. See [HL2 IO board](#hl2-io-board-hl2ioboard-pico-i2c-0x1d).
- Not in this build: **transverter slot count 4 → 8** and **OC Control
  rows for the broadcast (SWL) bands** — both shipped in **0.25.36**.
  Per-slot Xvtr OC rows have been in Filters / BCD since v0.25.29.
- Reported by: Mike K7MDL (GEN), Volker DL1VE (RPT).
- **v0.25.34 Sheliak** is the previous public build. **v0.25.22**
  remains the long return point. Settings stay.

## What's new in 0.25.34

- **HL2 IO board writes are now periodic, like deskHPSDR.** Instead of
  one I2C write per change, Lyra latches a snapshot (TX Hz, RF1 / Alt,
  RX codes) and re-sends registers **0–4, 11, 13, 14** every ~0.35 s.
  A write the Pico misses is repeated on the next cycle. The IO
  frames sit in the second USB frame of an EP2 datagram and step aside
  when the gateware is busy with its own filter-board frame, so the
  HL2 I2C bridge never has to hold two commands at once. Band hop →
  Pico commit ≈ 0.2 s. Fixes random / mixed-byte TX Hz on the Pico,
  REG 11 stuck after a 2 m → HF hop, RF1 / Alt not sticking, and J4
  band voltage not following the band.
- **Board detection.** Lyra reads the board's PCA9536 ID chip at
  **0x41** (same probe as Thetis / deskHPSDR) and writes **0x1D** only
  once it answers. Probes 10× at ~1.7 s, then every ~30 s. Without a
  board nothing is written to 0x1D. Settings → **Filters / BCD** →
  **IO board** shows **Detected / Not detected / Forced present**.
- **Force IO board present** (new checkbox) — for a DIY Pico on I2C
  bus 2 built without the PCA9536. Skips detection, writes every
  cycle. Default off.
- **Transverter bands send** (new picker) — **Hold last HF frequency**
  (default: the Pico keeps the last HF TX frequency while a transverter
  slot is selected, so an HF band-volts amp on J4 does not hop) or
  **On-air RF frequency**.
- **Send RX frequency codes (registers 13 / 14)** (new checkbox,
  default on). Replaces the `LYRA_NO_IOBOARD_FCODE=1` environment
  switch, which is no longer read — delete it if you set it.
- **REG 11** is only ever **0** (RF1) or **2** (Alt RX), never 1. TX
  frequency registers are never written with 0 Hz.
- **`[iob]` log records** (Settings → Hardware → **Enable verbose debug
  logging**, also a checkbox in Help → Show Log…) show every latch,
  write, probe, reply, slip and restart for bench diagnostics.
- Not in this build: **transverter slot count 4 → 8** and **OC Control
  rows for the broadcast (SWL) bands** (both shipped in 0.25.36).
  Per-slot Xvtr OC rows have been in Filters / BCD since v0.25.29.
- Testers: Mike K7MDL, Randy W7CPA, Volker DL1VE.
- Details: [HL2 IO board (HL2IOBoard Pico, I2C 0x1D)](#hl2-io-board-hl2ioboard-pico-i2c-0x1d).
- **v0.25.33 Sheliak** is the previous public build. **v0.25.22**
  remains the long return point. Settings stay.

## What's new in 0.25.33

- **Recommended upgrade for all Brick / Protocol 2 operators.** Fixes a
  TX drive handling issue present since **v0.25.16** that affected
  PureSignal calibration below full drive. PureSignal now calibrates at
  normal operating drive levels on Brick2 / Brick3. **Protocol 1 / HL2
  unchanged.**
- **Before your first transmit after upgrading: turn Drive down and
  walk it up.** On Protocol 2 radios the same Drive slider setting now
  produces more RF than previous versions (about **+8 dB at 40 %**,
  **+10 dB at 30 %**; **TUN included**). Essential if you drive an
  external amplifier. Learned amp watts-cap ceilings are reset once per
  P2 rig — **re-run TUN on each band.**
- **CTUN on Protocol 2.** The panadapter now stays locked at the
  engagement point and audio follows the VFO, matching Protocol 1.
- **I/O board (J4 analog PWM)** is now sent **before** band fcodes;
  VHF / transverter frequencies no longer push a wrong analog band.
- **PureSignal at 48 kHz** sample rate on Protocol 2 fixed.
- **Suggested Apps: STD.** Settings → **Apps** → Tested with and
  recommended lists **STD** (N8SDR's digital-modes app). The name
  opens the [GitHub releases](https://github.com/N8SDR1/STD/releases);
  details open <https://n8sdr1.github.io/STD/>. Connects over TCI, which
  carries rig control and audio. Hardware → Startup is unchanged
  (SDRLogger+ only).
- Internal: an experimental PureSignal host-reference path was removed;
  tests added.
- **v0.25.31 Sheliak** is the previous public build. **v0.25.22**
  remains the long return point. Settings stay.

## What's new in 0.25.32 (tagged, never released)

> v0.25.32 was tagged but no installer was published; its PureSignal
> "replica" fallback was a regression. Everything else here shipped in
> **0.25.33**.

- **J4 analog-first.** Analog BYTE0–4 is sent **before** Pico GPIO
  fcodes 13/14 so leftover PWM cannot pin J4 on the previous band
  (Volker / Mike: 12 m stuck on 20 m). RF above **54 MHz** is not
  packed into J4 (2 m xvtr leftover reading as 80 m).
- **PureSignal tightening (Protocol 2 replica).** Radio TX-DAC echo
  on the odd DDC0 samples goes into `pscc` when that energy is
  present. If those samples are empty, the host DUC tap is used so
  collect can start. This is **not** DeskHPSDR-identical PureSignal
  on Brick2 until D1 moves on B2 / Greg.
- **Suggested Apps: STD.** Settings → **Apps** → Tested with and
  recommended lists **STD** (N8SDR's digital-modes app). The name
  opens the [GitHub releases](https://github.com/N8SDR1/STD/releases);
  details open <https://n8sdr1.github.io/STD/>. Connects over TCI, which
  carries rig control and audio. Hardware → Startup is unchanged
  (SDRLogger+ only).
- **v0.25.31 Sheliak** is the previous public build. **v0.25.22**
  remains the long return point. Settings stay.

## What's new in 0.25.31

- **Minor PureSignal changes for Protocol 2.** Auto-att follows live
  feedback so a leftover pad cannot starve a calibration. PS **ON**
  turns **ATT-on-TX** on; PS off restores the checkbox. The ATT dB
  value is not changed.
- **v0.25.30 Sheliak** is the previous public build. **v0.25.22**
  remains the long return point. Settings stay.

## What's new in 0.25.30

- **Xiegu / XPA125 / Micro PA50 band** comes from the I/O-board PIC as
  a **voltage on J4 pin 8**, not from J16 OC and not from USB-BCD.
  Settings → **Filters / BCD** → **Band Volts on J3** stays **Off**.
  J3 is the fan header. Analog BYTE0–4 goes out before Pico GPIO
  fcodes 13/14 (those share I2C2; leftover PWM was 12 m stuck on 20 m).
  2 m xvtr RF is not written into J4. [Band Volts on J3](#band-volts-on-j3-fan-pwm--leave-off-for-pico--j4).
- **`LYRA_NO_IOBOARD_FCODE=1`** (optional tester switch). Skips Pico
  I2C registers **13 / 14** only. Analog J4 (BYTE0–4) and RF1 / Alt
  stay. This is a **Windows user environment variable**, not a Lyra
  Settings box. Retired in 0.25.34 — see
  [LYRA_NO_IOBOARD_FCODE (retired)](#lyra_no_ioboard_fcode-retired-in-02534).
- **CW keyer** stays radio KEY jack + **Settings → CW → CW key over
  COM port**. Lyra does not add a separate Winkeyer USB driver (same
  as Thetis / DeskHPSDR).
- **v0.25.29 Sheliak** is the previous public build. **v0.25.22**
  remains the long return point. Settings stay.

## What's new in 0.25.29

- **OC Control (Thetis / DeskHPSDR model).** Settings → **Filters / BCD**
  emits the pin ticks you set. Protocol 2 now sends them on HP **`[1401]`**
  (was 0). Accessory **Off / N2ADR / Custom** is **per rig** — HL2
  defaults N2ADR; Brick / ANAN default Off. Named **Xvtr** rows start
  empty. Lyra does **not** auto-write Yaesu BCD on a radio DB9 (Brick 2
  vs 3 pinouts differ). **Example Yaesu A–D** is an optional starting
  grid you then edit. [Filters / BCD](#settings--filters--bcd).
- **USB-BCD (FTDI)** unchanged — PC cable, Yaesu codes, 60 m / 11 m
  options. Confirmed on HL2, Brick 2, and Brick 3 RX with a VK Yaesu amp.
- **Parked Help balloon.** Hover a control and help appears in **one**
  glass speech bubble you can **drag** onto the spectrum or the
  lower-left of the waterfall (it remembers the spot). It fades a couple
  of seconds after you leave the control. Drive, TUN, MOX and the band
  chips no longer pop a tip on top of the thing you are clicking.
  **Settings → Visuals → Show tooltips** still hides it.
  [Tooltips](#tooltips).
- **Solar / Propagation chips** keep the **old** tip: hover a heat-map
  chip (or SFI / A / K) and the HamQSL rating pops **just under that
  chip**, not in the parked balloon.
- **Ham 6 m on Protocol 1.** Hermes Lite 2 / 2+ has no native 6 m, so
  that Ham chip is hidden. Use an **Xvtr** slot. BrickSDR2 / ANAN on
  Protocol 2 still show **6 m**.
- **PureSignal / Amp View** remember their floating size. P2 collect
  no longer sticks when FB stays 0.

## What's new in 0.25.28

- **HL2 IO-board RX fcodes (GitHub #23).** Same one-byte codes deskHPSDR
  writes to Pico registers **13 / 14**, from the **dial** (not the 10 m
  IF). Analog BYTE0–4 (GPA100 / J4 PWM) and RF1/Alt (register 11 = 0 or
  2) are unchanged. If a Pico GPIO decoder is wrong, set environment
  **`LYRA_NO_IOBOARD_FCODE=1`** (13/14 off, analog stays) or reinstall
  **v0.25.27**.
- **PureSignal dock ON.** One switch, like Thetis / DeskHPSDR. First ON
  records the coupler checkbox. Drive / watts cap / ATT-on-TX are not
  on that path. DIG/CW/FM still force the calibrator off.
- **v0.25.27 Sheliak** is the previous public build. If this cut
  misbehaves on J4 band volts or RF1/Alt, reinstall **v0.25.27**.
  **v0.25.22** remains the long return point. Settings stay.

## What's new in 0.25.27

- **VFO LED wheel (GitHub #22).** Wheel **on a digit** moves that place.
  Wheel **on the LED but not on a digit** uses that VFO's Tuning **Step**
  (A and B each have their own). **Snap VFO wheel to Step** (Settings →
  Hardware → Navigation) applies only on that empty-LED path, plus the
  USB encoder and panadapter wheel. Panadapter wheel stays Display
  **Panafall**; click stays **Exact / 100 Hz**.
- **Helios TX SWR.** On transmit the SOL readout is watts, then **SWR**,
  then the planet name. MIC / ALC / GAIN chips are unchanged.
- **View → Freq Cal (GitHub #21).** Opens the same floating panel as the
  Freq Cal chip (no re-dock crash). Settings → Calibration is unchanged.
- **v0.25.26 Sheliak** remains the previous public build. If this cut
  misbehaves, reinstall **v0.25.22**. Settings stay.

## What's new in 0.25.26

- **Layouts (GitHub #20).** Recalling **Lyra default (factory)** now
  survives a restart until you move a panel. Named slots remember which
  docks were open (Profiles / Display stay closed if you closed them).
  Uninstall does **not** wipe layout: `%APPDATA%\N8SDR\Lyra-cpp` and
  `HKCU\Software\N8SDR\Lyra-cpp`. After install: Recall factory, close,
  reopen. `--safe` starts factory without touching the saved slot.
  See [Getting around the window](#getting-around-the-window).
- **Snap wheel tuning to the Step grid** — **Settings → Hardware → Mouse wheel**,
  default **off**. First wheel notch lands on the step grid in that
  direction. Wheel **on a VFO digit** always moves that place. Wheel on
  the LED **but not on a digit**, and a USB tuning knob, use that VFO's
  Tuning **Step** (Snap applies there). Panadapter wheel uses Display
  **Panafall**; panadapter click uses **Exact / 100 Hz**. See
  [Tuning](#tuning-panel) and [Mouse wheel and USB tuning knob](#mouse-wheel-and-usb-tuning-knob).
- **Laptop Tuning row.** The Lyra logo matches the VFO boxes so SPLIT /
  RIT sit fully on a short dock.
- **v0.25.25 Sheliak** remains the previous public build. If this cut
  misbehaves, reinstall **v0.25.22**. Settings stay.

## What's new in 0.25.25

- **Lyra to Lyra: desk RX2 and CW**, on top of the v0.25.24 Sheliak
  release. The desk shows the host second-receiver picture and plays
  that audio when **SUB** is on and the radio has its own second
  converter. A single-converter **SUB** sends the audio and no second
  picture. CW from the desk follows the host pitch, and CW chip
  **Send** on a Protocol 2 Brick puts a carrier on the air. While the
  host is in CW, **Start voice**, the key, **MOX**, **Tune**, and
  **2-tone** stay off at 150 ms or more. Outside CW, voice, **MOX**,
  **Tune**, and **2-tone** stay off at 200 ms or more. The away
  picture stays about **60 Hz**. See [Lyra to Lyra](#lyra-to-lyra).
- **v0.25.24 Sheliak** remains the previous public build. If this beta
  misbehaves, reinstall **v0.25.22**. Settings stay.

## What's new in 0.25.24

- **HL2 RF1 / Alt RX.** Protocol 1 Xvtr (and ham-band) chips pick the
  IO-board RX jack: **RF1** is the PA / N2ADR antenna SMA; **Alt** is the
  Pico / IO **Alt RX** SMA. Remembered per chip. Thetis-style I2C 0x1D
  **register 11** only — analog BYTE0–4 (GPA100 band voltage) is unchanged.
  Protocol 2 hides these chips (use Ant / MAP). Station table:
  [Which Hermes Lite station is mine?](#which-hermes-lite-station-is-mine).
- **Protocol 2 TX clock.** DUC I/Q (UDP 1029) runs on its own native
  writer, not the radio session thread. Aimed at the occasional
  “keyed, relay clicks, no RF” stall after a long digital session.
  Dummy-load first key on Brick after install.
- **Lyra to Lyra.** The desk shows the host's second-receiver picture
  and plays that audio when **SUB** is on and the radio has its own
  second converter. A single-converter **SUB** sends the audio and no
  second picture. CW from the desk follows the host pitch. On a
  Protocol 2 Brick, **Send** holds transmit for the message and puts
  a carrier on the air for each element. While the host is in CW,
  **Start voice**, the key, **MOX**, **Tune**, and **2-tone** stay off
  at 150 ms or more. Outside CW, voice, **MOX**, **Tune**, and
  **2-tone** stay off at 200 ms or more. Both PCs need this version.
  If that beta is not for you, reinstall **v0.25.22**.

## What's new in 0.25.23

- **Lyra to Lyra (beta).** One Lyra on the shack, one Lyra on the laptop,
  over Tailscale. The shack is the host and stays on the radio. The
  laptop is the desk and does not open a local radio. Install this same
  version on both PCs. See [Lyra to Lyra](#lyra-to-lyra).
- If this beta misbehaves, reinstall the GitHub **v0.25.22** installer.
  Settings stay. That build has no Lyra to Lyra.

## What's new in 0.25.22

- **Meter faces.** Header **Arc | Bar | Ladder | Sonar | Sol | Clus**.
  **Helios** is the sun-and-planets look (S9 = Jupiter; TX watts, then
  SWR, then the planet name, plus MIC / ALC / GAIN chips). **Sonar** is the PPI with a compass ring (replaces
  Radar). **Cluster** is the cockpit arc plus segmented bars. Same
  calibration as Arc. See [The meter](#meter-panel).
- **Band change while transmitting.** A jump that would leave the
  amateur band is ignored. You stay keyed. Status bar:
  *Frequency change ignored while transmitting.*
- **Xvtr.** Each transverter chip remembers its LNA (HL2) or ATT (P2),
  last mode, and Auto on/off (Auto defaults **off** on the chip).
  HF Auto-LNA is per amateur band. **RF1 / Alt RX** on the wire lands in
  0.25.24.
- **Password required to listen** is disabled until a listen lock can
  run without breaking a receiver page or a digital program on another
  computer. **Start voice** still uses the password.

## What's new in 0.25.21

- **Lyra Remote.** A separate browser desk. Download it from
  [Lyra Remote releases](https://github.com/N8SDR1/Lyra-Remote/releases).
  How the page works is in the
  [Lyra Remote wiki](https://github.com/N8SDR1/Lyra-Remote/wiki).
  Lyra does not host the page. **Settings → Remote** is the password,
  the address lists, and the voice session. See
  [Settings → Remote](#settings--remote).
- **Voice session.** **Start voice** on the page proves the password
  once. Then **MOX** uses that browser's microphone and **Tune** sends
  a carrier from Lyra. The desk microphone, rack, and leveler come back
  when the session ends. A digital program on the radio computer is not
  asked for the password. End the voice session before that program
  transmits.
- **Brick3 first key.** The first key after Lyra starts waits until PA
  enable is already in receive, so RF is there without a stop and start.
- **ALC on the TCI meter line.** A fifth number, ALC headroom in dB,
  rides with the TX sensors. It is −200 while receiving.

## What's new in 0.25.20

- **Diversity** mixes the two converters on one frequency. Confirmed on
  **Brick3SDR**; the same path is **ANAN-100D / 200D**. The **DIV** chip
  opens the dock; **ON** arms the mix. The second antenna goes on the
  jack marked **RX2**, not ANT2. Each band keeps its own gain and phase. The mix
  drops while you transmit or while PureSignal is live. Not a second
  VFO — that is **SUB**. See [Diversity](#diversity).
- **Band stack.** Each band chip stores three frequencies (corner digit
  **1 / 2 / 3**). A click from another band returns the slot you last
  used. A second click on the band you are already on steps to the next.
  SUB has its own three. Solar chips tune VFO A and do not step the stack.
- **Separate RX and TX filter lows.** On the Filters dock, under the
  bandwidths (**RX lo** / **TX lo**, 0–500 Hz). The lock keeps them
  together; unlock and they stay apart. Older profiles copy the old
  shared low onto both sides.
- **Issue #17.** Filter-board voltage follows the band you selected,
  including a return to a band already showing on the dial.

## What's new in 0.25.19

- **HL2 analog J4 follows band hops again (Issue #17).** v0.25.18
  collapsed the I2C gap (`delay=0`) so two Pico writes rode one UDP
  packet and **BYTE0** never latched — J4 stayed on leftover voltage
  (often 20 m) with **no** change on clicks. This build restores
  Thetis/Quisk **delay=5** between every analog byte, still drops a
  leftover 0x1D burst, and only treats a hop as done when BYTE0 is
  **on the wire**. Recheck **J4 pin 8** on 160 → 80 → 20 → 15. Leave
  **HL2 Band Volts on J3** off unless the amp is on the fan header.
  See [Settings → Filters / BCD](#settings--filters--bcd).
- **PC audio.** A stalled RX drain cannot grow IQ forever. Short
  PC-ring underruns fade instead of hard-zero. NB / AF gain cannot
  tear across worker threads. DIGU/DIGL below the Drive/Tune sliders
  toasts the status bar.

## What's new in 0.25.18

- **HL2 analog band-follow (J4 pin 8).** A leftover I2C write from the
  previous band is dropped, and the Pico only latches when **BYTE0** of
  the new TX-Hz burst is on the wire. Fast hops (160 → 80 → **20** → 15)
  should no longer leave 20 m stuck on 80 m voltage — **if** I2C
  **delay=5** is in the build (that is 0.25.19; 0.25.18 used delay=0
  and hung some Picos — Issue #17). See
  [Settings → Filters / BCD](#settings--filters--bcd).
- **RX2 jack isolate on TX** (two-converter radios). Default **on**.
  Grounds/disconnects the RX2 jack for the whole key-down, then restores
  it. ATT-on-TX still pads both ADCs; it does not open that analog path.
  See [RX2 jack isolate on TX](#rx2-jack-isolate-on-tx-two-converter-radios).
- **11 m channel chips on the SUB pane.** Same markers as the main
  panadapter. Click-tune **mode follows Settings → Hardware → Region**
  (AM vs USB/LSB), not a fixed US map.

## What's new in 0.25.17

**Second spectrum on two-converter radios.** Brick3SDR, ANAN-100D / 200D,
and other **adcCount > 1** boxes get a **SUB panadapter** when **SUB** is
on (own waterfall, band-plan markers, click-tune). HL2 / BrickSDR2 still
draw RX2 as the green overlay on the main pane.

- **SUB RX floor / ceiling** — Settings → Visuals, two extra rows, only
  on dual-ADC radios. One pair drives SUB pan **and** SUB waterfall.
  Remembered **per RX2 band**. Drag the SUB scale edge the same way as
  Main. Main RX / TX dB stays independent.
- **SUB layout** — Settings → Visuals → **Use a saved layout when SUB is
  on**. Off (default): SUB splits the pan in place without stretching
  the control docks. On: SUB recalls a named **View → Layouts** slot
  (save it with SUB already on). Turning SUB off always restores the
  layout that was running just before SUB came on.
- **Click-tune.** SUB on: a click on the SUB pane tunes **RX2**. SUB +
  **SPLIT**: a click on the SUB pane moves **VFO B** only (TX offset),
  not RX2.
- **Trace / palette** on the SUB pane follow Settings → Visuals (same
  look as Main). Scale is the SUB floor/ceiling pair.

**Brick3 TX** keys like BrickSDR2 (Enable PA + MOX + Drive — no dummy-load
arm). Still **beta testing**: first RF into a dummy load.

**ANAN Protocol 2 TX mapping.** Pick the marketed model in Settings →
Hardware. **ANAN-10 / 10E** follow BrickSDR2 TX. **ANAN-100 / 100B /
100D / 200D** follow Brick3SDR TX (on-air, independent **Enable PA**).
**G2 / G2-1K** still use the dummy-load arm. **7000DLE / 8000DLE /
Orion MkII / Anvelina-Pro3** transmit like Brick3SDR / ANAN-100D
(Enable PA + MOX + Drive — no Arm Protocol 2 TX). Pick the marketed
model in Settings → Hardware. First RF: dummy load.

**PureSignal dock** — ON, 2-tone, **Voice** (male-voice shaped noise +
level), ATT, FB, Reset. Engine chips (st / cal / D0 / D1) live on
**Amp View**, not the compact strip.

**PC speaker volume** — Windows per-app mixer for Lyra is remembered
across Stop / Start and relaunch (separate from Vol / AF).

## What's new in 0.25.16

**Brick3 Beta Testing.** Protocol 2 RX + TX on **Brick3SDR** (Angelia
class). Discover MAC `02:B3`, pick **Brick3SDR** in Settings → Hardware.
Dummy load first.

- **MAP** — per-band ANT + RX jack chips. Brick3: 2 ANT; rear **RX2** is
  Ext1 (receive jack).
- **Auto Step** — Protocol 2 ADC pad 0–31, frozen while keyed, unwind
  toward 0. Overflow is gated on the selected ADC.
- **Per-band PureSignal pad** — last ATT remembered per TX band.
- **PS Reset** — restarts the calibrator in RX or TX. Clears st / cal /
  correcting and Amp View until a new collection. ATT is left as-is.
- Plug the sampler into the Brick3 rear **PS** jack (the coupler path).
  There is no Internal / EXT1 picker.

## What's new in 0.25.15

- **Auto Step 0–31 on Protocol 2.** DSP+Audio **Step** walks the ADC pad
  (Thetis Auto ATT: +3 dB on confirmed clip, −1 dB toward 0 when clear).
  Frozen on TX. Default off. S-meter still **adds ATT** — Auto Step does
  not subtract LNA on P2.

- **Protocol 2 TX follows the VFO.** After the first QSO, moving the dial
  (SSB, CW, AM, FM) now retunes the transmitter on BrickSDR2. Previously
  TX stayed on the frequency you started on until you restarted the
  stream. RIT / XIT / SPLIT were not required to see it.
- **Arrow keys from the keyboard.** Left / Right = **1 kHz**, Up / Down =
  **10 Hz**, on the focused VFO. Click a digit on the LED first if you
  want the arrows to step that place instead.
- **Startup profiles.** Lyra no longer always loads Default (SSB) on
  launch when you last ran FM or another mode. A per-mode binding wins;
  otherwise the last-used profile; Default is the first-run fallback.
- **Tuning Mem.** Left-click on **Mem** still opens the recall list after
  the radio has been idle.
- **How to create a profile.** Help → Profiles now has a step-by-step:
  dial the live chain, **Save As** / dock **Save** with a new name, optional
  mode-family bind.

## What's new in 0.25.14

- **TCI TUNE / TRX / CHRONO keying restored.** TUNE keys the same path as
  the TX panel **TUN** button. TRX keys MOX the same way the **MOX**
  button does. CHRONO TX-audio frames use the rate, sample count, format,
  and channel count already negotiated with the client. A TCI socket
  flicker no longer unkeys. Bench-checked with MSHV, WSJT-X, JTDX, and
  SDRLogger+. TUNE/TRX still need **▶ Start**. STOP still does not drop
  MOX (0.25.13).

## What's new in 0.25.13

- **TCI STOP no longer drops MOX.** WSJT-X / JTDX send STOP when TCI RX
  audio goes silent during TX. 0.25.11 stopped closing the radio on that
  command, but still unkeyed. STOP echoes `start` while the session is
  running. TUNE/TRX still need **▶ Start**. Dropped TCI TX-audio owner
  still unkeys.

## What's new in 0.25.12

- **Rec default folder is writable.** Sessions go to
  `%USERPROFILE%\Lyra\Recordings`. A Start-Menu launch used to land Rec
  under Program Files (not writable) so Rec looked like it did nothing.
  An old empty / relative / install-folder path is migrated on load.

## What's new in 0.25.11

- **First-run FFTW and companion apps no longer overlap.** Hardware
  Startup (SDRLogger+, Apps auto-start, the two generic slots) waits until
  the FFT plan cache and the radio layer are up. A 0.25.10 first launch
  could fire Logger while FFTW was still building and then vanish. Let
  optimizing finish — Lyra stays open, then Logger starts.
- **TCI STOP does not close the radio.** Handshake sends `start` only when
  the session is running; otherwise `stop` then `ready`. Dropped TCI TX
  audio unkeys. TUNE/TRX are refused until you press **▶ Start**.
- **HL2 analog IO** skips a redundant same-Hz write on a fast return to
  the same band (under half a second).

## What's new in 0.25.10

- **HL2 analog band-follow is independent of N2ADR OC.** Protocol 1
  always writes TX frequency to the IO board so analog filters follow
  the band. **Enable N2ADR / IO board** only drives OC / LPF relays.
  See [Settings → Filters](#settings--filters--bcd).
- **NR-C keeps the panadapter rectangular.** The reducer still cleans RX
  audio. The spectrum stays on uncleaned IQ, so a strong station does not
  paint a 70–90 kHz slope. The audio mask is full Wiener again (no
  occupied-bin mix) so the speaker floor drop matches pre-split NR-C.
  Floor default is **−24 dB** (older −12 migrates). See
  [Captured noise profile (NR-C)](#captured-noise-profile-nr-c--lyras-signature-noise-reduction).
- **Session recorder** — RX WAV on Protocol 1 and Protocol 2. Panadapter
  snapshots work on Vulkan (then screen, then widget). See
  [Session recorder](#session-recorder-rx-audio--snapshots--mp4).

## What's new in 0.25.9

- **NNR starts on Standard.** A fresh install picks the lighter
  **Standard** model (the 0.25.8 installer picked **Premium**). A model
  you already saved is kept. NNR is still **off** until you turn it on.
  The **Mask** tooltip suggests trying **−25 to −40**. See
  [Row 3 — Noise Reduction](#audio-panel).
- **PWR needle tracks voice peaks.** Between ticks the power meter keeps
  the loudest forward-power sample, so a syllable shows instead of a
  quiet average. Factory peak-hold for that needle is **700 ms** if you
  have not saved your own. See [Meter panel](#meter-panel).
- **TCI CW terminal** — a logger can hold the key line up between
  letters and correct the callsign while you are still sending.
  Prosigns (`|SK|`) and speed steps (`<` / `>`) work in the text. See
  [CW keying over TCI](#cw-keying-over-tci).
- **TCI TX sensors stay live at receive** — mic, forward power, peak
  power, and SWR keep updating while you are listening, so a client's
  TX meters do not blank between overs.

## What's new in 0.25.8

- **WDSP 2.10** — bundled DSP engine is NR0V **2.10** (`GetWDSPVersion` 210).
  First start after the update may re-run **FFT optimization** once (new
  wisdom file). Mac / Linux engine binaries are not in this installer.
- **NNR (neural noise reduction)** — Audio panel **NNR** button. Default
  **off**. While on: **Model** **Standard** (default) or **Premium**, and a
  **Mask** slider **−10** (least) to **−50** (most); default **−40**.
  Premium is the heavier model and uses more CPU; Standard is the
  everyday start, and Premium with a mask around **−40** is the setting
  to try once you are listening. NNR and classic **NR** (EMNR Modes 1–4)
  cannot run together; **NR-C** still can. Hover the NR row for a short
  cheat sheet. See
  [Row 3 — Noise Reduction](#audio-panel).
- **PureSignal Amp View** — still live on HL2 (Protocol 1) and Brick
  (Protocol 2). Display ABI is version-gated so the plot stays correct on
  2.10.

## What's new in 0.25.7

- **TCI handshake** — Lyra sends `start;` then `ready;` and echoes the
  client's own `start;` / `stop;`. **WSJT-X** and **JTDX** no longer
  report “TCI SDR is not switched on.” **MSHV** and Open SSTV still
  connect. Bench: RX and key-up on MSHV, WSJT-X, and JTDX. Settings →
  Network: keep both emulate boxes on (default). See
  [Settings → Network (TCI)](#settings--network-tci).
- **Apps recommended links** — Settings → Apps lists Open SSTV, MSHV /
  WSJT-X, VarAC, and midi2tci (install yourself, then Browse). See
  [Tested with and recommended](#tested-with-and-recommended).

## What's new in 0.25.6

- **HL2 analog band-follow** — Protocol 1 always writes TX Hz to the IO
  board (I2C2 / 0x1D). That is **not** gated on **Enable N2ADR / IO
  board** (that box is OC / LPF relays). Protocol 2 Brick/ANAN is
  unchanged. See
  [Settings → Filters / BCD](#settings--filters--bcd).

## What's new in 0.25.5

- **USB encoder** — **Settings → Hardware → Navigation**: a HID mouse-wheel
  knob (the usual 1-knob USB encoder) tunes the focused VFO by the Tuning
  **Step**. Windows only. See
  [Mouse wheel and USB tuning knob](#mouse-wheel-and-usb-tuning-knob).
- **FM 1750 Hz burst** — hold MOX / PTT, tap **1750**. Default length is
  **2 s** (was 0.5 s). Pick **0.5 / 2 / 3 / 4 s** under **Settings →
  Hardware → Band plan**. Chip is shown for **IARU Region 1** (Hardware
  override for other regions). See [Tuning panel](#tuning-panel).
- Extra VFO **Step** values **6.25 / 8.33 / 12.5 kHz**. FM **RPT** offset
  can be typed in kHz; **7.6 MHz** preset for 70 cm (−7600 kHz typical).
- RX EQ dock title no longer shows as TX EQ.
- **MIDI** is **not** native. Run a **MIDI→TCI sidecar** from
  [Settings → Apps](#settings--apps) (Browse to the `.exe`, point it at
  Lyra's TCI port **40001**). See
  [MIDI controllers](#midi-controllers).

## What's new in 0.25.4

- **Apps** — **Settings → Apps** plus the header **Apps** chip launch named
  companion programs (WSJT-X, fldigi, SSTV, …). Auto-start is **off** unless
  you tick it; those launches still wait until after Hardware Startup.
- **No in-radio RTTY modem** — RTTY / FT8 / SSTV belong in those programs
  (TCI or VAC). **CW send and CW decode stay in Lyra** (paddle, keyboard,
  TCI keyer, **CW Dec** chip). DX-cluster **RTTY** labels are unchanged.
- **Memory** — click a cell in **Settings → Bands → Memory** to edit (no
  Save button). Repeater Offset / UL / DL / Burst columns as before.
- Xvtr **out-of-band IF** clamp on the VFO was removed; keep IF inside the
  radio's native window yourself. Ten-digit RF from 0.25.3 still applies.

## What's new in 0.25.3

- **Xvtr VFO cap** — the frequency LED used to stop at **55.999.999 Hz**.
  It now has **ten digits** so 2 m / 70 cm / 23 cm **RF** can sit on the
  dial (signed-int ceiling ~2.147 GHz). TCI `vfo_limits` match. See
  [Xvtr (transverters)](#xvtr-transverters).
- Slot **RF low/high/LO** were already MHz in the editor — that was not
  the 55 MHz stop. **Settings → Hardware region** does **not** rewrite
  Xvtr slots; set 144–146 vs 144–148 yourself.

## What's new in 0.25.2

- **NR-C restore** — the last saved profile loads on restart. NR-C itself
  starts **on** only if it was on when you quit. See [Captured noise
  profile (NR-C)](#captured-noise-profile-nr-c--lyras-signature-noise-reduction).
- **TUNE and 2-tone** sit on the **dial** (USB/LSB/DIG). **CW TUNE** is on
  the RX marker, same as keyed CW. MOX was already correct.
- **TX span matches RX** — Zoom no longer jumps when you key (sip1 is
  96 kHz; RX may be 192 kHz). At Zoom 1× / 192 kHz RX, TX cannot show
  more than 96 kHz.

## What's new in 0.25.1

- **NR-C** tried an occupied-bin mix so voice/CW edges stayed brick-wall
  in audio. That mix also lifted the audio noise floor; 0.25.10 dropped it
  once the panadapter used uncleaned IQ.
- **Xvtr** chips on the Band row — four transverter slots (eight since
  0.25.36); VFO stays in RF; right-click the slot editor. See
  [Band panel](#band-panel).
- **Anti-aliasing (MSAA)** — Settings → Visuals **Off / 2× / 4× / 8×**
  (restart). See [Graphics backend](#graphics-backend).
- **Protocol 1 Brick / ANAN** still show in Discover; **Open is refused**.
  Flash Protocol 2 if you can. See [Supported radios](#supported-radios).

## Contents

- [What's new in 0.26.0](#whats-new-in-0260)
- [What's new in 0.25.57](#whats-new-in-02557)
- [What's new in 0.25.49](#whats-new-in-02549)
- [What's new in 0.25.48](#whats-new-in-02548)
- [What's new in 0.25.47](#whats-new-in-02547)
- [What's new in 0.25.46](#whats-new-in-02546)
- [What's new in 0.25.45](#whats-new-in-02545)
- [What's new in 0.25.44](#whats-new-in-02544)
- [What's new in 0.25.43](#whats-new-in-02543)
- [What's new in 0.25.42](#whats-new-in-02542)
- [What's new in 0.25.41](#whats-new-in-02541)
- [What's new in 0.25.40](#whats-new-in-02540)
- [What's new in 0.25.39](#whats-new-in-02539)
- [What's new in 0.25.38](#whats-new-in-02538)
- [What's new in 0.25.37](#whats-new-in-02537)
- [What's new in 0.25.36](#whats-new-in-02536)
- [What's new in 0.25.35](#whats-new-in-02535)
- [What's new in 0.25.34](#whats-new-in-02534)
- [What's new in 0.25.33](#whats-new-in-02533)
- [What's new in 0.25.32 (tagged, never released)](#whats-new-in-02532-tagged-never-released)
- [What's new in 0.25.31](#whats-new-in-02531)
- [What's new in 0.25.30](#whats-new-in-02530)
- [What's new in 0.25.29](#whats-new-in-02529)
- [What's new in 0.25.28](#whats-new-in-02528)
- [What's new in 0.25.27](#whats-new-in-02527)
- [What's new in 0.25.26](#whats-new-in-02526)
- [What's new in 0.25.25](#whats-new-in-02525)
- [What's new in 0.25.24](#whats-new-in-02524)
- [What's new in 0.25.23](#whats-new-in-02523)
- [What's new in 0.25.22](#whats-new-in-02522)
- [What's new in 0.25.21](#whats-new-in-02521)
- [What's new in 0.25.20](#whats-new-in-02520)
- [What's new in 0.25.19](#whats-new-in-02519)
- [What's new in 0.25.18](#whats-new-in-02518)
- [What's new in 0.25.17](#whats-new-in-02517)
- [What's new in 0.25.16](#whats-new-in-02516)
- [What's new in 0.25.15](#whats-new-in-02515)
- [What's new in 0.25.14](#whats-new-in-02514)
- [What's new in 0.25.13](#whats-new-in-02513)
- [What's new in 0.25.12](#whats-new-in-02512)
- [What's new in 0.25.11](#whats-new-in-02511)
- [What's new in 0.25.10](#whats-new-in-02510)
- [What's new in 0.25.9](#whats-new-in-0259)
- [What's new in 0.25.8](#whats-new-in-0258)
- [What's new in 0.25.7](#whats-new-in-0257)
- [What's new in 0.25.6](#whats-new-in-0256)
- [What's new in 0.25.5](#whats-new-in-0255)
- [What's new in 0.25.4](#whats-new-in-0254)
- [What's new in 0.25.3](#whats-new-in-0253)
- [What's new in 0.25.2](#whats-new-in-0252)
- [What's new in 0.25.1](#whats-new-in-0251)
- [Start here — Quick Basics](#start-here--quick-basics)
- [Supported radios](#supported-radios)
- [Why "Lyra"?](#why-lyra)
- [System requirements](#system-requirements)
- [Getting started](#getting-started)
- [Multiple radios & switching rigs](#multiple-radios--switching-rigs)
- [The header (top toolbar)](#the-header-top-toolbar)
- [The status bar (bottom — HL2 telemetry)](#the-status-bar-bottom--hl2-telemetry)
  - [Radio not responding / radio lost](#radio-not-responding--radio-lost)
- [Getting around the window](#getting-around-the-window)
- [The panadapter (spectrum display)](#the-panadapter-spectrum-display)
- [Tuning panel](#tuning-panel)
  - [Keyboard (VFO and PTT)](#keyboard-vfo-and-ptt)
  - [Your own keyboard shortcuts](#your-own-keyboard-shortcuts)
  - [SUB — second receiver](#sub--second-receiver)
  - [SPLIT — receive A, transmit B](#split--receive-a-transmit-b)
- [Second receiver (SUB / RX2) — how it works](#second-receiver-sub--rx2--how-it-works)
- [Diversity](#diversity)
- [Filters panel](#filters-panel)
- [Band panel](#band-panel)
  - [Xvtr (transverters)](#xvtr-transverters)
  - [Which Hermes Lite station is mine?](#which-hermes-lite-station-is-mine)
  - [GEN1 / GEN2 / GEN3 — general-coverage slots](#gen1--gen2--gen3--general-coverage-slots)
- [Audio panel](#audio-panel)
- [Setting up audio output](#setting-up-audio-output)
- [Setting up your mic input](#setting-up-your-mic-input)
- [First voice setup (SSB / AM / FM)](#first-voice-setup-ssb--am--fm)
- [Display panel](#display-panel)
- [Meter panel](#meter-panel)
- [TX panel](#tx-panel)
- [Waterfall ID (TX callsign courtesy ID)](#waterfall-id-tx-callsign-courtesy-id)
- [PureSignal](#puresignal)
  - [Amp View](#amp-view)
- [TX DSP rack (EQ + Speech + Combinator + Plating)](#tx-dsp-rack-eq--speech--combinator--plating)
- [Voice keyer & recording](#voice-keyer--recording)
- [Instant replay](#instant-replay)
- [Session recorder (RX audio + snapshots + MP4)](#session-recorder-rx-audio--snapshots--mp4)
  - [Settings → Recording](#settings--recording)
  - [Making an MP4 (the Convert button)](#making-an-mp4-the-convert-button)
  - [Playing a recording](#playing-a-recording)
  - [Is it legal to record?](#is-it-legal-to-record)
- [CW operating (paddle, keyboard, TCI)](#cw-operating-paddle-keyboard-tci)
  - [Reading CW — the RX decoder](#reading-cw--the-rx-decoder)
- [Tuner (manual ATU memory)](#tuner-manual-atu-memory)
- [Frequency calibration (WWV / time station)](#frequency-calibration-wwv--time-station)
- [Profiles (TX/RX chain presets)](#profiles-txrx-chain-presets)
  - [How to create a profile](#how-to-create-a-profile)
  - [What happens at startup](#what-happens-at-startup)
- [Auto-starting apps at launch](#auto-starting-apps-at-launch)
- [Solar / Propagation panel](#solar--propagation-panel)
- [Weather alerts](#weather-alerts)
- [Updates](#updates)
- [Backing up & sharing your settings](#backing-up--sharing-your-settings)
- [Operating with an external amplifier (hot-switch protection)](#operating-with-an-external-amplifier-hot-switch-protection)
  - [SWR protection & TX power limiting](#swr-protection--tx-power-limiting)
- [Settings → Hardware](#settings--hardware)
  - [Operator / Station](#operator--station)
  - [Band plan (Region)](#band-plan-region)
  - [Mouse wheel and USB tuning knob](#mouse-wheel-and-usb-tuning-knob)
  - [Diagnostics (debug log)](#diagnostics-debug-log)
  - [Getting help / reporting a bug](#getting-help--reporting-a-bug)
  - [Radio](#radio)
  - [Transmit (PA enable + safety timeout + hardware PTT)](#transmit-pa-enable--safety-timeout--hardware-ptt)
- [Settings → Filters / BCD](#settings--filters--bcd)
  - [HL2 IO board (HL2IOBoard Pico, I2C 0x1D)](#hl2-io-board-hl2ioboard-pico-i2c-0x1d)
  - [Filter board — OC Control (J16 pins)](#filter-board--oc-control-j16-pins)
  - [Transmit pin action + external-PA gating](#transmit-pin-action--external-pa-gating)
  - [USB-BCD (PC FTDI cable)](#usb-bcd-pc-ftdi-cable--same-as-thetis)
- [Settings → Audio](#settings--audio)
  - [Virtual Audio Cable (VAC1)](#virtual-audio-cable-vac1)
  - [Virtual Audio Cable (VAC2)](#virtual-audio-cable-vac2)
  - [ASIO for VAC (test stage)](#asio-for-vac-test-stage)
- [Settings → DSP (filter type)](#settings--dsp-filter-type)
- [Settings → TX (Mic + ALC + Leveler + TR sequencing + cos² fade)](#settings--tx-mic--alc--leveler-tr-sequencing--cos-fade)
- [Settings → VOX (voice-operated transmit)](#settings--vox-voice-operated-transmit)
- [Settings → PA Gain (per-band power calibration + watts cap)](#settings--pa-gain)
- [QRV board](#qrv-board)
- [Settings → Network (TCI)](#settings--network-tci)
  - [SDRLogger+ Combo link](#sdrlogger-combo-link)
  - [CW keying over TCI](#cw-keying-over-tci)
- [Settings → Remote](#settings--remote)
  - [Lyra to Lyra](#lyra-to-lyra)
  - [The browser desk](#the-browser-desk)
  - [A direct connection](#a-direct-connection)
  - [Who may connect](#who-may-connect)
  - [Password and the voice session](#password-and-the-voice-session)
  - [What Lyra applies today](#what-lyra-applies-today)
- [Settings → CAT / Serial (rig control over COM / TCP)](#settings--cat--serial-rig-control-over-com--tcp)
  - [Digital modes over TCI](#digital-modes-over-tci-ft8--ft4--msk144--q65--etc)
  - [Digital modes over VAC](#digital-modes-over-vac-virtual-audio-cable)
  - [DX-cluster spots](#dx-cluster-spots)
- [Settings → Apps](#settings--apps)
  - [Tested with and recommended](#tested-with-and-recommended)
  - [MIDI controllers](#midi-controllers)
- [Settings → Visuals](#settings--visuals)
  - [Trace color](#trace-color)
  - [Spectrum fill](#spectrum-fill)
  - [Peak markers](#peak-markers)
  - [Noise-floor line](#noise-floor-line)
  - [Trace smoothing](#trace-smoothing)
  - [Peak glow](#peak-glow)
  - [Glass sheen](#glass-sheen)
  - [Tooltips](#tooltips)
  - [Gridline brightness](#gridline-brightness)
  - [Frame rate](#frame-rate)
  - [dB range (floor / ceiling)](#db-range-floor--ceiling)
  - [SUB RX floor / ceiling](#sub-rx-floor--ceiling)
  - [Waterfall dB range (RX and TX)](#waterfall-db-range-rx-and-tx)
  - [SUB layout](#sub-layout)
  - [Watermark](#watermark)
  - [Meteors](#meteors)
  - [Graphics backend](#graphics-backend)
- [Settings → Weather](#settings--weather)
- [Credits and References](#credits-and-references)

---

## Start here — Quick Basics

Brand new to Lyra? This is the five-minute on-ramp — do these in order and
you'll be listening, and talking, fast. Every step is covered in more depth
in the sections that follow.

**Currently supported:** Lyra is a native **Windows** app — Windows 10
(64-bit, v1809+) or Windows 11, a DirectX 11 / OpenGL 3.3 GPU (built-in
graphics are fine), and a **wired Ethernet** link to a **Hermes Lite 2 / 2+**
(Protocol 1) or a **BrickSDR2 on Protocol 2**. (See
[Supported radios](#supported-radios) and
[System requirements](#system-requirements).)

**Brick on Protocol 1:** Discover may still **list** it; **Open is refused.**
Flash **P2** (Brick FPGA help: **Anton (linoobs)** on Discord). Details below.

1. **Wire it up 🔌** — connect the radio to your PC with an **Ethernet cable**
   (wired, not Wi-Fi) and power it on.
2. **Launch & connect 📡** — open Lyra; it lists any radio it finds.
   **Double-click your radio** to open it (or use **Add by IP** for a fixed
   address). *First launch spends a few minutes tuning DSP to your CPU — a
   one-time step; let it finish.*
3. **Start the radio ▶️** — click **▶ Start** in the top header.
4. **Hear a signal 🔊** — click **RX Out** on the Audio panel: pick
   **HL2 audio jack** or **Radio headphones / speaker** (headphones in the radio) or your **PC speakers/headset**, turn
   the **Volume** up, then **click the panadapter/waterfall** to tune and set
   the mode (USB above 10 MHz, LSB below, or AM/FM).
5. **Talk 🎙️** — see [First voice setup (SSB / AM / FM)](#first-voice-setup-ssb--am--fm).

**If something's off:** no radio found → check the **wired** cable + power;
**Open says Protocol 1 ANAN** → that row is a Brick/ANAN still on P1 — flash
P2, then Open the Protocol 2 row (see [Supported radios](#supported-radios));
no audio → check the **RX Out** device and **Volume**; can't transmit → see
[First voice setup](#first-voice-setup-ssb--am--fm).

---

## Supported radios

Lyra **opens** these today:

| Radio | Protocol | Notes |
|---|---|---|
| **Hermes Lite 2 / 2+** | Protocol 1 | Full RX + TX. HL2+ adds the on-board mic / headphone jacks. |
| **BrickSDR2** | **Protocol 2 only** | Full RX + TX, SUB / SPLIT, PureSignal. |
| **Brick3SDR** | **Protocol 2 only** | **Brick3 Beta Testing.** Angelia-class (2 ADC, Alex, 2 ANT, RX2 jack). Pick **Brick3SDR** in **Settings → Hardware**. TX keys like BrickSDR2 (Enable PA + MOX + Drive — no dummy-load arm). First RF into a dummy load. With **SUB** on, a **second panadapter** opens. **RX2 jack isolate on TX** default on. **Diversity** mixes both converters on one frequency (RX2 jack, not ANT2) and turns SUB off. |

A Brick (or classic ANAN) that still answers **Protocol 1** can show in
**Discover**. Lyra **will not Open** that row. Protocol 1 TX in Lyra is the
**Hermes Lite 2** layout (PA, drive, attenuator, C&C, TX I/Q). A Brick on the
old P1 FPGA answers as generic **Hermes**, not HermesLite — connecting it
would send the wrong bytes (no RF, wrong T/R / PA, wrong power, RX wide open
while keyed, or a dirty first burst). We refuse rather than half-drive it.

**What to do:** flash a **Protocol 2 FPGA**, rediscover, Open the **Protocol 2**
row. For Brick flash / image help, ask **Anton (linoobs)** on Discord. Dummy
load on the first TX after a flash.

Classic ANAN that can run P2 should do the same, then pick the **marketed
model** in **Settings → Hardware** (discovery **Hermes** still defaults
to BrickSDR2). Leftover P1 rows stay refused.

| Model | TX posture |
|---|---|
| **ANAN-10 / 10E** (and **HERMES**) | Like **BrickSDR2**: on-air, Enable PA + MOX + Drive, no dummy-load arm. Classic Alex. One ADC — SUB is overlay, not a second pane. |
| **ANAN-100 / 100B** | Like **Brick3SDR** TX (on-air, independent Enable PA). One ADC + classic Alex — SUB overlay, not a second pane. |
| **ANAN-100D / 200D** | Like **Brick3SDR** TX **and** two converters: **SUB** opens a second panadapter. **Diversity** is the same path as Brick3. **RX2 jack isolate on TX** default on. |
| **ANAN-G2 / G2-1K** | Dummy-load **Arm P2 TX** until a tester validates RF. Two ADC. |
| **7000DLE / 8000DLE / Orion MkII / Anvelina-Pro3** | Like **Brick3SDR** TX (on-air, Enable PA + MOX + Drive — no Arm Protocol 2 TX). Pick the marketed model. Anvelina PROIII: filters follow the band. Dummy load on first TX. |

---

## Why "Lyra"?

The openHPSDR naming tradition leans Greek. The radio hardware itself is
**Hermes** (the messenger god). Thetis — the venerable reference PC
client — is named after the sea-nymph mother of Achilles. New projects in
this ecosystem have historically reached into the same mythology for
names that share the family.

**Lyra** continues that tradition:

- **Apollo's lyre** was the instrument that turned invisible vibrations
  in the air into music — which is essentially what an SDR does: it takes
  vibrations in the electromagnetic field, digitizes them, and turns them
  back into something you can hear.
- The **constellation Lyra** contains **Vega** — a star with a long
  history of amateur-radio significance (Vega is the zero point of the
  astronomical magnitude scale, and was the first star ever photographed).
  That's the lyre + Vega you'll find as the faint watermark on the
  panadapter.
- It's short, pronounceable in every language the HPSDR community uses,
  and stays well clear of any existing SDR software or hardware product
  name.

Lyra is built by **Rick Langford (N8SDR)**. This version is a ground-up
native **C++23 / Qt 6** rebuild (Qt Quick + Vulkan/RHI) of the original
Python Lyra — same spirit, no Python and no GIL anywhere. Licensed
**GPL v3 or later**, to align with the wider openHPSDR / WDSP ecosystem.

73 and good DX.

---

## System requirements

Lyra is a native **64-bit Windows** application. Its panadapter and waterfall
render on the GPU, so graphics capability matters more here than in a typical
desktop app — but Lyra runs comfortably on modest hardware, and integrated
graphics are fine.

| Component | Minimum | Recommended | Maxed+ |
|---|---|---|---|
| **Operating system** | Windows 10 64-bit, **v1809 (build 17763)** or newer; or Windows 11. (32-bit not supported.) | Windows 11, or Windows 10 22H2 | Windows 11, current release |
| **CPU (Intel)** | 4th-gen Core (Haswell, ~2013) or newer — e.g. Core i3-4000 series | Core i5 / i7, 10th-gen or newer | Core i7 / i9, 12th-gen or newer |
| **CPU (AMD)** | Any Ryzen, or an AVX-capable FX/A-series | Ryzen 5 / 7, 3000-series or newer | Ryzen 7 / 9, 5000-series or newer |
| **Cores** | Dual-core (quad preferred) | Quad-core+ with AVX2 | High-core-count with AVX2 |
| **Memory** | 4 GB (8 GB comfortable) | 16 GB | 32 GB |
| **Graphics** | DirectX 11 / OpenGL 3.3-capable (integrated OK) | **Vulkan 1.1-capable** | **Vulkan 1.3-capable** dedicated GPU with ample VRAM |
| &nbsp;&nbsp;• NVIDIA | GeForce GT 700-series or newer | GeForce GTX 10-series / RTX or newer | GeForce RTX 30/40-series |
| &nbsp;&nbsp;• AMD | Radeon HD 7000 (GCN) or newer, incl. integrated | Radeon RX 400/500 / Vega / RX 5000–9000 (RDNA) | Radeon RX 6000/7000/9000 (RDNA 2/3/4) |
| &nbsp;&nbsp;• Intel | HD Graphics 4000 (Ivy Bridge) or newer / UHD / Iris | UHD 620 / Iris Xe / Arc | Arc A-series or newer |
| **Storage** | ~300 MB free (SSD recommended) | SSD, ~500 MB free | NVMe Gen4 SSD |
| **Network** | 100 Mbit **wired** Ethernet to the radio | Gigabit Ethernet, ideally a dedicated NIC | Dedicated Gigabit / 2.5 GbE NIC, wired straight to the radio |
| **Display** | 1600 × 900 | 1920 × 1080 | Dual / triple monitor; 1440p or 4K. Use **Windows Display scale** (e.g. 150% on 4K). Do **not** set `QT_SCALE_FACTOR`. |

**About the display minimum — what you get at 1600 × 900.** Lyra's front panel
is a set of dockable panels, and they need real estate, so it's worth being
precise about what the minimum buys you rather than leaving you to find out.

At **1600 × 900** Lyra ships arranged with the panels you need to operate, all
of them fully reachable:

| Panel | What it's for |
|---|---|
| **Panadapter + waterfall** | See the band, click to tune |
| **Tuning** | The VFO, step, mode, SUB / SPLIT, RIT / XIT |
| **Band** | Band switching |
| **Filters** | Sample rate, RX and TX bandwidth |
| **Audio** | LNA, volume, AF gain, mute, and the RX DSP row (NB / NR / ANF / LMS / SQ …) |
| **Meter** | S-meter on receive, power / SWR / ALC on transmit |
| **TX** | Drive, mic gain, ATT, PROT, VOX, Tune, MOX |

The remaining panels are **closed by default at that size** and available any
time from the **View** menu — but each one needs screen space you don't have to
spare at 1600 × 900, so opening them means giving something else up:

| Panel | Roughly needs |
|---|---|
| **Solar / Propagation** | ~780 px of width on its own — it's a wide strip |
| **Display** | Panadapter zoom, frame rate, waterfall rate, peak hold |
| **Profiles** | TX/RX profile picker and Save |

At **1920 × 1080** you can have all of them open at once with room to spare,
which is why that's the Recommended tier.

**Why not 1366 × 768?** It's height, not width, that binds. Below about 900 px
there simply isn't room for a usable panadapter *and* the operating panels
without something being cut off the bottom — so 1366 × 768 doesn't work even
for the minimal set. Lyra will still start on a smaller screen, but the window
won't be able to shrink to fit it.

**About the graphics tiers.** Lyra draws the spectrum and waterfall on the GPU.
It works on any DirectX 11 / OpenGL-class card (the Minimum tier), but the
**Vulkan** path is smoother, uses less CPU, and is vendor-neutral — it runs
equally well on NVIDIA, AMD, and Intel. That's why Recommended and Maxed+ call
for a Vulkan-capable GPU: it's what lets high-FPS waterfalls scale cleanly
across large or multiple monitors.

**What the higher tiers actually buy you.** Lyra runs fine on the Recommended
spec — the extra CPU/GPU headroom in **Maxed+** isn't about *whether* it runs,
it's about running *everything at once* without the machine breaking a sweat:
dual receivers, the full TX speech-processing rack, spots, high-refresh
spectrum and waterfall on a big screen, and comfortable margin for the heavier
DSP features on the roadmap.

**NNR and CPU.** Neural noise reduction adds CPU in the receive audio chain.
**Standard** is the factory default. **Premium** uses more and is comfortable
on the Recommended tier and up. On Minimum, prefer Standard or classic NR if
the machine is already busy (dual receive, a high waterfall rate).

**Two things that matter on any tier:**

- On first launch Lyra tunes its FFT math to your CPU and caches it — a
  one-time step that takes a few minutes (a faster CPU finishes sooner). You
  can rebuild it later from **Settings → Backup & Restore** after a CPU change.
- A **wired** connection to the Hermes Lite is the single biggest factor in
  glitch-free audio. Wi-Fi in the radio path is the most common cause of pops
  and dropouts.

---

## Getting started

### 1. Know your hardware

- **HL2** (plain) — a stock Hermes Lite 2 board. Received audio is
  decoded on the PC and played through whatever output you pick in
  **Settings → Audio**.
- **HL2+** — the HL2 base **plus** the AK4951 audio add-in board (and the
  updated HL2+ gateware). Adds on-board audio routing and a microphone
  input. The HL2's own headphone jack is the default, lowest-latency audio
  path.
- **Filter board, transverter, Pico / IO board, or band-voltage amp** —
  you do **not** pick a “station type” in Settings. Defaults already match
  a basic radio. See
  [Which Hermes Lite station is mine?](#which-hermes-lite-station-is-mine).
- **BrickSDR2** — Protocol **2** only. See [Supported radios](#supported-radios)
  if Discover shows a Protocol 1 Hermes row that will not Open.

### 2. Network

The HL2 is a Layer-2 Ethernet device speaking HPSDR Protocol 1 over UDP
port 1024. It has to be reachable on your local network:

- **Direct Ethernet** PC ↔ HL2 — simplest, no switch needed.
- **Same LAN** through any gigabit switch — also fine.
- **Across routers** — not supported (discovery is broadcast-only).

The first time you run Lyra, allow it through **Windows Firewall** so it
can talk to the radio (inbound UDP 1024 for `lyra.exe`).

### 3. First contact

Connecting to the radio lives in **Settings → Hardware** — open Settings
(**Ctrl+,** or **File → Settings…**), pick the **Hardware** tab, and find
the **Radio** section. Or just use **▶ Start** on the toolbar:

1. Power on the HL2 / HL2+ and make sure it's on the same network.
2. Click **▶ Start** on the toolbar (or **Discover** → **Open** in
   Settings → Hardware → Radio). Lyra also auto-connects to the last radio
   you used, so it may already be running.
3. You should see a live spectrum and hear the band noise floor. **■ Stop**
   disconnects.

### 4. First-launch note (one-time)

The very first time Lyra runs (and after a settings reset **or a DSP-engine
update** such as v0.25.8), it tunes its signal-processing math for your
CPU — a one-time "FFT optimization". A setup window appears with the Lyra
logo, a few tips, and a progress bar; it takes a few minutes once, then
Lyra opens **automatically** and every launch after is fast. **Please let
it finish and don't close it** — the main window opens on its own when
it's done. (You can force a fresh optimization later from **Settings →
Backup & Restore → "Rebuild FFT optimization on next start"**, e.g. after
a CPU change.)

### 5. Tune and listen

- **Tuning panel** — set the **RX1** frequency on the LED readout, and pick
  the **mode** (USB/LSB/CW/…) and **step** right under the VFO; see
  [Tuning panel](#tuning-panel).
- **Filters panel** — sample rate, **RX/TX bandwidth** on the top line,
  and **RX lo / TX lo** directly under them;
  see [Filters panel](#filters-panel).
- **Band panel** — jump between bands.
- **Audio panel** — the **DSP + AUDIO** strip: **Vol / MUTE**, the **AGC**
  cycle, and **Noise Reduction** (NR or **NNR**, plus NR-C).
  Choose the output
  device in **Settings → Audio**.
- **Panadapter** — click/drag/wheel to tune; drag the right edge to set
  the signal-strength scale. See [The panadapter](#the-panadapter-spectrum-display).

### Finding your version

The version is shown in the **title bar** and under **Help → About
Lyra…**. Include it when reporting a problem so it can be matched to the
exact build.

---

## Multiple radios & switching rigs

Lyra can manage more than one radio — a Hermes Lite 2 / 2+ on **Protocol 1**
and a **Protocol-2** radio such as a **BrickSDR2** (P2 FPGA required),
**Brick3SDR** (Angelia / ANAN-100D class — 2 ADC + Alex),
**ANAN G2**, or classic **ANAN-10 / 100 / 200** series on P2 (pick the
marketed model) — and keep
**separate settings for each**. Every saved radio is a **"rig,"** and each
rig remembers its own:

- radio model, filter board, and antenna choice;
- **audio output path and device** — e.g. Hermes out its own headphone jack,
  the Brick out your PC soundcard — set once per rig and remembered (see
  *Setting up audio output*);
- band / frequency / mode memory, frequency calibration, meter and DSP
  settings, and profile bindings.

You still connect to **one radio at a time**; "rigs" are about keeping each
radio's configuration in its own drawer so nothing bleeds between them.
**Start** opens the **active** rig only. If an HL2 and a Brick are both
on the LAN, pick the rig you want first, then Start — don't try to stream
two radios in one Lyra window. (A Start crash when two radios were listed
is fixed in current builds.)

### The Rig menu

The **Rig** menu (in the menu bar at the top of the window) lists your rigs
with the active one checked, plus:

- **Add rig…** — create a rig by name; the MAC address is optional, so you
  can pre-stage a rig before its hardware is on the bench.
- **Rename active rig…**
- **Manage rigs (Settings → Hardware)…** — opens the radio list.

A rig is also created **automatically** the first time you connect to a new
radio.

### Switching rigs

Pick a rig from the **Rig** menu. Because Lyra loads a rig's settings at
**startup**, switching restarts the app so the new rig comes up cleanly:

- **Restart now** — Lyra relaunches on the chosen rig and (if *Auto-start
  radio on launch* is on) connects to it.
- **Later** — the switch takes effect on your next launch.
- **Cancel** — stay on the current rig.

Lyra **won't switch while you're transmitting** — unkey first. Opening a
radio in **Settings → Hardware → Radio** that belongs to a different rig
offers to switch to that rig for you.

> Because each rig keeps its own audio path, you set **Hermes → the radio
> jack** and the **Brick → PC audio** just once each, and Lyra selects the
> right one automatically every time you switch — no re-choosing the output.

---

## The header (top toolbar)

The strip across the top, between the menu bar and the panels:

- **▶ Start / ■ Stop** — connect to the radio and start streaming, or stop
  it. On Start, Lyra connects to your saved radio (or scans and opens the
  first one found). The button is **green when stopped** (a click starts you)
  and **red when running** (a click stops you).
- **Connection status** — **green "Connected to …"** while streaming, **red
  "Disconnected"** when not, and **amber "Connecting…/Scanning…"** during a
  connect attempt.
- **Audio and Tools menus** — the panel buttons, in two drop-downs.
  **Audio ▾** holds TX Speech, TX EQ, TX Combinator, TX Plating, RX EQ and the
  [Audio Scope](#audio-scope).
  **Tools ▾** holds **Tuner** (the manual-ATU
  [tuning memory](#tuner-manual-atu-memory)), **CW**, **CW Dec**, **Voice
  Keyer**, **Freq Cal**, [**SWR Sweep**](#swr-sweep), **Amp View**, **DIV** (two-converter radios only)
  and **QRV** (the floating [QRV board](#qrv-board) roster; publishing stays
  opt-in in Settings → Network). Click a name to open or close its panel.
  - **On the row** — tick this beside a name to give it its own button on the
    row, or untick it to keep it only in the menu. Lyra remembers your
    choice. Everything starts ticked, so untick what you seldom use.
  - A menu lights up and shows a number, such as **Tools (1)**, when that
    many panels are open without a button on the row.
  - Keyboard and MIDI shortcuts work either way.
  - With **Group DSP panels into one window** on (Settings → Visuals), a
    single **DSP Rack** button replaces the Audio menu.
- **Always on the row** — **CTUN** (centre-tune lock), **WF-ID** (arm the
  waterfall callsign ID), **PureSignal**, **Recorder**, **Replay** and
  **Apps** (companion programs and web receivers). A lit button means that
  panel is open, or that switch is on.
- **● TCI** — the TCI-server indicator, just after the connection status.
  Green **● TCI: N** when one or more programs (logger, cluster, etc.) are
  connected, showing the client count; amber **● TCI** when the server is
  enabled but idle. Hidden when TCI is off. See
  [Settings → Network (TCI)](#settings--network-tci).
- **★ Spotted!** — appears just before the clocks when *your own callsign*
  is spotted on the DX cluster (if the toast/badge option is on). See
  [DX-cluster spots](#dx-cluster-spots).
- **⬆ vX.Y.Z** (only when present) — an update is available; click it to
  open the release page. See [Updates](#updates).
- **Clocks** — a **local** clock (amber) and a **UTC / Zulu** clock (cyan,
  ending in *Z*), centered in the header. They read straight off your PC
  clock. **Right-click either clock** to *Check clock drift now…* — Lyra
  asks a network time server how far off your PC clock is and tells you
  (under 1 sec = fine). This matters for the **NCDXF beacons**: their
  rotation is locked to UTC on 10-second slots, so a PC clock that's off by
  a few seconds makes the beacon markers / Follow track the *wrong* station.
  If your clock is off, a **⚠** appears on the UTC clock; use the same
  right-click menu's *Sync time (w32tm /resync)* to fix it (Windows).
- **Weather badges** — ⚡ lightning, 💨 wind, ⚠ severe — appear toward the
  right edge when an alert is active and **flash** on the most serious
  tier. Hidden when all-clear. See [Weather alerts](#weather-alerts).

---

## The status bar (bottom — HL2 telemetry)

The thin strip across the bottom of the main window. While a stream
is connected, it shows live **HL2 telemetry** read from the EP6
status rotation:

```
HL2:  T 24.7°C    V 12.3 V    PA 0.00 A
```

- **T** — board temperature in °C, sampled every ~400 ms.
- **V** — HL2 supply voltage in volts (a normal HL2 / HL2+ reads
  **12.3 – 13.0 V**; well below ~11 V suggests the supply is sagging
  under load).
- **PA** — combined PA drain current in amps. The key telemetry
  during transmit:
  - **≈ 0 A** at rest (PA bias disabled, gateware idle).
  - **~0.2 A** at idle bias (PA Enable ON, MOX keyed, Drive = 0 %).
  - **~1.8 A** at full output on a bare HL2+ on the dummy load.
  - **Goes BOLD RED at ≥ 50 mA** — visual confirmation that the
    gateware is producing RF. If you see red and your wattmeter
    reads zero, something in the chain (relay, BPF, antenna) is
    eating the RF.

`n/a` in any field means the gateware hasn't delivered that slot
yet (briefly at startup) or the telemetry decode is mid-rotation.
A persistent `n/a` is a stream / gateware issue worth investigating.

> The PA-current readout is the **single most useful TX bench
> instrument** Lyra exposes. It's the gateware's own measurement,
> independent of any external watt-meter, and tells you whether
> the PA is actually biased + drawing current the way it should
> be for the drive you commanded.

### Radio not responding / radio lost

The connection status on the status bar watches the radio for the whole
session, on Protocol 1 and Protocol 2 radios alike. A connected radio
sends packets constantly, so silence means it has gone away — powered
off, network cable pulled, switch or router down.

- **Amber — *Radio not responding (N s)…*** after **15 s** with nothing
  from the radio. Nothing is closed yet; if the radio comes back, the
  status returns to normal on its own.
- **Red — *Radio lost — press Start to reconnect*** at the **Radio lost
  after** limit (Settings → Hardware, 20–60 s, default **30 s**). Lyra
  closes the session, so any transmission is dropped and the external
  TR line releases. CAT clients see the radio as off (`PS0;`) and an
  attached Lyra-to-Lyra desk is told.

Fix the cause, then press **▶ Start** to reconnect. The red status stays
until you do, so you can see it happened even if you were away.

A busy or slow network can give a false amber now and then; if it ever
reaches **lost** when the radio was fine, raise **Radio lost after**.

---

## Getting around the window

Lyra's window is built from **dockable panels** — like a workbench you
arrange to taste. Lyra opens **full screen (maximized)** by default — the
way it's meant to be run — in a curated default layout (panadapter on top,
control panels in a row beneath).

- **Move a panel — drag it by its title bar.** As you drag, a **cyan
  highlight** previews where it will land:
  - against an **edge** of the window → docks along that edge;
  - over the **left/right/top/bottom third of another panel** → splits
    that panel and shares the space;
  - over the **centre of another panel** → stacks as a **tab** behind it;
  - **out on its own** (away from any panel) → floats as a free window.
  Drop when the highlight shows the spot you want. Double-click a title
  bar to toggle floating.
- **Resize panels:** drag the **separators** between them — they're the
  thin bars that brighten **cyan** when you hover. Drag the divider
  between the **panadapter and waterfall** the same way; the waterfall
  stays clean even squashed into a thin strip, and its position is
  remembered with your layout.
- **Show / hide panels:** the **View** menu lists every panel; tick or
  untick to show or hide it.
- **Lock the layout:** **View → Lock panels** (or **Ctrl+L**) freezes
  everything — panels can't be moved, floated, closed, **or resized** —
  so you can't disturb your arrangement by accident during operating.
  The move cursor disappears on locked title bars as a reminder.

**Undo a bad drag.** Dropped a panel somewhere you didn't mean to?
**View → Layouts → Undo layout change** puts it back where it came from.
It remembers the last few arrangements, so you can step back a couple of
times — and it now **survives a restart**, so a layout you wrecked just
before closing is still recoverable the next morning. (It only tracks
panel *moves* — it won't re-open a panel you closed; use the **View**
menu for that.)

**Named layouts.** **View → Layouts** gives you **four save-able slots**
plus the built-in **Lyra default** — five arrangements you can recall in
one click:

- **Save to a slot** — snapshots the current arrangement (panels *and*
  the spectrum/waterfall divider) into that slot; name it whatever you
  like.
- **Recall a slot** — snaps the window back to that arrangement.
- **Lyra default** — returns to the built-in factory arrangement. (Use
  this if a layout ever gets scrambled.) That choice **survives a
  restart** until you move a panel; closing used to photograph a bad
  Qt snapshot and come back corrupted (laptop / GitHub #20).

Recalling a layout restores only your main panels — it won't pop open the
TX/RX DSP-rack or CW tool windows you reach from the header chips.

**The factory arrangement** is the set of panels you need to operate a
radio, and it is built to fit the minimum supported display (1600 × 900):
the panadapter and waterfall across the top, then **Tuning · Meter ·
Filters** side by side, with **Audio**, **Band** and **TX** below. The
optional panels — Solar/Propagation, Display, Profiles and the tool
windows — start closed, because at the minimum size there is nowhere for
them to go. On a bigger screen open whatever you like from the **View**
menu; see [System requirements](#system-requirements) for what fits at
what size.

**Your layout is remembered per monitor setup.** Lyra keeps a separate
arrangement for each combination of screens you use it on, so plugging
into a projector, undocking a laptop, or running it on a small second
machine **cannot overwrite the layout you built on your main display** —
each comes back the way you left it. Window size and the
spectrum/waterfall divider are remembered the same way, and survive a
lock + restart. To move a layout to another PC or keep a backup, see
[Backing up & sharing your settings](#backing-up--sharing-your-settings).

**Share a layout with someone.** **Settings → Backup & Restore → Share a
layout** has **Export layout…** / **Import layout…** buttons that save just
your panel arrangement to a small **`.lyralayout`** file. Post that file
(and a screenshot) on Discord or email it, and the other person imports it
in one click — their panels rearrange to match. Only the *arrangement*
travels: no settings, no radio address, and no window size, so a shared
layout drops cleanly onto any screen. (Importing applies it live; use
**Save current layout to** a slot afterward if you want to keep it.)

**Opening Settings:** **File → Settings…**, or press **Ctrl+,**. The
dialog shell opens at once; each tab is built the first time you visit
it, so the first open no longer stalls the radio for a couple of seconds.

---

## The panadapter (spectrum display)

The panadapter is the live picture of the radio spectrum — signals show
up as peaks rising out of the noise floor. Lyra draws it with a glassy,
glowing look that takes advantage of your graphics card.

**Tuning on the panadapter:**

A **TUNE A** / **TUNE B** tag follows the cursor so you always know which
VFO a click or wheel step will move. **TUNE A** is orange and means
RX1 / VFO A. **TUNE B** is lime-green and means VFO B (SPLIT) or the
second receiver while **SUB** is on and that VFO is focused.

- **Click** anywhere to tune the **focused** VFO there (RX1 unless
  **TUNE B** is showing). Where it lands depends on the **Exact / 100 Hz**
  setting and the **Panafall step** on the [Display panel](#display-panel):
  in **Exact** the click snaps to the Panafall-step grid (1 Hz = truly
  exact), in **100 Hz** it rounds to the nearest 100 Hz.
- **Click + drag** left/right to pan across the band.
- **Mouse wheel** steps the frequency by the **Panafall step** (set on the
  Display panel). With **Snap wheel tuning to the Step grid** on (**Settings →
  Hardware → Mouse wheel**), the first notch lands on that grid —
  `14.228.200` at 500 Hz goes to `14.228.500` or `14.228.000`, not
  `14.228.700`. **Ctrl + wheel** zooms instead.
- **Middle-click** — while SPLIT or SUB is on: from **TUNE A**, parks VFO B
  (or SUB) on the click and focuses it (**TUNE B**); from **TUNE B**,
  returns focus to VFO A. Left/right/wheel stay for tuning, notches, and
  zoom.
- A small **frequency readout** follows your cursor (toggle in
  Settings → Visuals).
- These gestures work on the **waterfall** below, too — **click** it to tune,
  **wheel** to step, **Ctrl + wheel** to zoom. It shares the spectrum's
  frequencies, so a click lands at the same spot either way.

**Second receiver on the same pane (HL2 / BrickSDR2, SUB on).** The live
spectrum trace is always **RX1's** IQ. RX2 is drawn on top of that
picture:

- **Green passband box** and **green carrier line** — where RX2 is
  listening (same idea as RX1's cyan box / orange carrier). Drag a green
  edge to change **RX2 BW**.
- If that green box sits **inside** the current span, you see both
  receivers at once (same-band dual watch).
- If RX2 is **off this span** (another band, or far up/down the same
  band), a chip appears mid-height at the edge it would be toward:
  **◀ RX2** on the left, or **RX2 ▶** on the right. Green border, green
  label. **Click it** to swap VFOs so the panadapter (RX1) lands on that
  parked frequency; the second receiver keeps the band you just left.
  Click again (or hop bands) to go back. Tooltip shows the parked MHz.

**Second spectrum (two-converter radios, SUB on).** Brick3SDR,
ANAN-100D / 200D, and other **two-ADC** models open a **SUB pane**
(default **below** the main panadapter) with its own waterfall,
band-plan markers, and click-tune. **Click** on that pane: **SUB**
tunes **RX2**; **SUB + SPLIT** moves **VFO B** only. Trace colour
and palette follow Settings → Visuals; **floor / ceiling** are the
SUB pair (see [SUB RX floor / ceiling](#sub-rx-floor--ceiling)).
Hide SUB and the extra pane closes.

Full colour map and a worked example: [Second receiver (SUB / RX2)](#second-receiver-sub--rx2--how-it-works).

**SPLIT TX marker.** With SPLIT on, the **TX (VFO B)** frequency is a solid
**lime** line — **red while transmitting**. If VFO B is off-span, **◀ TX** /
**TX ▶** appear the same way (lime idle, red keyed) so you still see the
pile-up offset. Those TX chips are **not** the RX2 chips.

**The RX filter passband** is shown as a translucent box over the tuned
signal. **Drag either edge** of the box to widen or narrow the receive
bandwidth — the **RX BW** readout in the Filters panel updates to
match (and is remembered per mode). The orange center line marks your
tuned carrier (offset into the passband on CW, where the tone sits).

**The dB scale (signal-strength scale) down each side.** The numbers on
the left and right edges show signal strength in dB. Adjust by **dragging
on the right-hand edge**:

| Where you drag (right edge) | What it does |
|---|---|
| **Top third** | Raises / lowers the **ceiling** (top of the scale) |
| **Bottom third** | Raises / lowers the **floor** (bottom of the scale) |
| **Middle third** | **Pans** the whole scale up or down together |

Dragging **up** always raises that edge. (Exact numbers live in
**Settings → Visuals → dB range**.)

**The frequency scale** runs along the bottom in MHz, centered on your
receive frequency. **Zoom** in/out from the [Display panel](#display-panel).

**Overlays you can turn on:** [peak markers](#peak-markers) (held signal
peaks) and a [noise-floor line](#noise-floor-line) — both configured in
Settings → Visuals, with quick controls on the Display panel; the
[EiBi shortwave schedule](#shortwave-broadcasters-eibi); and
[DX-cluster spots](#dx-cluster-spots) (from TCI, SpotHole or a DX-cluster
node).

---

## Tuning panel

Sets the **RX1 receive frequency** on a big amber **LED-style readout**
(megahertz · kilohertz · hertz), the way old Lyra showed it.

- **Click a digit** to select it (a cyan underline marks it). **Roll the
  mouse wheel on that digit** to tune **that place** (not the Tuning
  **Step**). **Wheel on the LED but not on a digit** uses that VFO's
  **Step** (VFO A and VFO B each have their own). With the LED focused,
  the **arrow keys** also step the underlined place (Left / Right pick
  the digit, Up / Down change it).
- **Arrow keys anywhere else** (not typing, not in a dialog): **Left /
  Right = 1 kHz**, **Up / Down = 10 Hz** on the focused receiver.
- **Double-click** the display to type an exact frequency.
The frequency, **Step**, and **Mode** form one bordered **VFO cluster**.
The border is **green while receiving** and turns **red on transmit**
(MOX/TUN); an amber **RX/TX tag** in the top-left corner marks the role
(it flips RX→TX on key). The Lyra logo sits centred to its right, with
**VFO B** to the right of that (it appears when **SPLIT** or **SUB** is
on). Each VFO has a small **TX pip**: **gray** = this VFO would not
transmit if you keyed now; **click the gray pip** to assign transmit to
that VFO (enters or leaves SPLIT). The pip on the TX VFO turns **red**
while you are on the air.

**SUB and SPLIT are independent** — both can be on, one, or neither. They
are not a three-way cycle. FM **RPT** still replaces the SPLIT button in
FM (repeaters); leave RPT alone if you are not on FM.

- **Step** — under each VFO, the click/wheel tune step: **1 Hz / 10 Hz /
  100 Hz / 500 Hz / 1 kHz / 5 kHz / 6.25 kHz / 8.33 kHz / 10 kHz /
  12.5 kHz** (default **1 kHz**). The last step is remembered **per
  mode** (FM vs USB vs …) and separately for RX2. **6.25 / 8.33 / 12.5 kHz**
  are land-mobile and airband channel spacings.
- **Snap wheel tuning to the Step grid** — **Settings → Hardware → Mouse wheel**,
  default **off**. When on, the **first** wheel notch lands **on the
  grid**, in the direction you rolled, then further notches step.
  Example, Tuning **Step = 500 Hz**, dial `14.228.200`:
  - wheel **up** → `14.228.500`
  - wheel **down** → `14.228.000`
  Off (today's habit) **adds** the step from wherever you are →
  `14.228.700`.
  - **VFO LED, not on a digit** uses that VFO's Tuning **Step** (Snap
    applies here). **Wheel on a digit** still moves that place only.
  - **USB encoder** uses the Tuning **Step**.
  - **Panadapter wheel** uses the Display **Panafall** step (that is
    already the pan wheel's step).
  - Panadapter **click** still uses **Exact / 100 Hz** on the Display
    panel. SPLIT is radio state, not this checkbox.
- **Mode** — under the VFO: **LSB, USB, CWL, CWU, DSB, AM, FM, DIGU,
  DIGL**. (Mode lives with the VFO it applies to — moved here from the
  old Mode + Filter panel.) **PureSignal** only runs in phone/AM-class
  modes; **DIGU / DIGL / DRM / CWL / CWU / FM** force it off — see
  [Modes that force PureSignal off](#modes-that-force-puresignal-off).
- **CW Pitch** — on the centred row beneath the VFO, only in CW modes
  (CWU/CWL): your preferred sidetone / beat-note pitch, **200–1500 Hz**.
  The receive filter centers on this pitch and the tuned-carrier marker
  offsets to match, so a signal you zero-beat lands at your chosen tone.

### Keyboard (VFO and PTT)

When you are **not** typing in a box, **not** in Settings, and **not**
on a dropdown, the **arrow keys** move the **focused VFO** (the LED you
last clicked — RX2 when SUB is on and that receiver has focus):

| Keys | Step |
|---|---|
| **Left / Right** | **1 kHz** |
| **Up / Down** | **10 Hz** |

Hold a key for auto-repeat. Click a digit on the **frequency LED** first
if you want the old place-step instead (Left / Right pick the digit, Up /
Down change that place).

**Space** is momentary PTT (same as holding MOX) when that toggle is on
in **Settings → Hardware → Transmit**. It does not fire while a text
field, dialog, or combo has focus.

A separate **USB tuning knob** is optional — see
[Mouse wheel and USB tuning knob](#mouse-wheel-and-usb-tuning-knob).

### Your own keyboard shortcuts

**Settings → Keyboard** lets you give any key a job: bands, modes, volume,
NR, filters, tuning, Replay, the panels on the top row and more. It is the
same list of functions as for a MIDI controller. Shortcut pads that send
keyboard keys work too; **F13 to F24** are a good choice for a pad because
nothing else uses them.

1. Click in the **Key** box and press the key, on its own or with Ctrl, Alt
   or Shift.
2. Choose **What it does**. Some functions need a setting (for example
   *40m* for **Go to band**), a direction (up or down), or a level to set.
3. Click **Add as new**.

Good to know:

- Lyra has to be the window in front.
- While you type in a text box, only F-keys work as shortcuts. Nothing runs
  while a dialog such as Settings is in front.
- If the key already does something in Lyra, your shortcut replaces it. The
  page tells you.
- **Transmit while held (PTT)** stops when you let go, and also when you
  switch to another program. MOX, Tune and the 2-tone test switch on and
  off. Closing Lyra ends anything a shortcut turned on.
- Space stays transmit while Space PTT is on, so it cannot be used here
  until you turn that off.

### SUB — second receiver

**SUB** is a **second receiver** on DDC1 — Hermes Lite 2 / 2+ (Protocol
1), BrickSDR2, Brick3SDR, and Protocol-2 ANAN. **One-converter** radios
(HL2, BrickSDR2, ANAN-10 / 10E / 100 / 100B) draw RX2 on the **main**
panadapter. **Two-converter** radios (Brick3SDR, ANAN-100D / 200D)
open a **second pane** when SUB is on. How the colours, **◀ RX2** /
**RX2 ▶**, audio, and band chips fit together is in
[Second receiver (SUB / RX2)](#second-receiver-sub--rx2--how-it-works).

- **SUB** (button **green** when on) — turns RX2 on. Off keeps DDC1
  mirroring RX1. On: RX2 has its own frequency, mode, and last-band
  memory. Stereo: **RX1 left, RX2 right** (Audio **Bal**). **Vol2** /
  **MUTE2** ride RX2 without changing RX1 **Vol** / **MUTE**.
- **Click the VFO B cluster** (or **Ctrl+2**) to focus RX2 — the
  panadapter tag reads lime **TUNE B**. **Ctrl+1** or click VFO A
  returns orange **TUNE A**. Band-chip **click** stays VFO A unless
  **TUNE B** is already focused — use **Shift+click** / **right-click**
  to hop SUB without stealing focus.
- SUB can run **with or without** SPLIT. With both on: two receivers,
  transmit still on VFO B.

### SPLIT — receive A, transmit B

**SPLIT** — receive on **VFO A**, transmit on **VFO B** (typically the same
band, a pile-up offset). The action row beneath the VFOs has:

- **SPLIT** — toggles split on/off. Transmit moves to **VFO B**; VFO A
  keeps receiving. On key, VFO B's border + tag go **red** while VFO A
  stays **green**. VFO B transmits in the **same mode** as VFO A.
- **Right-click SPLIT** — per-mode pile-up **shift**: up/down **1 / 5 /
  10 kHz**, plus **Last used** for that mode. Sets VFO B relative to VFO A
  and remembers the offset per mode.
- **1→2 / 2→1 / ⇄** — copy VFO A → B, copy B → A, or swap them. With SUB
  on this copies full RX2 state; with SUB off it is frequency (VFO B
  shadow).

**In FM**, **Dev / Emph / RPT / Offset / CTCSS / 1750** stay on the **same
action row** as SPLIT / SUB / Mem (fields are compact so a second row is
not needed):

- **Dev** — FM deviation (same control as Settings → TX → FM). Changing it
  auto-sizes the RX bandwidth to the matching FM channel width
  (±2.5 kHz → 12 kHz, ±5 kHz → 16 kHz).
- **Emph** — FM pre-emphasis, **Comm** (6 dB/oct voice) / **Off** (flat,
  for data). Same control as Settings → TX → FM; leave it on Comm for voice.
- **RPT** — the FM split toggle. Turn it on, then pick **Offset** direction
  (**−** / **+**) and the shift in **one** field (type kHz / MHz, or pick
  100 kHz / 500 kHz / 600 kHz / 1 MHz / 5 MHz / **7.6 MHz**).
  **70 cm** IARU Region 1 repeaters are typically **−7600 kHz**. Band
  defaults when you first arm RPT: 10 m 100 kHz, 2 m 600 kHz, 6 m 1 MHz,
  70 cm 7.6 MHz (all shift down). VFO B = VFO A ± offset, split armed.
  As you tune VFO A, VFO B **tracks** the offset (duplex) — **within the
  band**. Since **0.25.35**, when VFO A crosses into a different band
  (an HF band button, another Xvtr chip, a broadcast / CB band) while
  RPT is armed, RPT and SPLIT turn **off**, VFO B is set to the new VFO
  A, the status bar shows **RPT off — left ‹band›** and the log records
  `TX: RPT off — RX1 left ‹band› on a band change`. A 2 m repeater
  offset therefore never reaches HF as a stale VFO B / out-of-band TX
  frequency on the IO board or amplifier (that is how Thetis and
  deskHPSDR behave too). This applies only to the **RPT**-armed split
  (RPT button or a repeater memory). **Operator SPLIT** — the SPLIT
  button, a CAT / TCI client or the desk — is **not** dropped on a band
  change: it persists with VFO B where you left it, as before. One-time
  upgrade note: a split left armed by an RPT session on a build before
  0.25.35 loads as operator split; click **SPLIT** (or **RPT**) off once.
  **CTCSS** is a
  lit button → enable it and pick **UL** (TX encode) and **DL** (RX recipe).
  Either combo may be **—** (no tone). Hold FM
  **MOX / PTT**, then tap **1750**: a 1750 Hz tone is mixed into TX audio
  for the duration set in **Settings → Hardware → Band plan** (default
  **2 s**; the chip lights for that window). Memory Burst=1750 stores
  the recipe. Shown by default only for **IARU Region 1**; Region 2/3 hide
  it (CTCSS is the usual access). Toggle visibility under **Settings →
  Hardware → Band plan → Show 1750 Hz tone burst**.

On the panadapter (centred on your RX, VFO A) the **RX** carrier is a
solid orange line at centre and the **TX (VFO B)** freq is a solid
**lime** line — **red while transmitting** — so you can see exactly where
you'll transmit before you key. (Split is the same mechanism FM repeater
offsets use; PureSignal tracks VFO B automatically.)

To jump between bands, use the **Band panel**; to change the filter
width, the **Filters panel**.

**RIT / XIT — incremental tuning.** Two lit toggle buttons on the action
row, each revealing a small **± offset** spin (±9.99 kHz, 10 Hz steps)
when engaged:

- **RIT** (Receiver Incremental Tuning) shifts **only the receiver** by
  the offset — chase a station that's drifted or zero-beat a CW signal
  without moving your VFO. The panadapter re-centres on where you're
  actually listening, and a pale-blue **DIAL** marker shows where your
  VFO still reads. Your transmit frequency is unaffected.
- **XIT** (Transmitter Incremental Tuning) shifts **only the transmit**
  frequency by the offset — RX stays put. In simplex a lime TX marker
  (red on key) shows where you'll transmit. PureSignal tracks the
  shifted TX automatically.

Both persist across sessions. The **± arrows** step 1 Hz, the **wheel**
steps 10 Hz (Shift = 100 Hz), and the **0** button clears the offset (or
just toggle off). Tip: RIT/XIT are session-style fine offsets — for a fixed
transmit split (a repeater, or working a DX pile-up up/down), use
**SPLIT** (or the FM **RPT** button) instead.

### Zero-beat markers — dead-tune a carrier

A tiny Kenwood-style **± needle** that appears under the frequency readout
and shows how far the strongest carrier in the passband sits from where
you're dialed — so you can **dead-tune ("zero-beat")** onto a CW, AM, SAM,
or FM signal **by eye** instead of by ear.

- **Turn it on** in **Settings → Visuals → Show zero-beat markers** (off by
  default). It then shows **only** in the carrier modes where it makes
  sense — **CWU, CWL, AM, SAM, FM** — and stays hidden in SSB / digital.
- **Read it** — the needle rides left/right of a centre detent over a
  **±500 Hz** span, with the offset printed beside it. Tune until the needle
  centres and the readout snaps to a green **● 0 Hz** — you're zero-beat.
  The colour cues how close you are: **amber** (far) → **cyan** (within
  ~45 Hz) → **green lock** (within 8 Hz). A grey **—** means no carrier is
  strong enough to trust yet (it briefly holds the last lock through CW
  keying gaps, then greys out).
- It sits in the gap just above the SPLIT button, so switching into a CW
  mode with it enabled never grows the Tuning panel nor nudges the
  frequency readout — the layout stays put.

**Also handy for the CW decoder.** In CW the needle reads the carrier's
offset from your **CW Pitch**, so centring it lands the beat note exactly
on the pitch the [RX CW decoder](#reading-cw--the-rx-decoder) listens at.
The decoder has **no AFC**, so a needle-centred signal is the quickest way
to put a station right on frequency for clean copy.

### CTUN — centre-tune lock

The **CTUN** chip (on the top row) freezes the
panadapter / waterfall on its current
centre so you can tune the VFO **within** the displayed span without the
waterfall scrolling. Click it (it lights **green**) and the band stays put
while the dial marker slides to where you're listening — ideal for watching a
fixed slice of spectrum (a pile-up, a net, an FT8 window) and clicking
signals across it. Tune past the edge of the span and it re-centres on the
new dial automatically. Click again to release and return to normal
scroll-tuning. RX1; works in any receive mode. When you **transmit** with
CTUN engaged, your transmit signal shows on the VFO marker where you're
tuned — not the frozen display centre.

---

## Second receiver (SUB / RX2) — how it works

**SUB** opens the second DDC (DDC1). **SPLIT** is separate — that only
moves **transmit** to VFO B. You can run SUB, SPLIT, both, or neither.

**One converter** (HL2, BrickSDR2, ANAN-10 / 10E / 100 / 100B): one ADC
and one analog filter. Same-band SUB is full strength. **Cross-band
SUB** is allowed on the wire, but with an N2ADR / filter board the
relays follow **RX1** — RX2 on the other ham band will be **much
weaker**. The status log notes that once when the two amateur bands
differ. RX2 is the **green overlay** on the main panadapter.

**Two converters** (Brick3SDR, ANAN-100D / 200D, G2): RX1 and RX2 sit
on **separate ADCs**. **SUB** opens a **second panadapter** (own
waterfall, band-plan, click-tune). MAP **RX2** is that converter's
antenna jack, **not** the PureSignal coupler. **Diversity** is a
different mode: both converters on the **same** frequency. Turning it
on turns SUB off. See [Diversity](#diversity).

RX2 has its own frequency, mode, last-band memory, passband, and audio
ear. Click-tune on the SUB pane: **SUB** → RX2; **SUB + SPLIT** →
**VFO B** only.

### What you see (colour coding)

Use this map on the air. **Green = second receiver.** Lime on the
spectrum is **SPLIT TX**, not RX2.

| Colour | Where | Meaning |
|---|---|---|
| **Orange** | Carrier line, **TUNE A** tag | RX1 / VFO A — click and wheel tune this |
| **Cyan / blue** | Translucent passband box | RX1 filter (drag edges = RX BW) |
| **Green** (button, passband box, carrier line) | **SUB**, RX2 overlay | Second receiver is on and listening here |
| **Lime TUNE B** | Panadapter cursor tag | Focus is on VFO B / RX2 — a click moves **that** VFO |
| **Red glow** | Ham / BC / 11m **band chip** | RX1 is on that band |
| **Green glow** | Band chip (with SUB on) | RX2 is parked on that band (can be the same chip as red if both VFOs share a band) |
| **Green VFO border** | Tuning cluster | That VFO is receiving |
| **Red VFO border / TX pip** | Tuning cluster | On the air (transmit VFO) |
| **Gray TX pip** | Next to a VFO | This VFO would **not** transmit if you keyed; click it to assign TX (SPLIT) |
| **Lime TX line** | Spectrum | SPLIT VFO B (idle). Turns **red** while keyed |
| **◀ TX** / **TX ▶** | Spectrum edge | SPLIT TX is off this span (lime / red). Not the RX2 chips |

RX1 and RX2 on the **same** span: cyan box + green box together. Different
bands: only RX1's slice is the waterfall; RX2 is the green overlay if it
fits, otherwise the edge chips below.

### ◀ RX2 and RX2 ▶

When **SUB** is on and RX2's passband is **not** in the current span, a
chip sits halfway up the **left** or **right** edge:

- **◀ RX2** — RX2 is lower in frequency than this picture (left of the
  span).
- **RX2 ▶** — RX2 is higher (right of the span), including "on another
  ham band."

Green border, light-green label. Hover shows the parked frequency in MHz.

**Click the chip** to **swap** so the panadapter (RX1) shows that parked
spot. RX2 keeps the frequency you just left. Mode and RX bandwidth swap
with the VFOs. Focus returns to **TUNE A**. Click the matching chip again
(now pointing at the other band) to swap back. This is the same swap as
**⇄** on the Tuning row, aimed at "show me the other receiver on this
pane."

The waterfall does **not** magically display two bands at once — one IQ
slice at a time. The chips exist so you never lose the second VFO when it
walks off the picture.

### Typical operating

1. Light **SUB** (green). Hear RX1 in the **left** ear / left of **Bal**,
   RX2 in the **right**. Ride **Vol2** / **MUTE2** if one side is loud.
2. **Shift+click** or **right-click** a band chip to park SUB there
   without moving VFO A (chip goes **green**; RX1's chip stays **red**).
3. Watch **TUNE A** (orange) vs **TUNE B** (lime) before you click the
   panadapter. **Middle-click** from TUNE A parks SUB on the click and
   focuses B; middle-click from TUNE B returns focus to A.
4. Filters **RX BW** becomes **RX2 BW** while TUNE B / SUB is focused;
   drag the **green** passband edges the same way as the cyan box.
5. Filters, NR, and the main S-meter stay the **focused** receiver's
   story unless a control is labelled Vol2 / MUTE2 / RX2.

DSP+Audio **NR / AGC / notches** follow the **focused** RX (the one
**TUNE A / TUNE B** names). GEN / TIME / Mem do not hop SUB.

---

## Diversity

**Diversity** mixes the two converters on **one** frequency so a
fading signal can be filled in from a second antenna. It is not a
second VFO. **SUB** is the second VFO. They do not run together:
pressing **ON** turns **SUB** off.

HL2 and BrickSDR2 have one converter. The **DIV** chip stays hidden
on those radios. It shows on **Brick3SDR**, **ANAN-100D / 200D**,
**ANAN-7000DLE / 8000DLE** and **Anvelina-Pro3**. Confirmed on Brick3SDR;
nobody has reported on the others yet.

### Where it is

The **DIV** chip is on the top row, and in **Tools ▾**. It only opens and closes the dock. The dock remembers
its size and place the next time you open it.

**ON** inside the dock arms the mix. Opening the dock does not.
While the mix is armed the button reads **ON** and lights green.

### The second antenna

Put the second antenna on the jack marked **RX2**, not ANT2, and not the
PureSignal coupler. That jack feeds the second converter directly, so there
is nothing to select for it. On an ANAN, **Ext1**, **Ext2** and **XVTR** are
extra inputs for the main receiver, not the second one.

Leave the RX input on **TRX**, so the main receiver stays on its ANT jack.
On a Brick3SDR the RX input also offers **RX2** (Ext1 in the MAP). That puts
the main receiver on the second antenna by itself, which is a quick way to
hear what that antenna hears. While DIV is on it makes no difference: DIV
always mixes the ANT jack with the RX2 jack.

### Gain and phase

The polar dot and the **Gain** / **Phase** steppers are the same two
numbers.

- **Gain** is **−27 to +27 dB** (0.05 dB steps). Distance from the
  centre of the disc.
- **Phase** is **−180 to +180 degrees** (0.1° steps). The angle of
  the dot.

Each **band** keeps the last pair you used. Change bands and the
dot moves back to that band's pair. A band you have never set starts
at **0 dB / 0°**. The **ON / OFF** switch is global — it does not
change when you change bands.

### Auto: let Lyra find the gain and phase

Auto looks for noise
that **both** antennas hear and sets gain and phase so it cancels. It keeps
following if the noise changes.

1. Press **ON**, then **AUTO**. The steppers grey out, and the dot shows
   what Auto is using.
2. Pick what it listens to:
   - **Wideband**: the noise around your frequency, outside your filter.
     Good for a noise that covers the band. Start here.
   - **Passband**: what is inside your filter. Press **Acquire** while the
     station you want is **quiet**. If you press it while the station is
     talking, Auto learns to cancel the station.
   - **Passband Auto**: the same, but a voice-trained network tells the
     station from the noise, so there is nothing to press.
3. Read the line underneath. **Nulling, -14 dB in your filter** means your
   filter got 14 dB quieter. That counts the station too, so go by how well
   you hear the station, not by the number alone. **No common noise** means
   the antennas share nothing to cancel, and you hear the main antenna only.
   The dot then sits grey in the centre.

**Hold** freezes the numbers it has. **Copy to manual** puts them in Gain
and Phase for this band and switches Auto off, so you can trim by hand.
Changing band or antenna makes Auto start over.

Auto cancels noise that comes from one direction, such as a neighbour's
power supply. It cannot cancel noise that comes from everywhere at once, and
a station in the same direction as the noise gets weaker too. The second
antenna has to hear the noise well.

### While you transmit

The mix drops for the whole key, including Tune, MOX, footswitch,
two-tone, and while PureSignal is live. The steppers grey out. It
comes back when you unkey. **RX2 jack isolate on TX** (default on)
still grounds that jack for the key, which is what you want: the
second antenna is not left connected while RF is up.

---

## Filters panel

Sets the sample rate, how wide the RX/TX filters are, and where each
sideband opens at the low end. Bandwidths are the **top** line. The
low-edge spins sit in the **same columns underneath**, so the dock stays
short. (The **mode** picker moved to the Tuning panel, under the VFO.)

- **Rate** — the IQ sample rate / panadapter span: **96 k / 192 k /
  384 k**. Higher shows more spectrum at once (wider waterfall) for a bit
  more CPU/network.
- **RX BW** — the receive filter bandwidth. The list is **per-mode**
  (sensible presets for SSB, CW, AM, FM, digital, with SSB running up to
  10 kHz and AM up to 12 kHz for ESSB-style wide audio), and Lyra
  remembers the width you last used for each mode. If you **drag a
  passband edge** on the panadapter to a width that isn't a preset, the
  combo shows it as **"(custom)"** at the top of the list so the readout
  always matches what you're actually hearing; pick a preset to snap back.
  With **SUB** focused (**TUNE B**), this control reads **RX2 BW** and
  drives the **green** passband; RX1's width stays on the cyan box.
- **🔗 (Lock)** — links RX and TX **bandwidths and low edges** so a
  change on either side mirrors the other for the current mode. Click
  to toggle. Toggling it ON pulls the RX bandwidth **and** the RX low
  into TX. With the lock OFF, RX and TX widths and lows are
  independent. (Disabled in **FM** — there's no separate TX width or
  low to lock to; see TX BW below.)
- **TX BW** — the transmit filter bandwidth. Per-mode just like RX BW.
  For **SSB / digital** it's the high edge: the TX passband runs from
  **TX lo** up to this high edge — e.g. TX lo = 50 Hz and TX BW = 4 kHz
  gives a 50–4000 Hz single sideband, even if RX lo stays at 150 Hz.
  For the **double-sideband modes (AM, DSB, SAM)** the value is the
  **total occupied width**: the TX filter is symmetric around the
  carrier at **±(TX BW / 2)**, so AM at TX BW = 6 kHz transmits ±3 kHz
  = 6 kHz total and lands exactly inside the on-screen filter markers
  (matching RX). Sign-codes correctly per mode (USB positive, LSB
  negative-and-swapped, double-sideband symmetric) inside the WDSP TXA
  chain. In **FM** the TX BW is **not editable** — it shows the
  auto-derived occupied width `2 × (deviation + 3 kHz)` (e.g. **"16 k
  (auto)"** at ±5 kHz), which updates live as you change the FM
  Deviation. The RX BW presets in FM are FM channel widths (8 / 10 /
  12 / 16 kHz) and follow the deviation too (see the FM section).
- **RX lo** — under **RX BW**. Receive low cutoff, **0–500 Hz**, step
  10 Hz, default **100 Hz**. SSB and digital only. Dragging the RX
  passband's low edge on the panadapter writes this same value.
- **TX lo** — under **TX BW**. Transmit low cutoff, same range. Greyed
  out in **FM**. With the lock on it follows RX lo. With the lock off
  it stays where you set it. The same two spins live on
  **Settings → Audio**.

SSB and digital filters open at those lows. CW filters are centered on
your **CW Pitch**. AM/DSB/FM are symmetric around the carrier (the low
spins don't apply to those modes). An older profile that stored one
shared low loads that number on **both** sides until you pull them
apart.

---

## Band panel

Quick band switching, in four rows:

- **Ham** — the HF amateur bands (**160m … 10m**, plus **6 m** on
  Protocol 2). On a **Hermes Lite 2 / 2+** (Protocol 1) the stock **6 m**
  chip is hidden — the radio has no native 6 m; put 6 m on an **Xvtr**
  slot. **BrickSDR2 / ANAN** on Protocol 2 keep the Ham **6 m** button.
  Click a chip and Lyra returns the **focused** receiver to a stored
  frequency on that band
  (the band's default the first time). Each chip keeps **three**
  frequencies. A small **1**, **2**, or **3** in the corner is the slot
  you are on. The first click, arriving from another band, lands on the
  slot you last used and does **not** skip ahead. Click that **same**
  chip again and it steps to the next slot. An empty slot starts as a
  copy of the frequency you just left, so the first extra click changes
  the digit without jumping the dial; tune from there and that slot
  keeps what you set. The digit and the three frequencies survive a
  restart. **Shift+click** and **right-click** still open SUB and do
  not use this cycle. The Solar heat-map chips tune **VFO A** to the
  current slot and do not cycle it either. The click tunes **VFO A /
  RX1** unless the panadapter already shows **TUNE B** (SPLIT VFO B, or
  SUB focused). VFO B shares RX1's three slots for that band.
  **Colour:** RX1's band chip has a **red** glow; SUB's
  band (when SUB is on) has a **green** glow. Same band on both VFOs →
  one chip can carry both stories (red + green treatment). Full map:
  [Second receiver](#second-receiver-sub--rx2--how-it-works).
  An optional **11m** button (the **Citizens Band**, 26.965–27.405 MHz AM)
  appears at the end of this row, right after the last Ham chip, when you enable it in
  **Settings → Hardware → Band panel**. When you're tuned on it, the
  panadapter marks all **40 CB channels** (Ch1…Ch40) across the top —
  **click a channel marker to jump to it**. Click-tune **mode follows
  Settings → Hardware → Band plan → Region** (same picker as the ham
  overlay), not a fixed US map: **US / IARU Region 2** uses **AM** on
  1–35, **USB** on 36–40 except **Ch38 LSB** (27.385 calling);
  **IARU Region 1** uses **USB** on 36–40; **IARU Region 3** uses
  **LSB** on 36–40; **None** stays **AM** on every channel. Same click
  on the **SUB** pan tunes RX2.
- **BC** — the shortwave **broadcast** meter bands (**120m … 13m**, all
  AM). Like the Ham bands, BC and the 11m band **remember their last
  frequency and mode** and return to it when you click them (band default
  the first time). The active band lights the same way.
- **Gen** — the GEN1/2/3 general-coverage slots (below).
- **Xvtr** — eight transverter chips (defaults **2m / 70cm / 23cm**; the
  other five start disabled and empty until you right-click and set them
  up). One row of eight on an HL2; they wrap 2 × 4 when the ANT / RX
  chips share the row. Click a chip to tune RX1 to that slot’s last RF.
  Full detail:
  [Xvtr (transverters)](#xvtr-transverters). On Protocol 1 the same row
  has **RF1** / **Alt** (HL2 RX jack). Most stations leave **RF1**. See
  [Which Hermes Lite station is mine?](#which-hermes-lite-station-is-mine).
- **Ant** — Protocol 2 radios with an Alex-style front-end (ANAN-100D
  class, Brick3SDR, G2 / Saturn — **not** Hermes-class BrickSDR and
  **not** HL2). ANT chips pick the **shared TX/RX jack** (Brick3SDR:
  **1 / 2** only; 7000 / 8000 / G2: **1 / 2 / 3**). RX chips pick the
  receive input: **TRX** (the selected ANT jack) plus any extra RX-only
  jacks the box actually has. Brick3SDR rear **RX2** is that extra jack
  (Alex Ext1). **MAP** opens a per-band grid of the same ANT + RX
  choices (DeskHPSDR-style all-bands assignment). Remembered **per
  band**. Same live ANT/RX as Settings → Hardware. The row stays hidden
  when the radio has no antenna ladder. Not on the TX dock — that strip
  is already full.

  **Diversity** is the phase/gain mix of both converters on one
  frequency. It is not SUB, not MAP, and not the Settings ADC combo.
  The second antenna goes on the jack marked **RX2**; leave the RX
  choice above on **TRX**. See
  [Diversity](#diversity). Brick2 and HL2 have one ADC and do not
  show the DIV chip.

**SUB hops (HL2 / BrickSDR2).** **Shift+click** or **right-click** a Ham / BC /
11m chip to park **SUB** on that band (turns SUB on if it was off, keeps
VFO A focused). SUB remembers **its own three frequencies and mode** per
band — independent of RX1. A second Shift+click or right-click on the
band SUB is already on steps SUB's next slot. A SUB hop does **not** apply RX1's band
memory (LNA, TX drive, panadapter range). **GEN / TIME / Mem** stay
RX1-only (not SUB hops). **Xvtr** Shift+click is a SUB hop; right-click
opens the slot editor.

### Xvtr (transverters)

Use the **Xvtr** row when an external transverter sits in front of the
radio. Lyra shows **RF** on the VFO LED, panadapter, TCI, and memories.
The radio NCO still runs at **IF** = RF − LO − error (Hz).

**VFO LED.** Ten digits, **MMMM.kkk.hhh**, so 144 MHz / 432 MHz /
1296 MHz fit. The old eight-digit ceiling (**55.999.999 Hz**) was the
display cap, not the slot editor. ~2.147 GHz is the signed-int ceiling
(13 cm / 2.3 GHz is above that).

**Slot editor (right-click a chip).** On/off, name, **RF** low/high
(MHz), LO (MHz), error (Hz), Disable PA, RX-only. Disable PA defaults
**on** so the Hermes Lite onboard PA stays off with a transverter in
circuit. Clicking a chip (or QSYing into its RF range) also recalls that
slot’s last **mode**, **LNA** (Hermes Lite PGA) or **ATT** (Protocol 2 pad),
and whether **Auto** was on. Auto-LNA is **per HF band and per Xvtr chip**,
not one switch for the whole radio. Xvtr chips default Auto **off**, so a
20 m Auto-on hop onto **2m** keeps the stored 2 m LNA instead of walking
it. Turn Auto on on 2 m if you want it there. First visit to a slot keeps
the live mode until you change it; LNA stays live until you move the slider. PA-gain and USB-BCD follow **displayed RF**. The N2ADR / OC
table has **named Xvtr rows**: each chip has its
own J16 RX/TX ticks. They start **empty (pins off)**. The N2ADR preset
does **not** fill them. Copy the 10 m ticks onto a chip if the HL2 LPF
must stay on the IF; leave them empty so an HF amp on J16 does not
follow 10 m while a Mini is selected. USB-BCD still keys on RF.
Analog BYTE0–4 / J4 is unchanged.

**HL2 + transverter with a 30 dB pad** (for example UR3LMZ TR2020 Mini and
an automatic TX/RX switch). The split RX/TX ports are **on that box**, not
an extra HL2 antenna. Right-click the **2m** (or matching) chip: uncheck
**Disable radio PA**, set **Error** about **−200…−300 Hz** (re-trim if the
LO drifts). Turn **Enable PA** on in Settings when you want the HL2 PA into
the pad. **Auto** on the DSP+Audio strip is Auto-LNA (lit = on). It is
remembered **per band / per Xvtr chip**. HF bands default on; Xvtr chips
default off. Click Auto off for a fixed LNA, then use the LNA slider.
Each chip remembers its last LNA **and** last mode. IF on the HL2
antenna SMA → leave **RF1**. IF on IO-board **Alt RX** → click **Alt**
on that chip ([station types](#which-hermes-lite-station-is-mine)).

**HL2 RX jack.** Protocol 1 shows **RF1** and **Alt** on this row.
Default is **RF1** (the PA / N2ADR antenna SMA). Click **Alt** only if
that transverter’s IF is plugged into the IO-board **Alt RX** jack.
Pick once per chip; it is remembered. Not Protocol 2 Alex. Which chips
to touch for your hardware:
[Which Hermes Lite station is mine?](#which-hermes-lite-station-is-mine).

**IF window.** The HL2 ADC/NCO is HF (~DC–30.72 MHz). Example: RF
144–146 MHz with LO 116 MHz → IF 28–30 MHz (inside). RF **148** MHz at
the same LO → IF **32** MHz (outside that window). Tighten RF high or
raise LO so IF stays in the radio’s native range.

**Region.** **Settings → Hardware** band-plan region (US / IARU R1 /
IARU R3 / none) does **not** rewrite Xvtr slots. Factory defaults are US-style
(2 m 144–148). IARU R1 2 m is often 144–146 — type that in the editor.

**SUB.** **Shift+click** an Xvtr chip parks **SUB** on that slot.

**Out-of-band TX banner.** The HF amateur table does not include VHF/UHF,
so Lyra does **not** flash “transmitting out of band” merely because you
are on an enabled Xvtr slot. It still warns if your occupied bandwidth
walks past that slot’s **RF low / RF high**.

### Which Hermes Lite station is mine?

Lyra does **not** have a Thetis-style “I2C board” checkbox that you must
set before the radio works. Protocol 1 defaults are a **basic Hermes Lite
2 / 2+**: main antenna SMA (**RF1**), N2ADR OC if you leave that box on,
band voltage for a GPA100-class amp already going out on J4. You only
click something extra if your **coax** uses a second RX jack.

Find **RF1** / **Alt** on the Band dock, Xvtr row (Protocol 1 only). Find
N2ADR and band volts in **Settings → Filters / BCD**. Band **?** → Help
guide opens this Band chapter.

| What you have | What to click in Lyra |
|---|---|
| **Basic HL2 or HL2+.** One antenna SMA. PureSignal or not. No Pico, no IO board, no transverter. | Nothing extra. Leave **RF1**. **Enable N2ADR / IO board** on if you have the filter board, off if you do not. PureSignal is its own panel; this jack choice does not move the PS tap. |
| **N2ADR (and maybe PS) plus a basic transverter** on the antenna jack — IF in/out of **HF** on the transverter, that box does T/R (6 m Mini with VHF / TRX / HF / PTT). No Pico / IO board. | **Xvtr** chip for the LO (so the VFO shows 50 MHz while the radio sits on 10 m IF). Leave **RF1**. Do **not** click **Alt**. Disable PA in the slot editor unless you intentionally drive the pad with the HL2 PA. |
| **N2ADR + Pico + IO board**, transverter IF on the rear **Alt RX** SMA, HF antenna still on **RF1** (Volker-style Mini). | HF bands: leave **RF1**. On the **2 m** (or matching) Xvtr chip, click **Alt** once. That chip remembers it. Hopping HF ↔ VHF then switches the IO-board mux the same way Thetis does. |
| **Band voltage / BCD to an amp or antenna switch** (GPA100 on J4 pin 8, USB-BCD cable, or J3 Band Volts). Pico analog, with or without a transverter. | Nothing on **RF1** / **Alt** unless you also have station 3. Analog TX-Hz on J4 is sent on Protocol 1 whenever the IO board is detected (Settings → Filters / BCD → IO board shows **Detected**) — it is **not** the N2ADR checkbox and **not** the Alt chip. A Pico without the PCA9536 ID chip needs **Force IO board present**. **Do not** tick **HL2 Band Volts on J3** for J4 / GPA100. USB-BCD is a separate picker on the same Settings tab. |

**Do not click Alt** if you have only one SMA. It does nothing useful without an IO board, and with an IO board it listens to an empty jack.

Protocol 2 (Brick / ANAN) hides **RF1** / **Alt**. Use **Ant** / **RX** / **MAP** on the same row.

More pin detail: [Settings → Filters / BCD](#settings--filters--bcd).

### GEN1 / GEN2 / GEN3 — general-coverage slots

**GEN1 / GEN2 / GEN3** (to the right of the band buttons) are
**general-coverage slots** for listening outside the ham bands —
shortwave, MW, time stations, utility. Each works like a band button but
for any frequency: click it to jump to that slot's last freq + mode, and
while it's the active slot (highlighted) **tuning around updates it**, so
it always remembers where you left off. Defaults are WWV 10 MHz, WWV
15 MHz, and 1 MHz (MW), all AM. **Right-click** a GEN button to reset it
to its default. Clicking an amateur band button leaves general-coverage.

**RF1 / Alt and LNA per GEN slot** (since 0.25.35). Each GEN slot also
remembers its own **RF1 / Alt** (Protocol 1, HL2 IO board RX jack),
**LNA** and **Auto-LNA**, the same way the Xvtr chips do. Click **Alt**
while GEN1 is active and GEN1 comes back on Alt next time, even after a
hop through 20 m on RF1 and a restart; GEN2 keeps its own choice. The
per-band memory cannot do this for you because general-coverage
frequencies sit outside its ham / broadcast / CB tables — before 0.25.35
a GEN slot simply kept whatever the previous band left, which is what
GitHub #24 reported. Defaults: **RF1**; LNA / Auto are only remembered
once you touch them while that slot is active (an untouched slot leaves
the live LNA alone). **Right-click → reset** clears them along with the
frequency and mode. TX drive is not stored per GEN slot.

**TIME — HF time stations.** Between GEN3 and Mem, the **TIME** button
hops through the world's shortwave time-and-frequency stations — handy for
checking propagation or setting your clock by ear:

- **Left-click TIME** to tune the next station/frequency. It cycles through
  the whole list — WWV (2.5/5/10/15/20/25 MHz), WWVH, CHU, BPM, RWM, and
  others — advancing one step each click, and picks up where you left off
  next time. The mode is set for you (AM, or **USB for CHU**).
- **Right-click TIME** for the full list grouped by station — pick any
  station and frequency directly, or **Reset cycle to first entry**.
- The stations are ordered to put the most useful ones first based on your
  callsign (a US operator leads with WWV, etc. — set your callsign in
  **Settings → Hardware**).

**Mem — frequency memory bank.** At the end of the GEN row, the **Mem**
button holds up to **20 saved frequencies**, each remembering its name,
frequency, mode, and (optionally) RX filter bandwidth. Optionally put
the same chip on the **Tuning** dock: **Settings → Bands → Band panel →
Show memory recall on the Tuning panel**.

- **Left-click Mem** to open the recall list — pick a preset and Lyra
  tunes straight to it (mode first, then frequency). Works on both the
  Tuning dock and Band → Mem, including after the radio has been idle.
- **Right-click Mem** to **Save current frequency** (the VFO is stored with
  an auto-name like "14.074 USB") or open **Manage presets…**.
- Full editing lives in **Settings → Bands → Memory**: **click a cell**
  to type (or **Edit cell** / F2). There is no Save button — leave the
  cell or press Enter to keep the change. You can rename, retype the
  frequency/mode/bandwidth, add notes, delete, clear all, and
  **import/export CSV** (columns: Name, Freq_Hz, Mode, RX_BW_Hz,
  Notes, Offset_Hz, CTCSS_Hz, CTCSS_DL_Hz, Burst_Hz) to back up or share
  your list. Older 7-column CSVs still import.
- **Repeaters:** set **Offset** (TX shift in kHz — e.g. −100 for 10 m,
  −1000 = −1 MHz for 6 m, **−7600** for 70 cm IARU R1), **UL** (TX CTCSS Hz), optional **DL** (RX
  tone if different from UL), and **Burst** (`1750` for a 1750 Hz burst
  recipe). Store the **output** frequency in Freq, Mode = FM. Recall
  tunes the output, **arms SPLIT** to the input, and sets UL. **DL**
  appears on Tuning whenever CTCSS is on (pick **—** if unused; RX decode is
  stored, not yet squelched). Blank Offset/UL/DL = simplex (recall clears split +
  tone). "Store current" captures offset, UL, DL, and Burst. The **Mem**
  recall list and the Settings table both **scroll** when you have more
  than a handful of presets.

Pick the **mode** under the VFO (Tuning panel) and the **filter width**
in the **Filters** panel.

**Per-band memory.** Lyra remembers each band's settings independently and
restores them when you move to that band: the **three stored
frequencies** (the band-chip stack; the current slot is the one a click
from another band recalls), the **demod mode**, the **panadapter dB min/max**
(reference-level range), and the **waterfall dB min/max**. Set 40m to LSB with a tight waterfall range and 20m to a wider
one, and each comes back the way you left it as you hop between them — no
need to re-adjust every time. (Auto-scale on/off is global; RX filter
bandwidth is remembered per *mode*, as before.) Memory is saved live as you
adjust, and persists across sessions.

---

## Audio panel

The **DSP + AUDIO** panel — what you hear and how it's cleaned up. It's
laid out in old Lyra's three-row arrangement:

**Row 1 — Levels**
- **Vol** — RX1 output volume, shown in dB beside the slider (−∞ when
  fully down). The mouse wheel nudges it in fine steps.
- **MUTE** — silences or restores RX1 without disturbing the Vol slider;
  the button reads **MUTED** while engaged. (Lyra starts **unmuted**.)
  **MUTE only cuts the speaker / HL2-jack path.** VAC Output and **MON TX**
  can still play. If VAC Output is the same speakers (or a loop back into
  the mic), unmute sounds like an echo or a second copy. Point VAC at a
  dedicated cable (or turn it off), and turn **MON TX** off, so only one
  path hits the speakers.
- **Vol2 / MUTE2** — same pair for **RX2** when SUB is on (HL2 / BrickSDR2).
  MUTE2 does not change Vol2.
- **LNA** — RF input gain on the HL2's AD9866 PGA (−12…+31 dB; slider or
  mouse-wheel). Higher = more sensitivity; back off on strong bands to
  avoid ADC overload. The S-meter compensates for it automatically, so
  changing LNA doesn't shift the signal reading.
- **ATT** (Protocol 2) — ADC step pad 0…31 dB on ANAN / Brick / G2 class.
  Higher = more pad (less ADC gain). Remembered per band. This is **not**
  Auto-LNA: Hermes Lite 2 uses a PGA; Protocol 2 uses the LTC pad. The
  S-meter **adds** ATT (loss) so walking the pad does not move the
  reported signal — the previous Auto attempt subtracted LNA on P2 and
  that is what broke the meter.
- **AF** — audio makeup gain (0…+40 dB), applied **before** Vol. Use it to
  set a comfortable working level for your headphones/speakers once, then
  ride **Vol** on top of it for moment-to-moment changes. The value shows
  in dB beside the slider.
- **Bal** — stereo balance. With SUB off, pans RX1 left/right. With SUB
  on, it pans **RX1 vs RX2** (left vs right); centre = both equal and
  snaps to dead-centre so it's easy to recentre.
- **MON TX · Monitor** — *hear yourself transmit.* With **MON TX** on, while
  you're keyed up Lyra plays your own TX audio in place of the auto-muted
  receiver. The **Monitor** slider rides its level (dB beside it).
  **Settings → Audio → TX monitor hears** picks what you listen to:
  - **Transmitted audio (short delay)** — the default. The finished audio
    Lyra sends to the radio: DSP rack, mic gain, leveler, TX filter and ALC.
    You hear yourself about a tenth of a second late. It cannot show what
    happens after that, in the radio, amplifier or antenna; for that, use a
    second receiver.
  - **Quick: mic with TX filter (no delay)** — the DSP rack, then your mic
    gain and a copy of your TX filter's width, so you hear 2K and 10K sound
    different. It leaves out the Leveler and ALC. If you process your voice
    in external gear, or your ALC only moves on peaks, it sounds close to
    what goes out. It only feeds the monitor and changes nothing on the air.
  - **Mic after the DSP rack (no delay)** — Speech → EQ → Combinator →
    Plating only, without mic gain or TX filter.

  Transmitted audio works on SSB and digital modes. AM, FM and CW use the
  mic, and TUN and two-tone are not played. MON TX does nothing on receive.
  Start with **Monitor** low: the transmitted audio is louder than the mic.
  **Mon Out** picks where it plays:
  **Same as receive audio** (the default), the radio's own headphone jack, or
  any PC device. It moves only the monitor, never your receive audio, and the
  button turns orange when it is set to its own output. When enabled, a **VAC**
  PC device and your **TCI** clients get the monitor too.
- **Auto / Step · RX Out** — on Hermes Lite 2, **Auto** is Auto-LNA (PGA),
  remembered per amateur band and per Xvtr chip (lit = on). HF defaults
  on; a transverter chip defaults off so 20 m Auto does not follow you
  onto 2 m and overwrite that chip’s LNA. Manual: click Auto off, then
  the LNA slider or mouse-wheel (−12…+48 dB). The S-meter compensates,
  so moving LNA should not jump the S-reading (extremes can differ a
  little). On Protocol 2 the same slot is **Step** (Auto Step 0–31):
  confirmed ADC clip → ATT **+3 dB** (cap 31); when the band clears, ATT
  **−1 dB** toward 0, frozen while transmitting. Turning it off leaves
  the pad where it settled. Hold / Undo knobs in **Settings → Hardware**
  are shared. **RX Out** is a live output-device quick switch: click it for a
  pop-up list of the radio's own jack (**HL2 audio jack**, or **Radio
  headphones / speaker** on Protocol 2) + your **PC output devices** (the
  current one marked), and pick one to move all receive audio there live. The
  monitor moves with it unless **Mon Out** is set. The full audio setup (host API, exclusive mode, VAC) still lives in
  **[Settings → Audio](#settings--audio)**.

**Row 2 — DSP toggles + AGC**
- A row of effect buttons **NB · BIN · NR · ANF · LMS · SQ · APF · NF**.
  **NR** (Noise Reduction), **ANF** (Auto Notch — nulls carriers/
  heterodynes automatically), **LMS** (Line Enhancer — lifts CW/tones out
  of the noise), **NF** (manual Notch Filter), **SQ** (all-mode squelch),
  **NB** (Noise Blanker), **APF** (Audio Peak Filter), and **BIN**
  (Binaural) are all live. NR and LMS are *complementary* — NR subtracts
  broadband noise, LMS predicts the periodic signal, so both can run
  together on weak CW.
- **BIN — binaural pseudo-stereo:** widens the soundstage on **headphones**
  by sending the signal to one ear and a 90°-phase-shifted copy to the
  other, so weak CW/SSB seems to lift out of the noise and voices gain a
  sense of space. A **depth** slider appears in the bottom row while BIN
  is on (0 = mono → 100 = full); loudness stays constant as you sweep it.
  (Headphones only — on speakers the effect collapses.)
- **APF — CW peaking:** a narrow peak parked on your CW pitch that lifts
  a CW tone out of the surrounding hiss. It engages only in **CWU/CWL**
  (no effect in SSB/AM/FM) and re-centres automatically when you change
  the CW pitch. A **gain** slider appears in the bottom row while APF is
  on — pick how hard it lifts (3–18 dB in 3 dB steps; default 12). Stacks
  well with LMS for weak-signal CW.
- **NB — noise blanker:** suppresses *impulse* noise (ignition, power-line
  arcing, lightning crashes) by gating it out of the raw IQ before demod.
  A **strength** slider appears in the bottom row while NB is on — higher
  = more aggressive blanking; back it off if it starts chewing CW/SSB
  transients. (For a steady carrier-type interferer use a manual notch or
  ANF instead — NB is for clicks/pops, not tones.)
- **SQ — all-mode squelch:** mutes the audio between transmissions and
  unmutes when a signal opens it. It routes automatically by mode — a
  voice-presence detector (SSQL) on SSB/CW/DIG, the FM noise squelch on
  FM, and the carrier squelch on AM/SAM/DSB. A **threshold** slider
  appears in the bottom row while SQ is on: higher = tighter (only
  stronger signals open it); the usual sweet spot is ~10–30.
- **NF — manual notches** (right-click the panadapter to use):
  - **Right-click empty spectrum** drops a notch at that frequency
    (200 Hz wide) and turns NF on.
  - **Drag** a red band to slide it onto the offending carrier.
  - **Mouse-wheel** over a band: down = wider, up = narrower.
  - **Right-click** a band to remove it.

  Each notch **visibly cuts the spectrum trace and the waterfall** in
  that region — the trace drops to the noise floor and the waterfall
  shows a dark stripe across the notch width, so you can see exactly
  what's being removed instead of guessing. The notches are deep and
  sharp by design — Lyra uses WDSP's NBP filter in a deep
  rectangular-window, 2048-tap configuration, so a carrier drops into the
  noise rather than just dipping. The **NF** button toggles all notches
  at once without losing their positions; the count shows beside the
  button. ANF (the auto-notch) likewise runs deep adaptive settings — a
  marked step up from the softer notching in the Python build.
- **AGC** — click anywhere on the AGC cell (it highlights on hover) to
  cycle **Off → Fast → Med → Slow**. Med is the everyday default; Fast for
  fast-changing signals, Slow for steady ones, Off for fixed gain (digital
  modes / measurement). The three modes are genuinely distinct — Fast
  recovers in ~50 ms with no hang, Med in ~250 ms, Slow holds ~1 s then
  decays over ~500 ms (industry-standard time constants). The cell shows the AGC
  **threshold** and the **live gain action** (dB) beside the mode.
  **AGC gain slider** (beside the AGC cell, −20 to 120 dB): the most gain
  AGC may use. Left = less hiss between signals, right = weak signals come
  up louder. It is greyed out while AGC is Off.
  **Auto:** right-click the AGC cell and press **Auto**. Lyra then follows
  the band noise and sets the gain for you; the cell and the slider's number
  turn orange. If there is too much hiss in your headphones, drag the slider
  a little left; if weak signals are too quiet, a little right. Auto stays
  on and remembers it (it is the **off** number in the right-click box,
  higher = less gain, and it starts at 25). Turn Auto off and the gain you
  set by hand comes back. After a band change Auto waits a second for the
  noise reading to settle before it raises the gain.
  **AGC for each band and mode:** right-click the AGC cell and tick
  **Remember for each band and mode** (also in **Settings → DSP**). Each
  band then keeps its own AGC speed, gain, Auto and Auto offset for SSB,
  CW, digital, AM, SAM, DSB and FM, so 40 m CW can stay on Fast while 40 m
  SSB stays on Slow. Set AGC the way you like it on each one, once. The
  first time you visit a band and mode, it keeps the AGC you had. While
  this is on, TX profiles don't change AGC. RX2 uses the same AGC as RX1.
  It pauses while Remote is connected. It starts off, and turning it off
  gives you one AGC setting everywhere again.

**Row 3 — Noise Reduction character**

Use **either** classic **NR** (EMNR) **or** **NNR** (neural). They are
exclusive. **NR-C** (captured profile) is independent of both.

- **NNR** — WDSP 2.2 neural denoiser. Default **off**. While on, Row 3
  shows **Model** and **Mask** instead of Mode / AEPF / NPE:
  - **Standard** (default) vs **Premium**. Premium is the heavier model
    and uses more CPU. Standard is the start; switch to Premium when
    you want to hear the stronger model (a mask around **−40** is the
    amount to try while listening). On a Minimum-tier PC, stay on
    Standard — or classic NR — if the machine is already busy.
  - **CW modes** — in **CWU / CWL**, Lyra automatically uses the
    CW-trained version of the model you picked (Standard or Premium),
    on RX1 and RX2 separately, and switches back to the voice model
    when you leave CW. Nothing to set.
  - **Mask** −10 dB (least suppression) … **−50 dB** (most). Default
    **−40**. More negative = more noise cut (and more chance of watery
    artifacts). This is the main NNR amount control.
  NNR adds a small extra delay (~50 ms class). Hover the NR / NNR
  controls for the same cheat sheet.
- **NR Mode (1–4)** — only while classic **NR** is on (NNR off). Picks the
  WDSP EMNR gain function: **1** Wiener + speech-presence, **2** plain
  Wiener (edgier), **3** MMSE-LSA (the smoothest, default), **4**
  trained-adaptive (most aggressive). Turn **NR** on in Row 2, then sweep
  modes to find the best sound for the band.
- **AEPF** — anti-musical-noise smoother (classic NR only). On (default)
  engages *both* of WDSP's cleanup stages — artifact elimination **and**
  the post-filter that stock WDSP leaves off by default — so the "musical
  twinkle" is knocked down hard while MMSE-LSA (Mode 3) keeps the voice
  natural rather than robotic. Turn it off to hear raw EMNR on
  already-quiet bands. If you still want the most natural voice, stay on
  **Mode 3** (Mode 4 trades smoothness for aggression and brings musical
  noise back).
- **NPE** — classic NR only. How the denoiser tracks the noise floor:
  **OSMS** (smooth, best for steady atmospheric hiss) or **MCRA**
  (faster-tracking, better for changing/intermittent QRM).
- **LMS strength** — appears in this row only while **LMS** is on: 0 is
  subtle, 50 is the WDSP-class default, 100 is full prediction (more taps,
  harder pull). Most useful digging weak CW out of band hiss.

Classic NR Mode + AEPF + NPE stay operator knobs when NNR is off. All of
the above persist across restarts.

### Captured noise profile (NR-C) — Lyra's signature noise reduction

This is the one that's genuinely different. Instead of a generic denoiser,
NR-C learns **your** band's actual noise spectrum and subtracts it — in the
IQ domain, *before* WDSP's chain — so it's mode-independent and doesn't fight
the AGC. Used well it drops the noise floor several dB and the signal pretty
much sits where it was.

**The workflow (left to right on Row 3):**

1. Tune to a **quiet, signal-free** spot on the band you're working — NR-C
   subtracts whatever it captures, so don't capture on top of a signal.
2. Pick a **capture length** (3 / 5 / 10 s) next to the **📷 Cap** button.
3. Press **📷 Cap**. The button shows a percentage while it averages the
   noise; press it again to cancel.
4. Press **Save**, give the profile a name (e.g. `40m-night`, `20m-ESSB`) in
   the box that pops up. It's now in the picker.
5. Flip **NR-C** on. The captured noise is subtracted from RX audio. The
   panadapter stays on the uncleaned IQ so strong stations keep a sharp
   rectangular shape (the reducer STFT would otherwise slope 70–90 kHz
   around a loud signal). You hear the floor drop; the display does not
   follow the mask.
6. Fine-tune with the **⚙** button (appears next to NR-C while it's on):
   - **Strength** (1–5×) — how hard to subtract. Higher = more cut.
   - **Floor** (−3 to −30 dB, default −24) — the deepest any bin is allowed
     to drop before WDSP AGC. More negative = more audible hiss cut. −12
     is too gentle once the panadapter no longer follows the mask.
   - **Smoothing** (0–95%) — steadies the gain so it doesn't "twinkle."
     Raise it if deeper Strength/Floor starts to sound watery.

**FFT size** (2048 / 4096 / 8192) sets the resolution — 8192 resolves wide
ESSB noise finest (a touch more latency), 2048 is lowest latency. Changing it
clears the current profile (a profile is tied to the size it was captured at).

**Profiles are files you own.** Each saved profile is a small `.lnp` file in
`%LOCALAPPDATA%\N8SDR\Lyra-cpp\profiles\` — browsable, backup-able, and
shareable between rigs (drop a friend's `.lnp` in there and it shows up in
your picker). Profiles are tagged with their capture rate + FFT size and
won't load against a mismatched rate (you'll get a recapture hint).

**Manage them in Settings → Noise:** the full list with rate/size/date, plus
**Rename**, multi-select **Delete**, and **Open folder**.

**Auto-load on startup (Settings → Noise).** Pick a saved profile to load
automatically each launch, so NR-C comes up ready instead of an empty field.
If you left NR-C **on** last session it re-enables too — unless the chosen
profile no longer matches your sample rate, in which case it stays off with a
recapture hint. **CTUN** is remembered the same way (it comes back on if it was
on). Set the picker to **None**, or turn the toggles off before closing, for a
clean start.

Notes: NR-C adds about one FFT window of RX latency (≈21 ms at 4096) *only
while it's on*; off, the path is unchanged. The panadapter does not take
that delay — it stays on the uncleaned IQ so the trace stays rectangular.
It's independent of the WDSP **NR** denoiser — you can run either, both, or
neither.

---

## Setting up audio output

*RX listening — the HL2 jack vs a PC device, plus feeding digital apps.*

Lyra can send received audio out two ways — pick the one that matches how
your station is wired:

- **HL2 audio jack** — the headphone/speaker jack **on the Hermes Lite 2**
  itself (its onboard codec, the AK4951 on HL2+). *Recommended for most
  operators.*
- **PC sound device** — your computer's speakers, headset, or USB audio
  interface (or a virtual cable to another program).

You can switch any time; Lyra remembers your choice **per rig** — each
radio keeps its own output path and device, so a Hermes set to its jack and
a Brick set to your PC soundcard each come back correctly when you switch
between them (see *Multiple radios & switching rigs*).

**Which one:**

- Headphones/speakers straight into the HL2 → **HL2 audio jack**.
- Listen on the PC's speakers / a USB headset → **PC sound device**.
- Feed RX audio to WSJT-X / FLDigi / a recorder → **PC sound device via
  VAC**, or **TCI** if the app speaks it (see *Digital modes* below).

**ASIO for VAC (test stage, v0.25.41).** Qt speaker **RX Out** is still
ordinary Windows audio (WASAPI), and the HL2 jack is still the codec
path. VAC1 / VAC2 can optionally open an **ASIO** driver (full duplex
on one device: mic in + RX out) after you tick **Enable ASIO devices
for VAC** and restart. Default off. This is **not** Thetis **CMASIO**
and not a 48-channel WING-as-mixer: Lyra still cannot park RX on
channel 17 and TX from an arbitrary bus. A Scarlett-style USB
interface still works via Windows names or, in this test, via its
ASIO driver on VAC. Online FAQ:
[Can I use ASIO / a Behringer WING / X32 / CMASIO with Lyra?](https://github.com/N8SDR1/Lyra-SDR-cpp/wiki/FAQ-and-Troubleshooting#can-i-use-cmasio-or-a-behringer-wing--x32-with-lyra).

The HL2 jack is the easy button: the radio and its codec share one clock,
so there's no drift to correct — glitch-free audio, lowest latency, zero
setup. The PC path bridges two clocks (the HL2's and your sound card's),
which Lyra handles with an adaptive resampler, but it's a little more to
get right.

### Where the controls are

On the **Audio panel**, top "LEVELS" row: **RX Out** is the output-device
quick-switch — click it for a drop-down of every output (the radio's own
jack is always first; the active one is marked). **Vol** is listening volume,
**AF** is pre-volume makeup gain (0…+40 dB, for when everything is too
quiet even at full Vol), **MUTE** silences without touching Vol, and
**Bal** is left/right balance. **Settings → Audio** has the same chooser
plus the Virtual Audio Cable (VAC1) options.

### HL2 audio jack (onboard codec / AK4951)

1. Plug headphones or powered speakers into the **PHONES jack on the
   Hermes Lite 2**.
2. Click **RX Out** on the Audio panel and choose **HL2 audio jack** (the
   first entry). *(Or Settings → Audio → output device.)*
3. Bring **Vol** up; if it's still quiet, add a few dB on **AF**.

No device matching, no sample-rate fiddling — this is the default and the
path we recommend unless you specifically need PC audio.

### PC sound device

1. Click **RX Out** (or open **Settings → Audio**).
2. Pick your PC output — speakers, USB headset, or interface.
3. Set **Vol** to taste.

Lyra resamples between the radio and your sound card automatically. If your
device name appears more than once (different Windows audio backends), just
try one; pick another only if you hit dropouts.

**Windows mixer.** The Windows per-app volume for **Lyra** (the slider in
the system volume mixer, not Lyra **Vol** / **AF**) is saved when you
**Stop** and restored on **Start** and relaunch. If audio comes back
full blast after a restart, check that mixer — it used to reset to 100 %
each session.

### Digital modes — getting RX audio to another program

A digital program (WSJT-X, JTDX, MSHV, FLDigi…) needs to *hear* the
receiver. Add the program under **[Settings → Apps](#settings--apps)** so
you can launch it from the header chip. Lyra offers **two audio routes** —
pick the one your program supports:

- **TCI** — if your program speaks TCI (e.g. **MSHV**, **SDRLogger+**), it
  connects over the network and the RX audio rides that link directly. No
  virtual audio cable needed, and the same link carries transmit audio back
  the other way.
- **VAC** — for programs that expect a **sound-card input** (e.g. WSJT-X,
  JTDX classic, FLDigi). Lyra plays RX audio into a virtual audio cable and
  the program records from it.

*Which?* If the app has a "TCI" radio/transport option, use TCI — least
setup. If it only offers sound-card in/out, use VAC.

**TCI route:** Settings → Network — enable Lyra's **TCI server**, note the
port. In the program, choose **TCI** and point it at Lyra's address + port.
RX audio now streams over TCI (transmit goes back the same way — set the
mic source to **TCI**; see *Setting up your mic input*).

**VAC route:** install a virtual audio cable on Windows first (e.g.
VB-CABLE) — it appears as both a playback and a recording device.

1. **Settings → Audio → Virtual Audio Cable (VAC1)**.
2. Tick **Enable VAC1 (RX→PC and PC→TX)**.
3. **Driver** — the audio backend for the cable (default usually works).
4. **Output device** — the cable's **input side** (e.g. "CABLE Input"):
   where Lyra sends RX audio.
5. Set **RX gain** so the program's level meter sits in its happy range.
6. In the program, set its **audio input** to the cable's **output side**
   (e.g. "CABLE Output").

There's an option to auto-enable VAC1 when you switch to a digital mode.
VAC1 also carries **PC → TX** (covered in *Setting up your mic input*).

> **One device is enough.** VAC1 carries RX→PC and PC→TX in one stream.
> Set either device to **(none)** to use only the other direction: Output
> only for a digital program's receive audio, Input only for a PC mic.
> If a device you *named* is missing or held by another app, the whole
> cable fails to open — you lose both directions. If digital RX suddenly
> goes silent, check that the VAC devices in Settings → Audio are real,
> free devices (Lyra logs "VAC off this session" when the open fails).
> Close any app holding the cable and re-enable VAC1.

**Latency (for fast ARQ modes like VarAC).** Two controls tune how much
buffering the cable carries:

- **Buffer size** — the audio block (smaller = lower latency, more CPU, less
  dropout margin). 2048 is the safe default for SSB/voice.
- **Latency** — the ring‑buffer depth in each direction.

For a quick‑turnaround digital mode (VarAC and other ARQ modes), a smaller
buffer + lower latency shaves the TX↔RX turnaround. Keep the latency above
roughly **2× the buffer‑block time** or the ring underflows. Use the live
**Monitor** line below the controls — it shows ring fill % plus
overflow/underflow per direction; drop the latency until the over/underflow
counters just start to climb, then back off one step.

Both values are **saved with the profile** (schema v5), so a tight VarAC
profile and a fat, safe SSB profile each keep their own latency posture —
switching profiles switches the whole VAC setup with them.

### Radio speaker (Protocol 2)

On a Protocol 2 radio (Brick, ANAN), receive audio can play out the
radio's own PHONES / speaker jack instead of the PC. With the radio
running, click **RX Out** on the Audio panel and pick **Radio headphones /
speaker**. It switches at once, the PC output goes quiet so the audio is not
doubled, and Lyra remembers it for that radio. (**Settings → Hardware →
Radio → Audio** is the same setting.) **MON TX** follows it unless you set
**Mon Out**. Ride the level with **Vol**. If you also feed a VAC or a PC output into the same mixer,
pick only one path, or you will hear an echo.

### Hearing your own transmit

On the Audio panel, **MON TX** lets you hear yourself while you transmit.
Start with the **Monitor** slider low, key up and raise it slowly. On SSB
and digital modes you hear the finished audio Lyra sends to the radio,
about a tenth of a second late. If the delay puts you off, set **Settings →
Audio → TX monitor hears** to **Quick: mic with TX filter (no delay)**. AM
and FM always use the mic. It plays wherever your receive audio goes, plus VAC and TCI when
those are on. To hear yourself somewhere else, for example receive on the
speakers and yourself in headphones, click **Mon Out** and pick the radio's
jack or a PC device. For CW, **CW MON** sets the gateware
sidetone level (separate from MON TX).

### If something's wrong

- **No audio:** check **MUTE** is off and **Vol** is up; confirm the right
  device under **RX Out** (the marked entry is active); on the HL2 jack make
  sure the plug is in the *radio's* jack.
- **Too quiet at full Vol:** add gain on **AF**.
- **Clicks/dropouts on a PC device:** that's the two-clock bridge under
  load — try a different backend of the same device under **RX Out**, close
  heavy audio apps, or switch to the HL2 jack (which avoids it entirely).
- **One side only:** centre the **Bal** slider.
- **A digital app can't hear the radio:** *TCI* — confirm the TCI server is
  on and the app is set to TCI on the right port; *VAC* — Lyra's Output
  device must be the cable's *input* side and the app's input the cable's
  *output* side (a matched pair); nudge **RX gain**.

---

## Setting up your mic input

*TX audio source — the radio's codec mic, a PC mic, or digital-mode audio.*

Lyra lets you choose what drives the transmit chain, at **Settings → TX →
Mic source**:

- **Mic In** — a microphone in the **Hermes Lite 2's mic jack** (its
  onboard codec, AK4951 on HL2+). *The default for voice.*
- **PC Soundcard (VAC1)** — audio from your **PC** (a USB/headset mic, or a
  program) via a virtual audio cable.
- **PC Soundcard (VAC2)** — the second cable (RX2 audio; enable **SUB**).
- **TCI (digital modes)** — audio streamed from a digital-mode program
  (MSHV, JTDX, WSJT-X, FLDigi…) over Lyra's TCI link; the mic is bypassed.
  A browser voice session is separate. It does not use this picker, and
  it does not leave the desk microphone on TCI. See
  [Settings → Remote](#settings--remote).

Only one source is live at a time — whatever's selected goes on the air.

**Remembered per radio.** The mic source is saved **per rig**, so a
Hermes Lite on its codec mic and a Brick on a PC mic each keep their own
setting when you switch rigs — set it once per radio.

**No usable mic jack? (some Brick / ANAN setups)** Not every rig has a mic
jack you can use — for example a Brick whose RX audio already runs over the
network to your PC. For those, transmit with a **PC Soundcard (VAC1)** mic
for voice, or **TCI (digital modes)** for FT8/etc. — both work on any rig,
including the Brick. The "Mic In" default only applies to a radio with an
onboard codec mic (e.g. the Hermes Lite 2's jack).

**Which one:**

- Voice with a mic on the radio → **Mic In**.
- Voice with a PC/USB mic or headset → **PC Soundcard (VAC1)**.
- FT8 / FT4 / RTTY / digital → **TCI (digital modes)**.

**Watch the ALC meter while setting any source.** A little ALC action on
peaks is good; ALC slamming hard the whole time means too much input — back
the gain off.

### Mic In (radio's codec mic, AK4951)

1. Plug your mic into the **MIC jack on the Hermes Lite 2**.
2. **Settings → TX → Mic source → Mic In**.
3. Key into a dummy load, speak at your normal level, and raise **Mic
   Gain** until the **ALC** meter just flicks on voice peaks.
4. If your mic is genuinely weak, tick **Mic Boost (+20 dB hardware, radio
   mic jack only)** — the radio's analog mic preamp — then fine-trim with
   Mic Gain. *(Mic Boost only affects the radio's mic jack; it does nothing
   for PC or TCI sources.)*

### Line In (ANAN / Orion rear line input)

Radios with a rear **LINE IN** jack (ANAN / Orion class) can take transmit
audio from it instead of the mic jack: a mixer, a voice processor or any
line-level source.

1. Connect the source to the radio's **LINE IN** jack.
2. **Settings → TX → Mic source → Mic In**.
3. **Settings → TX → Mic + ALC → Radio input → Line In.** The row appears
   only while a radio with that jack is connected.
4. Set **Line In Gain** (−34.5 to +12 dB) so normal audio reads well
   without clipping, then trim with **Mic Gain** while watching ALC.

Mic Boost does not apply to the line input and is hidden while Line In is
selected. The choice is saved per radio and in TX profiles.

### Burst of receive audio at the start of each over (Protocol 2)

If stations hear a short burst of your receive audio as you key, your
speakers are still playing for a moment after Lyra mutes receive audio,
and the mic picks it up. Speakers fed by an optical or digital input can
keep playing for 0.2 s or more. Set **Settings → TX → Mic + ALC → Mic
Hold** a little longer than that tail, typically 250–400 ms. Since
v0.25.52 Lyra also drops the mic audio captured just before the key.

### PC Soundcard (VAC1) — a PC/USB mic

Use this when your microphone is on the computer. It rides the same
virtual-cable bridge as digital modes (install one, e.g. VB-CABLE, if
you're routing from another program; for a plain PC/USB mic, point VAC1's
input straight at the mic).

1. **Settings → TX → Mic source → PC Soundcard (VAC1)**.
2. **Settings → Audio → Virtual Audio Cable (VAC1)**: tick **Enable**,
   set **Input device** to your PC mic (or the cable's output side if
   feeding from another program), and set **TX gain** so the ALC sits
   right when you talk. **Combine input** mixes a two-channel source to
   mono if it comes through one-sided.
3. Key up and check the ALC as above.

### TCI (digital modes)

For FT8/FT4/RTTY/etc., the digital program sends transmit audio to Lyra
over TCI — no microphone involved.

1. **Settings → TX → Mic source → TCI (digital modes)**.
2. **Settings → Network** — make sure the TCI server is enabled.
3. In the program (MSHV / JTDX / WSJT-X / FLDigi…), select **TCI** and
   point it at Lyra's address + TCI port.
4. Set levels in the **program** so Lyra's ALC shows only light action —
   digital wants clean, just-below-ALC drive. If it's hot, turn the
   program's output / drive down, or Lyra's **digital drive %**
   (Settings → TX). In **DIGU / DIGL** the ALC is a peak limiter only
   and the Leveler is held off (since 0.25.36).

### Setting levels (any source)

Aim for voice peaks (or digital drive) to push the **ALC** into a little
action, not pinned. Too hot (ALC slammed) = distortion/splatter — reduce
the gain (Mic Gain, VAC1 TX gain, or the digital app's level). Too cold (no
ALC, low power) = raise it. For voice, start on a **dummy load** and use
**MON TX** to hear your own processed audio while you dial it in.

### If something's wrong

- **No transmit audio:** confirm **Mic source** matches what you're using
  (a PC mic won't work if the source is still *Mic In*), you're keyed, and
  PA + Drive are set for real RF.
- **Mic In weak even at high Mic Gain:** tick **Mic Boost (+20 dB)**, then
  trim with Mic Gain.
- **Distorted, ALC pinned:** back off the gain for the active source.
- **PC mic silent:** source must be **PC Soundcard (VAC1)** *and* VAC1
  enabled with the right **Input device**; enable **Combine input** if a
  stereo source is one-sided.
- **Digital app keys but nothing goes out:** source must be **TCI**, the
  app set to TCI on the right port, and the app's output level up.

---

## First voice setup (SSB / AM / FM)

New to the radio and just want to **talk**? This is the short, no-jargon
path to your first voice contact. It covers the phone modes — **SSB**
(USB/LSB), **AM**, and **FM**. The audio wiring is the **same for all
three** — you just pick the mode you're operating. (Digital modes like FT8
use a different path — see *Digital modes over TCI / VAC*.)

**Start with one question — where are your microphone and headphones/speaker
plugged in?**

- Into the **radio** (it has a MIC jack and a PHONES jack on the box) →
  **Path A**.
- Into your **computer** (USB headset, a PC mic, PC speakers) → **Path B**.

Follow only your path.

### Path A — mic & headphones plugged into the radio  ✅ simplest

This needs an **HL2+ / AK4951** — the version with audio jacks on the box.
Nothing touches Windows sound settings.

1. Plug your headphones or speaker into the radio's **PHONES** jack.
2. Plug your microphone into the radio's **MIC** jack.
3. Click **RX Out** on the Audio panel and pick the radio's own jack: **HL2
   audio jack**, or **Radio headphones / speaker** on a Brick or ANAN.
4. **Settings → TX → Mic source = "Mic In"**. If people say you're quiet,
   tick **Mic Boost (+20 dB)**.
5. Pick your mode and frequency — SSB (**USB** above 10 MHz, **LSB** below),
   or **AM** / **FM** as the band or net calls for.
6. Hold your mic **PTT** (or a foot switch, or click **MOX**) and talk —
   watch the **MIC** meter move as you speak. That means it's hearing you.

### Path B — mic & headphones plugged into the computer

Works on any HL2 or HL2+.

**Hearing the radio (RX):**

1. **Settings → Audio → Out =** your PC speakers/headset (pick your Windows
   playback device from the list).

**Talking (TX) — through a computer microphone:**

2. Know which kind of mic you have — both appear in Windows as an **input
   device**:
   - a **USB** microphone or USB headset shows up as its own device;
   - an **analog** mic in the PC's pink MIC jack, or into a sound-card / USB
     interface input, shows up as that card's *Microphone* / line-in.
3. **Set the mic up in Windows first** — Lyra can't fix a mic Windows can't
   hear. In **Windows → Settings → Sound → Input**, choose that microphone
   and set its **mic level** to a usable value (not muted, not maxed). Many
   mics ship muted or at 0; some USB mics/headsets also have their own
   manufacturer app or a hardware volume/mute — check it. Speak and confirm
   the Windows input bar moves.
4. Point Lyra at it — **Settings → TX → Mic source = "PC Soundcard (VAC1)"**,
   then **Settings → Audio → VAC1**:
   - tick **Enable VAC1**
   - **Auto-enable for digital** **off** (if that is on, USB/LSB **stops**
     VAC and you get no PC mic)
   - **Input device** = that same Windows microphone (the headset **mic**,
     not the speakers, not `(none)`)
   - **Output device** = **`(none)`** for a USB headset used as a mic
     (RX already goes through **RX Out**; do not pick the headset twice)
   - tick **Combine input (mono)** if the headset is stereo
5. Dummy load. **Enable PA** / Drive above 0. USB or LSB. Click **MOX**
   and talk — watch the **MIC** meter (not watts) move. No movement →
   Windows mic (step 3) or the VAC Input device. **MON TX** on, raise
   **Monitor**; you should hear yourself in the headset.

**USB headset, no virtual cable (VB-CABLE not required).** One device for
listen and talk: **RX Out** = headset speakers, VAC1 **Input** = headset
mic, VAC1 **Output** = `(none)`. You do **not** need a virtual cable
for this.

---

## Display panel

The handful of spectrum/waterfall controls you reach for most often, one
click away instead of buried in Settings. These mirror **Settings →
Visuals** — change them in either place and both stay in sync. The panel
is laid out in old Lyra's three-row arrangement:

- **Zoom** — magnify the panadapter around center: a preset combo
  (**1× / 2× / 4× / 8× / 16×**) plus a fine slider and a live "N.Nx"
  readout. Zooming in narrows the displayed span so you can pull a single
  signal apart.
  - **Detail grows as you zoom.** On receive, the panadapter and waterfall
    get finer at **2×**, **4×** and **8×** (and **16×** at 384k), down to
    about 6 Hz per point. At 96k the finest step is 4×. There is nothing
    to set.
  - The noise floor drops as detail grows, while signals keep their level.
    This is normal, and weak signals stand out better. If you use fixed
    display levels, the trace and waterfall may look darker.
  - Fully zoomed in, the picture reacts a little slower (about 0.17
    seconds). At 1× nothing changes. While you transmit, on the RX2
    panadapter, and on a Lyra-to-Lyra laptop, the picture is as before.
- **Panafall** — the step the mouse wheel tunes by when you scroll over
  the panadapter/waterfall (**1 Hz … 100 kHz**). This is your coarse
  band-skim step, separate from the fine VFO step on the Tuning panel.
  **Snap wheel tuning to the Step grid** (**Settings → Hardware → Mouse
  wheel**, default off) lands the first wheel notch on this grid.
- **Exact / 100 Hz** — how a panadapter **click/drag** lands:
  - **Exact** — go to where you clicked, snapped to the **Panafall step**
    above. With Panafall = 1 Hz that's truly exact; set it to 10/50 Hz
    (or higher) and clicks snap to that grid. The RX1 readout shows the
    full resolved frequency.
  - **100 Hz** — quantize every click/drag/wheel tune to the nearest
    100 Hz, regardless of the Panafall step.

  (At low zoom the panadapter is pixel-limited — each pixel can be tens
  of Hz wide — so to actually land on a 1 Hz boundary, zoom in or use the
  Tuning panel's fine step.)
- **Spec** — spectrum frame rate (how many times per second the panadapter
  redraws).
- **WF** — waterfall scroll rate (history rows per second). On a
  high-DPI screen (4K at 150% Windows scale) the waterfall keeps as
  many history rows as the pane is tall on screen (512…1024), so a
  tall pane is not a stretched 512-row smear. Use **Windows Display
  scale** — do not set `QT_SCALE_FACTOR`. **Auto-fit** (below, and in
  Settings → Visuals) is the waterfall **dB colour map**, not a DPI
  substitute.
- **Peak Hold** — how the [peak markers](#peak-markers) behave:
  - **Off** — no peak markers.
  - **Live** — markers ride the current spectrum.
  - **1 / 2 / 5 / 10 / 30 s** — hold each peak for that long, then fade.
  - **Hold** — peaks never fade until you press **Clear**.
- **Decay** — how fast held peaks fade once their hold time is up:
  **Fast / Med / Slow** (only matters in the timed modes).
- **Clear** — wipe the held peaks and start fresh (handy in **Hold** mode).

Hover any of these controls (or the row name) and the
[parked Help balloon](#tooltips) shows a short note. It does not cover
the slider or combo.

The look-and-feel settings — palettes, smoothing, glow, gridline, peak
style/color, noise floor — live in **Settings → Visuals**. Those apply
to **both** panes on a two-converter radio. **SUB RX floor / ceiling**
is the extra Visuals pair for the second pane.

---

## Meter panel

A GPU-drawn **RX / TX meter** with four looks — pick with the small
**Arc | Bar | Ladder | Lyra** toggle in the panel's top-right corner
(your choice is remembered):

- **Horizon Arc** (default) — a sweep dial against a fixed, calibrated
  S-scale. The fill climbs through colour zones (cyan → green → amber →
  red over S9) with a glowing "comet head" at the current level, a thin
  **peak-hold** pip that holds then fades, and a faint **history trail**
  in the dial's belly showing the last few seconds (handy for watching
  QSB / a station rising). Big **S-unit** readout in the centre with the
  **dBm** and **SNR** lines beneath.
- **Plasma Bar** — a continuous level bar through the same colour zones,
  with a bright leading edge, peak-hold cap, a glass reflection beneath,
  and the readout (S-units / dBm / SNR) along the top.
- **Vertical Ladder** — a compact multi-source column that shows several
  readouts at once as labelled bars (e.g. PWR / SWR / ALC together on
  transmit) instead of one big primary readout — handy when you want to
  watch the whole picture at a glance.
- **Sonar** — PPI with a compass ring. The return rides the sweep all the
  way round (afterglow of the last rotation). Same 0…1 as Arc. Replaces
  the earlier Radar face (saved style 3 becomes Sonar).
- **Helios** — sun plus a planet row on the **same 0…1** as Arc. On RX,
  Earth holds S5–S7, Jupiter is S9+, Saturn +15, Uranus +30, Pluto a
  tickle at +45, wormhole at +50. On TX the planets follow the watts
  scale (rated max in Settings → Meter); a small **MIC · ALC · GAIN**
  line (cyan / green / red, no bars) sits under the poster. The bottom
  readout is **TX PWR**, watts, **SWR** (`1.12:1`, or `—` below usable
  power), then the planet name (e.g. WORMHOLE). SWR is green under 1.5,
  gold from 1.5, red at 2.0 and up. The big S / watts number stays.
- **Cluster** — cockpit arc of lamps plus segmented bars for the Ladder
  stack (S / NF / SNR on RX; PWR and the TX rows on TX). Theme cyan.

Both styles also carry an optional **max-peak marker** — a second, **red**
"high-water mark" that latches the highest level reached and falls back
*gently*, so a fleeting DX or QSB crest stays readable long after the fast
yellow peak pip has dropped. The fast pip tracks recent activity; the red
max marker remembers the loudest moment.

In **[Meter panel](#meter-panel)** you can tune both timings:
**peak-hold** (how long the fast pip hangs before falling, default 800 ms)
and the **max-peak marker** (on/off + its own hold time, default 3 s)
before its gentle decay.

**Separate RX / TX style (optional).** By default one style is used for
both receive and transmit. Tick **Separate RX / TX meter style** in
**Settings → Meter** to use a different look on each — for example
**Horizon Arc** while receiving and **Vertical Ladder** for a clean
PWR/SWR read on transmit. Just like the source swap below, the style then
changes automatically the instant you key up and back on unkey. The header
**Arc | Bar | Ladder | Sonar | Sol | Clus** buttons stay a live override for whichever state is
showing at that moment.

What the meter shows:

- **S-units** — standard scale (S1…S9, then +20/+40/+60 dB over S9). The
  scale follows the band: S9 = −73 dBm below 30 MHz, −93 dBm above, the
  same convention major HF SDR software uses.
- **dBm** — the calibrated signal level.
- **SNR** — signal *above the noise floor* in dB (shows `—` when there's
  nothing above the floor). The faint band/marker on the meter is the
  current noise floor, so you can see at a glance how far a signal stands
  out — i.e. how readable it is, not just how strong.

The meter reads the in-passband signal level from the DSP engine (the
same source professional SDR software uses) and only moves while you're
receiving (press **▶ Start** first; it rests at S0 when idle).

> **Calibration:** the meter taps WDSP's in-passband `RXA_S_PK` level —
> the standard in-passband signal-strength point — and maps it through
> the HF/VHF S-unit scale (S9 = −73 dBm below 30 MHz, −93 dBm above). To make the
> *absolute* dBm/S reading exact, trim it once in
> **[Meter panel](#meter-panel)**: tune to a known reference
> (WWV, or a signal generator at a known level) and adjust the **S-meter
> calibration** offset until it matches. With this tap the trim is only a
> few dB. On Hermes Lite 2 the meter subtracts **LNA gain**. On Protocol 2
> it **adds ATT** plus the model's meter offset — never LNA, which is
> inert on P2. Either way the reading stays true-to-source as you (or
> Auto) move the front end; you can calibrate at any setting.
> The relative movement, peak-hold, SNR, and
> noise-floor behaviour are all live regardless.
>
> **PWR peaks.** The forward-power needle keeps the loudest coupler
> sample between ticks, so a voice peak shows instead of the quiet
> sample that happened to land on the tick. Factory peak-hold for that
> needle is **700 ms** if you have not saved your own
> (`Settings → Meter`).
>
> **Transmit meters** are fully wired. The wire / safety / telemetry
> set — **PWR** (forward power, watts), **SWR** (antenna match),
> **ID** (PA bias current), **VDD** (PA supply), **Temp** (HL2
> board) — plus the full TX-chain dynamics set that taps every
> stage of the modulator chain in signal-flow order:
>
> | Picker entry | What it shows | Unit |
> |---|---|---|
> | **MIC** | mic peak into the modulator | dBFS |
> | **LEV** | leveler **output** level | dBFS |
> | **LVL G** | leveler gain (how much it's boosting weak passages) | dB (typically positive) |
> | **ALC** | ALC **output** level — what the wire sees | dBFS |
> | **ALC G** | ALC gain reduction (how hard the limiter is working) | dB (typically negative or 0) |
> | **ALC Σ** | ALC_PK + ALC_GAIN — what the wire **would** see if the ALC weren't acting | dBFS |
>
> All read live from the running TX chain the moment MOX engages,
> and show "—" on RX. Each meter uses the reference's ballistic
> exactly: the DSP engine smooths internally over ~100 ms, and the
> peak marker decays exponentially over ~500 ms (no UI-side
> over-smoothing — needles respond crisply to voice attack so
> transients show their true peak). Set the active TX source (and
> an optional secondary readout line, or a third line under that)
> in **[Meter panel](#meter-panel)**. The panel auto-swaps from
> your RX source to your TX source on every MOX edge and back, so
> you can watch what you need without manual switching.
>
> **On CW** the meter swaps to your TX set and shows forward power
> too — for keyboard/macro (console) sending and for a paddle,
> straight key, or external keyer into the radio. CW keys the PA
> at the radio's gateware (so the wire doesn't go through the
> normal MOX path), but Lyra still flips the meter for the duration
> of the over, then back to the S-meter when you stop.
>
> **Tip for dialing in the chain:** pick **MIC** as primary +
> **ALC G** as secondary, key the mic, and adjust Mic Gain until
> MIC peaks land near −6 dBFS with ALC G staying under 3 dB. Want
> to see the leveler doing its work? Pick **LVL G** — a positive
> reading means the leveler is boosting a quiet passage to keep
> your modulator level consistent.
>
> **What's coming with v0.2.1:** the **Combinator** (5-band
> multiband compressor + speech enhancements + parametric EQ +
> tube plating) lands as a Lyra-native processor before the WDSP
> TXA chain. Its per-band activity and total gain reduction will
> arrive as additional Meter Panel sources at that time — picker
> values 10/11/12 are reserved for them now.

---

## TX panel

The operating-time TX controls — a single strip across one of the
docks. Layout (left → right):

```
[TX]  Drive ──●── 25 %  Mic ──●── +10 dB     [ VOX ] [ Tune ] [ MOX ]
```

(The full button cluster also carries **ATT** and **Prot** lamps — see
[ATT on TX](#att-on-tx-rx-adc-protection) and
[SWR protection](#swr-protection--tx-power-limiting). All five buttons
share one tidy size, and each lamp always reflects the true on/off state
no matter where you changed it — front panel or Settings.)

- **TX Drive** (slider, 0–100 %, default 0) — how hard the HL2
  drives its on-board PA. **0 % = no carrier even with PA enabled
  and MOX keyed.** Start LOW (5–10 %) on a dummy load; raise gradually
  while watching the watt-meter. **Mouse-wheel** adjusts (Shift + wheel
  = 5 % steps). Live readback to the right shows the current %.
- **Mic Gain** (slider, −90 dB to +40 dB, default 0 dB) — input gain
  into the WDSP TXA modulator (PanelGain1 — the only operator-tunable
  software gain stage in the TX chain, before the bandpass / leveler /
  ALC / everything downstream). **0 dB is WDSP unity** = no boost vs
  the raw mic signal. Typical SSB voice runs **+10 to +20 dB**; ESSB
  with headroom **+25 to +35 dB**. The range matches the reference's
  Default TX profile (−90 deep-attenuate floor, +40 ceiling), so the
  full operating travel is preserved. **Mouse-wheel** adjusts (Shift +
  wheel = 5 dB steps). Bidirectionally bound with the spin-box in
  **Settings → TX → Mic + ALC** — moving either updates both, so you
  can adjust on the fly here or type a precise value in Settings.
  Watch the **ALC meter** as you raise — back off when ALC engages
  hard (more than ~3 dB of gain reduction means you're driving past
  the limiter ceiling and creating splatter risk).
- **VOX button** (labelled **VOX off** / **VOX** / **VOX ●**) — arms
  **voice-operated transmit**: when armed, speaking into the mic keys
  TX and TX drops after your voice stops (see
  [Settings → VOX](#settings--vox-voice-operated-transmit) for the
  threshold / timing / anti-VOX knobs). Gray = off; **green = armed**
  (listening to your mic); **red ●** = keying right now on your voice.
  Click to arm / disarm — bidirectional with the Settings → VOX tab.
  VOX keys **voice modes only** (never CW or digital), and **never overrides a
  manual or foot-switch key**. Clicking it off is an **instant kill**:
  it drops a VOX-held transmission immediately. Default OFF.
- **Tune button** (labelled **Tune**) — single-click gesture: arms a
  1 kHz **tune carrier**
  AND keys MOX in one click. Click again to release MOX; the carrier
  auto-disarms on the next MOX-off edge for any reason (your click,
  the safety timeout, the FSM unwinding). When armed the button
  border glows amber. Carrier power follows the **Tune drive mode** you
  pick in [Settings → TX](#settings--tx-mic--alc--leveler-tr-sequencing--cos-fade)
  (your TX Drive slider, a separate tune slider, or a fixed value — see
  there), and is always held to your **Max TX drive** ceiling. The button
  reads **Pulse** when you chose
  [pulses](#pulsed-tune-for-loading-an-amplifier) instead of a steady carrier.
- **MOX button** — the keying button. Funnels through Lyra's TR-
  sequenced FSM (the same one your **space-bar momentary** uses when
  no text widget has focus). Goes **bold red** the instant the wire-
  MOX bit settles after the TR-delay window. A short tap shorter
  than the TR-delay (≈ 65 ms by default) still flashes the button
  **orange** for ~220 ms so you get visual feedback that your press
  registered — even if the FSM cancelled mid-keydown.

What the button colours mean, at a glance:

| MOX button colour | Meaning |
|---|---|
| Gray | Idle (RX) |
| **Orange flash** (~220 ms) | You just pressed; wire-MOX hasn't settled yet |
| **Bold red** | Wire-MOX bit is high — radio is keyed, RF flowing if PA + Drive permit |

TUN is a strict superset of MOX for tune-up: it does what MOX does
PLUS injects the 1 kHz tune carrier. Use **MOX** when you want the
relay to switch (CW key-down testing, mic feed-through, or with
future SSB modulator); use **TUN** when you want a steady carrier
on your dial frequency to set drive level / read an SWR / cal an
external watt-meter / bias-tune an external amp.

> **Both buttons honour the safety knobs.** They route through the
> same FSM that respects the **TR-sequencing delays** (see
> [Settings → TX](#settings--tx-mic--alc--leveler-tr-sequencing--cos-fade)) and the
> **PA Enable** safety gate (see
> [Settings → Hardware → Transmit](#transmit-pa-enable--safety-timeout--hardware-ptt)).
> Carrier amplitude follows the **cos² fade envelope** on every
> keydown and keyup — no hard step, no click.

> **PA Enable is separate from MOX.** With PA disabled, keying MOX
> or TUN gives you the relay click + the wire-MOX state but **zero
> RF** (the gateware PA bias never engages). This is the safe state
> for first-time bench work — leave PA off until you're confident
> in your Drive setting, fade defaults, and amp configuration.
>
> If you transmit with it off, Lyra says so at the bottom of the window.
> On Protocol 2 radios the **P2** box on the TX panel also turns orange and
> reads **PA OFF**. "It keys, but there is no power" is nearly always this
> setting. It is off by default and remembered for each radio.

> **Foot switch / hand-mic PTT** — the HL2's hardware PTT-input pin
> is supported via an opt-in checkbox in
> [Settings → Hardware → Transmit](#transmit-pa-enable--safety-timeout--hardware-ptt).
> Default OFF for safety; tick it after a quick bench check on your
> specific HL2 unit.

---

## Waterfall ID (TX callsign courtesy ID)

Lyra can paint your callsign as a small image in the top of your
transmitted SSB waterfall — a **courtesy ID** the receiving station can
read on their own waterfall. It's a visual nicety, not a substitute for
identifying by voice.

- **Arm it** with the **WF-ID** chip (on the top row).
  Armed (amber) = it sends one ID now and then repeats every N minutes.
- **Set it up** on the **TX panel → Waterfall ID** section: the repeat
  **interval**, the **Level** (how strong the image is in the passband —
  keep it low so it doesn't dominate your audio), and a manual **Send**
  button for a one-shot ID.
- **USB/LSB voice only.** In digital modes your call is already in the
  payload, so WF-ID is disabled there.
- **Ham bands only.** The chip is dead — and the ID can never fire, from
  any tune source — anywhere **outside an amateur allocation for your band
  plan** (Settings → Hardware region). So 11m / CB and, say, a US ham who
  spins onto **7.310** (the 41m broadcast band) can't raster a callsign
  where it doesn't belong. The check follows your **region** (US / IARU-R1
  / R3), so it uses the right band edges.
- **Safe by design.** It re-arms **OFF** every session (so it can never
  auto-key on a fresh launch), and any band-edge crossing or mode change
  disarms it — a courtesy ID can't carry over into a context you didn't
  intend.

> Right-click the **WF-ID** chip for this help; the same goes for **CTUN**.

---

## PureSignal

PureSignal is **adaptive predistortion**: while you transmit, Lyra
watches a **coupler sample** of the PA output and trains a correction so
the on-air signal is cleaner (less IMD). It is **not** a power booster.

**Hardware.** Hermes Lite 2 / 2+ needs the **PureSignal coupler mod**
on that radio. BrickSDR2 uses the radio's Protocol-2 feedback path
(ADC0 pad). **Do not** turn this on unless that hardware is actually
installed — without a coupler you get garbage feedback and a worse
signal. On Protocol 2 the reference is the radio's own **TX-DAC
replica** (odd DDC0 samples) and the TX IQ stream stays at **unity**;
Drive only moves the analog drive byte. That is why **PureSignal
no longer needs 100 % Drive on Brick2 / Brick3** to make FB rise.
**Drive warning after upgrading from v0.25.16–0.25.31 to v0.25.33:**
those builds also scaled the IQ with Drive, so the same slider position
(and TUN) now produces **more RF** (about +8 dB at 40 %, +10 dB at
30 %). Turn Drive down and walk it up before the first key-up; re-run
TUN per band.
Turn Drive down before keying into an amplifier and walk it up; learned
watts-cap ceilings are reset once on a P2 rig, so re-run **TUN**.

**Feedback input (Protocol 2).** **Settings → Hardware → Transmit →
PureSignal feedback input** picks where the feedback comes from:
**Internal coupler** (the radio's own coupler), **Ext1**, **ByPass** or
**Ext2** (an external sampler, for example the one in a linear amplifier, cabled
to that jack, so PureSignal corrects the whole chain including the amp).
Same choice as the deskHPSDR PS menu and Thetis "Ext1 out on TX" /
"RX1 out on TX". Saved per radio. On ANAN-7000DLE / 8000DLE / Orion MkII
/ G2, the band-pass filter is bypassed while PureSignal is on (as
Thetis "BPF ByPass on PS"). MAP **RX2** is a receive jack, not the PS
coupler. Do not retune MAP to “fix” PureSignal.

**Anvelina-Pro3 with an external sampler: use Ext2.** Its sampler path
comes in on the EXT2 input. With Ext1 or ByPass the radio keeps using
its own signal, the **FB** level stays low and does not change with the
sampler, and PureSignal does not correct the amplifier.

**Dummy load first.** Bring PS up into a **dummy load**, not the
antenna. You need enough RF for the coupler to see (on a bare HL2 that
is often **more than 2–3 W** — typically closer to **5–8 W** / high
drive).

**Kill-test (before any antenna).** While keyed with PS armed into the
dummy, force-kill Lyra (`taskkill /F` on `lyra.exe` / `python` is not
the app — kill **lyra.exe**). Confirm PA current / wattmeter **drops**
within a few seconds. That proves the radio will not sit keyed if the
PC dies.

### Where the controls live

| Surface | What it is |
|---|---|
| **Settings → TX** | **Coupler installed** (default **off**). First **ON** on the PureSignal dock sets this for you, same as Thetis. Uncheck to disable PS on a radio with no tap. Drive / watts cap / ATT-on-TX stay separate. |
| **Settings → Hardware → Transmit** | **PureSignal feedback input** (Protocol 2), **PureSignal correction hold**, **Warn when PureSignal sees the amplifier over-driven**, and **PureSignal diagnostic log**. See below. |
| **PureSignal** on the top row | Opens the compact **PURESIGNAL** dock |
| **Amp View** on the top row, or **Tools ▾ → Amp View** | Opens the **AMP VIEW** plot |
| PureSignal dock **2-tone** | Two equal tones that **key MOX**. Same generator as the TX dock. Average power reads about half of TUN. |
| PureSignal dock **Voice** | Male-voice shaped noise that **keys MOX**. The level spin next to it is **−12 to +3 dB**. |

### Modes that force PureSignal off

The **ON** chip follows the **focused** Mode combo (the VFO you
last clicked), not only RX1. SUB on RX2 in DIGU with RX1 still USB
still turns PS off.

Your **ON** state is remembered. Lyra just **holds the calibrator off**
in the modes below; leave those modes and ON comes back if it was on.

| Mode | PureSignal |
|---|---|
| **USB, LSB** | Available — this is the usual phone / ESSB path |
| **AM, SAM, DSB** | Available |
| **DIGU, DIGL, DRM** | **Forced off** — data / AFSK (PS can raise IMD) |
| **CWL, CWU** | **Forced off** — keyed CW; HL2 also uses CW state bits, not a voice envelope |
| **FM** | **Forced off** — constant-envelope; nothing for the coupler to linearize |

**FM RPT** is still FM — PS stays off. This list is **not** the same as
TX-rack auto-bypass: the rack greys out in **DIGU / DIGL / CW**; **FM**
still uses the mic rack, but PureSignal stays off.

### Compact PureSignal dock

**PureSignal** on the top row opens a **floating** strip. Where you
put it **and how large you make it** are remembered when you close the
chip or Lyra (same as Amp View and Diversity).

- **ON** — arms the calibrator (Thetis / DeskHPSDR one-switch). First
  ON also records **Settings → TX** coupler installed. The coupler
  path is live only while **MOX is also on** and the focused mode is
  **not** on the lock-out list above. The chip goes **off** in those
  modes even if ON is still remembered. Uncheck the coupler box to
  fully disable PS.
- **2-tone** — two equal tones into the transmit chain, and it keys
  MOX. Peak power matches TUN; the wattmeter reads **average**, so
  expect about half the TUN reading (18–20 W TUN is often 8–11 W of
  2-tone). Click again to unkey. The same button is on the TX dock.
- **Voice** — continuous noise shaped like a male voice: most of the
  energy from about **300 Hz to 1 kHz**, consonants falling off through
  **3 kHz**. The transmit filter still sets the occupied width. It
  keys MOX. Click again to unkey. **Voice** is only on this dock.
  Only one of TUN, 2-tone, and Voice runs at a time; clicking another
  switches the generator without you having to unkey first. All three
  drop when MOX drops. Voice does **not** stay armed across restarts.
- **Voice level** — the spin beside **Voice**, **−12 to +3 dB**.
  **0** is a normal loud level. **+3** is the top. **−12** is quiet.
  The number is remembered. A continuous noise has no speech pauses,
  so average PA power is higher than talking — keep key-downs **short**,
  and use a **dummy load**. The wattmeter still stays under a full TUN
  carrier, because TUN is one full-scale tone and Voice is a shaped
  band. If the reading is only a couple of watts, turn the spin up.
- **SUB** — if Dual-RX was on, Lyra **pauses SUB for the keyed PS
  window** so DDC0/DDC1 can carry TX + feedback. Your saved SUB
  preference is **not** flipped off in Settings; SUB comes back when
  you unkey / disarm.
- **Diversity** — the mix drops for the same keyed window and comes
  back when you unkey. The ON switch stays where you left it.
- **FB** chip — glance **feedback level** (0–255-class count). Colour
  while armed **and** keyed:
  - **Teal** — too low (below 129): raise drive / coupler coupling, or
    the auto-att is still hunting down.
  - **Green** — the working window **129–181** (aim near **~152**).
  - **Red** — too hot (above 181): auto-att should pad down; if it
    stays red, drop drive.
  - **Muted** — not armed+keyed (idle).
- **ATT** chip — the **auto-att pad** Lyra last used (dB). On **HL2**
  this is the **TX step attenuator** (same writer as ATT-on-TX). On
  **Brick** this is the **ADC0** receive pad (0–31), **not** the
  ATT-31 PROT lamp. Lyra **keeps the last pad across PTT and per TX
  band** (20 m can sit at 8 dB while 40 m stays 0) so the next key
  on that band does not re-hunt from the seed.
- **OVER-DRIVE** chip — appears for a few seconds when PureSignal
  stops correcting because the amplifier is driven past what it can
  correct. Reduce drive. Can be turned off in Settings (below).
- **RAISE LEVEL** — your audio does not quite reach the level
  PureSignal needs. Raise mic gain or drive a little.
- **PS OFF: OVER-DRIVE** — over-drive happened three times in a
  row, so PureSignal switched itself off. Reduce drive, then turn it on again.
- **Reset** — restart the calibrator. Use after a stuck state, not as
  a daily ritual. Engine chips (**st / cal / D0 / D1**) live on
  **Amp View**, not this strip. **D0/D1 both ~0** with drive up
  usually means **not enough RF into the coupler**.

**How the auto-att decides.**

- **Voice** (and any time there is no 2-tone): the pad is judged only
  right after the engine finishes a calibration attempt, using the
  engine's own FB, which it measures at the drive peak. It steps only
  if FB is above 181, or at 128 or below with pad left to take out.
  The FB chip wanders while you talk — that is normal, and the pad
  does not chase it, so the calibration can finish. The first
  calibration in voice can take around 10 seconds of continuous
  talking; after that it keeps refining while you talk.
- **2-tone**: the steady tone gives a steady live FB, so the pad
  follows it directly (Protocol 2 window 140–165, HL2 129–181). This is
  the quickest way to set the pad on a new band: a 10-second 2-tone,
  then talk.
- The pad is **not** reset on each key-up, and PureSignal keeps its
  correction between transmissions. It starts over only after a pad
  step, an engine reset (over-drive, or repeated failed calibrations),
  **Reset**, or turning PS off.

### PureSignal settings (Settings → Hardware → Transmit)

- **PureSignal feedback input** — Internal coupler / Ext1 / ByPass /
  Ext2 (Protocol 2 only; Ext2 is for the Anvelina-Pro3). See *Feedback input* above.
- **PureSignal timing** — three settings most stations never need to touch.
  **MOX wait** (0.2 s) is the pause after key-down before PureSignal
  measures; raise it if your amplifier is slow to switch. **CAL wait**
  (0 s) is the pause between calibrations. **Amp delay** (150 ns) lines up
  the transmitted signal with the feedback, and depends on the amplifier,
  the sampler and the cables. Change it in small steps during a two-tone,
  into a dummy load, and keep what gives the cleanest signal. **Default**
  puts all three back.
- **PureSignal correction hold** — how far into over-drive PureSignal
  keeps correcting before it stops and starts again.
  **Normal (engine standard)** stops as soon as the amplifier is
  over-driven. **Lenient (recommended)**, the default, keeps correcting
  a little further, closest to the PureSignal of earlier WDSP versions.
  **Most lenient** keeps correcting well into saturation but cannot
  fully clean up a saturated amplifier. Whatever you choose, the real
  cure for over-drive is less drive. Takes effect at the next key-down.
- **Warn when PureSignal sees the amplifier over-driven** — shows the
  OVER-DRIVE chip (default on).
- **PureSignal diagnostic log** — writes a `[PS]` line to the log once a
  second while transmitting with PureSignal on. Diagnostic only; turn
  it on when a tester asks for a log.

### Amp View

Same PS engine, bigger picture — modeled on the usual HPSDR AmpView
plot (live `GetPSDisp` curve). The floating window keeps the **size
and place** you last used after a chip-close or a restart.

- The plot **keeps moving** while you transmit (plasma-style trace).
- **Snap** — captures the peak marker (`GetPk`). It is **not** a
  retune of SetPk. SetPk follows the radio (HL2 **0.233**, Hermes-class
  P2 / 100D / Brick3 **0.2899**, G2 **0.6121**) and is stored per-rig;
  Amp View can still nudge it. Use Snap to mark
  where the peaks sat; the plot still runs.
- **Hold** — **freezes the plot only**. Telemetry chips still update.
- **Correction** shows the cyan curve in numbers: how many dB and degrees
  PureSignal changes your signal at **25 %** and **50 %** drive, compared
  with full drive. All close to zero means the amplifier needs little
  correction. The last numbers stay after you unkey, in grey.
- **Amp compression** is how many dB more drive the amplifier needs at the
  top than in the middle. A higher number means it is running out of
  headroom: try less drive. Below zero means its gain rises at the top.
- Extra chips (same GetPSInfo words as the compact dock, plus more):
  **txrx, mag, phc, phs, sln.chk, rxs, dg.cnt**, plus **FB** (same
  colour rules) and **ATT**. **sln.chk** / **dg.cnt** go **amber**
  when non-zero (worth a look, not an automatic panic).

### Typical dummy-load session

1. Dummy load, PA on, drive low, then raise until the wattmeter is in
   the **5–8 W** class on a bare HL2 (Brick often wants similar or a
   bit more until ADC0 auto-att settles).
2. Stay in **USB / LSB / AM / SAM / DSB**. Open **PureSignal**, press **ON**.
   (First ON records the coupler. FM, CW, and DIG force ON off — you
   will not see a live coupler.)
3. Key **Voice** or **2-tone** (or TUN / MOX + speech). **Voice**
   fills the voice band and is the easier stimulus when 2-tone is
   light on the coupler. Watch **FB** go teal → green. **ATT** may
   step a few times, then hold.
4. Open **Amp View** if you want the curve. Snap / Hold as needed.
5. Unkey — FB goes idle/muted; **ATT stays** at the last pad.
6. Next keyup should land **near** the previous FB, not a full hunt.
7. Kill-test once, then antenna when you are ready.

> **ANAN-7000DLE / 8000DLE / Orion MkII / Anvelina-Pro3** transmit
> without Arm Protocol 2 TX (Enable PA + MOX + Drive). First RF: dummy
> load. PureSignal on those boxes is still unproven — dummy-load first.

---

## TX DSP rack (EQ + Speech + Combinator + Plating)

Lyra ships four native, operator-tunable DSP stages that sit on the mic
audio **before** the WDSP TXA modulator — your own EQ, speech-conditioning,
multiband-compressor and plate-reverb rack, done Lyra-native. They run in
chain order **Speech → EQ → Combinator → Plating**. Each lives in its own
dockable / collapsible
panel (show/hide from the window's dock menu; drag, float and resize like
any Lyra panel), and your layout is saved with the rest of your window
state.

### How bypass works (read this first)

Every item in the rack is **independently bypassable**, and bypass means
exactly what you'd hope:

> **When an item is OFF it leaves the mic audio untouched — that stage's
> processing is skipped entirely (a true pass-through), bit-for-bit.**

This matches the reference's behaviour — its TX EQ and compressor are
manual on/off, and off means "not applied." Three things to keep in mind
so you're never surprised:

- **The EQ ships ON.** Its default layout includes a gentle high-pass and
  a high-shelf that shape the audio *even at 0 dB gain*. For a genuinely
  flat, unprocessed mic path, turn the EQ's **ON** button off — don't just
  zero the gains.
- **The rack is pre-modulator.** Turning rack items off does **not**
  bypass the radio's transmit DSP: the always-on **ALC** limiter (splatter
  protection) and your selected **TX bandwidth** filter always run
  downstream — plus the Leveler / PHROT if you've enabled them in
  [Settings → TX](#settings--tx-mic--alc--leveler-tr-sequencing--cos-fade).
  "Item off" means clean *through that item*, not clean *to the antenna*.
- **Default states differ.** The **EQ ships ON**; **TX Speech, the
  Combinator and Plating ship OFF** (they materially process the audio, so
  they wait for you to enable them).
- **Digital modes auto-bypass the whole rack.** In **DIGU / DIGL** Lyra
  automatically skips the entire native rack (EQ + Speech + Combinator +
  Plating) so FT8 / JS8 / etc. transmit unshaped — you don't have to switch
  anything off. Since **0.25.36** the same gate also holds the **Leveler
  off** and caps the **ALC** at a peak limiter in DIGU / DIGL, so
  variable-envelope digital waveforms (RADE, PSK) are not reshaped
  either. (This auto-gate is a Lyra convenience; the reference leaves
  it to you to untick manually or load a digital profile.) The panels show
  this at a glance: in **DIGU / DIGL** — and in **CW**, where there's no mic
  audio to shape — each rack panel's **ON** lamp greys out, its controls dim,
  and an amber **"bypassed (MODE)"** hint appears in the header. It's purely
  cosmetic: your settings are untouched and the panels re-light the instant
  you return to a voice mode (USB / LSB / AM / FM).

### TX EQ — 10-band parametric

A draggable response curve over a live spectrum analyzer.

- **Bands** — drag a node to set its **frequency + gain**; **mouse-wheel**
  over the selected node sets **Q** (width). Each band has a **Type** chip
  that cycles Peak / Low-shelf / High-shelf / Low-pass / High-pass /
  Bandpass / Notch. The default layout opens with a 60 Hz high-pass and a
  high-shelf; that high-pass — like any band — can be dragged down to the
  **20 Hz** frequency floor or up.
- **Tile row** under the curve shows each band's #, type, freq and gain/Q.
  **Right-click a tile** to reset just that one band.
- **Top bar** — **ON** (bypass; see above) · **Makeup** output trim
  (± dB) · **Reset** (flatten *all* bands back to their defaults) ·
  collapse ▼.
- **Analyzer behind the curve** — the **Spec** button cycles
  **Off → Spectrum → RTA** (a line/fill spectrum, or log-spaced 1/N-octave
  band bars). **Acc** adds a **red peak-hold** overlay; **right-click Acc**
  for the hang preset: **Live** (tracks the instantaneous signal, no hold) /
  **Fast** / **Medium** / **Slow** / **Hold** (never decays). **B/A**
  overlays the pre-EQ ("before") trace in **white** against the post-EQ
  **cyan** so you can see exactly what the EQ did. On an HL2+ the mic codec free-
  runs, so the analyzer animates on receive too — you can shape your EQ
  while just listening, no need to key up (it's analysed, not
  transmitted, until you actually key).

### RX EQ — receive parametric EQ

The receive-side twin of the TX EQ — the **same 10-band panel and the same
controls** (drag a node for frequency + gain, wheel for Q, Type chips, the
tile row, Makeup, Reset, and the analyzer behind the curve), applied to what
you **hear** instead of to your mic. Open it from the **RX DSP → RX EQ** chip
on the header strip; it pops as a movable window and your layout is
remembered, exactly like the TX DSP panels.

- **What it shapes** — the receive audio after WDSP, so it colours the
  headphone/speaker output *and* anything bridged out (recording, VAC, a
  digital-mode app).
- **Graph width tracks the RX bandwidth** — the curve spans the receive
  passband actually in use, so the bands sit where the audio is. Change your
  RX filter width and the EQ rescales to match.
- **ON / bypass** — the top-bar **ON** button bypasses the RX EQ in **any**
  mode. It additionally **auto-bypasses in the digital data modes (DIGU /
  DIGL)** so decoders always get flat audio; it stays available in CW and SSB.
- **Separate from TX** — the RX EQ is a standalone listening setting (its own
  bands + bypass + makeup, remembered across sessions). It is **not** part of
  a TX profile — switching TX profiles never touches your receive EQ.

### Audio Scope

A picture of the audio: the **waveform** on top and the **spectrum** below.
It shows what you are receiving, and your own finished transmit audio while
you are keyed. It only looks. Nothing you hear or send is changed, and it
only runs while it is open.

Open it from **DSP Rack**, or from **Audio ▾ → Audio Scope** when the DSP
panels are not grouped.

- **Spectrum** — lows on the left, highs on the right. The shaded part is
  your filter: RX while you listen, TX while you transmit. The frequency
  scale follows that filter.
- **Peaks** — the gold line keeps the highest level at each frequency, and
  the strongest peaks get a dot and their frequency. **Options → Peak line →
  Stays until cleared** holds them.
- **Under the spectrum** — the strongest frequency, and how low and how high
  the audio reaches (to 40 dB below the strongest part).
- **Mouse** — point at the spectrum to read a frequency and level. The wheel
  stretches or squeezes the level scale. A click holds the picture; click
  again to carry on. A right-click opens the options.
- **Compare** — keeps the spectrum you see as a gray line behind the live
  one, to compare two TX profiles or two stations.
- **Time** — how much time is across the waveform.
- **Options** — what to show, receive or transmit only, the peak line,
  smoothing, how many peaks are named, and the level scale.

Receive levels do not change with the AF gain. On transmit, SSB and digital
show the audio after your TX filter and ALC. AM and FM show the mic audio
after mic gain. CW and tune have no audio to show. With SUB on, it shows the
receiver that has the focus.

It shows audio inside Lyra, before the amplifier and antenna. It cannot show
splatter or how clean your signal is on the air.

### TX Speech — Noise Gate → Auto-AGC → De-esser

Three independent stages, processed in that order, each with its own
**ON** toggle. **All three default OFF**, so the panel changes nothing
until you enable a stage.

- **Noise Gate** (first) — gates shack background noise between words.
  **Threshold** (default −45 dBFS), **Range/Depth** (how far it attenuates
  when closed, default 60 dB) and **Hold** (default 120 ms). It freezes the
  Auto-AGC gain while closed so pauses don't "breathe."
- **Auto-AGC** — an input leveller that rides quiet and loud passages
  toward a target level (**Target**, **Max-gain** cap). This is distinct
  from the WDSP output **Leveler** in
  [Settings → TX](#settings--tx-mic--alc--leveler-tr-sequencing--cos-fade).
- **De-esser** — a frequency-selective compressor that tames harsh
  sibilance ("s" / "sh"). **Frequency** (where it listens), **Threshold**
  and **Range** (maximum ducking).

### TX Combinator — 5-band multiband compressor

The last native stage (after the EQ). It splits the mic into five bands
with 24 dB/oct crossovers, compresses each independently, sums them, and
optionally auto-balances the bands — the classic "broadcast / ESSB"
multiband sound. **Default OFF.** Lyra does **not** expose a separate
WDSP CFC control — the Combinator **is** the multiband compressor.

- **ON** — engages the stage (top-bar button). Off = true pass-through.
- **Global controls:** **Mix** (wet/dry — 100 % = fully processed),
  **Attack** / **Release**, **Ratio** (one ratio, all bands), **X-Over**
  (shifts the whole band split), and global **Thresh** / **Makeup** that
  every band rides on top of.
- **SBC (Spectral Balance Control)** — when engaged, automatically balances
  the level *between* the bands; **Speed** sets how aggressively it works.
- **Per-band** — pick a band (**LOW / LO-MID / MID / HI-MID / HIGH**) and
  set its **Thresh** offset and **Gain** (makeup), or switch the band off.
  The five colour-matched meters show each band's gain reduction live while
  you transmit.

The panel mirrors a hardware multiband processor's layout; the shipped
default is N8SDR's own preset. It auto-bypasses in DIGU/DIGL with the rest
of the rack.

### TX Plating — plate reverb (ESSB air)

The last native stage (after the Combinator). A plate-class reverb for the
ESSB "broadcast air" sound — a subtle wet tail that adds space without
washing out the voice. **Default OFF.** Bandplan-constrained operators
(contest, crowded DX) just leave it off.

- **ON** — engages the stage. Off = true pass-through.
- **Preset picker** — **W5UDX** and **N8SDR** load the two ship presets
  (the eight reverb params); your **Mix** is left untouched (it's a
  personal wet-level).
- **Controls:** **Pre-Delay** (gap before the tail), **Decay** (tail
  length / RT60), **Damp** (how fast the tail's highs roll off), **Size**
  (plate size), **Density** + **Diffusion** (echo smoothness), **Bass** /
  **Treble** (wet-tail tone), and **Mix** — the reverb amount, **capped at
  15 %** (the useful ESSB range) and shipped at **7 %**.

It sits before the always-on ALC limiter, so the reverb tail is caught by
the limiter; it auto-bypasses in DIGU/DIGL with the rest of the rack.

---

## Voice keyer & recording

The voice keyer is the phone-mode counterpart to the CW macro bank: record
your standard messages once — a CQ call, a contest exchange, a "please stand
by" — and send them on the air from a labelled button or an **F-key**. It
also doubles as a recorder for **what you hear** (RX), so you can grab a
weak signal or an odd bit of traffic to a WAV file.

Open it with **Tools ▾ → Voice Keyer** on the top row — it's
a floating panel you can dock or leave floating, laid out like the CW
console's macro chips.

**Recording a message**

1. Pick the source with the **Mic / RX** toggle — **Mic** records your voice
   through the mic (for a keyer clip), **RX** records the receiver audio
   you're listening to.
2. Press **REC**. If you set a **record countdown** (see Settings below), the
   button shows **⏱ 5… ⏱ 4…** so you can get set before capture starts —
   click it again to cancel.
3. Press **Stop**. The clip is saved, auto-named ("Message 1"…), and appears
   as a labelled row.

**Managing clips** — each row has an edit mode (rename, assign an **F-key**,
set a per-clip **gain** trim, or **delete** with the trash-can). **Import
WAV** pulls in a clip you recorded elsewhere; the footer shows the storage
folder (clips live as 48 kHz WAV in `%APPDATA%\Lyra\clips\`).

**Playing a clip two ways**

- **▶ Review** plays the clip **locally** through your speakers — it does
  **not** transmit. Use it to check a recording before you send it.
- **▶ OTA** (or the clip's **F-key** in a voice mode) **transmits** the clip.

**Transmitting on the air (opt-in)** — OTA transmit is gated behind the
amber **Enable TX** toggle at the top of the panel, **off by default**. Until
you arm it, the keyer can only Review locally — so you can build and audition
your clips with no risk of keying up. With it armed, a clip is injected at
the **mic input with MOX**, so it runs your full TX DSP chain (EQ, speech,
compression, ALC) and is **PureSignal-safe** exactly like your live voice.
The **Bypass DSP** toggle skips the EQ, speech, compressor and plate. **RX**
clips always go out that way, and without your mic gain, so the other
station hears what you heard. Clips work on every radio and with a PC mic. The keyer keys
with its own priority and **never overrides** a manual, foot-switch, or VOX
key.

**Gain** is adjustable three ways — a global keyer level, the per-clip trim,
and the input level while recording — and the OTA level is **live while
you're transmitting**, so you can ride it up or down mid-message.

**Recording options (Settings → Audio → "Voice keyer recording")**

- **Maximum length** — caps any single recording (default **5 minutes**).
- **Record countdown** — **Off / 5 s / 10 s**, the "get set" timer shown on
  the REC button.

---

## Instant replay

Missed a callsign? Press **↺ Replay** in the header, next to the
**⏺ Recorder** chip, to hear the last **15 seconds** again. Nothing has to
be recording.

- **Press again** to go back 15 seconds more, up to a **minute**.
- While it plays, the button turns amber and shows how far back it started,
  for example **-30 s**. It then plays up to the moment you pressed and
  returns to live by itself.
- **■ Stop**, beside it, returns to live at once.

**⤓ Save 2 min** keeps the last **two minutes** of receive audio (or less, if
the radio has not been running that long) as a recording, even though
nothing was recording. Press it any time, during a replay or not. One press
writes the whole file, and the button turns green and shows **✓ Saved**. It
appears with your other recordings under **▶ Play…** on the Recorder panel
and in **Settings → Recording**, with **_replay** in its name. It has no
panadapter pictures. The name shows the frequency you are on when you
press it, so if you have just moved, the start may be from the old one.

Replay itself changes only what you hear: your speakers or the radio's headphone jack.
The panadapter, waterfall and S-meter stay live, and so does everything
else that takes receive audio: TCI and VAC programs such as WSJT-X, the
session recorder, the CW decoder and a remote desk.

Transmitting, tuning, or changing band, mode or **SUB** also returns to
live. Your own transmissions are not kept, so 15 seconds back means 15
seconds of receiving. Unless you save it, the audio is held in memory only
(about 46 MB) and is gone when you close Lyra. If you listen through a VAC device, you will not
hear the replay. The button is not shown on a remote desk.

**Not using it?** Untick **Settings → Recording → Keep the last 2 minutes
for Replay**. Lyra then keeps nothing, frees the memory and greys out both
buttons. Normal recording still works. Tick it again and it starts keeping
from that moment.

These buttons can go on a MIDI controller, see
[MIDI controllers](#midi-controllers). Instant replay comes from Lyra Glass
by **Brent Crier (N9BC)**.

---

## Session recorder (RX audio + snapshots + MP4)

Where the voice keyer grabs short clips, the **session recorder** captures a
whole listening session — the **receive audio** to a WAV, plus **timed
snapshots of the panadapter/waterfall** — into one timestamped folder. You
can later turn that folder into a single **MP4** where the snapshots play as a
slideshow over the audio, handy for sharing a band opening or an unusual
signal.

**Open it from the `⏺ Recorder` chip in the header**, between the *RX DSP* and
*Options* groups. Click it to pop out the **Recorder** panel (a floating tool
window). While a recording is running, that same chip turns into a red
**`● REC hh:mm:ss`** timer so you always know at a glance that it's rolling —
click it to reopen the panel, where **Stop** lives.

**The Recorder panel**

- **● Rec / ■ Stop** — start or stop a session.
- The **timer** shows elapsed time.
- **▶ Play…** — opens the [recording player](#playing-a-recording).
- **Snapshots** — a checkbox plus a **/min** rate (1–120). Off =
  audio-only (no images). The rate also lives in Settings and stays in
  sync.
- **Level** — the peak level of what is being recorded (−48 to 0 dBFS:
  green, yellow above −6 dB, red above −1 dB) and a **CLIP** light that
  stays on for a moment whenever the recording reaches full scale.
- **Gain** — the record gain in dB (−24 to +12, default **−3 dB**). The
  **AF gain** and **Volume** sliders are not in the recording, so this
  is the only control that sets its level. If CLIP comes on, lower it a
  couple of dB.
- **My TX audio** — also records your own overs (default **off**), so a
  contact plays back with both sides, each over where it happened. It is a
  copy of your finished transmit audio, after your mic gain, EQ, filter and
  ALC; what goes out over the air is not changed, and MON TX does not have
  to be on. On AM and FM it is your mic audio after the EQ and mic gain.
  **Tune**, two-tone and **CW** are recorded as silence. You can turn it on
  or off during a recording. With it off, your overs are missing on Protocol 2
  radios, and on the Hermes Lite 2 you hear whatever the receiver picks up.
- **⚙** — jumps to **Settings → Recording** for the folder, limits, and the
  saved-sessions list.

> **You have to be on the air to record.** Recording needs live receive
> audio, so **Record does nothing while the radio stream is stopped** — press
> **▶ Start** in the header first. (Otherwise you'd just capture silence.)
> RX WAV works on Protocol 1 and Protocol 2. Snapshots try a Vulkan
> framebuffer grab first, then a screen grab, then a widget grab.

### Settings → Recording

- **Recordings folder** — where sessions are saved (default
  `%USERPROFILE%\Lyra\Recordings`, never the install folder under Program
  Files). **Browse** to pick your own, **Default** to go back.
- **Snapshots** — master on/off and the capture **rate** (1–120
  per minute). Each snapshot is about 1.5 MB, so 60 a minute is about
  87 MB of pictures per minute and 120 a minute about 175 MB. The storage
  cap is only checked when you press Record, so watch your disk space on
  long recordings. If a snapshot is still saving when the next one is
  due, that one is skipped.
- **Record level** — the record gain and **Record my TX audio** (same
  controls as on the panel).
- **Auto-split** — start a fresh audio file every **N minutes** and/or every
  **N MB** (both default **off**). Useful for very long sessions.
- **Hard stop after** — an automatic stop (default **10 min**). This is the
  "did I walk away and leave it running?" guard — set it to *off* only if you
  really mean to record unattended.
- **Storage cap** — a ceiling on the whole recordings folder (default
  **5 GB**). When you're over it, Lyra **refuses to start a new recording**
  rather than silently deleting anything. Tick **Auto-delete oldest** if
  you would rather have Lyra make room: when you press Record, it moves the
  oldest sessions to the **Recycle Bin** until you are under the cap.
  Sessions you have **renamed** are never touched, so rename the ones you
  want to keep. The disk space comes back when you empty the Recycle Bin.
- **Recorded sessions** — a radio-button list of what you've saved (name +
  size), with **▶ Play**, **Convert to MP4**, **Open folder**, **Rename**, and
  **Delete**. The line underneath shows how many sessions you have and how
  much of the cap they use (it turns red when you're over).

**What's in a session folder** — the raw pieces, always kept: `audio_001.wav`
(and `_002…` if it split), `snap_0001.png`, `snap_0002.png`… and a small
`session.json` that records when each snapshot was taken. The MP4 (if you make
one) lands here too as `session.mp4`.

### Playing a recording

Press **▶ Play…** on the Recorder panel, or pick a session in
**Settings → Recording** and press **▶ Play**. The player opens with your
newest recording; choose another from the list at the top. No ffmpeg and
no conversion are needed.

- **▶ Play / ❚❚ Pause**, and **10 s** back or forward. **Space** also plays
  and pauses while a button has the focus; in this window it never keys the
  radio.
- **The slider** — click or drag to jump to any point. The panadapter
  picture, frequency and mode follow along.
- **Volume** — the playback level only. Lyra's own Volume stays as it is.
- **Play on** — the PC sound device to use. *Windows default* is the normal
  choice.

The radio keeps playing at the same time, so press **Mute** if you want to
hear only the recording. Recordings play on the PC only: they are never sent
over the air, and **playback stops as soon as you transmit**. Closing the
window also stops it. The session being recorded right now is not in the
list until you stop it.

### Sending a recording on the air

To let someone hear how they sound, open the recording with **▶ Play…**, find
the spot, tick **Enable TX** and press **Send on air**. It transmits from
there until you press **Stop sending** or it ends, 3 minutes at most. Use a
voice mode.

- **Enable TX** is off until you tick it. It is the same switch as in the
  Voice Keyer.
- **Hear it here while sending** plays it on your own speakers too, on the
  device under **Play on**. Untick it for silence. With **MON TX** on as well
  you hear it twice.
- **TX level** trims how loud it goes out (−20 to +10 dB), also while
  sending. Lyra levels each recording by itself first, so start at 0 and
  watch ALC. Your Mic Gain has no effect on it.
- It skips your EQ, speech processing and mic gain. Your leveler (if on),
  TX filter and ALC still apply.
- Your foot switch or MOX always wins: the recording stops. TX Inhibit, the
  transmit timeout and SWR protection work as usual.
- To record both sides of a contact, tick **My TX audio** on the Recorder
  panel. It keeps recording through transmit and receive until you stop it.
- Only send amateur stations, and tell them you are recording.

### Making an MP4 (the Convert button)

**Convert to MP4** builds one playable video from a session: the snapshots
become a slideshow, each shown at the moment it was actually captured (so it
lines up with the audio), with the receive audio underneath. An audio-only
session (snapshots off) exports as a `session.m4a` instead. The audio is
limited at −1 dBFS on the way into the MP4 so a loud peak cannot clip
it; the WAV files keep the original.

The conversion runs **in the background at low priority as a separate
program**, so it never interrupts your receive audio — you can keep operating
while it works; a progress bar tracks it.

- **It needs ffmpeg.** Lyra doesn't bundle it. Put **`ffmpeg.exe`** next to
  Lyra (or anywhere on your system **PATH**), or use the **Browse** button in
  the *Video encoder (ffmpeg)* box on this page to point at it. It's a free
  download from **ffmpeg.org/download**. Until Lyra finds it, that box shows
  **"not found"** and Convert is disabled.
- **Transmit is locked out while converting**, and Convert won't start while
  you're transmitting — the encoder and the radio don't fight over the moment.

### Is it legal to record?

For most operators, yes — but you own the local details. Amateur radio is an
**open service** (there's no expectation of privacy on the ham bands the way
there is on a phone call), so recording the traffic **you receive** for your
own use — a QSO, a band opening, a contest run — is normal and generally fine.
Two common-sense cautions: some regions have their own rules about recording,
and **before you publish** a recording (post a video, share a clip) it's
courteous — and in some places required — to have the **consent** of the other
operators you recorded. This isn't legal advice; when in doubt, check your
own country's amateur regulations.

---

## CW operating (paddle, keyboard, TCI)

Set the mode to **CWU** or **CWL** and your tuned carrier sits on the
marker, offset into the passband by your **CW Pitch** (the single pitch
shared by the RX beat note, the marker, the keyed carrier, and the
sidetone — set it on the Tuning panel or the CW console). There are **three ways to key**:

**1 — Paddle / straight key (into the radio's KEY jack).** The radio's
built-in iambic keyer reads your paddle and keys the carrier + sidetone
on its own — the host stays out of the timing, so it's crisp regardless
of PC load. Speed, weight, iambic A/B, and reverse are in **Settings →
CW**. This is also where an **external keyer or Winkeyer** goes: plug its
**KEY output** into the radio's KEY jack and turn **Iambic OFF** in Settings →
CW — the keyer already does its own timing, so the radio passes the key
straight through (leaving Iambic ON would re-key it as a paddle). A
Winkeyer's USB/COM port is for its own config app (WK3tools, your logger),
not Lyra. Touching the paddle stops a macro that is running.

Your own tone also comes from the radio, in **its own headphone jack**. It
does not play on PC speakers: they lag too far behind to send by ear.

On **Protocol 2** radios (Bricks, ANAN) the key jack is **new and so far
tried only on a Brick3**. Start with a dummy load and the amplifier out of
line. The radio can hold the first dit back only briefly (28 ms at 32 WPM,
50 ms at 18 WPM), which may be too short for an amplifier's relay. With an
amplifier, use **Manual** break-in: hold the foot switch first, then send.

**1b — CW key over a COM port.** If your straight key, bug, or external
keyer's key line is wired to a **serial port pin** instead of the KEY jack,
turn on **Settings → CW → "CW key over COM port"**, pick the port and the
key line (**CTS** or **DSR**), and it keys Lyra's CW. It's off by default.
Because a host-polled serial line adds a little timing jitter, the KEY jack
above is the better route for a paddle or high-speed sending — this option
is best for a straight key or a keyer that times itself.

**2 — Keyboard + macros (the CW console).** Click the **CW** chip on the
top toolbar to pop open the floating **CW Console** (it floats by default
and remembers where you put it — only open it when you want it). It works
only in CWU/CWL; outside CW the send controls dim, so switch to CW first.
The **WPM** slider sets the speed; **Esc** or the red **Stop · Esc** button
aborts whatever is sending. The bottom **type-and-send** line keys a line
live — type and press **Enter**. Lyra also has a separate **RX CW
decoder** panel (**Tools ▾ → CW Dec** on the top row) that reads the other station
and can drop their call straight into your macros — see
[Reading CW — the RX decoder](#reading-cw--the-rx-decoder).

The console's centerpiece is the **macro bank** — named, click-to-send CW
memories:

- **Send a macro** — click its chip, *or* press its **F-key** (F1–F12).
  The F-keys work anywhere in Lyra while you're in CW (you don't have to
  click into the console first), like a contest keyer. The chip lights and
  shows "sending…" until the keyed text finishes; **Esc**/**Stop** kills it.
- **Defaults** ship for the common calls (CQ, CQ contest, His call, Reply,
  Exchange, TU 73, AGN?, QRZ?). Below the **── My macros ──** divider is
  *your* space: click **+ Add macro** to build your own; they save
  automatically and survive restarts.
- **Repeat** (the toggle + seconds box) re-sends the *last* macro you fired
  every N seconds — handy for calling CQ. Stop also clears Repeat.
- **Edit** (top-right) flips every chip into editable **name + text**
  fields with a delete (✕); click **Done** when finished.

**Tokens — fill-in-the-blanks for your macros.** Instead of fixed text, a
macro can contain tokens in `{BRACES}` that expand when you send:

- **About the contact** (from the console's **contact row** — His call /
  Name / RST / #): `{CALL}` `{NAME}` `{RST}` `{#}`. Copy the other
  station's call into **His call** — type it, or grab it straight from the
  [CW decoder](#reading-cw--the-rx-decoder) — set RST/serial, and one
  "Reply" macro works for every QSO. `{MYCALL}` is your own call from
  Settings → Hardware.
- **Your personal tokens** — reusable facts about *you* that you set once.
  In **Edit** mode, under **My tokens**, add a name + value (e.g.
  `{ME}` = Rick, `{PWR}` = 25 watts, `{QTH}` = Hamilton OH, `{RIG}`,
  `{ANT}`). Then any macro using `{ME}` / `{PWR}` / `{QTH}` fills in
  automatically. (The five built-in names above are reserved.)
- **`{LOG}` — an *action* token, not text.** Drop `{LOG}` into a macro and
  it is **stripped from the keyed Morse** (never sent on the air) — instead
  it logs the current QSO to a linked **SDRLogger+** when the macro is sent.
  Put it on the end of your sign-off (`TU 73 {MYCALL} ee {LOG}`) to log as
  you say 73, or make a macro that is *only* `{LOG}` for a one-click
  "log it" button that keys nothing. It does something only when the
  **[SDRLogger+ Combo link](#sdrlogger-combo-link)** is on; otherwise it's
  harmlessly ignored.
- **Click to insert** — the **token palette** sits just above the send
  line. Click into a macro's text field (in Edit mode) or the send line,
  then click a token chip to drop it in at the cursor — no need to type the
  braces. Built-in tokens are **amber**, your personal ones **cyan**, and
  the **`{LOG}`** action token is **yellow** (it lights up only when your
  cursor is in a macro's text field — it doesn't belong on the live send
  line).

**3 — From a logger over TCI.** A TCI logging/contest program can key CW
through Lyra — see [CW keying over TCI](#cw-keying-over-tci).

**Break-in (Settings → CW):**

- **QSK** (default) — full break-in: the gateware keys the carrier and you
  stay on receive *between* elements, so you hear the band right up to the
  next dit. The panadapter stays on the RX waterfall and you can watch
  your own dits/dahs land on the marker.
- **Semi** — the radio holds transmit through the character and drops back
  to RX after a short hang.
- **Manual** — you hold a foot switch (PTT) to put the radio in transmit
  and key with your paddle inside it; release the foot switch to return to
  RX.

**Sidetone level** — the **CW MON** slider on the **Audio panel** (it
appears only in CW) sets how loud you hear your own keying in the radio's
headphone jack. It is separate from the **MON TX** monitor used for SSB.

### Reading CW — the RX decoder

Lyra has a built-in CW reader — this stays in Lyra (it is **not** an Apps
companion). Click the **CW Dec** chip on the top toolbar
to pop open the floating **CW Decoder** (it floats and remembers where you
put it). It reads **only in CWU/CWL** — outside CW the detector controls
dim and a "switch to CW to decode" note shows.

The panel has three **Engine** chips:

- **Classic** — a faithful port of **fldigi's** CW receiver (the W1HKJ
  open-source Morse engine). If you know fldigi's CW behaviour, this
  is it. **v0.25.38 does not change Classic.**
- **DeepFist** — neural decoder by **Brent Crier (N9BC)**. Since
  **v0.25.38** it searches only within **±80 Hz of your CW Pitch**, so
  a louder neighbour is not copied instead. Put the beat note on your
  pitch (same as Classic). Characters **print sooner**: a letter is
  committed once **two consecutive decodes agree**, still capped at
  the old delay so a disagreement cannot stall the copy.
- **Auto** — uses DeepFist while the keying is solid and falls back
  to Classic through a fade.

If DeepFist's model is missing, the panel stays on Classic and shows
"model not found". The detector knobs below are Classic (fldigi)
controls; they hide while DeepFist is selected.

> **Quick copy — the 60-second recipe.** The one thing that matters is
> putting the signal *on your pitch*; the rest is defaults.
>
> 1. **CW Dec** chip → set mode **CWU/CWL**.
> 2. **Land the note on your CW pitch** — by ear, or turn on the
>    [zero-beat needle](#zero-beat-markers--dead-tune-a-carrier) and centre
>    it. There's **no AFC**, so this is the whole game — a signal on pitch
>    copies, off-pitch doesn't.
> 3. **Set Speed** near the fist (≈18 rag-chew, 30+ contest) and leave
>    **Tracking on** — it learns and follows the real speed from there.
> 4. **Only if copy is rough:** narrow **Bandwidth** to ~80–100 Hz to shake
>    a close neighbour; flip **Matched filter** on for a steady signal in
>    QRM; turn **Squelch** on and set it (watch the **Signal bar**) just
>    under the signal peaks to kill `*` noise between stations.
> 5. **Answer in one move** — double-click their call in the text → **His
>    call**, and a `{CALL}` "Reply" macro is ready. Turn on **Match TX speed
>    to RX WPM** to send back at their pace.

**Tune the signal onto your CW pitch.** The decoder listens at the same
single **CW Pitch** the rest of the radio uses, so just put the signal's
beat note where you normally hear it and the decoder is on it. There is
**no AFC** (same as fldigi) — you tune the signal to your pitch and it
copies at that pitch; the **Bandwidth** control gives you the tolerance
for small drift.

**The text pane.** Decoded characters scroll live, and the pane
**auto-scrolls** to keep the newest text in view. The **WPM** readout (top
right) shows the speed it's tracking (it seeds from your **Speed** setting
and, with **Tracking** on, follows the sender's real fist). **Decoding**
toggles the reader; **Clear** wipes the pane. Under **Display** you can set
the **font size** and pick a **text colour**. An unrecognised element
string prints as `*` (fldigi's "noise" character) rather than a wrong guess.

**Grab a call or name into your macros.** Worked a station you want to
answer? Pull their call straight out of the decoded text:

- **Double-click a word** → it goes to **His call**.
- **Right-click a word** → a menu offers **→ His Call** or **→ Name**.
- Or drag-select and click the **→ His Call** / **→ Name** chips.

That fills the CW console's **contact row**, so a "Reply" macro built from
`{CALL}` / `{NAME}` instantly addresses that station — no typing. And if the
**[SDRLogger+ Combo link](#sdrlogger-combo-link)** is on, that same grab is
pushed to SDRLogger+: the call drops into its log entry, its callbook lookup
fires, and the operator's first name comes back to fill your `{NAME}` token
— so one double-click on the decoded call sets up both the reply *and* the
log.

**Match TX speed to RX WPM** (under **Keyer**) — turn this on and your
keyer's send speed follows the speed you're *copying*, so you answer at the
other operator's pace automatically. The current keyer speed shows beside
it.

**The detector knobs.** These are exactly fldigi's CW controls — nothing
more, nothing less. The shipped defaults (Speed 18, Tracking on, Matched
filter off, Bandwidth 150 Hz, Squelch off) are fldigi's own defaults and
copy well on typical signals; reach for the rest only when copy is rough:

- **Speed** — the WPM the decoder *starts* from, set with the **± chips**
  (or type a value). It's a seed, not a lock: with **Tracking** on the
  decoder learns the sender's real speed from the first few characters and
  the header **WPM** follows. Set it near the signal you're working (say 18
  for a rag-chew, 30+ for contest CW) so it locks in faster.
- **Tracking** — the adaptive speed follower. **On** (default) the decoder
  measures dot/dash lengths from validated element pairs and tracks a
  drifting or uneven fist automatically — the right setting for hand-sent
  CW. Turn it **off** to pin the decoder to your **Speed** value when you
  want it to ignore a ragged or interfering fist.
- **Matched filter** — swaps the decoder's front-end low-pass for a tighter
  **matched filter** whose bandwidth follows the speed (fldigi sizes it at
  5 × WPM). **On** gives cleaner element edges and better copy on a single
  steady signal in QRM; **off** (default) uses the plain **Bandwidth**
  filter, which is more forgiving of drift and speed changes. When it's on,
  the Bandwidth slider reads **"auto"** because the filter width is derived
  from the speed.
- **Bandwidth** — the width of the detection low-pass, in Hz (default 150).
  Narrow it toward ~80–100 Hz to reject a close neighbour and tighten the
  spacing between letters; widen it for fast CW or a drifting signal.
  Disabled while Matched filter is on.
- **Squelch** — an on/off **chip** plus a level slider. Off (default) the
  decoder always tries to copy. On, it gates on fldigi's own signal metric
  (an SNR-style 0–100 reading): raise the level to stop it printing `*`
  noise between stations, lower it if a weak signal isn't being read. The
  slider is greyed while the chip is off (no squelching — the decoder runs
  wide open). Because that metric is measured *against the noise floor*, one
  setting holds across bands — it's already "auto-levelling," so a value that
  works stays working when the band noise rises or falls.
- **Signal bar.** Just under the slider is a live **Signal** meter — the cyan
  fill is the decoder's current SNR reading, and (when Squelch is on) the amber
  tick marks your threshold. This is the tool for setting the level: watch the
  bar while a signal comes and goes, then set the threshold **just under the
  signal peaks** so it clears the between-station noise without choking the
  copy. (Keep it a touch low — the same signal that feeds the print also feeds
  the speed tracking, so too-high a squelch starves both.)

> **Tip.** There's no AFC — tune the signal onto your CW pitch on the
> panadapter and leave it there; **Tracking** handles fist and speed, and
> **Bandwidth** gives you the tolerance for small drift.

---

## Tuner (manual ATU memory)

If you run a **manual antenna tuner** (the kind you set by hand with
Input / Output / Inductor controls), the **Tuner** panel remembers your
settings so you can return to a known-good match without starting from
scratch. Open it with **Tuner** on the top row, or **Tools ▾ → Tuner**. It's a floating
panel; drag it anywhere. (Pure tuning memory — it doesn't drive or read your
tuner, it just remembers what *you* dialled in.)

**Pick your antenna.** Three antenna slots across the top — **Beam /
Dipole / Vertical** by default; rename any of them (Settings → Tuner) to
match your station. Pick the one you're using; each antenna keeps its own
set of saved points.

**Live SWR.** The pill in the header shows your real **SWR** while you
transmit, colour-coded — **green** ≤ 1.5, **amber** 1.6–2.4, **red** ≥ 2.5
— so you can watch the match as you adjust the tuner. It reads "—" until
you key up. The **Meter** panel also shows SWR on transmit (larger needle
/ bar) if the Tuner pill is hard to read.

**Reading the panel.** The big tiles show the **Input / Output / Inductor**
settings for the nearest stored point to where you're tuned:

- **Green "exact match"** — you're sitting on a saved frequency; the tiles
  are exactly what you set last time. Dial in those three numbers and you're
  matched.
- **Amber "nearest …"** — you're between saved points; the tiles show the
  closest one, with a **±x.x kHz** badge telling you how far off it is
  (**+** = the saved point is *above* you on the band, **−** = *below*). It's
  a starting position — set those numbers, then fine-tune to your SWR.
- The list below shows just the points that **bracket** your dial — the one
  just below and the one just above (and the exact one if you're on it). No
  endless scrolling: the complete table lives in **Settings → Tuner**.

**Saving a point.** When the amber banner says nothing's stored near you (or
you've improved a match), click **Store this freq** (or **Add current
freq**), type your Input / Output / Inductor numbers (whatever your tuner
shows — they're free text), and **Save**. Storing on a frequency you already
have overwrites that point.

**Editing / deleting.** Click **✎** to edit. Then **click a single row** to
make just that row editable (so you can't fat-finger a neighbour); change a
cell and click away to save. The **−** button on that row asks **✓ / ✗**
before it deletes. For bulk maintenance — add, rename antennas, delete,
clear, or set the "nearest match" window (how close counts as *exact*) — use
**Settings → Tuner**.

**Collapse** (**▸ / ▾**) tucks the panel down to just the SWR pill and the
match tiles for a compact at-a-glance reminder.

> The match is by **dial (carrier) frequency** — it reads the same in USB or
> LSB, which is correct: an antenna tuner matches the RF frequency, not the
> sideband.

---

## Frequency calibration (WWV / time station)

Your radio's reference oscillator (the HL2's TCXO) is a hair off, so a signal
on a *known* frequency lands a few hertz from where the dial says. Frequency
calibration measures that error against a rock-solid reference — a time
station like **WWV**, **WWVH** or **CHU** — and nudges every RX **and** TX
frequency by a tiny factor so the dial reads true.

> **`1.00000000 = no correction`** — exactly how the radio tunes out of the
> box. You can always get back there, so you can't paint yourself into a
> corner. Most HL2 boards are within a hertz or two on the HF bands and never
> need this; it's here for the operator who wants the dial spot-on, or who
> works a mode where a few Hz matters.

There are two ways in, and they run the **same measurement** — pick whichever
you like:

### The guided panel (Freq Cal chip)

Open **Tools ▾ → Freq Cal** on the top row. A floating instrument appears:

1. **Tap a time station chip** (only the ones your region can actually hear
   are shown — see [Band plan (Region)](#band-plan-region)). Lyra saves your
   current dial and mode, switches to **USB**, and tunes about 1 kHz below the
   carrier so you hear it as a steady ~1 kHz tone.
2. Watch the **hero readout**: the carrier marker walks across a centre-null
   scale and the big **"Hz off"** number colours green as the error nulls
   toward zero. `SNR ✓` means the carrier is strong enough to trust.
3. Press **Apply** to take the suggested correction. **Stop** (or closing the
   panel) puts your dial and mode back exactly where they were.

### Settings → Calibration (no visual)

Same flow without the moving dial, plus the manual controls:

- **Time station** dropdown — pick one and Lyra auto-tunes USB and starts
  measuring, just like the panel. Or type an **exact frequency** by hand for a
  station that isn't listed.
- **Measure** arms/disarms; **Apply suggested correction** takes the reading.
- **Set correction** — type a factor by hand (e.g. copy a known-good value
  from another app as a starting point).
- **Reset to 1.0** — always returns to how the radio tunes today.
- **Restore previous** — one-level undo of the last change.

### Good to know

- **USB on every band.** Use USB even on 2.5 / 5 MHz where you'd normally run
  LSB. WWV is AM, and calibrating in USB on every band keeps the sign of the
  correction consistent.
- **Filter and sample rate.** Use a normal SSB filter (**RX BW ≈ 2.4–4 kHz**)
  so the ~1 kHz carrier sits well inside the passband — a tight CW filter can
  clip it. **Sample rate makes no difference**: the measurement reads the
  demodulated audio, not the raw spectrum.
- **No Reset needed to re-calibrate.** Apply *composes* onto whatever
  correction is already in effect, so measuring again from a non-1.0 factor is
  exact in one shot — it won't push you back toward 1.0.
- **Restore previous holds one level.** It remembers the single value in effect
  before your last change. Reset moves your current correction *into* that slot
  (it doesn't erase it), so Reset then Restore-previous brings it back — but a
  Reset followed by a fresh Apply overwrites the slot with 1.0.
- **The correction is stored per install** and applied inside the one frequency
  choke point every tune path funnels through, so RIT/XIT, CTUN, split and
  PureSignal all track it automatically.

> Right-click the **Freq Cal** chip for this help.

---

## Profiles (TX/RX chain presets)

A **profile** is a named snapshot of your operator TX/RX *signal chain* —
recalled as a single unit so you can flip between, say, an SSB-voice
setup and an FT8/digital setup without re-touching a dozen controls. This
is the openHPSDR "TX profile" idea, done Lyra-native.

**What a profile stores:** RX bandwidth, TX bandwidth + the BW-lock,
**RX filter low** and **TX filter low** (separate; the lock keeps them
equal while it is on); mic source, mic gain, 20 dB mic boost; the Tune-drive
toggle + tune-drive %, and the TX drive level (your power knob); the TCI
RX and TX gains; the **VAC source** (VAC1 enable, auto-enable-for-digital,
and the VAC RX/TX gains); AGC mode (not used while AGC is remembered for
each band and mode); auto-mute-on-TX; and the TX
safety-timeout (minutes + bypass). Because mic source *and* VAC enable are
both stored, one profile can flip you from a TCI/voice setup to a
VAC/digital setup as a unit — see
[Digital modes over VAC](#digital-modes-over-vac-virtual-audio-cable).

**What a profile deliberately does NOT store:**

- **The operating mode / sideband.** A profile is a pure signal chain —
  recalling one (manually, at startup, *or* via auto-recall) **never
  changes your mode or which sideband you're on**. It applies the chain
  and leaves you exactly where you were tuned.
- **Safety / input-method settings that are global by design:** PA enable,
  hardware-PTT-input enable, and the space-bar-PTT toggle all live in
  [Settings → Hardware](#settings--hardware) and are *never* swept by a
  profile (you don't want a recalled preset silently arming your PA or
  changing how you key).
- **EQ, Speech, the Combinator and Plating** now ship as live TX DSP panels
  (see [TX DSP rack](#tx-dsp-rack-eq--speech--combinator--plating)), but
  their settings are **not yet swept into profiles** — that field lands
  with a future profile update, and older saved profiles migrate forward
  automatically. A separate monitor output remains **reserved** for the
  same reason. (VAC1 and VAC2 enable, auto-digital, gains, and latency
  are stored in the profile. Audio *device* names stay global station
  setup, not per-profile, since they're machine-specific.)

### The Profiles dock (front panel — quick recall)

A small dockable bar (show/hide it from the window's dock menu, like the
TX or Display panels). Hover the name, picker, modified dot, or Save and
the [parked Help balloon](#tooltips) explains that control. It has just
three things:

- **Profile dropdown** — pick a saved profile to recall it instantly.
- **● modified dot** — lights **orange** when your live chain differs from
  the active profile (i.e. you've changed something worth saving); grey
  when they match. Hover it to see which profile it compares against and
  **what changed**, with the saved value and the value now.
- **Save** — opens the **Save Profile** dialog: either *overwrite the
  active profile* with your current settings, or *give it a new name* —
  and (optionally) tick which **mode family** should auto-recall it. That
  last part means you can set up a chain for the mode you're on and save
  it as a brand-new bound profile without ever opening Settings.

### Closing Lyra with unsaved changes

If the dot is orange when you close Lyra, it asks before it exits. It
lists what changed, for example `TCI RX-out gain: -40.0 dB → -25.0 dB`.

- **Save** — update the active profile.
- **Save as new…** — keep the active profile as it was and store the
  current settings under a new name. Use this when you changed mode and the
  settings belong to a different kind of operating.
- **Don't save** — exit. The saved values come back the next time the
  profile loads.
- **Cancel** — stay in Lyra.

Lyra does not ask while you are transmitting, when Windows is shutting
down, or when no profile is active.

### Settings → Profiles (the full editor)

The complete manager lives in **Settings → Profiles**:

- A **list** of your profiles — each with a **radio button**; click one to
  select it. The active (on-air) profile shows a green **`ACTIVE`** badge;
  the startup default is tagged `[default]`.
- **Save** (overwrite active), **Save As…** (capture current settings to a
  new name), **Load** (recall the selected profile), **Rename…**,
  **Delete**, and **Set Default**. Bind FM / CW / … in the table below if
  you want that family's chain every launch. **Set Default** is only the
  last fallback — see [What happens at startup](#what-happens-at-startup).
- A status line showing the active profile and a `● modified` flag.
- **View & quick edit** — under the list, a panel shows the selected
  profile's core chain (**RX/TX bandwidth**, **RX low**, **TX low**, **Lock TX/RX BW**,
  **mic source / gain / boost**, **AGC**, **Leveler**, **PHROT**,
  **auto-mute on TX**). Change any of them and click **Apply changes** to
  save them back into that profile; **Revert** discards your edits. A
  `● You have unsaved changes` notice appears while edits are pending. This
  edits the **saved** profile only — it does **not** change what's on the
  air; click **Load** to apply it live. **RX low** and **TX low** are
  stored separately. With the lock checked they stay equal, and turning
  the lock on copies the RX low into the TX low. With the lock off a
  profile can hold different lows (TX at 50 Hz, RX at 150 Hz). An older
  profile that only stored one low loads that value on both sides.
- **Auto-recall by mode family** — one dropdown per family:
  **CW, SSB, Digital, AM, SAM, DSB, FM**. Bind a profile to a family and
  it's recalled automatically whenever you switch into a mode in that
  family. Sidebands collapse on purpose — **USB and LSB both map to SSB**,
  **CWU/CWL → CW**, **DIGU/DIGL → Digital** (the chain is identical
  regardless of sideband), while AM / SAM / DSB / FM each stand alone. Set
  a family to **(none)** to disable auto-recall for it.
- **Companion app** — optionally launch a digital-mode program (VarAC,
  MSHV, WSJT-X, …) when you **explicitly select** this profile from the
  front dock or the **Load** button. Tick **Launch a program when this
  profile is selected**, set a friendly **name**, **Browse** to the
  `.exe`/`.bat`/`.cmd`, add any command-line **arguments**, and a **start
  delay** (a couple of seconds lets Lyra's CAT server and VAC come up
  first). **Test launch** tries it now. It fires *only* on an explicit pick
  — never on the mode-family auto-recall above, and never at startup — and
  it never closes the app for you when you switch away (close it yourself).
  This binding is **per-PC only**: it lives on your machine, is never
  written into the profile, and is never exported in a shared `.lyra` — a
  shared profile carries the DSP chain only, never "run this program."

### How to create a profile

A profile is a **snapshot of the chain that is on the air right now**.
Set Lyra the way you want to operate, then save that snapshot under a
name. Mode is **not** in the snapshot — pick USB / FM / DIGU first if
you care which family you bind to.

1. **Show the Profiles dock** (window dock menu — same place as TX /
   Display) or open **Settings → Profiles**.
2. **Dial the live chain** — mic source and gain, RX/TX bandwidth and
   lock, AGC, VAC on/off and gains, Tune-drive, TX drive, auto-mute on
   TX, safety timeout. Use a dummy load if you need to hear TX. EQ /
   Speech / Combinator / Plating are **not** in the profile yet; leave
   those as panel settings.
3. **Give it a name:**
   - Dock **Save** → type a **new name** (do not overwrite unless you
     mean to replace the active profile). Optionally tick a **mode
     family** so that family auto-recalls this chain.
   - Or Settings → Profiles → **Save As…** (same capture, from the
     full editor).
4. **Bind it** (if you skipped the tick in step 3): in Settings →
   Profiles, use **Auto-recall by mode family** — e.g. map **SSB** to
   your Voice profile and **Digital** to your FT8 profile.
5. **Optional:** **Set Default** only if this should be the first-run
   fallback when nothing else applies. Day-to-day startup prefers a
   family binding, then last-used — see below.
6. **Check it:** change something on the air (the dock **●** goes
   orange), then pick the profile from the dropdown or **Load**. The
   chain should snap back. **Do not Load while keyed.**

To **copy** an existing profile, Load it, tweak, **Save As…** under a
new name. To **update** one you already use, Load it, tweak, dock
**Save** → overwrite the active name (or Settings **Save**).

First-time Voice vs Digital pair: build Voice on USB with your mic,
save as `"Voice"` bound to **SSB**; switch to DIGU, set TCI/VAC and a
wider filter, save as `"Digital"` bound to **Digital**. After that,
USB ↔ DIGU swaps the whole chain and leaves your frequency alone.

### What happens at startup

Mode is restored from prefs first (USB, FM, …). Then Lyra loads **one**
profile, in this order:

1. **Mode-family binding** — if last session left you in FM and FM is
   bound to an FM profile, that profile loads (Default can stay an SSB
   chain; it does not override the binding).
2. **Last used** — the profile you last loaded, if it still exists.
3. **Set Default** — only when there is no binding and no last-used
   name (typical first run).

A mode-family binding also fires when you **change** mode during the
session. It does **not** re-fire just because startup already restored
that same mode.

### Good to know

- **Recall is blocked while transmitting.** Loading a profile is a no-op
  while you're keyed — Lyra never switches mic source or bandwidth mid-TX
  (the same safety rule that governs every chain change). Drop PTT, then
  recall.
- **Switching is always operator-driven** — you Load from the dock,
  change mode into a bound family, or get the startup pick above.
  Lyra never picks a profile based on who you're working.
- A typical setup: a **"Voice"** profile bound to SSB (your mic, mic gain,
  speech bandwidth) and a **"Digital"** profile bound to Digital (TCI mic
  source, flat gain, wide filter) — then changing mode from USB to DIGU
  flips the whole chain for you, but leaves you on the frequency and
  sideband you chose.

---

## Auto-starting apps at launch

**Settings → Hardware → "Startup — launch apps when Lyra opens"** lets you
have companion programs open automatically after Lyra is ready (FFTW
cache loaded, radio layer up, CAT / TCI listening). They do **not**
launch during the first-run "optimizing" splash.

- **SDRLogger+** — Lyra's companion logger. If it's installed, the status
  reads *installed* and you can tick **Auto-start with Lyra**; the button
  launches it now. If it isn't installed, the button opens the download
  page so you can grab it.
- **Two generic slots** — tick the box, **Browse** to any program
  (`.exe`/`.bat`/`.cmd`), and it starts with Lyra too.

These are **per-PC** settings, kept on your machine and never written into
an exported profile. Launches are fire-and-forget — closing Lyra never
closes the apps; close them yourself. (This is separate from the per-profile
**Companion app** above, which fires only when you *select* that profile,
and from **Settings → Apps**, which is the named list behind the header
**Apps** chip.)

---

## Solar / Propagation panel

A compact strip showing current **HF propagation** conditions from
[HamQSL](https://www.hamqsl.com/) (N0NBH's solar data):

- **SFI** (Solar Flux Index), **A** (A-index), **K** (K-index) — each
  colour-coded green / amber / red so you can read conditions at a glance
  (higher SFI is better; lower A and K are better). Hover the **SFI**,
  **A**, or **K** box for the full picture — sunspot number, X-ray level,
  solar wind, and when HamQSL last updated. That tip pops **just under
  the box**, not in the parked Help balloon.
- **An 8-band heat-map** — `80` through `10` m, each tinted **green
  (Good)**, **amber (Fair)**, or **red (Poor)**.
  Hover a band and the rating pops **just under that chip** (Good / Fair /
  Poor, day or night). **Click a chip** to tune **VFO A** to
  that band's current stored frequency (the slot the Band panel would
  land on). It does not step the 1 / 2 / 3 stack. **160 m** and **6 m**
  stay on the Band panel; HamQSL has no prediction for them, so they
  are not shown here.

The ratings are shown for **your current day or night** — Lyra works out
whether it's daylight at your location and picks HamQSL's day or night
figures accordingly. For that to be right, set your **grid square** (or
manual lat/lon) in
[Settings → Hardware → Operator / Station](#operator--station); without a
location it assumes daytime.

The data is fetched when Lyra starts and refreshed about every 60 minutes
(hourly, matching HamQSL). The day/night split updates on its own as the
sun rises and sets. It's read-only and needs no account or key — just an
internet connection. If
the feed can't be reached, the last-known figures stay on screen and the
SFI tooltip notes the error.

**NCDXF beacon auto-follow.** The **Follow** button on the right of the
panel lets you chase a single NCDXF beacon station through the rotation.
Pick a station (e.g. **4U1UN**) from the dropdown and Lyra automatically
tunes (in CW) to whichever of the five beacon bands that station is
transmitting on *right now* — 20 → 17 → 15 → 12 → 10 m — re-checking every
second and hopping with it through the 3-minute cycle. It's a quick way to
hear how one station is propagating across the bands. Set it to **Off** to
stop; your choice is remembered between sessions. (While following, Lyra
re-tunes on its own, so manual tuning won't "stick" until you turn Follow
off.)

If you don't want the panel, close it like any other (the **View** menu
re-opens it). It's a dock — drag, float, or tab it wherever you like.

---

## Weather alerts

Lyra can watch for nearby **lightning**, high **wind**, and **severe-storm
warnings**, and show flashing badges in the header so you know to think
about your antennas. Turn it on and configure it in
**[Settings → Weather](#settings--weather)**.

> ⚠ **Advisory only.** These alerts are a convenience, **not** a substitute
> for official warnings or your own judgment. You must accept a short
> disclaimer before enabling them.

**What you'll see** — badges appear toward the right of the header when an
alert is active, and **flash** on the most serious tier:

- **⚡ Lightning** — shows the closest strike distance + compass bearing.
  Yellow ≈ far, orange ≈ mid, **red = close** (flashing).
- **💨 Wind** — shows gust (or sustained) speed. The badge appears only
  once wind **reaches the thresholds you set** (Settings → Weather):
  **orange** when sustained or gust crosses your value, **red = extreme**
  (your value + 15, flashing). In calm air below your thresholds there's
  no wind badge at all.
- **⚠ Severe** — an NWS thunderstorm/severe warning is active (red,
  flashing). Hover for the headline.

**Where the data comes from** depends on which sources you enable
(Settings → Weather): **Blitzortung** (global lightning, free),
**NWS / weather.gov** (wind + severe + live station wind, free, US), and
your own **Ambient Weather** or **Ecowitt** station (needs that account's
keys). Lyra needs your **location** to know what's "nearby" — set your
grid square in [Settings → Hardware → Operator / Station](#operator--station).

**Notifications** — optionally a desktop pop-up and an audible chime when
an alert first crosses a tier (with a cool-down so it doesn't nag). Lyra's
own weather pop-ups are titled **"Lyra — …"** so you can tell them apart
from other notifiers (your Ambient app, a Windows weather widget, etc.).
The wind pop-up only fires when your **local** readings cross your
thresholds; an area **NWS High/Extreme Wind Warning** pops a toast only if
you opt in (**"Pop NWS High/Extreme Wind Warnings"**, off by default — the
badge still reflects it either way). Toggle the desktop/chime options in
Settings → Weather, and use **Send test alert** there to see the badges
light up.

---

## Updates

Lyra checks GitHub for new releases so you don't miss one.

- A quiet check runs a few seconds after launch. If a newer version
  exists, you get a one-time pop-up (**Open release page / Remind me later
  / Skip this version**) and an **⬆** indicator stays in the toolbar.
- Check whenever you like: **Help → Check for Updates…**.
- Downloads are on the project's GitHub Releases page; grab the new
  installer and run it over the top.

---

## Backing up & sharing your settings

Everything lives on the **Settings → Backup & Restore** tab (the File menu's
**Export settings…** / **Import settings…** do the same jobs).

Lyra can save your **entire configuration** — panel layout, saved layouts,
and every preference (visuals, mode/bandwidths, TX chain, CW, spots,
weather…) — to a single portable `.lyra` file, and it keeps **automatic
dated snapshots** so you always have a known-good setup to fall back to.

**Export** — *Export to a file…* writes a `.lyra` you choose. Keep it as a
backup, or hand it to another operator for your exact setup.

**Snapshots** — Lyra drops an **automatic snapshot every N launches** (set
the cadence and how many to keep on the tab; 0 launches turns auto off).
*Save snapshot now…* takes one on demand and lets you name it — named
snapshots are kept until you delete them; automatic ones roll over. Pick one
from the list and **Restore selected…**, **Export selected…** (copy it out to
a USB stick or cloud folder), or **Restore from file…** for a `.lyra` you
saved earlier.

Snapshots live in your Windows app-data folder — the tab shows the exact
path and an **Open folder** button. Crucially, that folder **survives an
uninstall / reinstall** (and the registry reset), so if Lyra ever gets wiped,
do a fresh install, go to Backup & Restore → **Restore from file…**, and pick
your last snapshot out of that folder to get your setup back. (Copying that
folder somewhere safe now is a good habit.)

**Selective restore — the important part.** Restoring doesn't have to be
all-or-nothing. When you restore, Lyra shows a **checklist of sections**
(Audio & VAC, TX audio chain, CW, Calibration & meters, Spots, Display,
Panel layout, and so on). Tick only the groups you want back; everything
unticked stays exactly as it is now. So if a change to one subsystem went
sideways, you can roll back **just that part** without disturbing the rest.
(Panel layout is unticked by default, since restoring it rearranges your
window.)

**Safe to share.** A backup never includes your **radio's address** or the
**graphics backend** — those are per-machine, so a file is always safe to
move to another PC or send to a friend.

**Share just a layout.** The same tab has a **Share a layout** group for when
you only want to pass along your *screen arrangement* — where the panadapter,
meters, tuning, and other panels sit — not your settings. **Export layout…**
saves it to a small **`.lyralayout`** file (post it with a screenshot on
Discord, or email a friend your setup); **Import layout…** drops a
`.lyralayout` someone sent you straight onto your screen. Only the layout
travels — never your settings, radio address, or window size — so a shared
layout lands cleanly on any display. Importing applies it live; use **View →
Layouts → Save current layout to** a slot afterward if you want to keep it.

---

## Operating with an external amplifier (hot-switch protection)

If you're driving an external solid-state HF linear amplifier from
the HL2, **read this section first.** Hot-switching — applying RF
into a T/R relay that hasn't finished switching — can destroy a SS
linear's PA. Lyra has two layers of protection against this; they're
load-bearing, not cosmetic, and the defaults are chosen for typical
1 kW SS HF linears.

### How the two layers compose

| Layer | Knob | What it does |
|---|---|---|
| 1. **Scheduling** | RF Delay (default 50 ms) | After the wire-MOX bit goes hot, Lyra waits 50 ms before allowing any RF onto the antenna. Gives the external amp's T/R relay time to fully close. |
| 2. **Amplitude shape** | Fade-In Duration (default 50 ms) | Even WITHIN the RF Delay window, the host-side I/Q amplitude rises smoothly from zero via a cos² envelope. Redundant protection against any residual MOX-bit / relay timing skew. |

Both knobs live on **[Settings → TX](#settings--tx-mic--alc--leveler-tr-sequencing--cos-fade)**.

### Protocol 2 radios (Brick, ANAN): key-up

On a Protocol 2 radio Lyra also protects the **release**. When you
un-key, the transmit signal fades to zero over 10 ms and Lyra keeps
transmit on until that faded tail has reached the radio (about
50–70 ms in all). Only then does the radio drop transmit and its PTT
line to the amplifier, so the amplifier's relay opens with no RF
present. This matters most with a steady carrier (**Tune**, **2-tone**);
on voice you have normally stopped talking before you release. There
is no setting for it. The log shows *TX: keyup fade + drain N ms before
transmit drops* on each release. Added in v0.25.50.

### Workflow before the first on-air keying

The discipline that's saved more amps than anyone wants to admit:

1. **Dummy load on the antenna port.** Until you've confirmed the
   full chain works the way you expect, the HL2 talks to a 50 Ω
   resistor, not your antenna. A dummy load tolerates hot-switching;
   a relay-bypassed antenna won't.
2. **External amp OFF / bypassed.** First-RF goes to the dummy load
   straight from the HL2's on-board PA (a few watts). Confirm
   wattmeter behaviour, panadapter trace, and that TUN / MOX both
   ramp cleanly.
3. **PA Enable OFF in [Settings → Hardware → Transmit](#transmit-pa-enable--safety-timeout--hardware-ptt).**
   Run through your keying ergonomics first — TUN button, MOX
   button, space-bar, drive-slider movement — with **no actual RF**.
   You should hear the HL2 relays click and see the wire-MOX state
   flip; the wattmeter should read zero.
4. **PA Enable ON, Drive low (5–10 %).** Key TUN once. Watch the
   wattmeter trace ramp up smoothly over ~50 ms, hold steady, then
   ramp down smoothly. **No clicks, no spikes** at either edge.
5. **Verify your [Settings → TX](#settings--tx-mic--alc--leveler-tr-sequencing--cos-fade) values match your amp.**
   The defaults are bench-safe for typical 1 kW SS linears.
   If your amp's documentation specifies a T/R relay settle time
   greater than 30 ms, **leave RF Delay and Fade-In Duration at
   their defaults or HIGHER**. Only consider lowering them if your
   amp's spec explicitly says it can handle a faster onset (e.g.
   QSK-rated amps with vacuum relays).
6. **External amp ON / inline.** Re-do the TUN test with the amp in
   line, still on the dummy load. Confirm the amp keys and reads
   the right output for your drive level. Watch for any sign of
   relay arcing or other distress.
7. **Antenna connected.** Final step. By the time you reach this,
   the chain has been verified end-to-end.

### What to tune (and what NOT to tune)

| If you're seeing… | Tune this | NOT this |
|---|---|---|
| Amp T/R relay arcing on key-up | **Space MOX Delay** (and Fade-Out Duration must stay ≤ Space MOX Delay) | Don't touch RF Delay — keyup arcing is a different problem from keydown hot-switching |
| Amp shows symptoms of hot-switching on key-DOWN | **RF Delay** (raise it) — match your amp's T/R relay settle spec | Don't reduce Fade-In Duration as a "fix" — it's the second protective layer |
| Audible click in your monitor at keydown | **Fade-In Duration** — should be ≥ ~30 ms for clean SSB-band sound | Don't extend RF Delay just to remove a click — that's the amplitude envelope's job |
| Audible click in your monitor at keyup | **Fade-Out Duration** (raise it up to Space MOX Delay) | Don't extend Space MOX Delay just for a click — that lengthens the re-key window too |

### When Lyra is killed mid-transmit (process crash, power glitch)

The HL2 gateware has its own watchdog: no EP2 keepalive frames for
N seconds (gateware-specific, typically ~1 sec) → gateware drops PA
bias. This is your last-resort safety if Lyra dies while keyed.

**But it's slow.** A second of stuck carrier into an antenna is
enough to embarrass yourself or worse. The discipline above —
dummy-load → external-amp-off → progressively widen — exists
because the gateware watchdog isn't fast enough to substitute for
operator-side discipline.

---

## Settings → Hardware

The **Hardware** tab (Settings — **Ctrl+,**) holds your station identity
and connects to the radio + optional station hardware.

### Operator / Station

Your identity and location, used by the weather alerts (and, in time, the
solar panel and logging):

- **Callsign** — your call (stored uppercase).
- **Grid square** — your Maidenhead locator (e.g. `EN82`, `EN82dk`). When
  it's valid, Lyra computes your latitude/longitude from it — shown live
  in **Computed lat/lon**.
- **Manual lat / lon (°)** — a fallback if you'd rather not use a grid (or
  don't have one). Used only when the grid is blank/invalid.

Grid wins when it's valid; otherwise the manual lat/lon is used. Either way
that's the location the weather sources use for "nearby."

### Band plan (Region)

**Region** — your IARU region (**US / IARU Region 2**, **IARU Region 1**,
**IARU Region 3**, or **None**). This selects which amateur band-plan the
panadapter overlay draws. Set it to **None** to turn the whole overlay off.

**Country** — an optional refinement under Region, for the bands where a
country's allocation differs from its IARU region (today this is **60 m**).
Leave it on **Auto (use region)** and you get the region default; pick your
country to override just the bands that differ:

- **Auto** — US gets the five fixed **60 m channels**; IARU R1 / R3 get the
  contiguous **WRC-15 band (5351.5–5366.5 kHz)**.
- **United Kingdom** — replaces 60 m with the UK's own set of permitted
  segments (per the RSGB / Ofcom band plan), which differ from the plain
  WRC-15 band.
- **Canada** — full 160 m–6 m Canadian mode boundaries (per RAC), including
  Canada's own **five fixed 60 m channels** (Canada is in IARU Region 2 but
  channelizes 60 m rather than using the WRC-15 band).

The overlay paints a thin strip across the **top of the panadapter**:

- **Sub-band segments** — a coloured bar showing the mode allocations in
  view: **CW** (blue), **digital** (magenta), **SSB** (green), **FM**
  (orange). The label (CW / DIG / SSB / FM) shows when the segment is wide
  enough on screen.
- **60 m channel markers** — on the US 60 m band the five channels show as
  labelled **CH1–CH5** bars. The labels are always visible (the channels are
  narrow), and you can **click a channel to QSY** straight to its USB dial
  frequency.
- **Digital landmarks** — small **▼** markers at the common calling
  frequencies (**FT8 / FT4 / WSPR / PSK**), gold. **Click a marker to tune
  straight to it** (and Lyra switches to the suggested mode).
- **NCDXF beacon markers** — the five International Beacon Project
  frequencies, in cyan. **Hover one** and the tooltip shows the station
  that's transmitting *right now* (the 18 worldwide beacons rotate every
  10 seconds) — e.g. "Now: 4U1UN — United Nations, NY". Click to QSY
  there in CW.
- **Band-edge warning lines** — red dashed lines at each band's edges, so
  you can see at a glance when you're tuning toward the edge of an
  allocation.
- **License-class edges (US)** — *(optional, off by default)* amber dashed
  markers at the US phone sub-band boundaries where each license class
  (**Extra / Advanced / General / Tech**) gains privileges — e.g. the 20 m
  phone edges at 14.150 (Extra) / 14.175 (Advanced) / 14.225 (General).
  A passive reference so you can see where your class's limits fall; it's
  US-only (nothing draws for other regions). You are responsible for
  knowing your own class limits.

Each layer has its own checkbox here so you can show only what you want
(all on by default except the license-class edges). **Segment colors** —
the four swatch buttons (CW / DIG / SSB / FM) let you recolor each mode
category; click a swatch to pick a color, or choose the original color to
clear the override.

**Warn on transmit out of band** *(on by default)* — a separate safety
option, independent of the visual layers above, so turning the overlay
lines off to declutter never disables it. When you key up, if any part of
your **transmit signal** falls outside your region's amateur allocation,
Lyra shows a large, pulsing warning banner across the panadapter:

- It checks your **occupied bandwidth**, not just the dial frequency —
  Lyra works out where your signal actually reaches from your mode and TX
  filter. So a wide signal that spills past a band edge warns even when the
  carrier reads in band (e.g. a 6 kHz USB signal at 14.345 reaches 14.351,
  1 kHz over the 20 m edge, and warns — while 4 kHz at the same dial does
  not).
- It **re-checks live while you're transmitting** — if you roll the dial or
  change bandwidth mid-transmit and cross the edge, the banner appears
  immediately, and clears the moment you're back in band or un-key.
- It uses your **actual transmit frequency** — VFO B when you're in split.
- On **60 m** (channel-only in the US and Canada) it also warns when you're
  **off channel** (parked between the five channels) or when your signal is
  **too wide for the 2.8 kHz channel** — so set TX bandwidth to 2.8 kHz or
  narrower on 60 m.
- If you enable the **11 m / CB band** and tune within it, the banner stays
  silent there — you're deliberately on a non-amateur band, so Lyra doesn't
  nag you about the amateur allocations.
- On an enabled **Xvtr** slot (2 m / 70 cm / 23 cm, …) the HF amateur table
  is skipped — that table never listed VHF/UHF, so it used to false-alarm
  on every transverter key-up. The banner still fires if your signal walks
  past the slot’s RF low/high.

> The band plan is **advisory only** — the HL2 is unlocked and Lyra will
> transmit anywhere you tune; **nothing here inhibits transmit**. Sub-band
> boundaries vary by license class and country and change over time; verify
> against your own regulator. The overlay and the warning are aids, not a
> legal reference.

### Shortwave broadcasters (EiBi)

Lyra can overlay the **EiBi shortwave-broadcast schedule** on the
panadapter so you can see *who's on the air* across the SW broadcast and
utility ranges. Each station shows as a small tick + name:

- **Cyan** = broadcasting **right now** (the current UTC time falls inside
  the station's scheduled window for today).
- **Grey** = scheduled on this frequency but **off-air** at the moment
  (only shown if you turn off "Hide off-air").
- **Hover** a station for its frequency, language, target area, and on-air
  status; **click it to tune there in AM**.

Turn it on in **Settings → Bands → SW Database**:

- **Enable EiBi shortwave overlay** — master on/off (off by default).
- **Update database now** — downloads the current season's schedule
  (~3 MB) from eibispace.de. **You must do this once** before anything
  appears — the data isn't bundled (EiBi's licence is free but
  no-redistribution). Re-run it when the season changes (roughly April and
  October).
- **Load CSV file…** — the fallback if the download fails. eibispace.de's
  security certificate expires periodically, which can block the in-app
  download; when that happens, download the `sked-<season>.csv` from the
  EiBi website in your browser, then point Lyra at it with this button.
  (Lyra copies it into its own folder, so you can delete the download
  afterward.)
- **Hide off-air** — show only stations broadcasting now (on by default).
- **Show in all bands** — by default the overlay is hidden inside the
  amateur bands (so it doesn't clutter ham operating); tick this to show it
  everywhere.
- **Minimum transmitter power** — hide the weak stations; show only
  ≥50/100/250 kW transmitters to cut clutter.

> EiBi schedules are a planning aid — actual broadcasts vary with
> propagation, season, and last-minute changes. A cyan station may be
> inaudible (wrong band conditions) and you may hear stations the database
> doesn't list. Data © the EiBi project (eibispace.de).

### Radio

Find and connect to your radio — an HL2 / HL2+ (Protocol 1) or a Protocol-2
radio (BrickSDR2 / **Brick3SDR** / ANAN G2 / ANAN-10–200D P2). **Discover**
scans the LAN, **Open** connects to the selected radio (or just
**double-click** it), **Close** disconnects, and the status line shows what
you're connected to. The **connected radio is shown green and bold** in the
list, so with several radios it's obvious which one is live. Lyra remembers
the last radio and shows it here on launch. (The toolbar **▶ Start / ■ Stop**
does the same thing.)

**One radio at a time.** If the HL2 (or any other row) is already open,
**Open** will not start Brick3 until you **Close** the live radio first.
That is not a Brick3 limitation — Lyra has a single RX/TX path. Hover Open
while another radio is live: the tooltip says so; clicking Open repeats it
in the status line.

**Protocol 1 Hermes (not HermesLite)** is a Brick or classic ANAN still on
the old FPGA. **Open is refused** — that is not a bug. Flash **Protocol 2**
and Open the P2 row. Brick FPGA help: **Anton (linoobs)** on Discord. See
[Supported radios](#supported-radios).

**Multiple radios.** Keep as many radios in the list as you like and switch
between them: select one (or double-click) → **Open**; to change radios,
**Close** the current one first, then Open another. Lyra connects to one
radio at a time. To keep **separate settings per radio** (model, filter,
audio path, band memory, calibration…) use the **Rig** menu — see
[Multiple radios & switching rigs](#multiple-radios--switching-rigs).

- **Add by IP** — type a radio's address (e.g. `192.168.1.50`) and click
  **Add** for a radio **Discover** can't reach: a fixed-IP HL2, one on a
  different subnet, or a network where broadcast is blocked. Lyra sends a
  direct probe to that address and fills in the real board / gateware / RX
  count if it answers; either way the entry is added so you can **Open** it.
- **Discover** now broadcasts two ways (the limited and the subnet-directed
  broadcast), so it finds radios on networks where one form is blocked.

- **Radio lost after** (20–60 s, default **30 s**) — how long a connected
  radio may send nothing before Lyra declares it lost: closes the session,
  drops any transmission, tells CAT clients the radio is off (`PS0;`) and
  tells a Lyra-to-Lyra desk. The status bar warns in amber after 15 s
  first. Raise it if a busy or slow network gives false alarms. See
  [Radio not responding / radio lost](#radio-not-responding--radio-lost).
  This setting sits in the right-hand column, just below the Radio box.

- **Auto-start radio on launch** (checkbox, default **ON**) — when on,
  Lyra connects to the last radio automatically at startup (the historical
  behaviour). Untick it to have Lyra open without connecting; you then
  click **▶ Start** when you're ready.

- **P2 radio model** — pick the marketed model for the selected Protocol 2
  row. **Brick3SDR** is the ANAN-100D / Angelia class (2 ADC, classic Alex
  ANT 1/2/3). **BrickSDR** is Hermes-class (one ADC, fixed jack — hide the
  Alex row). **ANAN-100D** in the list is the same wire class as Brick3SDR
  if you prefer the Apache name.

- **Antenna / RX ADC / RX input / HPF bypass** — live on an **open**
  Protocol 2 radio that actually has those jacks. **RX input** (TRX /
  BYPS / EXT 1 / XVTR) **is** selectable on Brick3SDR and ANAN-100D once
  that radio is Open; it stays grey while an HL2 session is still running
  or on Hermes-class BrickSDR. **RX ADC 1 / 2** is the same: two converters
  on Brick3 / 100D / G2, one on BrickSDR. Antenna 1/2/3 can be saved before
  Open. Same ANT / RX chips live on the **Band** panel after Open.

### Transmit (PA enable + safety timeout + hardware PTT)

The deliberate-arm safety gates for getting on the air. Both are
intentionally OUT of the operating-time TX panel — they're set-and-
forget config you arm once when you're ready to transmit, not knobs
you touch between QSOs.

- **Enable PA** (checkbox, default **OFF**) — toggles the HL2 gateware's
  PA bias. With this OFF, keying MOX or TUN gives you the relay click
  and the wire-MOX state but **zero RF** (the gateware never biases
  the PA). With this ON, MOX + non-zero Drive % produces real RF. **The
  safest first-time-on-the-air bench gate**: leave OFF for relay /
  panadapter / wattmeter wiring checks; turn ON only after you're
  confident in your Drive setting, fade defaults, and amp configuration.
  Lyra defensively clears PA on every stream close and open — restart
  Lyra and PA is OFF again, no matter where you left it.
- **TX safety timeout** (spin box, default **600 s = 10 min**, range
  60 – 1200 s) — if the radio stays continuously keyed past this
  duration, the FSM auto-releases MOX through the normal keyup
  sequence (no shortcut on the wire — full TR-delay unwind, ATT-on-TX
  restore, the works). A pop-up toast notes the auto-release.
- **Bypass safety timeout** (checkbox, default OFF) — for long-form
  AM ragchews or slow CW beacons where the 10-minute default is
  genuinely too short. Bypass disables the timer entirely. **Use
  with intent** — a stuck PTT or a software fault now has no host-
  side rescue (the HL2 gateware watchdog is still in play, but
  treats EP2 keepalive as the only liveness signal).
- **Enable hardware PTT input (foot switch / hand mic)** (checkbox,
  **default OFF**) — when ticked, the HL2's hardware PTT-input pin
  is read on every status frame and an edge (press / release) is
  forwarded to MOX, so a foot switch, hand-mic PTT, or external
  mic-button keys Lyra just like the on-screen MOX button.
  **⚠ Bench-verify before enabling.** Some HL2 units (notably most
  observed HL2+ / AK4951 units) carry a non-zero PTT-input level at
  RX rest, so an always-on forwarder would mis-read it as a press
  and produce a phantom-TX surge the moment you launch Lyra.
  Default OFF lets you control when the read goes live: confirm
  with a scope or with the foot-switch unplugged that the pin
  reads stable 0 at rest, then tick this box. If your foot-switch
  press doesn't key after enabling, the issue is upstream of Lyra
  (HL2 connector / switch / cable / wiring) — Lyra can't paper
  over a dirty level at rest.
  If the PTT is **already on when Lyra connects** (foot on the switch, a
  stuck switch, a wiring fault), Lyra stays in receive: let go and press
  again. This works the same on every radio.
  **What keyed the radio?** **Help → Show Log…** has a line every time,
  for example *TX: keyed by the space bar* or *TX: keyed by a TCI program*.
- **RX resume delay after unkey** (spin box, default **50 ms**, range
  0 – 500 ms) — how long RX audio stays muted *after* you unkey, so the
  transmit tail still working through the receiver's DSP pipeline drains
  out as silence and the T/R relay settles before you hear RX again.
  Removes the "thud" and the quick echo of your own voice on unkey.
  Raise it if you still hear a bump or echo (**100 ms** cured it on an
  ANAN-200D); lower it for snappier
  break-in. **0** resumes RX instantly (the old behaviour). Works with
  the **Auto-mute RX while transmitting** option above — the auto-mute
  holds RX silent *during* TX, this delays the *return* to RX after.

> **Why these are in Hardware, not in TX:** Settings → TX is for
> *timing* knobs you might tune to match an external amp's switching
> spec. Settings → Hardware → Transmit is the *arm/disarm* surface
> for "ready to actually radiate" — different operational gesture,
> different cognitive bucket. Both honour each other: PA off ⇒ no
> RF regardless of timing, and the timing knobs are inert when PA
> is off.

### External band-following (filter board / USB-BCD)

The external filter board (OC) and the USB-BCD amp band-code output now
live on their own tab — see [Settings → Filters / BCD](#settings--filters--bcd).

### Mouse wheel and USB tuning knob

**Your normal mouse wheel needs no setting.** It tunes the VFO, zooms and
scrolls everywhere in Lyra out of the box. The two groups on **Settings →
Hardware** only adjust it, or add a separate knob.

**In the Settings window** the wheel scrolls the page. It never changes a
closed drop-down, and it changes a number box or slider only after you
click in it.

**Mouse wheel** group:

- **Snap wheel tuning to the Step grid** — default **off**. The first
  notch lands on the grid in that direction, then steps. `14.228.200` at
  500 Hz → `14.228.500` (up) or `14.228.000` (down). Off = add the step
  (`14.228.700`).
  - **VFO readout, not on a digit**, and a **USB tuning knob** → that VFO's
    Tuning **Step** (VFO A and VFO B each have their own).
  - **Panadapter wheel** → Display **Panafall** step.
  - Wheel **on a digit** always steps that digit. Panadapter **click**
    still uses Display **Exact / 100 Hz**.

**USB tuning knob (optional)** group — Windows only. **Only** for a
separate USB tuning knob that Windows sees as a mouse (the same kind of
device other HPSDR programs handle under Navigation / Raw Input). This is
**not** MIDI — for a MIDI surface see [MIDI controllers](#midi-controllers).
If you don't have such a knob, leave the whole group off.

- **Tune the VFO with a USB knob** — the on/off switch, default off. Pick
  the knob first, then tick this.
- **Device list** — every attached mouse-class device. **Pick the knob,
  never your everyday mouse.** If you pick your mouse, its wheel tunes the
  VFO instead of scrolling, and the wheel seems to stop working elsewhere
  in Lyra. **Refresh** re-scans if you plugged the knob in after opening
  Settings.
- **Knob test** — the box flashes red on each notch from the *selected*
  device, even while the switch is off, so you can find the right entry.
- **Keep the knob working when Lyra isn't the active window** — tune while
  you type in a logger. Only the knob; your mouse is unchanged.
- **Knob tunes the VFO only** (default on) — the knob doesn't also scroll
  whatever is under the pointer.

Each knob notch moves the **focused** VFO by the Tuning-panel **Step**
(CW carrier convention matches the readout), not the panadapter step.

**If your mouse wheel seems to stop working:** check this group. Untick
**Tune the VFO with a USB knob**, or set the device list back to **Select
your tuning knob…**, if it names your normal mouse.

### Diagnostics (debug log)

Lyra runs without a console window, so if something misbehaves there's no
black terminal to copy errors from. Instead, Lyra keeps a **diagnostic
log** you can read, copy, and send to us.

- **Help → Show Log…** opens the log viewer — a scrolling view of this
  session's diagnostic messages with **Copy all**, **Save…**, and **Open
  log folder** buttons. It updates live while open. On a 4K screen at
  150% Windows scale the window shrinks and moves so that button row
  stays on screen (inside the taskbar).
- **Enable verbose debug logging** (here in Diagnostics, also a checkbox
  in the log viewer) turns on detailed capture. Leave it **off** for
  normal use — the log then keeps only warnings and errors and stays
  small. Turn it **on** when you're chasing a problem: enable it,
  reproduce the issue, then Copy or Save the log.
- A copy of the log is always written to a file on disk
  (`…/N8SDR/Lyra-cpp/logs/lyra-log.txt`, reachable via **Open log
  folder**), refreshed each launch — so even a crash leaves a trace.

**To capture a log for a bug report:**

1. Open **Help → Show Log…**.
2. Tick **Verbose debug logging** (bottom-left of the viewer). Leave the
   window open.
3. **Reproduce the problem** — make it happen, and let it run for 30–60
   seconds so it's well captured.
4. Click **Save…** (pick a filename like `lyra-log.txt`) — or **Copy all**
   and paste it into your message.
5. Send the log with a one-line note of what it was doing and what you
   expected instead.

### Lyra won't start / hangs at launch — Safe Boot

Almost all "it just spins and never shows a window" cases are a **wedged
audio device** — most often a virtual audio cable (VoiceMeeter, VB-Cable)
that Windows has left in a bad state. Lyra enumerates audio devices
*before* the window appears, and a stuck device can fault right there, so
you never see anything. Lyra now guards that step and leaves a breadcrumb
in the log. There are two layers to get you back in — the first is automatic:

- **Automatic recovery (no action needed).** If a launch doesn't finish, the
  next one steps the graphics backend down to a safer one; and if startup
  *still* fails once it's reached the software renderer — meaning the fault
  isn't graphics at all — Lyra **resets just your panel layout to the
  default** and tries again. Every other setting (callsign, radio, DSP,
  profiles) is kept, and you'll see a one-time notice explaining what
  happened. This clears the most common "won't launch after an upgrade"
  case on its own; your real graphics backend is restored on the next launch.
- **Launch with `--safe`** (or set the environment variable `LYRA_SAFE=1`).
  Safe Boot uses **software graphics**, **skips audio-device enumeration**,
  **doesn't auto-connect**, and comes up in the **default panel layout** — so
  a wedged audio device, GPU driver, or a bad remembered layout can't block
  startup. It's fully non-destructive: your saved layout is left untouched
  and returns on your next normal launch. Change the offending setting, then
  restart normally.
- If it *still* won't start, the log at
  `…/N8SDR/Lyra-cpp/logs/lyra-log.txt` shows how far startup got — attach it
  to a bug report (see below).
- **Last resort — clear Lyra's saved settings** (rarely needed now that
  recovery is automatic; this forgets your layout/preferences but always
  un-sticks a bad remembered state). In a Command Prompt:
  `reg delete "HKCU\Software\N8SDR\Lyra-cpp" /f`, then launch Lyra again for a
  clean first-run. Your backup snapshots survive this — restore one afterward
  to get your settings back (the layout section stays off, so the bad layout
  won't come back with them).

The most common real fix once you're in: change your default audio device,
or restart/reset the virtual audio cable, then launch Lyra normally.

### Getting help / reporting a bug

Testers and bug reports are welcome — Lyra is in active development.

- **Discord (preferred for questions & quick help):**
  [discord.gg/BwjsQvjcSc](https://discord.gg/BwjsQvjcSc) — questions, feature
  ideas, and getting unstuck.
- **Bug reports:** file a
  [GitHub issue](https://github.com/N8SDR1/Lyra-SDR-cpp/issues) (or post in
  Discord). Attach the **log as a text file** (use **Save…** in the log
  viewer — don't worry about the on-disk copy, the saved `.txt` is easiest
  to attach).

To make a report actionable, please include:

- **The diagnostic log** — saved as a `.txt` and attached (see the capture
  steps above).
- **Lyra version** — **Help → About**, or the installer filename.
- **Windows version** (e.g. Windows 11 23H2) and your **PC basics** (CPU,
  RAM) if it's a performance or audio-glitch issue.
- **Your radio** — **HL2 or HL2+**, and your gateware version if you know
  it.
- **What you did and what happened** — the steps to reproduce, and what you
  expected instead.

---

## Settings → Filters / BCD

Everything that makes an **external band-following accessory follow your
tuning** lives here. On an **HL2 / HL2+** there are **two analog-voltage
paths** plus OC filters — they are not the same pin. Protocol 2 radios
(Brick SDR, ANAN) do not use the Pico I2C analog path.

If you only need “what do I turn on for *my* Hermes Lite,” start at
[Which Hermes Lite station is mine?](#which-hermes-lite-station-is-mine)
(Band dock **RF1** / **Alt**, N2ADR, GPA100 / J4, basic vs IO-board
transverter). This tab is the pin-level detail.

| Path | Pin | How Lyra turns it on | Same as |
|------|-----|----------------------|---------|
| Gateware Band Volts | **J3** (fan PWM / GPIO04_Fan) | **HL2 Band Volts on J3** checkbox | DeskHPSDR RX → *HL2 Band Volts / Dither Bit*; MI0BOT Thetis *HL2 Band Volts* |
| Pico analog (stock `n2adr_basic`) | **J4 pin 8** | Protocol 1, whenever the IO board is **detected** at 0x41 or **forced present** — Lyra writes TX Hz over I2C **0x1D** (I2C2) every ~0.35 s | Thetis / Quisk / deskHPSDR (same Pico TX-freq writes; OC is filters only) |
| N2ADR LPF / J16 OC | P1: J16 → I2C **0x20**. P2: HP **[1401]** (`OC<<1`) | **Enable N2ADR / IO board** | DeskHPSDR `filter_board` / `high_priority[1401]` |

USB-BCD stays off until you pick a cable. Turn N2ADR off if you have no filter board (the Pico path is separate and only runs when a board answers).

**Band hops.** Since **0.25.34** the IO-board registers are not written
"on change" at all — they are re-sent from one latched snapshot every
cycle (see [HL2 IO board](#hl2-io-board-hl2ioboard-pico-i2c-0x1d)
below). A hop restarts the cycle, and the Pico latches analog when
register **4** (the last TX-Hz byte) lands, roughly **0.2 s** after the
band change. A write the Pico misses is simply repeated ~0.35 s later,
so a leftover 80 m write cannot leave **J4 pin 8** on the 80 m voltage
after you hop to 20 m.

### HL2 IO board (HL2IOBoard Pico, I2C 0x1D)

Settings → **Filters / BCD** → **IO board (HL2IOBoard, I2C 0x1D)**.
Protocol 1 only; Protocol 2 radios show **Protocol 2 — not used**.

**What it drives.** The N2ADR **HL2IOBoard** (Pico) listens on the
HL2's second I2C bus at **0x1D**. Lyra writes:

| Registers | Carries | Used by |
|---|---|---|
| **0–4** | TX frequency (five bytes; register 4 commits) | Stock `n2adr_basic` → **J4 pin 8** band voltage (GPA100 / XPA125 / Micro PA50 / M0AWS DB9); K7MDL and other firmwares |
| **11** | RX input: **0** = RF1 (antenna SMA), **2** = Alt RX jack | The **RF1 / Alt** chip on the Band dock (Xvtr row). Never written as 1 |
| **13 / 14** | One-byte RX frequency codes for RX1 / RX2 (RX1 twice when SUB is off) | Firmware that follows the **RX** band (K7MDL Pico GPIO decoders) |

**How it is sent (the sequencer).** Lyra uses the same periodic model
as deskHPSDR. Every cycle (~0.35 s) it latches one snapshot — TX Hz,
RF1 / Alt, RX codes — and walks a fixed slot order: latch, detection
probe, registers 0–4, register 11, registers 13 / 14. Every cycle
re-sends everything, so there is no queue to drain and nothing to
retry: a write the Pico or the gateware's I2C bridge drops is on the
wire again next cycle. Each IO write rides in the second USB frame of
an EP2 datagram and slips one datagram when it would sit next to the
gateware's own filter-board frame, so the HL2 I2C bridge — which can
only hold one command — is never asked to hold two. A changed snapshot
(band hop, RF1 ↔ Alt, SUB on / off) restarts the cycle at the next
slot; band hop → register-4 commit is about **0.2 s**. The TX
frequency registers are never written with **0 Hz**.

**Detection and the Status line.** The IO board carries a PCA9536 at
**0x41**. Lyra reads it (the probe Thetis and deskHPSDR also use) and
writes **0x1D** only once it answers — a stock HL2 / HL2+ with just the
N2ADR filter board sees **no** 0x1D traffic at all. The probe runs ten
times at ~1.7 s, then every ~30 s, so a board you power up later is
still found. Status shows:

- **Detected** — 0x41 answered; registers are being sent every cycle.
- **Not detected** — no answer yet; nothing is written to 0x1D. The log
  says `[iob] IO board not detected (0x41 did not answer)`.
- **Forced present** — detection skipped by the checkbox below.
- **Protocol 2 — not used** — Brick / ANAN; this group is inert.

**Force IO board present (DIY Pico without PCA9536).** Tick this only
if you built a Pico onto I2C bus 2 without the PCA9536 ID chip (the
deskHPSDR `force_iob` case). Lyra skips the 0x41 probe and writes 0x1D
every cycle. Leave it **off** on a standard HL2IOBoard, and off if you
have no board — forcing it on a bare HL2 just puts unanswered I2C
traffic on the bus. Takes effect live; no restart needed.

**Transverter bands send.** What goes into registers 0–4 while the TX
is on an **Xvtr** chip:

- **Hold last HF frequency** (default) — keep sending the last HF TX
  frequency. An HF-only band-volts amplifier on J4 (GPA100 / XPA125B
  class) stays on the HF band it was on instead of hopping to a
  voltage it does not understand when you select 2 m. If no HF
  frequency has been used yet in this session, registers 0–4 are not
  sent until one has.
- **On-air RF frequency** — send the real RF frequency on every band
  (144.2 MHz gives the 2 m band voltage on J4). Pick this if your
  Pico firmware / amp decodes VHF and you want the board to follow the
  transverter.

Either way, **register 11** (RF1 / Alt) and the RX codes still follow
the live chip, so the Alt RX mux switches on an HF ↔ VHF hop as before.

**Send RX frequency codes (registers 13 / 14).** Default **on**, as
deskHPSDR. Untick it if a Pico GPIO decoder misbehaves on the RX codes
and you only need J4 analog and RF1 / Alt. This checkbox replaces the
old `LYRA_NO_IOBOARD_FCODE=1` environment variable, which is **no
longer read** — if you set it for 0.25.28–0.25.33, delete it (quit
Lyra, Start → *environment*, user list, select it, **Delete**).

**Troubleshooting with the `[iob]` log.** Turn on Settings →
**Hardware** → **Enable verbose debug logging** (the same switch is the
**Verbose debug logging** checkbox in Help → **Show Log…**), then
reproduce the problem. With it on, the log records every step: `latch`
(snapshot taken: tx, r11, f13, f14, armed), `W reg=… val=…` (a register
write), `R 0x41` (detection probe), `reply 0x41` (what the ID chip
answered), `slip` (an IO frame stepped aside for a gateware frame) and
`restart` (snapshot changed, cycle restarted). Since **0.25.35** there
is also a one-shot `[iob] TX regs follow VFO B (SPLIT on): ‹hz› Hz`,
written once whenever **SPLIT** is on and the TX frequency the board is
being sent (registers 0–4) is VFO B rather than the dial — if the J4
band voltage or an amp's band decode seems to sit on the wrong band,
this line tells you the TX word came from VFO B, and the cure is
**SPLIT** (or **RPT**) off. It re-arms when the condition clears and
never repeats per cycle. The **forced present** status line now shows
the TX Hz and REG 11 being sent, like the detected line. Then send
`%APPDATA%\N8SDR\Lyra-cpp\logs\lyra-log.txt` (or **Save…** from the
Log window) when you report a band-voltage or RF1 / Alt problem — the
lines tagged `[iob]` are the ones that matter; their `t=` and `c=`
columns (milliseconds and cycle number) let the write order and timing
be checked against the Pico's own IO-Control readback.

**Since 0.25.36:** eight **transverter slots** (was four) and **OC
Control rows for the broadcast (SWL) bands** (J16 pin ticks for the
shortwave broadcast bands, folded under the ham / Xvtr rows). Per-slot
Xvtr OC rows have been in Filters / BCD since v0.25.29 — see the next
section.

### Filter board — OC Control (J16 pins)

The HL2's **J16 open-collector (OC) pins** drive an external band-pass
filter board (N2ADR or compatible) so its filters follow the band
you're on — front-end protection against strong out-of-band signals (a
nearby AM broadcaster, say). Gateware relays those bits over I2C
(addr **0x20**). Stock Jim Ahlstrom Pico firmware (`n2adr_basic`) PWM
on **J4 pin 8** follows **TX frequency** written over I2C **0x1D** — not
the OC bits. Analog on **J3** is the separate Band Volts checkbox.

- **OC accessory** (Off / N2ADR / Custom) — what J16 is for, **per
  rig**. Same idea as Thetis **Ext Control** / DeskHPSDR **OC**: the
  host emits the pin ticks **you** set. It does **not** auto-choose
  Yaesu BCD for a Brick or ANAN DB9. Hermes Lite defaults to N2ADR;
  Brick / ANAN default **Off** (onboard filters are Alex).
  - **Off** — emit 0. Table is kept.
  - **N2ADR** — stamp the stock HF LPF map and (since 0.25.36) seed the
    **SWL broadcast rows** from it, RX only. Xvtr rows stay empty.
    Editing a tick promotes to **Custom**.
  - **Custom** — emit the grid as you ticked it.
  **Example Yaesu A–D** is only a starting grid (pins 1–4 = A/B/C/D).
  Verify against *your* amp and cable (ANAN OC is often inverted;
  Brick 2 vs Brick 3 DB9 pin order differs). Then edit.
  Protocol 1 (HL2) sends J16 via I2C **0x20**. Protocol 2 sends the
  same 7 bits on high-priority **[1401]**. Pico analog is Protocol 1
  only. **J3** analog is Band Volts, further down.
- **N2ADR pin example** (on the tab, and as column tips): pin 1 = 160 m,
  2 = 80 m, 3 = 60/40 m, 4 = 30/20 m, 5 = 17/15 m, 6 = 12/10 m,
  7 = 3 MHz HPF (RX on 80–10 m). 6 m = all off. Xvtr empty = J16 idle;
  copy 10 m (RX 6+7, TX 6) if the HL2 LPF must stay on the IF.
- **Live pins** (top-right) — the seven cells light to show which J16
  pins are being driven **right now**, on the wire. They follow the band
  as you tune and flip to the transmit pattern while you're keyed.
- **Radio's own filters** (Protocol 2 **ANAN** / **Brick3**, since
  0.25.40) — a second lamp row under Live pins, plus read-only ticks
  in the per-band grid, for the Alex **RX high-pass or band-pass**,
  **TX low-pass**, and **ANT1/2/3** the radio is actually using.
  Classic Alex (ANAN-10…200D, Brick3) labels the RX row as high-pass
  (1.5 MHz … 20 MHz / 6 m pre / Byp). Orion MkII / Saturn labels it
  as band-pass (160 … 6 m / Byp). Hidden on **HL2** and **BrickSDR**
  (onboard filters). Display only; the ticks do not change the wire.
- **The per-band grid** — one row per amateur band (160 m–6 m), then
  **named Xvtr chips** under that, then a folded **SWL broadcast rows**
  section (below).
  Each row has **J16 Receive pins** (green) and **J16 Transmit pins**
  (red), pins 1–7. Tick a pin to drive it on that band or chip. The live
  row is highlighted. Edits apply and save immediately.
- **SWL broadcast rows** (since 0.25.36) — click the fold arrow
  **SWL broadcast rows (12) — ham row wins on overlap** to open one row
  per shortwave broadcast band, **120 m … 13 m**, with the same RX / TX
  ticks. They are used only when the dial is outside every ham band and
  Xvtr chip: the order is **Xvtr slot → ham band → broadcast band →
  none**, so 7.200–7.300 is **40 m** (not 41 m), 75 m BC sits inside
  80 m and never fires, and 21.450 is 15 m. **CB (11 m) and GEN1–3 have
  no row** — pins off, as before. The rows start **empty (pins off)**
  and stay that way through first run and rig switches; they fill only
  when you pick **N2ADR** in the accessory combo or press **Reload
  N2ADR HF**, which seeds each with the RX LPF of the ham band just
  above it (41 m borrows 40 m's pins 3 + 7, 13 m borrows 15 m's pins
  5 + 7, 120 m is pin 2 only with no 3 MHz HPF) and leaves **TX
  unticked** — these are receive filters; a seeded TX mask would pull an
  LPF relay on key at a broadcast frequency. Tick TX by hand if you mean
  it. The log says `[oc] SWL rows seeded from N2ADR (12 rows, TX off)`.
  The live-row highlight and the **Live J16** status cover them:
  **Live J16: 49m BC (SWL row)**, or **none (GEN / CB / out of table)**.
  The fold open / closed state is remembered. On a Brick / ANAN these
  rows reach `[1401]` only when OC is enabled for that rig.
- **Xvtr rows default empty (all pins off).** Selecting a Mini / 2 m
  chip then idles J16 so an **XPA125 on HF** does not stay on the 10 m
  IF pattern. If the **N2ADR LPF** must follow the radio’s IF, copy the
  10 m ticks onto that Xvtr row.
- **Reload N2ADR HF** — same as picking N2ADR in the combo: the HF map
  plus the SWL rows (RX only); Xvtr rows stay as they are.
  **Example Yaesu A–D** — optional starting ticks only; then edit (it
  blanks the SWL rows — Yaesu BCD has no broadcast codes).
  **Clear all** — blanks HF, Xvtr and SWL and switches to Custom.
- **Allow hot switching** — lets transmit-pin edits take effect while
  you're transmitting. Off (default) is safer — edits apply on the next
  key.

> ⚠ **Pre-antenna gate.** Before you key RF into a filter board, verify
> the pins in the grid match your board's physical wiring, at low power,
> **on every band**. Wrong pins = wrong filter for the band =
> out-of-band emissions or a blown LPF relay.

### Transmit pin action + external-PA gating

For each of the seven pins you can choose **when** its transmit pattern
engages, and whether it also gates an external PA:

- **Transmit action** — the condition that counts as "transmit" for that
  pin: **Mox**, **Tune**, **2-Tone**, or any combination (default
  **Mox / Tune / 2-Tone** = engage on all three).
- **PA·RX / PA·TX** — mark a pin as feeding an external power amplifier's
  enable on receive and/or transmit.

**Split pins (per-VFO)** is reserved — it activates with the second
receiver (RX2).

### USB-BCD (PC FTDI cable — same as Thetis)

Thetis **USB/BCD Cable** is the only place those programs auto-write
Yaesu band codes, and it is an **FTDI dongle on the PC**, not the radio
DB9. Lyra matches that. Tick **Enable USB-BCD**, choose the cable, and
the readout shows the code. For a Brick/ANAN accessory jack, use the
**OC grid** (tick pins), not this cable.

Two bands have no standard BCD code of their own, with an
option to borrow the adjacent band's filter:

- **60 m uses the 40 m filter (BCD 3)** — sends the 40 m code on 60 m
  instead of bypassing.
- **11 m uses the 10 m filter (BCD 9)** — sends the 10 m code on the
  11 m / CB band (the appropriate adjacent filter) instead of bypassing.

> ⚠ **Operate only within the maximum power and band limits permitted by
> your country / region's regulations.** This control selects an amp
> filter; it does not change what you are licensed to transmit.

> ⚠ **Verify before you key.** Confirm the wiring and do a low-power test
> on each band before transmitting at full power — the wrong code can
> route TX through the wrong filter.

(If the FTDI driver, `ftd2xx.dll`, isn't installed, this section says so
instead — install the FTDI D2XX driver to use USB-BCD.)

### Band Volts on J3 (fan PWM) — leave off for Pico / J4

**Do not tick this** for stock Pico analog, M0AWS DB9 BAND, or a
GP100/GPA100 on **J4 pin 8**. That path is Protocol 1 TX-Hz on I2C
**0x1D** (always sent) — matching Thetis/Quisk. The N2ADR checkbox is
OC/LPF only.

Use this checkbox **only** if the amp is jumpered to **IO-board J3**
(the fan header / GPIO04_Fan). Tick **HL2 Band Volts on J3 / fan-PWM
pin (dither bit)**. That is Protocol-1 C0=0x00 C3 bit 3 — the same bit
DeskHPSDR and MI0BOT Thetis use. Off (default) leaves J3 as a cooling
fan.

> ⚠ **Trade-off:** while this is on, J3 outputs band voltage **instead
> of** fan-speed control. Gateware must include the fan/band-volts
> block (HL2 wiki Band-Volts, typically ≥72p5). Stock ak4951 builds
> without that block hold the pin low, so the checkbox does nothing.

Stop and Start the radio after you enable it so the dither bit is
seeded on the first C&C frame. This is independent of N2ADR OC/LPFs
and of HL2+ AK4951 serial band-follow (HardRock-50 / AH-4 — no setting
needed here).

### LYRA_NO_IOBOARD_FCODE (retired in 0.25.34)

The `LYRA_NO_IOBOARD_FCODE=1` environment switch from 0.25.28–0.25.33
is **no longer read**. Use Settings → **Filters / BCD** → **IO board**
→ **Send RX frequency codes (registers 13 / 14)** instead (untick =
the old switch). If you set the variable earlier, remove it: quit
Lyra, Start menu → type **environment** (German Windows: **umgebung**),
open **Edit environment variables for your account** /
**Umgebungsvariablen für dieses Konto bearbeiten**, select
`LYRA_NO_IOBOARD_FCODE` in the **user** list, **Delete** / **Löschen**,
OK. See [HL2 IO board](#hl2-io-board-hl2ioboard-pico-i2c-0x1d).

## Settings → Audio

Where Lyra sends received audio:

- **HL2 audio jack (AK4951)** — the default on HL2+ hardware. Audio is
  decoded on the PC, sent back to the radio, and played from the HL2's own
  headphone jack. Single-crystal, lowest latency, bypasses the PC sound
  card.
- **PC sound device** — pick any output Windows offers (sound card,
  headphones, a virtual audio cable to WSJT-X / FLDigi, etc.).

Pick your output device here; everyday **Mute** and **Vol** stay on the
[Audio panel](#audio-panel). This choice is saved **per rig** — each radio
remembers its own output path and device across rig switches (see
[Multiple radios & switching rigs](#multiple-radios--switching-rigs)).

**RX filter low** and **TX filter low** — the low cutoff for the
SSB / DIG audio bandpass, one spin each. Range **0–500 Hz**, default
**100 Hz**. The same controls sit on the
[Filters panel](#filters-panel), under the bandwidth combos. With
**Lock TX/RX BW** on, the two lows track and turning the lock on
copies the RX low into the TX low. With the lock off they stay apart.

- **100–200 Hz** suppresses 50/60 Hz mains coupling on the mic path
  and reduces low-end rumble on receive — safe choice for narrow
  comms.
- **50–70 Hz** preserves chest-resonance / low-end body for
  ESSB-style wide audio — verify your station isn't picking up
  mains hum at very low cuts.
- **0 Hz** opens the filter all the way down to the carrier (no
  low cut) — some operators want this for ultra-wide ESSB into a
  clean RF environment.

Applies to **SSB and DIG modes only** (USB / LSB / DIGU / DIGL —
the asymmetric passband case). CW is pitch-centred and AM / DSB /
FM are symmetric around DC; those modes ignore this setting.

You can also **drag the low edge of the RX passband** on the
panadapter (left edge on USB / right edge on LSB) to set **RX filter
low** in real time. Dragging below 0 just pins at 0. **TX filter low**
is the spin, not that drag.

> **Profiles carry their own bandwidth.** A saved
> [profile](#profiles-txrx-chain-presets) stores its own RX + TX
> bandwidth + filter-low edge and applies them on recall (manual or
> per-mode-family auto-recall). This control is the live value used
> when no profile is active — save it into a profile to make it stick
> per setup.

### Virtual Audio Cable (VAC1)

VAC1 bridges audio between Lyra and a PC sound device — typically a
**virtual audio cable** (VB-Audio CABLE, VAC, etc.) — so a digital-mode
or soundcard program can hear Lyra's receive audio and feed Lyra its
transmit audio. As of **v0.3.0** both directions run on one full-duplex
audio stream, and receive audio is automatically muted out of the cable
while you transmit (no open-mic monitor feedback into the cable). For the
end-to-end digital-mode wiring see
[Digital modes over VAC](#digital-modes-over-vac-virtual-audio-cable); the
controls here are:

- **Enable VAC1 (RX→PC and PC→TX)** — master switch; powers the VAC
  engine (receive into the cable, and the input path if you also arm it
  as the mic). **Enable is not the same as “TX from VAC.”**
- **Use VAC1 as TX source** — same as **Settings → TX → Mic source =
  PC Soundcard (VAC1)**. Greyed out when Mic source is **TCI** so a
  logger/digital app using TCI audio is not stolen.
- **Auto-enable for digital modes (disable for others)** — when ticked,
  VAC1 turns on automatically **only** for DIGU / DIGL and **off** for
  every other mode (including USB). USB with this ticked will **stop**
  VAC even if Enable looks on.
- **Driver** — the audio backend (PortAudio host API: **WASAPI**,
  DirectSound, MME, WDM-KS, or **ASIO** after you enable it). **WASAPI is
  the right choice for virtual cables.** **ASIO** is a **test-stage**
  option (v0.25.41): tick **Enable ASIO devices for VAC**, restart, then
  pick the **same** ASIO driver for Input and Output. Changing the
  driver repopulates the Output and Input device lists below; existing
  selections carry over by name where the device still exists.
- **Output device** — the PC output Lyra sends RX audio to (the cable's
  playback endpoint your digital app records from). Pick the **virtual
  cable, not your speakers**. `(none)` leaves the RX→PC direction off.
- **VAC RX gain** — trims the level of the RX audio Lyra feeds into the
  cable.
- **Input device** — the PC input Lyra reads transmit audio from (the
  cable's recording endpoint your digital app plays into). Used **only
  when Settings → TX → Mic source = "PC Soundcard (VAC1)"**. `(none)`
  leaves the PC→TX direction off.
- **VAC TX gain** — preamp on the captured PC mic audio before it enters
  the transmit chain.
- **Combine input (mono)** — sum the captured left + right channels to
  mono (use when the app puts its modulator audio on a single channel).

> **For a full receive-and-transmit bridge, select BOTH an Output and an
> Input device** — leaving either on `(none)` disables that direction.
> Transmit also requires **Settings → TX → Mic source = "PC Soundcard
> (VAC1)"**; with the mic source on anything else (the codec mic, or TCI)
> a VAC transmit produces **no power**. The
> [Digital modes over VAC](#digital-modes-over-vac-virtual-audio-cable)
> section walks the whole setup, including the no-power fix.

### Virtual Audio Cable (VAC2)

VAC2 is a **second** full-duplex cable, independent of VAC1, and carries
**RX2** audio. Typical use: digital app on VAC1 (RX1) and a logger or
second decoder on VAC2 (RX2). Enable **SUB** so VAC2 has RX2; with SUB
off the cable stays open but **silent**.

- **Enable VAC2** — starts the second PortAudio stream (`vac2/*` keys).
- **Use VAC2 as TX source** — same as **Mic source = PC Soundcard (VAC2)**.
  Mutually exclusive with VAC1 TX and with **TCI** audio (TCI always wins).
- Device / gain / buffer / latency / Combine / Mute-will-mute — same
  meanings as VAC1, on a separate device pair (e.g. CABLE-C / CABLE-D).

If both VAC1 and VAC2 have **Auto-enable for digital** on, TX prefers
**VAC1**. VAC2 TX is used when you pick **PC Soundcard (VAC2)** or when
only VAC2 auto-digital is live.

VAC2 **enable / auto-digital / gains / latency / buffer size** save with
the active TX/RX profile (same as VAC1). Device names stay in Settings →
Audio. Recalling a pre-VAC2 profile leaves VAC2 off.

### ASIO for VAC (test stage)

**v0.25.41.** Optional. Default **off**. Qt **RX Out** and the HL2 jack do
not switch to ASIO.

1. Settings → Audio → **Enable ASIO devices for VAC**, then **restart**.
2. VAC1 or VAC2: **Driver = ASIO**. Pick the **same** driver for Input
   and Output (full duplex). Only one VAC can use ASIO at a time. Close
   any other program using that driver (Thetis included).
3. **Mic input channel** / **Mono** / **Audio output channels** / **Block
   size** as needed (1 = channels 1–2 as a pair). Changes apply when the
   VAC starts — turn Enable off and on after changing them.
4. Leave **Hold the rate ratio at 1.0** on (the default). In testing,
   turning it off made TO VAC overflow and underflow steadily.
5. Lyra VAC is **48 kHz** — set the interface to 48 kHz.
6. Brick / ANAN listen on the PC path. HL2 operators who stay on the
   **jack** do not need this.
7. If Lyra did not finish starting while loading ASIO last time, Enable
   is forced off (crash guard). Tick it again only after you trust the
   driver.
8. **Healthy readings.** About two seconds after the VAC starts, Lyra
   re-centres both rings. The **Monitor** line should then hold TO VAC
   and FROM VAC around **45–55 %** full with **0 ovf / 0 unf**. Counts
   only reset when the VAC restarts, so turn Enable off and on before
   judging.
9. **Use VAC1 as TX source** follows your TX profile's mic source. If it
   keeps unticking at start-up, tick it and press **Save** on the
   Profile bar.

This is **not** Thetis CMASIO and **not** WING-as-the-radio-mixer. See
[FAQ](https://github.com/N8SDR1/Lyra-SDR-cpp/wiki/FAQ-and-Troubleshooting#can-i-use-cmasio-or-a-behringer-wing--x32-with-lyra).

---

## Settings → DSP (filter type)

This tab sets the DSP **filter type** per mode family — and it is
deliberately the only DSP knob here. If you've used Thetis you'll
remember its **DSP → Options** page full of buffer-size, filter-size
(taps) and FFT-mode controls; Lyra does not copy that, on purpose.

### What the control does

For each mode family — **Phone** (SSB / AM / SAM / DSB), **FM**,
**CW** (RX only), and **Digital** (DIGU / DIGL / DRM) — you pick the
filter type for RX and (where applicable) TX:

- **Linear Phase** *(default)* — the cleanest, perfectly symmetric
  filter response. This is what every install ships with, and what
  Lyra has always used.
- **Low Latency** — a *minimum-phase* filter that trims the filter's
  group delay (the built-in delay every sharp filter adds). Useful
  where round-trip timing matters: digital modes (VarAC / WSJT-X
  acking faster) and CW monitoring. The trade-off is a little phase
  asymmetry — most operators won't hear it on SSB.

It's **opt-in**: out of the box every cell is Linear Phase, so an
upgrade changes nothing. Flip a family to Low Latency only if you
want it. The choice applies automatically when you change mode and is
remembered across sessions. **CW transmit** has no entry — CW keying
is handled by the keyer, not a TX filter.

### Why Lyra doesn't have Thetis's buffer / taps / FFT options

Thetis exposes buffer size, filter (tap) size and FFT options because
it was built for the PCs of its era, where those were genuine
CPU-versus-latency trade-offs you had to balance by hand on slower
machines.

Lyra is a native **Qt 6 / C++23** application built for **modern
hardware** — multi-core CPUs, plenty of RAM, and a **Vulkan** GPU
rendering pipeline. It simply runs the DSP at a high-quality fixed
buffer all the time, so there is no trade-off left to make: you get
low latency *and* sharp filters at once, with no tuning required. The
one setting that still changes the *feel* on a fast machine is filter
*type* (group delay) — which is exactly what this tab exposes.
Everything Thetis made you tune for performance, Lyra handles
automatically.

## Settings → TX (Mic + ALC + Leveler, TR sequencing + cos² fade)

> **⚠ Read [Operating with an external amplifier](#operating-with-an-external-amplifier-hot-switch-protection) FIRST**
> if you're driving a solid-state HF linear from the HL2. The TR-
> sequencing + fade defaults on this tab are **hot-switch-safe** for
> typical 1 kW SS linears; reducing them without knowing your amp's
> T/R relay settle spec can damage the PA. Tooltips on the most
> dangerous knobs carry the warning; don't dismiss it.

**Layout (v0.2.x §15.28 polish):** the tab is now organized in **two
columns** with cyan column headers at the top — **TIMING** (left:
TR Sequencing + Amplitude Envelope + Tune — set once for your amp +
station) and **AUDIO + GAIN** (right: Mic + ALC + Leveler — operating
gain stages you tune actively).  All values persisted across Lyra
restarts; live-apply (changes take effect on the next MOX edge).

### Mic + ALC (TXA input + output gain stages)

The full operator-tunable TX-input-to-modulator-output gain chain,
rendered top-to-bottom in **signal-flow order** — what the audio
sees first is at the top, what it sees last is at the bottom:

```
Mic source → Mic Boost (+20 dB HW) → Mic Gain (SW) → Leveler (optional) → bp0 → ALC → wire
```

| Knob | Default | What it controls |
|---|---|---|
| **Mic source** | Mic In (codec) | Picks the audio source driving the TX chain. **Mic In** = the HL2 / HL2+ codec mic input (the v0.2.x default; this is the hand-mic / headset-mic / desk-mic path). **TCI** = inbound TX_AUDIO_STREAM from a digital-modes TCI client (MSHV / JTDX / FlDigi); pick this for digital-mode operation so the client's modulator audio replaces the hand-mic. **PC Soundcard (VAC1)** / **(VAC2)** route TX audio from Settings → Audio VAC1 or VAC2 (see [Digital modes over VAC](#digital-modes-over-vac-virtual-audio-cable)). VAC2 needs **SUB** for RX2 audio into the cable. TCI audio and VAC TX are exclusive — TCI always wins. A TCI client that sends `TRX:0,true,tci` auto-selects TCI — the picker tracks it. |
| **Mic Boost** | OFF | The radio's hardware +20 dB mic preamp, ahead of the digital chain. Enable it when your mic is too quiet to drive the transmitter well even with Mic Gain near the top. Hardware is off or +20 dB; fine trim comes from Mic Gain on top. **Applies only to the radio's mic jack**; PC soundcard and TCI audio do not pass through it. Before v0.25.52 this box was saved but never sent to the radio; it now works on Protocol 1 and Protocol 2. Hidden while **Radio input** is Line In. |
| **Radio input** | Mic In | **ANAN / Orion class only** (shown when the connected radio has a rear LINE IN jack). **Mic In** = the front mic jack; **Line In** = the rear line input, for a mixer, processor or other line-level source. Applies when Mic source is Mic In. Saved per radio and in TX profiles. |
| **Line In Gain** | 0 dB | Shown when Radio input is Line In. The radio's hardware line-input gain, −34.5 to +12 dB in 1.5 dB steps. Set it so normal audio reads well without clipping, then trim with Mic Gain. |
| **Mic Gain** | 0 dB | The mic-into-modulator gain (WDSP TXA PanelGain1 — TXA chain stage #3, before phrot / EQ / leveler / CFCOMP / bandpass / compressor / OSCtrl / ALC). **Bidirectionally bound with the TxPanel front-UI slider** — slider for quick QSO-time adjustments, spin-box here for typed precision. 0 dB = WDSP unity; +10 to +20 dB typical SSB; +25 to +35 dB ESSB with headroom. Range −90 dB to +40 dB matches the reference's Default TX profile. **Stacks on top of Mic Boost** — if Mic Boost is ON, the modulator sees Mic Boost +20 dB + Mic Gain combined. |
| **ALC Max Gain** ⚠ | 3 (LINEAR) | The ALC (Automatic Level Control) max-gain ceiling — the always-on output limiter that catches peaks the leveler and compressor didn't bound, **before** the I/Q reaches the wire. **LINEAR amplitude factor (NOT dB) — units corrected in §15.27**: 1 = unity (limiter cannot amplify, only attenuate); 3 = the verified reference's default = 3× amplitude headroom = +9.54 dB of allowed amplification before the ALC pulls down. Earlier Lyra builds shipped this property as dB and called `dbToLin(3.0) = 1.413` — capping the ceiling at 47% of the reference's value and producing a ~6 dB power deficit on continuous mic-input tones (the §15.27 / #79 root cause; fixed 2026-06-03). Range 0..120 LINEAR matches the reference spinner exactly. Operator tuning: lower (1–2) for tighter splatter protection at the cost of headroom; higher (5–20) for ESSB-style program-level headroom. In **DIGU / DIGL** the live ceiling is held at **1** (limiter only) whatever you set here (since 0.25.36); the saved value is untouched. |
| **ALC Decay** | 10 ms | The ALC release time constant — exponential-curve tau, NOT an absolute time. Sets how quickly the limiter releases gain reduction after a peak. Default 10 ms matches the verified reference's Setup-load value EXACTLY. Operator tuning: lower (3–5 ms) for snappier release that lets program material breathe but can sound 'pumpy' on aggressive content; higher (30–50 ms) for smoother release that holds gain steadier but compresses dynamics more. Range 1..50 ms matches the reference spinner exactly. Attack stays at the WDSP create-time default (1 ms) and is not exposed (reference UI doesn't expose attack either). |
| **True Peak ALC** | Off | Needs WDSP 2.2. The ALC normally looks at the samples only, and the real signal can go slightly higher in between. With this on, it catches those peaks too. The difference is small, usually under 0.1 dB; it matters most for very wide (ESSB) audio. It adds no delay. |
| **Mic Hold** | Off | **Protocol 2, voice modes.** Silences the mic for this long after each key-down (0–1000 ms). Use it when stations hear a short burst of your receive audio at the start of each over: receive audio is muted when you key, but some speakers (especially ones fed by an optical or digital input) keep playing for a fraction of a second and the mic picks it up. Set it a little longer than that tail, typically 250–400 ms. Anything you say during that time is not sent. Tune, two-tone and CW are not affected. |

> **The ALC ceiling is a SAFETY knob, not a daily-use one.** Set it
> once to match your mic + voice + amp combination, then leave it.
> The daily-use control is Mic Gain — that's what you tune per QSO.
> Watch the ALC meter as you raise Mic Gain; if ALC is engaging hard
> (more than ~3 dB of gain reduction visible on the meter), you're
> driving past the limiter ceiling and creating splatter risk —
> either reduce Mic Gain or carefully raise the ALC ceiling.

### Leveler (TXA pre-ALC amplifier stage)

The Leveler is a pre-ALC amplifier stage that **boosts weak input
signals up toward unity before the always-on ALC limiter sees them**
— particularly helpful for quiet passages of voice, or for ESSB
operators who want consistent on-air loudness without riding the mic
gain knob constantly.  Sits in the chain BEFORE bp0 (the SSB
bandpass) and the ALC — so on a quiet syllable, the Leveler can
amplify by up to its Max-Gain ceiling, then bp0 + ALC produce a
wire-level signal that's much closer to full scale than the raw
mic level would otherwise allow.

**Operator-preference default: Leveler is OFF in Lyra.** The
verified reference's UI ships this Enabled checkbox **ON** by
default (and silently auto-enables it when you create a new TX
profile), but some operators (including the project's primary
tester) prefer it off — typical reason is that always-on
leveler interaction with predistortion / PureSignal calibration
can be unpredictable.  Tick the Enable checkbox if you want
reference-parity gain behaviour; leave it off if you prefer to
ride mic gain manually.

> **Digital modes: automatic since 0.25.36.** Digital-mode software
> already outputs a controlled level, and the modes need a clean,
> *linear* TX chain. The Leveler rides gain on the envelope — on a
> digital signal that pumps the level and adds distortion, which widens
> your signal, raises IMD, and makes your reported levels inconsistent.
> So in **DIGU / DIGL** Lyra now holds the **Leveler off** whatever this
> checkbox says, and caps the **ALC Max Gain at 1.0** so the ALC only
> limits peaks over full scale — variable-envelope waveforms (RADE
> digital voice, PSK, OFDM) go out unshaped. Your saved Leveler / ALC
> values are untouched and come back the moment you return to a voice
> mode. You no longer need a separate digital profile just to park the
> Leveler; it is still a voice / ESSB tool.

| Knob | Default | What it controls |
|---|---|---|
| **Enabled** | OFF (Lyra) / ON (reference UI default) | Master Leveler on/off.  Default OFF in Lyra by operator preference; tick this if your reference profile has it on and you want Lyra to match the reference's signal behaviour exactly.  Mostly noticeable on quiet voice content — the Leveler does little when input is already loud. |
| **Max Gain** | 15 (LINEAR) | Maximum amplitude factor the Leveler will amplify weak signals by.  **LINEAR factor (NOT dB)**: 1 = unity (no boost); 15 = the reference's default = 15× amplitude ceiling = +23.5 dB of amplification headroom for weak input.  Same unit-correction class as ALC Max Gain (the WDSP API takes LINEAR; the reference's "(dB)" label on its UI is misleading — the value is passed straight through with no conversion).  Range 0..20 LINEAR matches the reference spinner exactly.  Operator tuning: lower (5–10) for gentler boost that preserves natural mic dynamics; higher (15–20) for ESSB-style consistent loudness.  Has effect only when Enabled is ticked. |
| **Decay** | 100 ms | Leveler release time constant (exponential-curve tau, NOT absolute time).  Sets how quickly the Leveler releases its boost after a stronger signal subsides.  Default 100 ms matches the verified reference's Setup-load value EXACTLY.  Operator tuning: lower (30–50 ms) for faster release that follows voice envelope more tightly; higher (200–500 ms) for smoother release that holds boost steadier across syllables.  Range 1..5000 ms matches the reference spinner exactly.  Has effect only when Enabled is ticked. |

> **When to enable Leveler:** if your reference setup has it on (most
> reference TX profiles do — check Setup → DSP → AGC/ALC → Leveler
> in the reference for your active profile), enable it in Lyra and
> set Max Gain + Decay to match.  With Leveler on at typical values
> (15 LINEAR / 100 ms) you'll see Lyra produce **reference-parity
> actual RF on the same mic input** — the missing pre-ALC gain stage
> was the root cause of the §15.27 / #79 "Lyra produces less power
> than the reference on the same whistle/voice" investigation; the
> Leveler closes that gap completely.

### Phase Rotator (PHROT)

The phase rotator is an all-pass network that **symmetrizes asymmetric
speech waveforms**. Human voice peaks much harder in one direction than
the other; evening that out lowers the peak-to-average ratio, so more
*average* talk power gets through for the same ALC / peak ceiling. It's a
classic SSB voice-processing trick and matches the reference's Setup
phase-rotator control.

| Setting | Default | What it does |
|---|---|---|
| **Enabled** | ON | Master phase-rotator on/off. Default ON (the WDSP / reference posture). |
| **Use my voice's setting** | OFF | On: the frequency Lyra learned from your voice. Off: the standard 338 Hz. |

**Learn my voice.** Voices differ, and so does the best rotator frequency.
Lyra can find yours:

1. Press **Start**, and choose SSB, AM or FM and your usual mic and TX
   profile.
2. Turn the receiver down or use headphones, so the mic hears only you.
3. Click **Learn my voice** and talk the way you do on the air. **Nothing is
   transmitted.** The bar counts seconds of speech up to 45; pauses don't
   count, so it takes about a minute.
4. Lyra tries the whole range on that recording and shows the best
   frequency, how much more average power it allows for the same peaks, and
   a picture of your speech **now** and **new**.
5. Click **Use ... Hz** to take it. Save your TX profile to keep it with that
   profile. Learn again if you change the mic or the EQ a lot.

Expect a small gain: the rotator itself does most of the work, and a
learned frequency usually adds up to about half a dB. Trust your ears and
the reports you get.

If your setting is already right, Lyra says so and changes nothing. To go
back, untick **Use my voice's setting**: you have the standard 338 Hz again,
and what Lyra learned is kept. Turning **Enabled** off switches the phase
rotator off completely, as always.

> **Auto-off in digital modes.** Phase rotation distorts FT8 / FT4 / RTTY /
> other digital waveforms — they need a clean, linear TX chain — so Lyra
> automatically disables PHROT whenever you're in **DIGU / DIGL**, even if
> the toggle is on, and re-enables it when you return to a voice mode. The
> Enabled checkbox is therefore your *voice-mode* intent; you don't have to
> remember to flip it for digital.

#### PHROT and wide / ESSB audio (4–10 kHz)

Phase rotation is tuned around the voice fundamental range (its corner is
down in the low hundreds of Hz), where speech asymmetry actually lives — so
most of its peak-flattening benefit is in the low end regardless of how wide
your TX filter is opened. On a **communications-grade** wide passband it
still earns its keep: more average talk power without raising your peak/ALC
ceiling, which is exactly what cuts through on a busy band.

On **high-fidelity ESSB** (wide, natural-sounding audio for its own sake)
the trade-off flips for many operators. PHROT is an all-pass network, so it
imposes frequency-dependent group delay across the band; on a 4–10 kHz
passband that can smear transients and take the "natural" edge off the audio
that the wide filter was opened to capture. ESSB-focused stations commonly
leave PHROT **off** and lean on the multiband processor / leveler / careful
gain staging instead, reserving PHROT for when punch matters more than
fidelity. Because it's a single toggle, the honest answer is to A/B it on
*your* voice and *your* passband — keep it on if it sounds punchier, turn it
off if it muddies your wide audio.

### AM Carrier (AM / SAM modulation)

AM and SAM are **double-sideband-with-carrier** modes — they put a steady
carrier on the air plus your audio in both sidebands. This control sets how
much power goes into that carrier, as a **percent of the standard AM
carrier**:

| Setting | Meaning |
|---|---|
| **100 %** (default) | **Standard full-carrier AM.** The carrier sits at one quarter of your peak (PEP) power — on 100 % modulation peaks the envelope swings up to full power, the textbook AM relationship. |
| **< 100 %** | **Reduced / controlled carrier** — softens the carrier and puts relatively more of your power into the sidebands (talk power / efficiency). Many AM operators run 40–85 % here. |
| **0 %** | Suppressed carrier (DSB-like). |

The percent is a **power ratio** (it maps to the modulator coefficient as
`√(pct/100) × 0.5`), so the number tracks carrier power linearly and "100 %"
is the standard carrier. The control affects **AM and SAM only** — DSB is
always suppressed-carrier, and FM / SSB / CW ignore it, so you can leave it
set and it only bites when you key an AM/SAM signal. The value persists
across sessions.

> **Carrier vs PEP:** at 100 % (standard AM) the carrier amplitude is half
> the peak envelope amplitude, so carrier power = 25 % of PEP. On a rig
> rated for 100 W PEP that's a ~25 W carrier, with the sidebands swinging
> the envelope toward 100 W on modulation peaks.

### FM (deviation, pre-emphasis & CTCSS)

FM transmit has three operator knobs in **Settings → TX → FM**. All affect
**FM only** — they're inert in SSB / AM / CW, so you can set them and they
only bite when you key FM. All persist across sessions.

| Setting | Default | What it does |
|---|---|---|
| **Deviation** | 5.0 kHz | Peak FM deviation. The spin box flags the two standard presets — **5.0 kHz — Wide (US)** and **2.5 kHz — Narrow (US/EU)** — and reads plain `kHz` at any other value. Too much deviation splatters into adjacent channels; too little sounds weak and quiet. Changing it also re-sizes the RX filter and the TX occupied-width readout to match (see below). |
| **Pre-emphasis** | Comm | The treble-boost curve applied before the modulator. **Comm** is the standard 6 dB/oct (300–3000 Hz) communications curve every FM rig and repeater expects — leave it here for **voice**. **Off** is flat (no boost) — use it for **FM data** (packet, 1200/9600 baud, VARA FM), where the treble tilt would distort the data tones, or for a deliberately flat/warm sound. (A true *Off* is a Lyra edge — most rigs force pre-emphasis on.) |
| **CTCSS sub-tone** | Off | Transmit a sub-audible **UL** CTCSS tone to open a tone-protected FM repeater. On the Tuning dock, **CTCSS** is available in FM even without RPT. Enable it and pick **UL** and **DL** (67.0–254.1 Hz, or **—** for none). Leave CTCSS off for simplex. RX CTCSS decode is not wired yet. **1750** (Region 1 burst chip) is hidden unless **Settings → Hardware → Band plan → Show 1750 Hz tone burst** is on; burst length is 0.5 / 2 / 3 / 4 s next to that checkbox (default 2 s). |

> **Why pre-emphasis exists:** FM brings high audio frequencies out of the
> receiver noisier than low ones. Every FM radio boosts the highs on
> transmit (pre-emphasis) and cuts them back on receive (de-emphasis) — that
> matching cut flattens your audio *and* knocks the now-amplified
> high-frequency hiss back down, so you come through clean. **Comm** sends
> the curve the receiving station expects; **Off** sends flat audio for data.

**FM runs a clean audio chain automatically.** In FM, Lyra bypasses the
whole TX speech rack (EQ, Combinator, Plate reverb, speech enhancements) —
exactly as it does for the digital data modes. Feeding a multiband
compressor / reverb into FM's pre-emphasis just over-drives into "mush", so
FM audio is shaped only by its band-limit and the pre-emphasis curve above.
Nothing to switch off by hand.

**Quick access on the Tuning panel.** In FM the same action row as
SPLIT / SUB / Mem / RIT shows **Dev**, **Emph** (Comm / Off), **RPT**, a
single **Offset** field (preset or type kHz), **CTCSS** with **UL** /
**DL** (either may be **—**), and **1750**.
Choosing a Deviation auto-sizes the RX bandwidth to the matching FM
channel width (±2.5 kHz → 12 kHz, ±5 kHz → 16 kHz); the
TX bandwidth in FM is always shown as the auto-derived occupied width
(`2 × (deviation + 3 kHz)`), so you never set a TX filter by hand in FM.
You can still override the RX bandwidth in the Filters panel afterward.

**Deviation by region (rule of thumb — match your band plan / the
repeater):**

| Region / use | Deviation |
|---|---|
| **US ham FM** (10 m / 6 m / VHF–UHF, wide) | **5.0 kHz** (≈16 kHz channel) |
| **US narrowband** | 2.5 kHz |
| **Much of Europe & elsewhere** | **2.5 kHz** narrow is the common norm (some use 3.0 kHz) |

When in doubt, match what the repeater or local band plan specifies — running
wide into a narrow channel splatters your neighbours; running narrow where
everyone else is wide makes you sound quiet and distant.

CTCSS **UL** is a *transmit* sub-tone (Lyra encodes it). **DL** is stored
for the repeater recipe; RX tone squelch is not decoded yet. If you can
hear a repeater but can't bring it up, UL is the usual culprit — set it
to the published CTCSS / "PL" frequency. Use **1750** (or Memory Burst)
for older European relais that want a burst instead of (or as well as)
CTCSS.

> **HL2 FM is 10 m / 6 m.** On a bare Hermes Lite 2/2+ (no transverter),
> FM lives on 29.5–29.7 MHz (10 m) and the 6 m FM segment. CTCSS only
> matters when you're working a tone-protected repeater there.

### ATT on TX (RX-ADC protection)

While you transmit, your own TX carrier couples back into the receiver.
Without protection it can drive the RX front-end ADC into overload — the
panadapter goes wide / off-scale and the S-meter pegs on key-down. **ATT
on TX** forces the HL2 step attenuator (drives the AD9866 RX LNA to
minimum gain) for the duration of every transmission, then restores your
RX setting on key-up. This mirrors the reference's Setup → General →
Ant/Filters → "ATT on Tx" + "ATT: 31".

| Knob | Default | What it controls |
|---|---|---|
| **Enabled** | ON | Master ATT-on-TX. Default ON (the reference HL2 working posture). Turning it OFF removes RX-ADC protection during TX — only do so for a specific reason. |
| **ATT** | 31 dB | Step-attenuator value forced on the RX front end while transmitting. 31 dB = maximum attenuation (LNA to minimum gain) = strongest protection and the reference default. Range 0..31. Effective only when Enabled. |

**Front-panel "ATT" lamp.** The TX panel shows a live ATT lamp (in the
gap between the Mic and Tune sliders) so you can see the protection
state at a glance:
- **gray `ATT off`** — disabled.
- **orange `ATT 31`** — enabled + armed (on RX): the value it will apply on key-down.
- **red `ATT -31`** — engaged (keyed): the attenuation now applied to the front end.

Click the lamp to toggle ATT-on-TX (same control as the Settings
checkbox). The lamp snaps orange → red on key-down — your visible
confirmation that the front end is protected. (Note: the LNA gain
*readout* itself keeps showing your RX setpoint — the ATT lamp is the
TX-state indicator, not the LNA number.)

### RX2 jack isolate on TX (two-converter radios)

On a two-converter radio (ANAN-100D / 200D / G2 / 7000 / 8000,
Brick3), transmit always goes out **ANT**, not the RX2 jack. The RX2
jack stays on its analog path unless you isolate it. **ATT on TX**
pads both ADCs; it does **not** open the analog relay on the RX2
jack.

**Settings → TX → RX2 jack isolate on TX** (default ON, hidden on
one-converter radios) grounds/disconnects the RX2 jack for the
duration of every transmission, then restores it on key-up. Leave it
on. Diversity uses that jack in receive and drops the mix for the
key, so isolate and the pause agree. SUB itself does not
change this — isolate still applies whenever you transmit, SUB or
not.

### External TX Inhibit (lock out all transmit)

A hard safety lockout for when sensitive gear — a second receiver / SDR, a
scope, a spectrum analyser — shares your antenna or bench and you must be
sure the radio can't key while it's connected. Tick **Settings → TX →
External TX Inhibit** and MOX, foot switch / hand-mic PTT, CW, Tune, and TCI
are all blocked at the source. Engaging it while you're transmitting drops
you straight to receive.

**A key or paddle plugged into a Hermes Lite 2** works inside the radio, so
Lyra cannot stop the radio from seeing it. With TX Inhibit on, Lyra switches
the radio's **power amplifier and drive off** instead. A very small signal may
still leave the radio, so for sensitive gear unplug the key as well.

- It lives in **Settings → TX** on purpose — not a one-click front-panel
  button — so an accidental click can't release it; you must open the dialog
  to turn it back off.
- It is **remembered across restarts** (fail-safe): leave it on and it stays
  on until you consciously clear it.
- While it's active a red **⛔ TX INHIBIT** badge shows in the top toolbar so
  you always know why keying is dead.

### SWR Sweep

**Tools ▾ → SWR Sweep** plots the SWR of your antenna across part of a band.
**It transmits by itself:** a steady carrier that steps from one end of the
range to the other. Listen first, and stay inside what your license allows.

1. Pick the **band**, and set **From** and **to**, for example 3.500 to
   3.700. **Whole band** and **Around my dial** fill them in. Each band
   remembers its range.
2. Set the **Power**. It is only for the sweep; Drive and Tune are not
   changed, and your Max Drive limit still counts. Start low. Below about
   1 watt the reading is less steady, and SWR protection does not act.
3. Put an amplifier in **standby**, so you measure the antenna. With a manual
   tuner in line you see the tuner and antenna together.
4. Press **Start sweep**.

The line is **green** up to 1.5, **amber** up to 2.5 and **red** from there.
The text below gives the best frequency, and how wide the antenna is under
1.5 and under 2.0. Point at the line to read it. Click it to tune there.

**How it protects your radio**

- It starts at your dial, or in the middle, and works outward. When the SWR
  reaches **Stop at**, it goes no further that way. If you have SWR
  protection on, it always turns back just before that limit.
- **Stop**, your foot switch, MOX, tuning, or closing the window ends it. TX
  Inhibit, the TX timeout and SWR protection work as usual.
- It stays inside the ham bands of your region. 60 m is left out, because it
  is channels.
- Your dial does not move. If you pick a band you are not on, Lyra goes there
  first so the right filters are in, and comes back afterwards.

**Save** keeps a sweep with its band, antenna name (from the Tuner panel),
power and date. Choose one under **Compare with** to see it in gray behind
the next one. To see whether the SWR changes with power, save a low-power
sweep and compare it with one at higher power.

### SWR protection & TX power limiting

Two operator-set guards that protect your PA / finals and a downstream
amplifier. Both live in **Settings → TX** (the safety column, next to
ATT-on-TX); SWR protection also has a front-panel **PROT lamp** on the
TX panel.

**Band change while transmitting.** A one-shot VFO jump that would leave
the amateur band (band chip, memory, GEN/TIME, CAT, TCI, and so on) is
**ignored**. Transmit stays up. The status bar says *Frequency change
ignored while transmitting.* Same-band hops still go through. Filters
and the PA band do not switch under RF.

**SWR protection (auto-cut / fold on high reflected power).** While you
transmit, Lyra watches forward/reflected power and acts if the SWR stays
above your limit — protection against a bad antenna, a disconnected
feedline, or an ATU that didn't latch. It's deliberately hard to
false-trigger: a key-down **blanking** window skips the T/R + ALC settle,
forward/reflected power **floors** ignore the low-power regime where the
ratio is just noise, and the over-limit condition must persist for a
short **dwell** before it acts. The SWR reading is calibration-free (it's
a power ratio), so it works without the PWR-meter calibration. After it
acts it **latches** — re-key (MOX or TUN) to resume once you've fixed the
antenna; it never recovers on its own while keyed.

| Knob | Default | What it controls |
|---|---|---|
| **Enabled** | ON | Master SWR protection. |
| **Limit** | 5 : 1 | SWR at/above which it acts once sustained. 5:1 is conservative — most antennas run under 3:1. Range 1.5..10:1. |
| **On high SWR** | Cut TX | **Cut TX** unkeys immediately (safest). **Fold back power** halves TX drive in steps to try to bring the SWR down while staying on the air, escalating to a hard cut if it reaches the fold floor and the SWR is still over the limit. |
| **Fold floor** | 10 % | Lowest TX drive the Fold action steps down to before it gives up and cuts. Used only with the Fold action. |
| **Protect during tune (TUN)** | ON | Whether the SWR cut also applies to a deliberate ATU tune carrier. |

**CW on a Hermes Lite 2.** The radio keys CW by itself, so Lyra counts the
readings taken while the carrier is up; the gaps between dits do not reset
it. If the SWR stays too high, or the **TX safety timeout** runs out with the
key down, Lyra switches the power amplifier off until the key has been up for
a second. Both need at least about half a watt to notice that you are sending.

**Front-panel "PROT" lamp** (TX panel, next to the ATT lamp):
- **gray `PROT off`** — disabled.
- **green `PROT`** — enabled + armed (watching reflected power).
- **red `SWR x.x:1`** — it acted (cut or folded): the latched ratio that
  tripped it. With Fold, the live TX **Drive %** readout shows the reduced
  level. Re-key to reset. Click the lamp to toggle enable.

**TX power cap (watts, per band).** The amp-protection power limit now
lives on its own **Settings → PA Gain** tab and is set in **watts**, not
drive %. It protects a low-drive amplifier whose input can't take the
HL2's full output by holding your TX output at or under a watts ceiling
on **every band** — and because each HL2's drive→watts curve differs by
band, it **auto-calibrates** instead of guessing. See
[Settings → PA Gain](#settings--pa-gain) for the full set-up. In short:
enter each band's full output, tick **Limit TX output to ___ W**, then
key **TUN** on each band into a **dummy load (amplifier out of line)** —
Lyra walks the power up to your cap from below and locks that band exactly
at it (the band turns green ✓). SSB and the other modes then hold each
tuned band at your cap automatically, capping voice peaks without chasing
them. *(The old "Max TX drive %" cap is retired — the watts cap supersedes
it.)*

### TR Sequencing + Amplitude Envelope (timing knobs below)

Seven operator-tunable knobs that control the **timing of the MOX → RF
edges** and the **amplitude shape** of the TX I/Q at the start and
end of every keying event. All values are in milliseconds; live-
apply (changes take effect on the next MOX edge — no restart, no
MOX cycle required). Persisted across Lyra restarts.

### TR Sequencing (PTT → wire-MOX → RF timing)

Four scheduling knobs. They unwind in this order on every keying
event:

| Knob | Default | What it controls |
|---|---|---|
| **MOX Delay** | 15 ms | From operator-PTT (your click / space-bar / TUN) to the wire-MOX bit going hot. Gives the RX-protect step-attenuator + external filter-board relays a window to settle into TX configuration **before** RF appears. |
| **RF Delay** ⚠ | 50 ms | From wire-MOX hot to the "RF settled" edge (when actual RF appears on the antenna). **This is the hot-switch protection window for external SS linears** — their T/R relay needs typically 30–50 ms to settle. The default is bench-safe for typical 1 kW SS HF linears. **Reducing this below your amp's T/R settle spec can destroy the PA.** |
| **Space MOX Delay** | 13 ms | Keyup re-key window: the time between operator-keyup and the wire-MOX bit clearing. Allows a mic-clip / CW-dot-tail re-key in this window to collapse-stay-TX (no on-the-air drop, no extra T/R cycle). Also sets the upper bound on **Fade-Out Duration** below — fade-out must fit inside this window or it gets truncated at MOX-clear. |
| **PTT-Out Delay** | 5 ms | Final cleanup window after wire-MOX clears — before step-att restores, OC pattern flips back to RX, and `moxActive` emits false. Lets external relays finish switching back **before** the RX front-end re-opens. |
| **TX-Stop Delay** | 10 ms | **In-flight UDP datagram clear window.** Time between the TX-DSP channel stopping (blocking flush) and the wire MOX bit clearing on keyup. UDP datagrams already-sent (or sitting in your OS network buffer) carrying MOX=1 + non-zero TX I/Q need this window to actually reach + be processed by the HL2 BEFORE the wire MOX state flips — otherwise the gateware could see momentary MOX=0 with stale TX I/Q from a previous datagram. Default 10 ms matches the verified-reference value. Reduce only on a very low-latency NIC + LAN where you're confident no datagrams sit in OS buffer. |

### Amplitude Envelope (cos² fade on TX I/Q)

Two knobs that shape the **amplitude** of the TX I/Q at the EP2
wire-pack stage. The shape is a cos² half-cycle (raised cosine —
smooth, no high-frequency content, the gold-standard envelope for
PTT-onset shaping).

| Knob | Default | What it controls |
|---|---|---|
| **Fade-In Duration** ⚠ | 50 ms | The cos² ramp from zero to full amplitude at keydown. **Belt-and-suspenders amp protection** — even if RF Delay is right, the soft amplitude rise INSIDE the RF Delay window adds redundant protection against any residual MOX-bit / relay timing skew. Default matches the default RF Delay so the ramp completes exactly when "RF settled" fires. **Reducing this without knowing your amp's switching behaviour can expose the PA to hot-switch transients.** |
| **Fade-Out Duration** | 13 ms | The cos² ramp from full amplitude to zero at keyup. **Must fit inside Space MOX Delay above** — the gateware DAC stops consuming TX I/Q the instant wire-MOX clears, so a fade-out longer than Space MOX Delay gets truncated mid-ramp (audible click). RF going DOWN doesn't damage amps (the relay disengages cleanly), so this is shorter than Fade-In — purely click-prevention. |

The asymmetric default (50 ms in / 13 ms out) reflects the
**asymmetric risk**: RF coming UP into a still-switching relay can
destroy amps; RF coming DOWN cannot.

### Restore hot-switch-safe defaults

A single button that resets all seven values to **15 / 50 / 13 / 5 /
50 / 13 / 10** ms — the bench-validated profile that's safe for typical
1 kW SS HF linears (and reference-faithful for the in-flight UDP
datagram clear). Use it any time you've experimented with values and
want a known-good starting point.

> **The two layers compose into one "clean PTT onset" story.** The
> TR-sequencing values control *scheduling* of the MOX → step-att →
> RF → cleanup edges; the amplitude envelope shapes the *I/Q
> amplitude* itself. At defaults the fade-in completes exactly when
> "RF settled" fires (50 ms after wire-MOX hot), and the fade-out
> completes exactly when wire-MOX clears (13 ms after operator-keyup).

> **Live-apply behaviour:** changes take effect on the next MOX edge,
> not the in-flight one. If you change a value while the radio is
> keyed, the in-flight transition finishes at the prior rate; the
> new value applies at the next keydown or keyup. So you can A/B
> values mid-session by changing then re-keying — no MOX cycle,
> no app restart.

### Tune drive (what the TUN button keys at)

A 3-way **Tune drive** picker decides the power the [TUN
button](#tune-drive-what-the-tun-button-keys-at) uses when you key it, plus the two values it
can draw from:

| Mode | TUN keys at |
|---|---|
| **Use TX Drive slider** | your live TX Drive % — same as a normal transmit (the classic behaviour). |
| **Use Tune slider** | the separate **Tune slider** % below — a per-band, live-adjustable level (remembered per band, and also shown inline on the TX panel while armed). |
| **Use fixed drive** | the **Fixed drive** % below — one value, the same on every band, ignored sliders. |

In the two non-slider modes Lyra stashes your TX Drive on key-down and
restores it when you un-key, so tuning at a safe low power never disturbs
your voice-TX setting. Only the spinner the active mode uses is enabled.

> **TUN can never exceed your Max TX drive.** Both the Tune and Fixed
> spinners are capped at your **Max TX drive** ceiling (Settings → TX),
> and the wire enforces the same ceiling on every drive write regardless
> — so a tune level can never overdrive past the maximum you've set. The
> typical workflow: set a low tune level (e.g. 25 % into a dummy / tuner)
> and a higher voice-TX drive, and TUN tunes safe while your QSO drive is
> untouched.

### Pulsed tune (for loading an amplifier)

**Settings → TX → Tune → Tune button sends** has two choices:

- **Steady carrier** — the normal tune carrier.
- **Pulses** — the same carrier in short bursts. The amplifier reaches full
  peak power in every burst, while its tube and power supply see much less on
  average. Made for tuning amplifiers with a tetrode or other tube that should
  not sit at full carrier for long.

With **Pulses** chosen the button on the TX panel reads **Pulse**.

| Setting | Starts at | What it does |
|---|---|---|
| **Pulses** | 30 per second | How many bursts a second (5 to 50). |
| **On time** | 25 % | How much of the time the carrier is at full power. |
| **Ramp** | 6 ms | How long each burst takes to rise, and to fall. Longer is softer. |

The lines below them show the **window** (the time from one pulse to the next),
the **on time**, the **total ramp** (up and down together), the **total pulse**,
and the average power. Lyra limits the three settings so the pulse always fits
the window. Changes count from your next press of Tune.

**Good to know**

- **Use a peak-reading wattmeter** or a scope to load the amplifier. Lyra's own
  watt meter reads low on pulses, because the radio reports an average.
- An **automatic antenna tuner** may need the steady carrier. Match the antenna
  first, then load the amplifier with pulses.
- **SWR protection** works on pulses. It looks at several whole pulses, so it
  acts within about half a second.
- **Calibrate this band** and the learning of **Max Output** need the steady
  carrier, and wait while pulses are going out.
- **SWR Sweep** always uses a steady carrier.
- A program or MIDI button that starts Tune gets the same choice.

---

## Settings → VOX (voice-operated transmit)

**VOX** keys the radio when you speak and drops it after your voice
stops — hands-free SSB, no PTT. It has its own Settings tab (kept off
the TX tab to keep that one uncluttered), and an arm/disarm button on
the [TX panel](#tx-panel).

VOX is a **keying decision only** — it watches your mic and RX audio and
decides when to key. It adds **zero** DSP to your transmit signal, so it
can't colour your audio and is safe alongside every TX feature. It keys
**voice modes only** (never CW), and **never overrides a manual or
foot-switch key** — a hardware key always wins, and VOX only ever
releases the key it took itself. Default **OFF**.

### Arming

Tick **Enable VOX** here, or click the **VOX** button on the TX panel —
the two stay in sync. Green = armed (listening); red **●** = keying now.
To stop instantly, click the button off (or in Settings untick Enable):
that drops a VOX-held transmission the same moment, without waiting for
the timing to run out. A foot-switch or MOX press also overrides VOX at
any time.

### The two level meters (dial against these)

dBFS threshold numbers are hard to guess, so the tab shows two live
colour bars — green at low level rising through yellow to red. The mic
bar has markers for the levels your voice must pass. The bars are live even
when VOX is off, so you can set everything up before arming.

- **Mic level** — the live level of the mic you picked under Settings → TX
  (radio mic, Line In or a PC mic), before Lyra's own audio processing.
  The **cyan marker** is your **Threshold**. Speak normally and watch where
  your voice peaks; set Threshold **just below** those peaks but **above** where the bar sits
  when you're silent (desk / room noise).
  The **orange marker** is **Anti-VOX**. It moves with your speakers: louder
  speakers push it right, quiet speakers or headphones leave it at the left.
  **Anti-VOX strength** shifts it. VOX keys when your voice passes **both**
  markers.
- **Speaker level** — what Lyra sends to your speakers, after the **Vol**
  slider and **Mute**. It greys out when Anti-VOX is off.

### The knobs

- **Threshold** (dBFS, default −35) — how loud your voice must be to key
  TX. Higher (toward 0) = you must speak up / desk noise won't trip it;
  lower = more sensitive. Set it with the Mic-level bar (above).
- **Open delay** (ms, default 10) — how long your voice must stay above
  the threshold before VOX keys. Rejects clicks, thumps and short
  noises. Raise it if stray sounds key you; keep it small so speech
  onset isn't clipped.
- **Hang time** (ms, default 300) — how long TX is held after your voice
  drops below the threshold. Bridges the gaps between words so VOX
  doesn't chatter mid-sentence. Raise it if VOX drops between words;
  lower it to release faster at the end of a transmission.
- **Anti-VOX** (toggle + strength, default ON / −15 dB) — stops a received
  station from keying you through the mic. Your voice has to be louder than
  what your speakers may put into the mic. With the speakers turned down it
  does nothing, and you can always talk over a loud station. Raise the
  strength if a station keys you, lower it if your voice doesn't. It cannot
  see the volume knob on the speakers themselves, so set it again if you
  change that. On headphones you can leave Anti-VOX off.

### Good to know

- VOX works on every radio, with the radio's mic, Line In or a PC mic (VAC).
  It does not work in CW or the digital modes, or with audio from a TCI
  program.
- After you release MOX or a foot switch, or if a key is cut off, VOX waits
  until you pause before it keys again.
- If the TX timeout or SWR protection ends a VOX transmission, Lyra switches
  VOX off. Fix the cause, then click the **VOX** button again.
- The first words can be clipped, because VOX has to hear you first. If you
  use a **mic hold** on the TX tab, that time is silent as well.

### Quick setup

1. Pick a voice mode and leave VOX off while you set it up.
2. **Cyan marker:** turn the speakers down and talk normally. Set
   **Threshold** so the cyan marker sits a little below your voice peaks,
   but above where the **Mic level** bar rests when you are quiet.
3. **Orange marker:** play a station at your normal volume and stay quiet.
   Raise **Anti-VOX strength** until the orange marker sits a little above
   the bar.
4. Turn **VOX** on. The station should not key you, and talking over it
   should. If your voice does not key, lower the strength a few dB. The
   button shows green when armed and red while it keys.
5. If the start of words is cut, lower **Open delay**. If it drops between
   words, raise **Hang time**.

All settings persist across sessions.

---

## Settings → PA Gain

Per-band TX power calibration and amplifier protection, all set from a
**dummy load with your amplifier out of line** and PA Gain left at **100**.

> ⚠ **Always calibrate into a dummy load, amp OUT.** Calibrate at **full
> drive (100 %)**, and **not in CW** — CW won't make a steady tune carrier,
> so use SSB / AM / FM.

**Calibrate each band (do this first).** Under **PWR meter calibration**:
key a **full-drive TUN** carrier, read your **external watt-meter**, type
that figure into **"Your watt-meter reads:"**, and press **Calibrate this
band**. You don't have to hold TUN while you type — Lyra captures the
reading *while you tune*, so you can drop TUN, type, and calibrate. At full
drive that one press does **two** jobs: it trims the on-screen PWR meter to
match your external meter, **and** it fills that band's **Full Output (W)**
(the amp-cap reference) — so you measure each band just once. Repeat for the
bands you use. (Calibrate below full drive and only the meter trim is set;
the status line tells you.)

**ANAN-7000DLE, ANAN-8000DLE, Orion MkII, Anvelina-Pro3 and Red Pitaya:**
versions up to 0.25.56 read far too few watts on these radios. The first
time you connect one with a newer version, Lyra clears its old meter
calibration and learned cap levels, because they no longer fit. Calibrate
each band again, then TUN each band again if you use the Max cap. On every
Protocol 2 radio, the PWR meter now follows this calibration.

**Ready-to-calibrate indicator.** A live box sits right beside the
**Calibrate this band** button so you don't have to remember the two setup
traps — it's **green "READY ✓"** when you're set, and warns otherwise:
**red "IN CW — CAN'T TUNE"** if the band is in CW (CW makes no steady tune
carrier — switch to SSB / AM / FM), or **amber "…% — NOT FULL"** if the drive
TUN will use isn't at 100 %. It follows the *right* drive automatically — your
**TX Drive** slider, or the **Tune** slider / **Fixed** tune drive if you've
set a separate tune drive in **Settings → TX** — and names which one to bump.

**PA Gain By Band.** One number per band, default **100 = neutral** — leave
it at 100 while calibrating. Each HL2, and each band, varies, so nothing is
computed: it's a per-band trim you can later nudge to tame a hot band or
push a weak one. Drive % stays the dial; this calibrates what the dial
*means* in watts. Each row's **Clear** button starts that band over — it
resets **PA Gain → 100**, wipes its **Full Output**, and un-learns any cap
tuning for the band, so you can re-calibrate it from scratch.

**Full Output (W).** The watts each band makes at full drive — **filled for
you** when you Calibrate that band at full drive (or type it by hand). Shows
"—" until measured. It's the reference the watts cap needs.

**Max Output (amp protection).** Once you've calibrated the bands you use:
tick **Limit TX output to ___ W** and set your cap, then tick **Enable Max
cap (arm)** — the cap does **nothing until it's armed**, and you can't arm
it until at least one band is calibrated. Now key **TUN** on each band: Lyra
walks the power up from below and **parks that band on the highest drive
step that stays *under* your cap** — the **Cap tuned** column shows a green
✓ when locked, a red — when not yet tuned. SSB and the other modes then hold
each tuned band at that level automatically, capping voice peaks without
chasing them. A band you haven't tuned runs *conservatively under* the cap
until you do. Change the cap → re-key TUN on each band to re-learn.

Because the approach is always *from below* and parks on the under-cap
step, the output never overshoots — safe for a solid-state amp where a
fraction of a watt over matters. *(This replaces the old "Max TX drive %"
control — the watts cap supersedes it.)*

**Why a band can land noticeably under the cap.** The Hermes Lite's drive
control is **coarse** — the on-board DAC has only about **16 hardware
steps**, and each step is a *different* number of watts on every band. Your
cap almost always falls **between** two of those steps (for example, one
step makes 3.0 W and the next jumps to 3.7 W, with nothing available in
between). Lyra always chooses the step just **under** your cap, so on that
band a 3.5 W cap holds at ~3.0 W — not because the servo is timid, but
because that is the closest the radio can get without going *over*. This is
deliberate: under-is-safer is the right call for amp protection, and the
level is rock-steady rather than flickering across the gap. Landing exactly
on the cap would require finer-than-hardware drive control (filling the gaps
between the coarse steps with the continuous digital gain) — a planned
future refinement, not something worth rushing into the safety path.

**Power curve (per band).** Measures how many watts each Drive setting makes,
and draws it. It only measures: your Drive and Tune settings, and your
transmitted power, stay as they are.

1. Connect a **dummy load** and take the **amplifier out of line**. The run
   goes up to full power.
2. Calibrate the PWR meter for the band first (above). The curve is only as
   good as that reading.
3. Tune to the band, in SSB, AM or FM. Turn off PureSignal and **Enable Max
   cap** if they are on.
4. Click **Measure ...** and then **Transmit**. Lyra sends a steady carrier
   from low to full drive, for about 15 seconds. Press **Stop**, your foot
   switch or MOX to end it early; nothing is saved then.

The line shows the watts at every Drive percent; point at it to read a value.
Dashed lines mark where your **Drive** and **Tune** are now. It stops by
itself if the SWR goes over 2:1. If you turned Enable Max cap off, turn it on
again before the amplifier goes back in line.

**Drive and Tune in watts.** Tick **Show the Drive and Tune sliders in watts**
and the two sliders on the TX panel read in watts on every band you have
measured. Off by default.

- **Nothing to set again.** Every band keeps its Drive and Tune setting and its
  power; only the reading changes. Untick it and you are back in percent.
- **Sliders go up to** sets where they end, for example 20 W. At **Full power**
  they end at what the band makes. This is only the scale: to protect an
  amplifier use the Max cap. If the cap holds the power down, the slider can
  show more than goes out.
- **Still in percent:** bands that are not measured, transverter bands, a
  remote desk, CW on a Hermes Lite 2, and while the radio is stopped. TCI
  programs, MIDI controllers and the other Settings pages always use percent.
- The watts are for a steady carrier. Voice peaks can come close to it; the
  average of a voice is much lower. A pulsed tune reads lower on a meter.
- There is one curve per band. On a wide band such as 10 m the far end can be
  a little off.
- Tune moves in whole percent steps, so where the power climbs fast it jumps
  by about a watt.

> **⚠ The cap won't limit until you arm it.** Ticking **Limit TX output to**
> only sets the *value* — the cap does nothing until you also tick **Enable
> Max cap (arm)**, which stays greyed until you've calibrated at least one
> band. This is deliberate: a cap can never *silently* mis-limit your power.
> If you arm before a band has a **Full Output** reference, that band runs a
> safe conservative **~30 % drive** fallback (power reads LOW) until you
> calibrate it. While Max cap is armed, a **CAP** chip stays on the TX panel
> on every band (including at low Drive): amber **CAP learn** = not yet
> TUN-locked, cyan **CAP nW** = locked at your set watts. The chip stays
> fully visible when Drive is under the lock — RF may drop, but the learned
> ceiling does **not** follow Drive back up. Raising the slider past the
> lock while keyed must not flash full output; RF stays at the capped watts.
> If you
> don't run an amplifier, just leave the cap unticked and Lyra transmits at
> full drive. *(Upgrading from an older version keeps an existing cap armed,
> so you never lose amp protection on update.)*

---

## QRV board

Who is on the air — call, band, mode, and app. Lyra, STD, and Logger can
share the same roster at **https://qrvsdr.cc**. The Discord **#qrv**
message is that same board, refreshed by the server, not by Lyra.

**Off until you turn it on.**

1. **Settings → Network** → tick **Enable QRV board (opt-in; default off)**.
   Confirm the callsign (station call is pre-filled if you already set one).
2. Click **▶ Start** so the radio is actually running.
3. Open the panel: toolbar **QRV** chip (right after **Apps**), **View →
   QRV**, or **Open QRV panel** on the Network tab. It floats like
   PureSignal.
4. Press **QRV** on the panel. Heartbeats go to `https://qrvsdr.cc/v1/`
   about every 30 seconds. The service issues an install key on first
   success (shown truncated; **Regenerate** drops it).
5. Press **QRT** when you are done. Disable, radio disconnect, and quit
   also send QRT so the row leaves the board.

**Exact frequency** is a separate checkbox, default **off**. Roster users
can see Hz only if you share it. Discord **#qrv** never gets Hz or the
optional 40-character note.

**Tune from the panel.** A row is clickable as a spot only when it is a
**Lyra** station that **shared Hz**. **Double-click** the call or frequency
to take the focused receiver (green border — RX1 or RX2) to that carrier
and the posted Lyra mode — same path as a TCI / cluster / panadapter
spot. **Single-click** only highlights the row. STD and Logger rows, and
Lyra rows without Hz, do not retune (same callsign on two apps is two
rows; only the Lyra line tunes). Discord and the public website are not
tune surfaces.

Lyra POSTs only presence: call, band, mode, app, optional Hz, optional
note. No QSOs, logs, spots, or audio. If the service is down the panel
shows an error and backs off; the radio is unaffected.

---

## Settings → Network (TCI)

**TCI** (Transceiver Control Interface, the Expert Electronics protocol)
lets logging, cluster, and digital-mode programs drive Lyra over your
local network — set frequency, mode, and filter; read your current state;
and pull DX-cluster spots onto the panadapter. SDRLogger+, Log4OM, N1MM,
WSJT-X and others speak it.

Lyra runs a TCI **server**; the other program connects to it as a client.

- **Bind address** — which network interface to listen on. Leave blank /
  `0.0.0.0` to accept connections from any interface (e.g. another PC on
  your LAN); use `127.0.0.1` to allow only programs on this same PC.
  Who may connect, and the password for a remote voice session, live on
  [Settings → Remote](#settings--remote).
- **Port** — the TCI listening port (Lyra default **40001**, same as
  ExpertSDR3). Older Expert gear and some logger templates still use
  **50001** — match whatever is in this box, not a guess.
- **Rate limit** — minimum gap between repeated broadcasts of the same
  value, to avoid flooding a client during fast tuning.
- **Drop TX if the program freezes** — 15 to 30 seconds, default 15. If a
  program puts Lyra in transmit over TCI and then freezes, Lyra stops
  transmitting after this many seconds without an answer, and disconnects
  the program. A working program answers by itself, so long overs are not
  cut. A program that never answers is left alone; the TX timeout still
  covers it.
- **Send full state to clients on connect** — push the current
  frequency/mode/filter the moment a client connects, so it starts in
  sync.
- **Add "CW" to the modulations list (CWL/CWU alias)** — some clients
  only understand a bare `CW`; enable this so they can select it.
- **Emulate ExpertSDR3 / Emulate SunSDR2 PRO** — default **on**. JTDX
  and WSJT-X only attach to that protocol/device pair; they also need
  `start;` **before** `ready;` (otherwise WSJT-X says “TCI not switched
  on” even when this checkbox is on). MSHV and Open SSTV accept Lyra's
  own names. Un-tick only if you need Lyra to identify as itself.
- **TCI server running** — the master on/off. When on, the header shows
  the **● TCI** indicator (green with a client count, amber when idle).

**Audio / IQ streaming** is automatic: if a connected client asks for an
audio or IQ stream, Lyra sends it the receiver audio (or raw I/Q) as TCI
binary frames — no extra toggle needed. Lyra advertises the audio format
(48 kHz / float32 / stereo / 2048-sample frames / 50 ms TX-buffer hint)
at connect so the client decoder configures itself correctly the moment
it attaches.

**Two TCI channels** (HL2 / BrickSDR2 SUB). Lyra advertises **`channel_count:2`**.
There is **no extra Settings → Network toggle** for RX2 — SUB is the
Tuning **SUB** button (or TCI `rx_enable:1`). Mapping matches deskHPSDR /
Thetis, not “channel 1 = always RX2”:

| Client command | What Lyra does |
|---|---|
| `vfo:0,0` / `dds:0` | RX1 / VFO A |
| `vfo:0,1` | **SPLIT VFO B** (TX offset) — does **not** turn SUB on |
| `vfo:1,0` / `dds:1` | **RX2 / SUB** frequency |
| `rx_enable:1` | Enable / disable SUB |
| `modulation` / `if` on channel 1 | RX2 mode / IF |

Setting an RX2 frequency does **not** auto-enable SUB. Drive SUB with
`rx_enable` or the panel button.

**Signal-strength readings.** Lyra broadcasts calibrated dBm as
`rx_channel_sensors:RX,SUB,<dbm>` — RX1 is **`0,0`**, RX2 is **`1,0`**.
The RX2 sensor is sent whenever a client is connected; with SUB **off**
the reading is a quiet floor (about −140 dBm), not a live second
receiver. Combo auto-RST (below) still uses the **RX1** S-meter (and
Combo SNR is RX1-only).

### SDRLogger+ Combo link

**SDRLogger+** is the companion logging program (by the same developer).
Over an ordinary TCI link it already drives Lyra and shows spots — but
turning on **Combo** upgrades that one-way link into a two-way
*collaboration* that runs over the **same TCI socket**: no bridge app, no
second connection, no extra port. The CW Console, the CW Decoder and the
logger start acting as one desk.

**Engage it** with a single switch:

1. **Settings → Network** → tick **"SDRLogger+ Combo (share CW Console
   contact)"**. It's **off by default**, and it's a per-machine setting
   that's remembered.
2. Make sure **TCI server running** is on (Combo rides the TCI link), and
   that **SDRLogger+ is connected to Lyra as a TCI client** (point its
   radio/TCI connection at Lyra's IP + port, the same **40001** default
   above unless you changed it).
3. When the two are linked, SDRLogger+ shows a **`● Lyra Combo`** badge in
   its Log-Entry header — that badge is your confirmation the link is live.

With Combo on, four things happen automatically as you work a station:

- **Call → logger.** Put a call in Lyra's CW Console **His call** — type
  it, or grab it from the [CW Decoder](#reading-cw--the-rx-decoder) — and
  it lands in SDRLogger+'s log entry and fires its callbook (QRZ / HamQTH)
  lookup. You copy the call once, in Lyra, and the logger catches up.
- **Name → back to `{NAME}`.** After that lookup resolves, SDRLogger+
  sends the operator's **first name** back to Lyra, which fills the
  **`{NAME}`** token in the CW Console. A reply macro like
  `{CALL} DE {MYCALL} GE {NAME}` now greets them by name with no typing.
- **Received signal → RST.** SDRLogger+ can auto-fill the **S** digit of
  **RST-Received** from the **RX1** calibrated S-meter (TCI channel 0) —
  so the number it logs is exactly what your main meter shows, not a
  guess. Lyra also sends a small signal-to-noise figure alongside it
  (Combo only, **RX1**) so the logger peak-holds and fills the S **only
  on a real signal**, not on the band noise. Turn on the **S-auto**
  control next to the RST-Rcvd field in SDRLogger+; typing a value
  latches it to manual, and working a new call re-arms it. Works on
  SSB / CW / digital (not SAT). SUB / RX2 is **not** used for Combo RST
  (that slice is **held** — Combo stays on the RX1 meter).
- **One-click log with `{LOG}`.** Add the **`{LOG}`** action token to a CW
  macro — e.g. `TU 73 {MYCALL} ee {LOG}` — and sending that macro sends
  the sign-off *and* logs the QSO in SDRLogger+ (call, RST, mode and
  frequency all stamped from the shared state). A macro
  that is **only**
  `{LOG}` is a log-only button that keys nothing. See
  [CW operating](#cw-operating-paddle-keyboard-tci) for how `{LOG}` sits in
  the token palette (it's the **yellow** action chip).

Combo is a Lyra ↔ SDRLogger+ conversation — a plain third-party TCI logger
simply ignores the extra messages, so leaving it on does no harm. Nothing
here changes the normal TCI control/spots behaviour; it only *adds* the
contact-sharing, name-back, signal-report and one-click-log conveniences on
top.

### CW keying over TCI

A TCI logging or contest program can **key CW through Lyra** — it sends
the text, Lyra's keyer generates the Morse and the radio puts it on the
air (the same path the on-screen CW Console uses). Lyra implements the
Expert Electronics TCI CW commands:

- **`cw_macros`** — send a plain message ("CQ TEST DE N8SDR"), the
  everyday "send this text" command.
- **`cw_msg`** — the contest exchange as prefix / callsign / suffix
  (e.g. `TU` / `N8SDR` / `599 004`), with `$N` to repeat the callsign.
- **`cw_macros_speed`** — set the keying speed (WPM); a bare query reads
  it back.
- **`cw_macros_stop`** — abort the current send immediately.
- **CW terminal** — the key line stays up between letters so you can
  correct the callsign mid-send. Lyra reports when the queued text has
  drained and when the callsign's last letter starts. `|SK|` (and the
  other prosigns) join as one character; `<` and `>` step the speed by
  5 WPM inside the text. Turning the terminal off finishes the letters
  already queued, then drops the line. Idle for 30 seconds drops it
  too.

Keying only happens in **CWU/CWL** (in any other mode the commands are
ignored). Set your logger's TCI keyer to Lyra and it sends straight
through. SDRLogger+, N1MM and similar work this way.

**TX sensors** (mic dBm, RMS watts, peak watts, SWR) keep streaming
while you are receiving, so a client's transmit meters do not go blank
between overs. A fifth number, ALC headroom in dB, rides on the same
line. It is −200 while receiving, and a client that reads the first
four numbers is unchanged.

### Digital modes over TCI (FT8 / FT4 / MSK144 / Q65 / etc.)

Lyra is a fully bidirectional TCI partner for the digital-modes clients
operators already use — MSHV, JTDX, WSJT-X and similar. There is **no**
in-radio RTTY (or FT8) decoder; run those programs from **Apps**. The
client both **receives** Lyra's RX audio over TCI and **sends** its
modulator audio back over TCI for Lyra to transmit; no VAC, no virtual
cables, no host-side sound card needed.

**One-time setup:**

1. **Settings → Network (TCI)** — make sure the server is running and
   the port matches what your digital-modes client expects (Lyra default
   **40001**).
2. **Settings → TX → Mic + ALC → Mic source** — pick **TCI**. This
   routes the digital-mode client's audio into Lyra's TX chain in
   place of the hand-mic. (The client can also auto-select TCI by
   sending a `TRX:0,true,tci` command — supported, but having the
   picker on TCI means manual TUNE buttons in the client also work.)
3. In the client (MSHV / WSJT-X / JTDX) configure: TCI server
   `127.0.0.1:40001`, sample rate **48 kHz**, block size **2048**,
   buffering **50 ms**. Most clients set these defaults out of the box;
   just confirm.

**Operating flow:**

* The client tunes Lyra's VFO and sets the mode (typically **DIGU** for
  FT8 on the standard 14.074 / 7.074 / 21.074 / … MHz dial frequencies).
* RX audio streams to the client continuously; its waterfall decodes the
  band exactly as if the client were attached to any other TCI radio.
* When the client wants to transmit, it sends a TRX-on command. Lyra
  keys MOX the same way the TX-panel **MOX** button does. The client's
  modulator audio is fed through the WDSP TXA chain (with your **TX mic
  gain**, **ALC**, **leveler**, **TX bandpass**, and any EQ active), and
  onto the radio. At keyup the client sends TRX-off; Lyra returns to RX.
  A **TUNE** command keys the same path as the TX-panel **TUN** button.
  TX-audio **CHRONO** headers use the rate / samples / format / channels
  negotiated at connect — not a fixed 1024-sample assumption.

> Lyra's TCI keying follows the Expert TCI protocol exactly: the
> transmit/receive state is confirmed to the client on the **real key
> edge** (not before it). A client therefore cycles cleanly between
> transmit and receive on every over — no getting stuck in transmit and
> no lag returning to receive, even for clients that gate their own
> keying tightly on the reported state (MSHV, etc.). Tune buttons in the
> client key and release the same way.
* The **Mic gain** slider on the TX panel still applies to TCI audio —
  the same chain handles voice and digital. [Profiles](#profiles-txrx-chain-presets)
  now save mic gain (and the TCI RX-out gain), so you can keep an SSB-voice
  profile and an FT8/MSHV digital profile each with their own trim and
  bind them per mode family — switching mode then recalls the right trim
  automatically.

**Dedicated TCI-only gain slider** (Settings → Network → TCI server
group). One ±dB knob sized for the common digital-mode mismatch, so you
can dial the TCI path without disturbing your voice mic gain:

- **RX-out gain** (−40 … +10 dB, default **0 dB** = unity) — attenuates
  or boosts the audio Lyra **sends** to TCI clients. Drop this if
  MSHV / JTDX / WSJT-X show an unusably hot waterfall and the
  client-side RX gain slider isn't bringing it down enough. 0 dB =
  Lyra's RX level. Takes effect at the next emitted audio packet
  (~43 ms at 48 kHz / 2048-sample frames).
- The **AF** slider on the Audio panel does **not** change the TCI
  audio — it only sets your own listening level. Turn AF up for your
  ears without disturbing WSJT-X; set the level for the digimode app
  with RX-out gain above.
- **Coming from an older Lyra?** TCI audio used to follow the AF
  slider, so many stations set RX-out gain well below 0 dB (often
  around −20 dB) to make up for it. That cut now makes the TCI audio
  far too quiet. Set **RX-out gain back to 0.0 dB** as a starting
  point, then set the level in your digimode program (WSJT-X, JTDX,
  STD …) with its own RX / input gain.

There is no Lyra-side gain on the TX audio it **receives** from a TCI
client: the level is set by the client app's own TX / drive slider,
Lyra's **digital drive %** (Settings → TX), and the TXA ALC, which in
DIGU/DIGL acts as a peak limiter only.

The slider is the live, always-available adjustment. The TCI RX-out
gain is also saved in [profiles](#profiles-txrx-chain-presets), so you
can store balanced ESSB-voice and digital setups and recall them —
manually or via per-mode-family auto-recall — instead of retouching the
gain every time you switch.

**Troubleshooting:**

* **MOX engages but the client says "no audio"** — confirm Mic source =
  TCI on **Settings → TX → Mic + ALC**; without it Lyra processes audio
  from the configured hand-mic source while the client's audio gets
  dropped.
* **Client RX waterfall looks unusably hot** — Lyra advertises the
  format at connect so the client's RX gain slider should land in a
  sensible position. If your client doesn't honour the advertised
  parameters, drop **Settings → Network → RX-out gain** (Lyra side,
  works for all clients at once) or the client's own RX gain slider
  until the waterfall sits in the normal −20 to −10 dB range.
* **MSHV / JTDX TX overdrives Lyra's ALC** — lower the client's own
  TX / drive slider (the client's modulator is louder than Lyra's TXA
  chain wants by default) and set power with Lyra's digital drive %.
  Watch the MIC and ALC bars on the multimeter while keying — MIC
  should peak around −10 to −6 dBFS with ALC barely budging.
* **You're transmitting but nobody's decoding you (no PSKReporter
  spots)** — usually means a frequency / band / power issue on the
  station side (wrong dial, antenna fault, low drive). Check the
  external watt-meter, confirm the band is open, and try a known-good
  digital-mode sked partner. The TCI audio path itself is verified
  reference-faithful end-to-end.

### Digital modes over VAC (Virtual Audio Cable)

If you'd rather wire audio the classic way — through a **Virtual Audio
Cable** instead of over TCI — Lyra has a built-in VAC path. This suits
clients you prefer to run by soundcard, or any setup where TCI handles
**control** (PTT, CAT, frequency, band) while the **audio** rides a cable.
That's the recommended split for MSHV: let TCI key the radio and follow
the band, and route the audio over VAC.

Operators who prefer TCI for **both** audio and rig control can skip VAC
entirely. VAC is for apps that only speak soundcard (or a second decoder
on RX2 via **VAC2**).

> **VAC carries audio only — it does not key the radio.** Keying still
> comes from TCI (or CAT). TCI *control* and TCI *audio* are independent;
> using TCI to PTT does **not** mean you're using TCI audio.

**You need two cables per VAC** (e.g. VB-Audio "CABLE" + "CABLE-B") — one
for each direction. VAC2 uses a **second pair** (CABLE-C / CABLE-D) and
needs **SUB** so RX2 is on the cable:

| Direction | Lyra side (Settings → Audio → VAC1) | Client side |
|---|---|---|
| **RX** (decode) | **Output device** = cable A (e.g. Line 1) | **Input** = cable A |
| **TX** (transmit) | **Input device** = cable B (e.g. Line 2) | **Output** = cable B |

**Setup:**

1. **Settings → Audio → VAC1** — tick **Enable** (or **Auto-enable for
   digital** so it follows DIGU/DIGL), set the **Output device** to the
   cable your client reads (RX), and the **Input device** to the cable your
   client writes (TX). Leave RX/TX gain at the defaults to start (0 dB /
   +3 dB). The status log shows `[vac1] LIVE: out='…' | in='…'` when it's
   up — if `in='(none)'`, no input device is selected and TX audio can't
   reach the radio.
2. **Settings → TX → Mic + ALC → Mic source = "PC Soundcard (VAC1)".**
   **This is the step that catches people.** Without it the TX chain reads
   a different source (the codec mic, or TCI) and you get **no power out**
   even though RX on the cable works. You can also tick **Use VAC1 as TX
   source** on the Audio tab (it is disabled when Mic source is TCI).
   Stay on **DIGU / DIGL** if Auto-enable for digital is on — USB turns
   VAC off.
3. **TCI for control:** keep your TCI client connected for PTT/frequency
   (Settings → Network). In MSHV's audio panel, point **Output** at the TX
   cable and **Input** at the RX cable (the reverse of Lyra), and pick the
   channel (Left) your cable carries.
4. The **[Leveler](#leveler-txa-pre-alc-amplifier-stage)** is held off
   and the ALC is a peak limiter only in **DIGU / DIGL** (since 0.25.36)
   — nothing to switch by hand.

**The fastest fix when a VAC transmit produces no power:** check the
**Mic source** — if it's on **TCI** (e.g. your TCI/voice profile left it
there), the TCI side claims the TX-audio path and pulls from an empty TCI
stream → silent → no RF. Set it to **PC Soundcard (VAC1)**. Saving a
**digital/VAC [profile](#profiles-txrx-chain-presets)** (which stores the
mic source *and* the VAC enable) lets you flip the whole setup with one
recall instead of toggling these by hand.

### DX-cluster spots

Lyra paints DX spots right on the panadapter at each spotted frequency —
callsign-tagged, with the spotter's **country** abbreviation. CW spots are
placed allowing for your **CW pitch** so they sit on the actual signal, not
zero-beat. **Click a spot** to tune to it *and* grab the call into the
CW-console contact row (so a `{CALL}` macro instantly addresses that
station). All controls live in **Settings → Network → DX-cluster spots**.

#### Three spot sources

Spots can pour in from any (or all) of three sources at once — they share
one list, and the filters, clutter caps and marker colours below apply to
all of them.

- **TCI** — spots pushed in by a logger or cluster app (e.g. **SDRLogger+**)
  connected to Lyra's TCI server. This works automatically: whenever such an
  app is wired to a DX cluster, RBN or Skimmer and connected over TCI, its
  spots land on the panadapter with no extra setup.
- **SpotHole** — a standalone internet aggregator (DX cluster + POTA +
  skimmer, all modes) that needs **no logger** of your own. It's an opt-in
  network feature, **off by default**:
  - **Fetch DX spots from SpotHole** — turn it on.
  - **Sources** — which SpotHole sub-feeds to include (e.g. `Cluster,POTA`;
    blank = every source).
  - **Only the band I'm on** — request just your current band so the list
    stays focused.
  - **Poll every** — how often Lyra refreshes from SpotHole.
  - **Initial age** — on connect, pull spots received within this window.
  - **Refresh now** — fetch immediately; a status line beside it reports
    what happened.
- **DX-cluster telnet** — connect to a *specific* node (VE7CC / DXSpider /
  AR-Cluster). Standalone, no SpotHole needed:
  - **Connect to a DX-cluster node** — turn it on, then set **Host** and
    **Port** for the node.
  - **Login call** — the callsign you log in with; **blank = your MYCALL**.
    Set a club call, a friend's login, or a node-registered call if the node
    requires one.
  - **Login cmds** — optional commands sent right after login (separate
    several with `;` or new lines).

  > **Tip — get more than CW.** Many nodes default to **RBN CW skimmer spots
  > only**. To also receive FT8/FT4 on VE7CC, set **Login cmds** to something
  > like `set/ft8;set/ft4` (and `set/nocw` to quiet the CW firehose). SSB
  > spots are human-posted, so they're always sparse.

#### Filters

These are display-only — the underlying list always keeps everything; the
filters just decide what's drawn.

- **Show modes** — a comma list, family-aware (e.g. `CW`, `SSB`, `DIGI`).
  Blank = every mode.
- **Show regions** — continent codes (NA/EU/AS/SA/AF/OC) and/or ISO-2
  country codes (US, CA, DE… — the same codes shown on the spot markers).
  For example `US,EU` = the US plus all of Europe. Blank = worldwide.

#### Clutter caps

These keep a busy band readable.

- **Show at most** — the maximum number of spots drawn at once (newest win);
  0 = unlimited. Default 25.
- **Per-freq max** — the maximum spots per frequency before the rest
  collapse into a **"+K"** badge on the newest marker (tames FT8 pile-ups);
  0 = off. Default 3.
- **Bucket width** — how close two spots must be to count as the same
  frequency. Default 500 Hz.

#### Marker colours

Set how the markers are coloured under **Marker colour**:

- **Source / client colour** (default) — colour by where the spot came from.
- **Single colour** — one custom colour you pick via the swatch.
- **By mode** — CW / phone / FT8-digital / RTTY tints.
- **By region** — a colour per continent.
- **By country** — a distinct colour per DXCC entity.

Tick **Show colour legend on the panadapter** to draw a small key.

- **Colour new spots** / **New-spot colour** / **New for** — a freshly
  arrived spot shows a distinct colour for N seconds so you notice it, then
  settles to the normal colour rules. (It's a *solid* colour, not a blink.)

The own-callsign highlight (below) and its optional toast still apply on top
of whichever colour mode you choose.

#### Your own callsign + notifications

- **Highlight my callsign when spotted** + **Highlight colour** — draw
  *your* spots in a colour you pick (default pink/magenta) so they stand out.
- **Pop up a notification when I'm spotted** — show a toast (and the header
  **★ Spotted!** badge) when your own callsign is spotted.
- **Re-notify after** — how long to wait before notifying again about your
  callsign, so you're not spammed (set to *every time* to disable the
  cooldown).

#### Other controls

- **Show spots on the panadapter** — master on/off for the overlay.
- **Max spots** — how many spots to keep in memory (the display caps above
  decide how many are *drawn*).
- **Spot lifetime** — how long (in **minutes**) a spot stays before it
  ages out.
- **Clear spots now** — wipe the current spot list.

---

## Settings → Remote

This tab holds two desks. **[Lyra to Lyra](#lyra-to-lyra)** is a second
copy of Lyra on the laptop. The
**[browser desk](#the-browser-desk)** is the separate page.

### Lyra to Lyra

Both computers run this same version of Lyra. This 0.25.25 build is
a beta of that link. The shack PC is the **host** and stays on the
radio. The laptop is the **desk** and does not open a local radio.
The host stays **Open**. HPSDR UDP stays on the shack LAN. The shack
panel stays live. Host unkey, TX inhibit, and TX timeout win. The
host can **Drop desk**.

On the laptop, the header reads **Host rig**, the MagicDNS name, and
the rig label. Local **Start** is hidden while this computer is
attached as the desk. The laptop leaves **Discover** and
**Add-by-IP** alone, and it sends no UDP to the radio.

#### Tailscale

Reachability is Tailscale Personal. Create an account and install it
on both PCs from
[tailscale.com/download](https://tailscale.com/download). The account
step is also at
[login.tailscale.com/start](https://login.tailscale.com/start). Sign
both computers in to the same personal account (a personal email such
as Gmail). An address on your own domain starts an Enterprise trial.
Leave Tailscale running. Both machines should show in the Tailscale
machines list. Lyra leaves the Tailscale Windows service alone.

On the shack, the read-only name on **Settings → Remote** is the
MagicDNS name. Use **Copy**, then paste that name on the laptop. A
public IP is refused. A blank name is refused. Lyra listens only on
the Tailscale IPv4 address (100.64.0.0/10). Leave Tailscale Funnel
off. Do not port-forward. Lyra does not listen on the open internet.

#### Where to click

Open **Settings → Remote**, group **Lyra to Lyra**. **Rig → Remote…**
opens that page.

On the shack: the read-only Tailscale name, **Copy**, **Allow desk**,
and **Drop desk**. Turn **Allow desk** on after you copy the name.
Until then, Lyra is waiting with the name ready to copy.

On the laptop: paste the shack name into the box whose placeholder is
*Paste the shack Tailscale name*, then **Attach to host**. **Detach**
is the way off. The name in the two boxes is the shack's name.

The password is shared with the browser Lyra Remote. Save it once on
the shack: **Settings → Remote → Password**, then **Password**,
**Confirm**, and **Save password**. The phrase rules are in
[Password and the voice session](#password-and-the-voice-session).

On the laptop, type that phrase only after **Attach to host**, in the
box whose placeholder is **Remote password**, on the same row as
**Start voice** and **End voice**. Lyra clears that box when voice
starts. The phrase is not kept on the laptop. The password stays off
the wire.

**Start voice** stays grey until the laptop is attached. On the shack,
**Start voice** stays grey.

#### The three connections

Three connections, all on the Tailscale address:

- **Control**, port **40111**. This is the path that unkeys.
- **Receiver and microphone audio**, port **40112**.
- **Spectrum**, port **40113**.

One desk at a time. A second laptop is told the shack is busy.

Windows may ask to allow Lyra on private networks for the audio and
spectrum ports. Allow private. Do not port-forward.

#### From the shack to the laptop

On attach the host sends its current radio state, and the laptop
follows it. Frequency, band, antenna, and drive stay the shack's at
connect.

Receiver audio is a mono tap taken before the shack volume and before
binaural, so the shack **Vol** and **MUTE** leave the laptop level
alone. The laptop's own volume sets the laptop level. When the host
has **SUB** on, the second receiver is its own mono tap, and the
laptop mixes it with **Vol RX2**.

The spectrum is the host picture, full span. The laptop zooms on its
own screen. The away desk picture stays at about **60 Hz** so the
connection can carry the receiver audio, the microphone, keying, and
the controls. A faster panadapter on that link is not used.

**Rig → Remote** is listed with the local radios. While this Lyra is
attached as the desk, Remote is the checked entry. Calibration and
the local **Start** button are hidden. The panels follow the host
rig. This computer does not open a radio of its own, and the local
transmit badges stay dark. Detach before choosing a radio on this
computer.

When the host has **SUB** on and that radio has its own second
receiver, the host sends that picture on the same ~60 Hz tick as the
main picture, and it sends the second receiver's audio. The main
picture stays at 60 Hz. Neither rate goes up. When SUB is off, no
second picture is sent. The desk's second panadapter shows the
host's second receiver, not a copy of the main one. A
single-converter SUB still sends the second receiver's audio and
does not send a second picture.

While attached, the desk follows the host mode. The key stays off
unless the host is in CW. The host sends its CW pitch. The desk
applies that pitch to the VFO, the marker, and the passband, so both
show the same carrier.

A straight key, the serial key line, CW chip **Send**, and the CW
macros tell the host to key. **Start voice** is required first.
Without it the desk says *Start voice before the key.* Sidetone
plays on the desk. The password is unchanged, and one desk is the
transmit owner.

On a Protocol 2 Brick, **Send** holds transmit for the whole message
and puts a carrier on the air for each element. Power is the
**Drive** slider. The **Tune** button stays off.

The decoder prints from the host audio the laptop is already playing.
Focus on the second receiver and it reads that receiver.

While the host is in CW, **Start voice**, the key, **MOX**, **Tune**,
and **2-tone** stay off at 150 ms or more. Outside CW, voice,
**MOX**, **Tune**, and **2-tone** stay off at 200 ms or more.
Listening stays up. The **CW** lamp is under 150 ms. The **Voice**
lamp is under 200 ms. A lit **Voice** lamp does not allow those
controls while the host is in CW and the ping is 150 ms or more.

S-meter, forward power, and SWR come from the host.

#### When the shack radio goes quiet

The shack tells the desk how its radio is doing, and the desk's status
line shows it:

- *Host rig · shack · radio not responding…* (amber) — the shack has
  heard nothing from its radio for 15 s.
- *Host rig · shack · radio lost (not responding)* (red) — the shack
  reached its **Radio lost after** limit and closed the radio.
- *Host rig · shack · radio stopped* — no radio is running at the shack.

While the shack radio is **lost** or **stopped**, the desk shows
**↻ Reconnect radio** where Start normally is. It asks the shack PC to
press Start for you; the shack status bar notes that the desk asked. It
starts **receive only** — it never keys the transmitter. The shack ignores
the request while a radio is already running or a connect is already in
progress. It can only bring back a radio that is still powered and
reachable on the network; Lyra cannot power a radio on.

A TCI program's `start;` on the desk does **not** send this request —
only the button does.

Both PCs need **0.25.49 or later**. With an older shack, the desk shows
the button but nothing happens.

#### From the laptop, while you listen

While attached, these follow the laptop onto the host: band,
frequency, mode, filter, RIT, Split, AGC, NR, squelch, drive, NB,
BIN, ANF, NNR, LMS, APF, TX bandwidth, antenna, and SUB.

**BIN** affects the shack speakers only.

#### Voice

Choose the laptop microphone on **Settings → Remote → Laptop
microphone**: **Windows default**, or a named input such as
Microphone High Definition. While this computer is attached as the
desk, the TX panel **Mic** control sets the laptop microphone level.
Type the password, then **Start voice**.
Microphone audio goes to the host and passes through the host TX rack
(EQ, leveler, speech, combinator, plate). The TX panel **Mic** control
is the laptop microphone level. PureSignal math stays on the shack.
The laptop **PureSignal** and **Amp View** panels show the shack
correction. From the desk, **PureSignal ON** and **2-tone** ask the
host. Start voice before **2-tone**. Voice-cal noise and the coupler
coupler-disable checkbox stay on the shack (**Settings → TX**).

During transmit, the laptop panadapter is that host transmit picture,
after the rack and before the **Drive** slider. The **Drive** slider
sets voice power. **Tune** uses the host Tune setting: **Use TX Drive
slider**, **Use Tune slider**, or **Use fixed drive**.

A silent link unkeys in about 300 ms. The number on the status line
is the worst ping, held about 3 seconds. Listening stays up past the
transmit gates.

**RX**, **CW**, and **Voice** sit beside that number. **RX** stays lit
while the desk is attached. **CW** lights when the latest ping is under
150 ms. **Voice** lights when the latest ping is under 200 ms. Dim
means out of range.

*The path is too slow to transmit.* means a ping crossed that gate.
*The link went quiet.* means the session dropped.

#### Digital apps on the desk

JTDX, MSHV, and Open SSTV on the laptop connect to TCI on this desk,
at `127.0.0.1` port `40001`. Receiver audio flows while the desk is
attached. Start voice before the app transmits. The host keys the
radio. The TX panel **Mic** slider is not applied to that app audio.
WSJT-X is not this path, and a virtual audio cable is not required.
The port stays on this computer. It is not opened to the internet,
and Tailscale Funnel stays off.

#### The path you need

The picture and the receiver audio travel shack to laptop, so the
number that matters is the shack's **upload** and the laptop's
**download**.

- **Preferred:** 100 Mbps in that direction, and a round trip under
  40 ms.
- **Supported for listening:** 25 Mbps in that direction, and a round
  trip under 100 ms. That holds the 60 Hz picture and the receiver
  audio.
- **Under 25 Mbps** is not supported. A phone tether sits under
  that floor. While the host is in CW, **Start voice**, the key,
  **MOX**, **Tune**, and **2-tone** stay off at 150 ms or more.
  Outside CW, voice, **MOX**, **Tune**, and **2-tone** stay off at
  200 ms or more. Listening continues above that. A
  silent link unkeys in about 300 ms. The desk shows a short
  peak-held ping and **RX**, **CW**, and **Voice** lamps for the
  latest ping. The **CW** lamp is under 150 ms. The **Voice** lamp
  is under 200 ms.

Lyra watches the round trip and whether the picture is arriving
whole.

#### Desk profile

**Save desk profile** and **Recall on host** sit on this tab. They
work while you are attached as the desk.

**Save desk profile** keeps the laptop's filters and transmit rack on
the laptop. **Recall on host** applies that set on the shack for this
session, and also applies AGC, NR, NNR, NB, ANF, LMS, APF, squelch,
RIT on/off, and CW pitch for the session. The shack's saved profile
stays as it was. **End voice**, **Detach**, or **Drop desk** puts the
shack's own filters, rack, and those receiver settings back. The
**Mic** slider level is part of the laptop profile and is applied on
the laptop.

Browser Lyra Remote (TCI) is a separate path, in
[The browser desk](#the-browser-desk). One transmit owner: a browser
voice session and this link take the microphone one at a time.

If this beta misbehaves, reinstall the GitHub **v0.25.22** installer.
Settings stay. That build has no Lyra to Lyra.

### The browser desk

The browser desk is a separate package, [Lyra Remote](https://github.com/N8SDR1/Lyra-Remote). Download it from [Lyra Remote releases](https://github.com/N8SDR1/Lyra-Remote/releases). How the page works is in the [Lyra Remote wiki](https://github.com/N8SDR1/Lyra-Remote/wiki). Lyra does not host the page. On the computer you are sitting at, double-click **Open Lyra Remote.cmd**. The browser opens `http://127.0.0.1:4173/`. That address is the page. The box at the top of the page is Lyra, `ws://` plus the radio computer and the TCI port from **Settings → Network** (default `40001`).

Same computer: leave the box at `ws://127.0.0.1:40001` and leave **Bind address** at `127.0.0.1`.

Another computer on the house network: copy the package there and open the page on that computer. Do not browse to the radio computer to get the page. On the Lyra computer set **Bind address** to `0.0.0.0`, allow inbound TCP on the TCI port for private networks, and fill the page box with `ws://` plus this computer's house-network address and that port.

Keep the port on the house network. Do not forward it to the internet.

The same **Settings → Remote** choices cover this page and the later full IP remote. The listen address and port stay on **Settings → Network**.

### A direct connection

The browser opens a link straight to the Lyra that is already running. Audio, the spectrum, and tuning commands travel between those two programs on your own network.

No outside server carries the link. No account is created anywhere else. No authentication service is contacted, and nothing is sent away to be checked. Lyra decides, on the computer where Lyra is running, which addresses may connect and how the password is kept.

### Who may connect

**Accept only these** and **Refuse these** take one full address, or a range written as a prefix.

- `192.168.1.40` is one computer.
- `192.168.1.0/24` is `192.168.1.0` through `192.168.1.255`.
- `192.168.0.0/16` and `10.0.0.0/8` are wider ranges.

A short piece, a star, or a dash range is refused. Separate entries with a new line, a comma, or a space.

Leave the Network bind address at `127.0.0.1` and another computer cannot open the port. A remote TCI program there is blocked. A program on this computer still connects. Set the bind address to `0.0.0.0` only when another computer on this network should reach Lyra, and do not forward the TCI port to the internet.

Both boxes blank: every address that can reach the port may connect. With the bind address open and Accept left blank, that includes every other remote TCI program that can reach the port.

Any entry in Accept: every other address is dropped before it can hear the radio. That is how you block other remote TCI programs. A remote TCI program on another computer connects only when that computer's address, or a range that covers it, is in Accept.

An address on Refuse is dropped even when it is also on Accept.

The computer running Lyra is always allowed, including when the page on that computer uses the house-network address. That computer cannot be refused, so a digital program on the radio computer keeps its connection.

A valid entry is applied as soon as you leave the box. A refused or unlisted address is dropped at the door and never counts as a password try.

### Password and the voice session

The password is one phrase you set on the Lyra computer.

- 12 to 128 characters. Spaces are allowed, so a short phrase works.
- Include a word. A string of only numbers is refused, and so is one character repeated.
- The callsign alone is refused, and so are `password`, `lyra`, `letmein`, `qwerty`, and `changeme`.
- Type it twice. The two lines have to match.
- Lyra stores a one-way hash on that computer. The phrase itself is not kept. Reopen the tab and the box is empty; type a new phrase only when you want to replace the saved one.
- Clear password removes the hash. With no password saved, remote transmit stays off.

A remote proves that phrase once, when it starts a voice session. The phrase stays off the wire. A correct proof receives a session token: a long random value held only in memory, and only for that connection. Closing the page or dropping the link drops the token. The next connection proves the password again. The password is not sent again for each transmission, and it is not put in the address or stored in the browser.

Five wrong proofs from one address lock that address for 15 minutes. The waits between tries are 1, 2, 4, 8, and 16 seconds. A correct proof clears the count. While an address is locked, Lyra offers it no new proof. Listening for everyone else stays up. Programs on the radio computer are not asked, so WSJT-X and MSHV there keep keying.

Taking the token is what moves the microphone. A TCI connection by itself leaves the desk microphone, the rack, and the leveler where they were. While the voice session is held:

- Transmit audio comes from that browser.
- On USB, LSB, and AM the host EQ, speech, combinator, and tube plating step aside for the session. The mode stays what it was. FM already runs with that rack aside.
- The host leveler is parked for the same span. ALC stays on.

Unkey only stops the transmit audio. The remote profile stays until the session ends or the link drops, and then the previous microphone, rack, and leveler come back. Lyra does not write those changes into Settings, so a crash comes back on the desk profile.

**Password required to listen** is **disabled** in this build. The tick was saved but never held spectrum or audio. Enabling it would look like a lock we do not apply, and it would break a receiver page or a digital program on another computer. **Start voice** already proves the password. Address lists still apply. A listen-only connection does not receive a transmit token.

The browser chooses its own microphone and applies its own EQ before the samples are sent. Lyra never sees the device name.

### What Lyra applies today

The address lists are already applied. Lyra drops a refused or unlisted address when it tries to connect.

A remote program that asks to start a voice session receives one challenge. The password stays off the wire. A correct proof receives a session token held only in memory for that connection. Five wrong proofs lock that address for 15 minutes, and Lyra names the locked address. Listening stays up. A program on this computer is not asked, so it keeps keying.

When a token is granted, Lyra moves transmit audio to that connection, steps the speech rack aside, and parks the leveler. Those three stay live only. Settings keep the desk microphone. Unkey leaves the session up. Releasing the token, or dropping the link, puts the desk microphone, rack, and leveler back.

The page asks for the password only after **Start voice**. A normal connection leaves the desk profile alone. After the session is on, **MOX** sends that computer's microphone and **Tune** sends a carrier from Lyra. Open the page with **Open Lyra Remote**. A file opened by double-click can still listen, and it cannot prove the password or open a microphone. **Password required to listen** is disabled until a listen lock can run without breaking those paths. The address lists and an unforwarded port keep other computers out.

Save the password before you allow a remote to transmit. The proof is checked by Lyra, on the Lyra computer, for that connection alone.

---

## Settings → CAT / Serial (rig control over COM / TCP)

This tab lets a **logger or digital-mode app control Lyra over a serial port
or a TCP socket**, using the Kenwood CAT protocol — the same way you'd
connect software to a real Kenwood rig.  It's separate from the TCI server
(previous section): TCI is for TCI-aware apps like SDRLogger+; CAT is for the
huge world of apps that speak **Kenwood CAT** (WSJT-X, VarAC, fldigi, N1MM,
Log4OM, Hamlib, and most loggers).  So between the two tabs you have **three
ways** for software to talk to Lyra: TCI, CAT-over-COM, and CAT-over-TCP.

### How apps connect to Lyra

Lyra is the *rig*; your app is the *client*.  On Windows, a serial connection
between two programs on the same PC needs a **virtual COM-port pair** —
install **com0com** (free), which creates a linked pair like COM10 ↔ COM11.
Point your app at one end and Lyra at the other.  **TCP needs none of that** —
the app just connects to Lyra's host/port directly, which is why it's the
simpler choice if your app supports it.

### Serial PTT input

A digital-mode app keys Lyra over a serial PTT line (its "PTT method = RTS"
or "DTR").  The app asserts the line; Lyra goes to transmit, which keys your
HL2 / ANAN / Brick rig exactly as the on-screen MOX button does.

- **Enable** — turn it on (off by default).
- **COM port** — the port Lyra watches (the *other* end of your com0com pair
  from the app's PTT port).  **Rescan ports** refreshes the list.
- **PTT line** — **CTS** (if the app uses RTS) or **DSR** (if it uses DTR).
  On a com0com pair the app's RTS crosses to Lyra's CTS and DTR to DSR.  If
  PTT seems stuck or backwards, try the other line or **Invert**.
- **Invert** — key on the line going *low* instead of high.

The status line shows *Watching for PTT* / *PTT ASSERTED — transmitting* /
*Disabled*.

### Kenwood CAT server (two instances)

Each **Kenwood CAT** group is an independent server, so you can run (say) a
logger on one and a digital app on another, each on its own port:

- **Label** — a free-text note for what the port's for (e.g. *N1MM*, *VarAC*,
  *FLDIGI*) — purely for your own reference.
- **Transport** — **COM Port** or **TCP**.  Choosing one grays out the
  other's fields:
  - *COM Port:* pick the **COM port** (Lyra's end of the com0com pair) +
    **Baud / Data bits / Parity / Stop bits** to match the app (most apps
    are **115200, 8-N-1**).
  - *TCP:* set **TCP host** (usually `127.0.0.1`) and **TCP port** (e.g.
    `60000`) — no com0com needed.  Multiple apps can connect to one TCP
    instance at once.
- **Rig model** — **TS-480** (reports ID 020) or **TS-2000** (ID 019).
  Match this to the rig model selected in *your app*.  Thetis-flavoured
  profiles (e.g. VarAC's "Anan Thetis") expect **TS-2000**.
- **CAT server running** — start / stop the instance.  Watch the bottom
  status bar: it confirms *listening on …* / *on COM… @ …*, or tells you
  *cannot listen / cannot open* with the reason.

The app can then read and set **VFO frequency** and **mode**, and key TX
(`RX;` / `TX;`).  Data modes map the standard way: **USB-D → DIGU (MD9)**,
**LSB-D → DIGL (MD6)**.

**Power status (`PS`).** `PS;` answers `PS1;` while the radio is connected
and `PS0;` when it is not, on Protocol 1 and Protocol 2 radios. `PS1;` and
`PS0;` from the app start and stop the radio. If the radio goes quiet and
Lyra declares it **lost** (see
[Radio not responding / radio lost](#radio-not-responding--radio-lost)),
the server answers `PS0;` and **nothing else** — the way a switched-off
rig behaves — so an amplifier or logger does not keep acting on a stale
frequency or mode. Apps using auto-information (`AI1;` / `AI2;`) get
`PS0;` / `PS1;` sent to them when it changes. Normal answers return as
soon as the radio is running again.

> **Tip — fastest digital turnaround.** For modes like VarAC/VARA that flip
> RX↔TX rapidly, keying via **CAT** (set the app's PTT method to *CAT*) is
> event-driven and snappier than a polled RTS/DTR line.  The bigger lever for
> turnaround is **Settings → TX → TR Sequencing** (RF delay etc.) — safe to
> shorten into a dummy load / barefoot; mind the hot-switch note if a linear
> is in line.

---

## Settings → Apps

**Settings → Apps** (between **CAT / Serial** and **Profiles**) is the named
list of programs you run *with* Lyra — FLDigi, Open-SSTV, WSJT-X, and so on.
They show up on the header **Apps** chip (after Amp View): click a name to
launch it. A second click does nothing if that program is already running.

Each row has a **name**, a **Browse** path to the `.exe`, optional arguments,
an **Auto-start with Lyra** tick (default **off**), and **Launch** to try it
now.

Hardware → [Startup](#auto-starting-apps-at-launch) (SDRLogger+ plus two
generic path slots) still runs at boot and is **not** replaced by this list.
Use Apps when you want a named chip menu; tick Auto-start on an Apps row only
if you also want that one to open after Lyra starts.

These entries stay on this PC — they are not written into an exported
profile.

RTTY, FT8, SSTV, and other digital programs live here (plus TCI / VAC).
Lyra does not ship an in-radio RTTY decoder. **CW** paddle / keyboard /
TCI send and the **CW Dec** reader stay native — do not look for Morse
decode under Apps.

### Web receivers (KiwiSDR / WebSDR)

When your local noise is bad, you can listen on someone else's receiver.
Save up to eight in **Settings → Apps → Web receivers**: a name, the
address copied from your browser, and the type (Lyra guesses it for the
usual addresses). The two links there list public receivers.

They appear on the header **Apps** chip under **Web receivers**.

**A KiwiSDR plays inside Lyra.** Pick it and the **Web receiver** panel
opens and connects.

- **Listen to** switches your ears: **My radio**, **Web receiver** or
  **Both**. Your Mute button, recordings, VAC and TCI are not changed. If
  the connection drops, your own radio comes back by itself.
- **Follow** keeps it on Lyra's frequency, mode and filter as you tune
  (RX1, or RX2 when it has the focus). Untick it to leave the web receiver
  where it is. RIT is not followed.
- **Mute it while I transmit** is on by default. After you unkey it waits
  a moment, so the end of your own over does not come back.
- **Volume** and **Play on** belong to the web receiver only. It plays on
  a PC sound device, not in the radio's headphone jack.
- **Name to show** is what the owner and other listeners see. Empty =
  "Lyra SDR". Many owners like to see a callsign.
- **Open in browser** shows its own page with the waterfall.
- Closing the panel disconnects.

What you hear is about a second late. KiwiSDR receivers cover up to
30 MHz (a few go to 32); above that you hear your own radio.

An owner can block other programs, limit listening time or have all
listening slots taken. Lyra tells you which. The browser may still work.

**A WebSDR opens in your browser** on Lyra's frequency and mode. It does
not follow while you tune: pick it again, and close the old tab. Lyra
cannot mute it, so **mute it before you transmit**. Some sites ignore the
frequency, and in CW some land a tone away.

### Tested with and recommended

Lyra does **not** bundle these. Install them yourself, then **Browse** to
the `.exe` on **Settings → Apps**. The same list is on that tab as clickable
links.

| Use | Program | Link |
| --- | --- | --- |
| Digimode console | STD (connects over TCI — rig control and audio; [details](https://n8sdr1.github.io/STD/)) | <https://github.com/N8SDR1/STD/releases> |
| SSTV | Open SSTV | <https://bucknova.github.io/Open-SSTV/> |
| FT8 / FT4 | MSHV | <http://lz2hv.org/mshv> |
| FT8 / FT4 | WSJT-X | <https://wsjtx.github.io/wsjtx/index.html> |
| VARA chat | VarAC | <https://www.varac-hamradio.com/> |

TCI vs VAC audio setup is in [Digital modes](#digital-modes-over-tci-ft8--ft4--msk144--q65--etc). MIDI
wiring is below.

### MIDI controllers

Lyra works with MIDI control surfaces directly: tuning wheels, knobs,
faders and buttons. No extra program is needed. Set it up under
**Settings → MIDI**. (A USB encoder that looks like a **mouse wheel** is a
different thing: see [Navigation](#mouse-wheel-and-usb-tuning-knob).)

**Set it up:**

1. Plug in the controller and close any other MIDI program. Only one
   program can use a controller at a time.
2. **Settings → MIDI**: choose it from the list and tick **Use a MIDI
   controller**. The status turns green.
3. Click **Layouts**. If yours is listed, load it. Otherwise use
   **Learn**, below.

**Set up one control:** click **Learn**, move or press the control, choose
**What it does**, then click **Add as new**. To change one later, select it
in the list, edit it and click **Save changes to selected**.

**What controls can do:**

- **Wheels:** tune VFO A or VFO B / RX2, RIT, XIT, TX drive, CW speed,
  panadapter zoom.
  Tuning uses Lyra's own **Step** unless you type one. **Tune faster when
  spun faster** suits jog wheels.
- **Knobs and faders:** RX1, RX2 and monitor volume, balance, AGC gain,
  squelch level, mic gain, TX and tune drive, RIT, XIT, CW speed, panadapter zoom. **Min** and **Max**
  set the range, for example a 50% limit on drive. Swap them to reverse a
  knob.
- **Buttons:** transmit (held, or on / off), Tune, bands, modes, filter
  width, split, RX2, VFO copy / swap, RIT, XIT, mutes, monitor, NR, NB,
  ANF, LMS, APF, BIN, notches, squelch and AGC speed. Also **CTUNE**,
  **Auto AGC**, **Auto LNA**, NR mode, **NNR** and its model, **Diversity**, **PureSignal**,
  **2-tone**, VOX, TX EQ, Combinator and Plate on / off, recording
  start / stop, [Replay](#instant-replay), back to live, save the replay, clear peaks, and
  zoom in / out or straight to a set zoom.
- **Recall buttons:** memory 1–20, GEN 1–3, or a TX profile by name.
- **Message buttons:** a **CW macro** or **voice clip** by its F-key number,
  the **waterfall ID** (same as the **WF-ID** button: press to arm and
  send, press again to turn it off), and **Stop message**.
- **Panel buttons:** open or close Recorder, Tuner, CW, CW Decoder, Voice
  Keyer, Freq Cal, PureSignal, Amp View, Diversity, QRV and the EQ, Speech,
  Combinator and Plate panels.

Buttons follow the same rules as the ones on screen: CW macros need CWU or
CWL, voice clips need a voice mode, and the waterfall ID needs USB or LSB in
a ham band. If Lyra refuses, the status bar says why. Turn PureSignal on
once from its panel before using a MIDI button for it.

**Transmit safety:** if the controller is unplugged while one of its
buttons has the radio transmitting, Lyra drops transmit. That includes
2-tone, CW macros, voice clips and the waterfall ID. VOX and PureSignal are
settings and stay as they are. The normal
**TX timeout** still applies.

**Layouts:**

- **CTR2-Max**: by Anthony, KG4WQP.
- **Hercules DJControl Compact (starter)**: a first layout to build on. The left **Play** button transmits
  while held and the right one tunes while held, so check the **Monitor**
  box before connecting an antenna or amplifier.
- **Import** and **Export** share layouts as files. Lyra also reads
  mapping files from **TciMidi**.

**If something is off:**

- **In use by another program**: close the other MIDI program.
- **A wheel only tunes one way**: change its **Wheel** setting.
- **A control does nothing**: watch the **Monitor** box as you move it. If
  it says *not assigned*, use **Learn**. If nothing appears, the
  controller is not sending it.
- **The lights do not follow Lyra**: see below.

**Button lights**, for controllers that have lights in their buttons: tick
**Light the controller's own buttons while their function is on** in
**Settings → MIDI**. A button on the controller then lights while its
function is on, also when you switch it on the screen or from a logger. This works for on / off
functions, transmit, Tune, 2-tone, a set mode and the AGC speeds. Wheels,
knobs and one-press buttons such as *Band up* have no light.

Lyra sends each button its own message back, which is how most controllers
light up. If yours needs something else, its lights stay as they were. The box
is off until you tick it; switch it off if a controller starts to act
strangely.

Lyra's MIDI support is based on **TciMidi** by Anthony, KG4WQP.

**Using a MIDI→TCI program instead** still works: point it at Lyra's TCI
server (**Settings → Network**, port **40001** unless you changed it). Over
TCI, Lyra does not act on RIT / XIT, VFO lock, NB settings or the DIG
offsets. **AGC gain** is the AGC's maximum gain (−20 to 120 dB); setting it
moves Lyra's AGC threshold and turns Auto AGC-T off. If a TCI program
disconnects after keying the radio, Lyra drops transmit.

---

## Settings → Visuals

Everything that controls how the panadapter *looks* lives on the
**Visuals** tab of Settings (**Ctrl+,**). Changes apply live — you see
them immediately. Your choices are saved between sessions.

### Trace color

How the spectrum trace (the moving signal line) is colored. Pick a mode
from the dropdown:

- **Solid color** — one fixed color for the whole trace. Choose from the
  preset color chips, or click **Custom color…** for any color you like.
- **By signal strength** — the trace color changes with how strong each
  part of the signal is, like a heat map (weak = dark/cool, strong =
  bright/hot). Pick a **palette** and a **preview strip** shows it (weak
  left, strong right). Choose **Custom color…** in the palette list to
  build your own dark-to-bright ramp from a base color.

### Spectrum fill

**Show fill beneath the trace** — fills the area under the signal line
with a soft gradient for a richer look. Turn it off for a clean,
line-only trace. (You can pick a separate **fill color** in solid mode.)

### Peak markers

Highlights the **held peak** of each signal across the tuned passband — a
running "high-water mark" so you can see the strongest a signal has been.
Drive the **mode** (Off / Live / timed / Hold) and **Decay** from the
[Display panel](#display-panel); the look lives here:

- **Show peak markers** — master on/off (the Display panel's Peak Hold
  combo also turns this on when you pick a mode).
- **Style** — **Line**, **Dots**, or **Triangles** (default Dots).
- **Show dB** — label the strongest few peaks with their level in dB.
- **Colour** — the marker color (default warm amber).
- **Decay** — fade rate in dB/s for the timed hold modes (the Display
  panel's Fast/Med/Slow are presets for this).

Peaks are drawn only inside your RX filter passband, so they track the
signal you're actually listening to.

### Zero-beat markers

**Show zero-beat markers** (off by default) enables the small **± needle**
under the frequency readout that helps you dead-tune a carrier. It appears
only in the carrier modes — **CWU, CWL, AM, SAM, FM** — and is described in
full under [Tuning panel → Zero-beat markers](#zero-beat-markers--dead-tune-a-carrier)
(it's also the fastest way to land a signal on frequency for the CW decoder,
which has no AFC).

### Drop-down lists

**Draw drop-down lists inside the panel** (off by default). Normally a
drop-down's list opens as a small separate window, so a narrow panel never
cuts it off. Tick this to draw lists inside their panel instead; lists near
a panel edge may then be cut off.

Use it only if the **mouse wheel stops working after you pick from a
list** and still does on v0.25.45 or later. A quicker Windows-side check:
Settings → Bluetooth & devices → Mouse → **Scroll inactive windows when I
hover over them** — turn it on. Either way, send the log (Help → Show
Log… → Save) if it happens again.

### Noise-floor line

**Show noise-floor line** — a dashed reference line at the current noise
floor, with an **"NF −NN dBFS"** label. Handy for judging how far a signal
sticks up out of the noise. Pick its **Colour** (default sage green). On
by default.

### Trace smoothing

Smooths the trace over time so it's less jittery. **0 = Off** (rawest,
most responsive); higher values (up to **10**) give a calmer trace. This
is time-based smoothing — it does **not** flatten or hide real peaks, and
it does not change how much detail you see. For more detail, zoom in.

### Peak glow

Adds a luminous bloom around strong peaks so they pop off the screen.
**0 % = Off**; raise it (up to **100 %**) for more glow. Costs a little
graphics work only when it's on.

### Glass sheen

A subtle glassy highlight across the panadapter for the "floating glass"
look. **0 % = Off**; **20 %** is the default. Raise for a stronger sheen.

### Tooltips

**Show tooltips** (default on) is the global hover-help switch
(**Settings → Visuals**). On the operating docks it does **not** glue a
bubble to the chip you are about to click (that covered Drive, TUN, MOX,
and the neighbor Ham chips). Instead:

1. Hover a control (Drive, a band chip, SPLIT, Zoom, a profile, …).
2. After a short pause a **glass speech balloon** appears — title plus
   wrapped text.
3. **Drag** that balloon anywhere on the main window. Typical parks: the
   **left of the spectrum**, or the **lower-left of the waterfall**. Lyra
   remembers the spot.
4. Leave the control and the balloon **clears after about two seconds**.
   Hover again to bring it back.

The balloon is translucent with white text so the waterfall still shows
through. Packed lamps (TUN / MOX / VOX / ATT / PROT, Ham chips, SPLIT /
SUB) all feed **this** balloon, so a tip never sits on the button.

**Solar / Propagation** is the exception: SFI / A / K and the heat-map
chips still use a small tip **right under the chip**, as they always
did. Settings dialogs still use ordinary widget tips.

Turn **Show tooltips** off for a quieter UI once you know the panels.

### Gridline brightness

How bright the reference grid lines are, **0** (no grid) to **100**
(bright). Default **35**.

### Frame rate

How many times per second the panadapter redraws, **1–240 fps**. Default
**60**. Higher is smoother but uses more graphics power.

### dB range (floor / ceiling)

The exact numbers for the bottom (**floor**) and top (**ceiling**) of the
**main** signal-strength scale. Most operators just drag the scale on the
panadapter edge, but you can type precise values here. Main **spectrum**
and Main **waterfall** stay independent. These are remembered **per band**
(40 m vs 20 m each keep their own).

### SUB RX floor / ceiling

On **two-converter** radios only (Brick3SDR, ANAN-100D / 200D, …) Visuals
adds **SUB RX floor** and **SUB RX ceiling**. One pair drives the **SUB
panadapter and the SUB waterfall** together. Remembered **per RX2 band**.
The first time you park RX2 on a band, Lyra copies Main spectrum floor /
ceiling so you are not starting from factory numbers. Drag the SUB
pane's scale edge and these spinboxes follow.

### Waterfall dB range (RX and TX)

The waterfall has its **own** dB floor / ceiling, independent of the
spectrum scale above, so you can tune the colour map for detail (a dark
waterfall with colours that **POP** on weak SSB) without changing how
the panadapter looks. Four numeric spinboxes plus an Auto switch:

- **Auto-fit the waterfall dB range** — tracks the band automatically
  (noise floor − 15 dB to peak + 15 dB). When on, the four manual rows
  below gray out. Off = use the floor/ceiling values you set.
- **Waterfall dB — RX floor / RX ceiling** — active when **MOX is OFF**.
  This is the scale your normal listening uses; drag the waterfall's
  right-edge during RX and these update automatically. Defaults
  **−120 / −20 dB**.
- **Waterfall dB — TX floor / TX ceiling** — active when **MOX is ON**.
  Separate from the RX pair so a key-down doesn't blow out your
  carefully-tuned listening scale. Defaults **−70 / +30 dB**, which
  frame a clean TX-tone line at typical HL2 drive levels (matching the
  reference's TX-side waterfall convention). Drag the waterfall's
  right-edge during MOX to tune from the panadapter instead — the
  spinboxes follow the drag live.

The RX and TX backings live on separate QSettings keys, so each pair
persists independently across sessions; existing operators who already
tuned their RX waterfall keep their settings on the same keys (no
upgrade migration needed).

The MOX edge switches which pair is **live** instantly — your RX
preferences (dark with pop) come back the moment you un-key, and the
TX scale snaps in the moment you key. If the live waterfall still
looks too hot on TX after first try, drag its right edge down a few dB
while keyed (or tighten the **TX ceiling** spinner) and it'll stick
for next time.

### SUB layout

**Settings → Visuals → Use a saved layout when SUB is on.** Off
(default): turning SUB on splits the panadapter in place and does **not**
stretch the control docks. On: SUB recalls a named **View → Layouts**
slot (1–4). Save that slot **with SUB already on** so the second pane has
room. Turning SUB **off** always restores the arrangement that was
running just before SUB came on, whether the tick is on or off.

### Watermark

**Show Lyra constellation watermark** — a faint Lyra (the lyre /
constellation) image with a gently pulsing **Vega** star, over the
panadapter. On by default. Untick to hide it.

### Meteors

Occasional "shooting star" streaks that drift across the panadapter —
ambient sky-weather, deliberately rare.

- **Show occasional meteor streaks** — master on/off (on by default).
- **Meteor frequency** — average gap between meteors, **5–120 s**
  (default **30 s**). Lower = more frequent.
- **Gold fireballs** — percent chance a meteor is a warm-gold "fireball"
  instead of cool blue, **0–100 %** (default **15 %**).

### Graphics backend

*Advanced — restart to apply.* Which graphics engine Lyra renders with.
Leave it on **Auto (recommended)** — on Windows that's Direct3D 11, the
most compatible. **Vulkan / D3D12 / D3D11 / OpenGL** can be forced if you
know your card prefers one. (If panels ever fail to draw or crash when you
drag them, set this to **Direct3D 11** or **Auto** and restart.) This
setting stays on the machine — it isn't carried in an exported profile.

**Anti-aliasing (MSAA)** on the same page — **Off / 2× / 4× / 8×**, restart
to apply. **4×** is the default (same look as earlier builds). Use **Off** or
**2×** on a weak laptop GPU if the panadapter stutters with a browser open;
**8×** is extra smoothing for a strong card (a 9070 XT class GPU). Safe boot
(`lyra.exe --safe`) and the software renderer always run with MSAA off.

**Graphics safe mode (automatic).** If Lyra ever crashes *while starting up*
(a bad GPU driver can do this before the window is even up), the **next**
launch automatically drops to **OpenGL** so Lyra opens instead of crashing
again — you'll see a one-time notice, and no registry editing is needed. It
stays in safe mode until you pick a backend here (which clears it). If OpenGL
still crashes at startup, it steps down again to the **software** renderer
(slow, but it always works — enough to get in and change settings). And if
startup *still* fails in the software renderer, the fault isn't the graphics
backend at all — so Lyra **resets just your panel layout to the default**
(keeping every other setting), shows a one-time notice, and restores your
real graphics backend on the next launch. If a backend keeps crashing, the
real fix is usually a **GPU-driver update**.

---

## Settings → Weather

Configure the [weather alerts](#weather-alerts) here. Nothing runs until
you accept the disclaimer and tick **Enable**.

- **Disclaimer** — tick to acknowledge the alerts are advisory only; this
  unlocks **Enable weather alerts**.
- **Sources** (enable any combination):
  - **Blitzortung** — global lightning network, free, no key. Uses your
    location.
  - **NWS / weather.gov** — US wind + severe-storm alerts, free, no key.
  - **NWS METAR** — live wind from a nearby station (set its **ICAO** below).
  - **Ambient Weather** — your own station (needs API + Application keys).
  - **Ecowitt** — your own station (needs Application key + API key + the
    gateway MAC).
- **Thresholds:**
  - **Lightning range** — how far out to consider strikes (shown in your
    chosen distance unit).
  - **Wind sustained ≥ / gust ≥** — the speeds (mph) that raise the wind
    tier.
  - **METAR station** — the ICAO id (e.g. `KTOL`) for live wind.
  - **Distance unit** — Miles or Kilometres (also used by the ⚡ badge).
- **Notifications:**
  - **Desktop notification on alert** — a system pop-up on a new alert.
  - **Audible chime on alert** — a beep on a new alert.
  - **Send test alert** — lights the badges + fires one notification for a
    few seconds so you can check it all works.
- **Station API credentials** — Ambient API/Application keys, Ecowitt
  Application/API keys, and Ecowitt gateway MAC (only needed for those
  sources).

Remember to set your location in
[Settings → Hardware → Operator / Station](#operator--station) — without
it, the location-based sources can't tell what's nearby.

---

## Credits and References

Lyra is a native C++23 / Qt 6 / Vulkan rebuild written from scratch by
**Rick Langford (N8SDR)**. The projects, documents, and conventions below
were studied for *ideas, ballistics, and protocol structure* while
building it. **No source code was copied** — each is referenced as
"how the standard idiom works," and Lyra implements each idea natively
in C++.

### Inspiration and references (studied, not copied)

- **Thetis SDR** (openHPSDR) — primary reference for HPSDR Protocol 1
  wire format, TX-chain ordering, meter ballistics, ATT-on-TX policy,
  TR-sequencing conventions, AAmixer routing.
- **openHPSDR project** — HPSDR Protocol 1 / 2 specifications, the
  authoritative wire-protocol documents.
- **PowerSDR** — Thetis's predecessor; convention provenance for many
  UI idioms (per-mode bandwidth memory, AGC profiles, etc.).
- **HermesLite 2 wiki + ak4951v4 gateware (RTL)** — the gateware-
  designer's authoritative register documentation, plus the Verilog
  source of the operator's specific HL2+ variant. The RTL is the
  ground-truth source for EP6 telemetry slot decoding, PA-enable
  mechanism, and TX-I/Q wire gating on the AK4951 gateware revision.
- **pihpsdr** — cross-reference for HL2 PA-enable bit, TX-drive
  nibble, and the generic Protocol-1 HL2 wire path.
- **Quisk** — cross-reference for HermesLite hardware register
  conventions (`hermes/quisk_hardware.py`).
- **linHPSDR** — additional cross-reference for the Protocol-1
  HL2 wire path (`protocol1.c`).
- **EESDR V3** — UI convention reference and the public **TCI**
  (Transceiver Control Interface) protocol specification that Lyra
  implements against.
- **Behringer X-Air mixer series** — operator-supplied screenshots
  drive the upcoming Lyra-native **Combinator** + 5-band parametric
  EQ design (lands in v0.2.1). The X-Air's multiband compressor +
  EQ behaviour is the reference for Lyra's TX dynamics chain.
- **SparkSDR** (binaries only — no source) — referenced for the HL2
  push-pull PA bias procedure documentation.
- **Lyra (Python predecessor)** — the author's earlier PySide6 SDR
  application. Several Lyra-cpp modules (band table, band-plan data,
  open-collector pin tables, grid-square math, frequency-display
  widget) are explicit ports from the Python predecessor — same
  author, same project lineage, internal port.

Lyra's source tree intentionally keeps these names out of code,
comments, commits, and operator-visible UI strings (the
"no-attribution rule"): the references inform the design, but every
line of Lyra is Lyra-native C++. This Credits section is the single
operator-facing place that names them, openly and once.

### Licensed components (GPL v3+)

Lyra is **GPL v3 or later** and is therefore license-compatible with
the GPL-licensed components it depends on:

- **WDSP** — DSP engine by **Warren Pratt (NR0V)**. GPL v3+. Lyra
  links to the WDSP shared library (`wdsp.dll` + FFTW companions)
  and calls its public C API through C++ wrappers. **No source
  modifications.** WDSP powers the RXA chain (noise reduction,
  AGC, bandpass, demod) and the TXA chain (modulator, ALC, leveler,
  bandpass, future EQ/compressor).
- **fldigi** — the RX **CW (Morse) decoder** is a faithful,
  no-drift source port of fldigi's CW *receive* chain (mixer →
  overlap-add FFT low-pass → adaptive slicer → timing FSM → Morse
  lookup) by **Dave Freese (W1HKJ)**, with the adaptive
  speed-tracking algorithm by **Lawrence Glaister (VE7IT)**. GPL
  v3+. Unlike the studied-but-not-copied references above, this is
  an actual code port — so, like WDSP, it is credited here as a
  licensed component. The port lives in `src/dsp/cw_fldigi/` with
  per-file provenance headers; see `CREDITS.md` / `NOTICE.md`.
- **TCI protocol** (Transceiver Control Interface) — public
  specification from **Expert Electronics** (EESDR). Lyra
  implements a TCI server compatible with the v1.9 / v2.0 spec so
  external logging / cluster / digital-modes software (SDRLogger+,
  any TCI-aware client) can drive Lyra. MIDI controllers do not need a
  TCI program; see [MIDI controllers](#midi-controllers).
- **WDSP FFTW** (Fastest Fourier Transform in the West) — GPL.
  Used by WDSP internally; bundled as `libfftw3-3.dll` /
  `libfftw3f-3.dll`. Lyra's first-launch FFTW WISDOM build optimises
  FFT plans for the host CPU and caches them under
  `%LOCALAPPDATA%\N8SDR\Lyra-cpp\fftw-wdsp22\`.

### Contributors

- **Rick Langford (N8SDR)** — project lead, architecture, all code.
- **Brent Crier (N9BC)** — co-contributor (joined during v0.0.9.1
  testing on the Python predecessor; continues into the C++ rebuild).
- **Anthony (KG4WQP)** — contributor and tester: MIDI controller support
  (from his TciMidi) and Anvelina-Pro3 PureSignal.
- **Timmy Davis (KC8TYK)** — tester (v0.1 tester flight).
- **W5UDX** — DSP2024P Plate Reverb presets and verification (lands
  with the Plate Reverb in v0.2.1).

### License

**GPL v3 or later.** Source repository:
[github.com/N8SDR1/Lyra-SDR-cpp](https://github.com/N8SDR1/Lyra-SDR-cpp).
Full license text: `LICENSE` / `NOTICE.md` in the install folder
(and the source tree). See
the **About Lyra** dialog (**Help → About Lyra…**) for the version
+ build date of the running binary.

---

### Disclaimer — use at your own risk

Lyra is provided **"as is"**, with **no warranty** of any kind, express or
implied — including, without limitation, any warranty of merchantability,
fitness for a particular purpose, or non-infringement. This is the standard
GPL v3+ posture; see the `LICENSE` file for the complete legal terms. The
summary below is written plainly for operators, and does not replace or
limit that license text.

Lyra controls a **radio transmitter** and drives **external equipment**
(amplifiers, tuners, antennas, other SDRs, computers, and audio gear).
Radio transmission carries real risks — RF exposure, high voltage, fire,
equipment damage, and interference — and is legally regulated.

**You, the licensed operator, are solely responsible for:**

- Operating only within your **licence privileges** and your country's
  regulations — correct **bands, frequencies, power limits, emission
  types, and identification**.
- **RF-safety / exposure** compliance for your station and everyone near
  it.
- Protecting your **amplifier, antenna, feedline, and other equipment** —
  including correct drive levels, SWR, grounding, and switching sequences.
- **Verifying** Lyra's behaviour on your own station with your own
  instruments before trusting it on the air.

**The authors and contributors accept no liability** for any damage,
interference, injury, loss, regulatory violation, or other consequence
arising from the use, misuse, misconfiguration, or malfunction of this
software or of any equipment connected to it.

**Protection features are aids, not guarantees.** The amplifier watts cap,
SWR fold/cut, TX safety timeout, TR-sequencing delays, and similar
safeguards are designed to *reduce* risk, but they depend on correct
calibration, working hardware, and accurate readings. They can fail or be
misconfigured. **Never rely on them as your only line of defence** —
calibrate into a **dummy load**, confirm with an external watt-meter / SWR
meter, and keep your amplifier out of line until you have verified every
band. When in doubt, run less power.

---

## Support Lyra — buy the developer a coffee ☕

Lyra is **free**, **open-source** (GPL v3 or later — see the License), and
primarily built by **Rick Langford (N8SDR)** in his spare time, with
**Brent Crier (N9BC)** joining as co-contributor during early testing
and **Timmy Davis (KC8TYK)** joining for the v0.1 tester flight.
There are no
ads, no telemetry, no subscription tier, no "pro" upsells.

If Lyra has saved you from a clunky SDR workflow, helped you work a new
state on FT8, or just makes your shack a little more comfortable, **a small
donation goes a long way** — it pays for the development hardware and keeps
the project moving through the long TX-path work still ahead.

**[☕ Donate via PayPal](https://www.paypal.com/donate/?business=NP2ZQS4LR454L&no_recurring=0&item_name=Built+by+a+fellow+ham%2C+for+the+community.++Free+to+use%2C+free+to+share.+A+small+donation+keeps+the+code+flowing.+73+de+N8SDR&currency_code=USD)**

Any amount is welcome — $5 buys a coffee, $20 buys a pint at the hamfest,
$100 keeps the development bench rolling for a month. You can also reach the
donate page any time from **Help → About Lyra**.

> *Built by a fellow ham, for the community. Free to use, free to share.
> A small donation keeps the code flowing. 73 de N8SDR.*

---

*Last updated as features ship. Sections are added when their feature
lands — see the maintainer note at the top.*
