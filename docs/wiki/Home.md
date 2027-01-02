<div align="center">

<img src="https://n8sdr1.github.io/Lyra-SDR-cpp/logo.png" width="120" alt="Lyra logo">

# Lyra — Hermes Lite 2 / 2+, Brick, and ANAN (P2)

**v0.26.0 RR Lyrae** — native C++23 / Qt 6 SDR for **Windows 10 / 11 x64**. Protocol 1 **HL2 / 2+**; Protocol 2 **BrickSDR2 / Brick3SDR** and **ANAN** (G2 dummy-load arm). Dual RX1/RX2 panadapters, independent SUB, **Diversity** (dual-ADC phasing), PureSignal + Amp View, **WDSP 2.2**, CW TX + decode, **QRV board** (opt-in; double-click Lyra+Hz spots), LAN remote. **ASIO for VAC is in test** (default off). Radio-lost detection (CAT `PS0;` while lost) and Lyra-to-Lyra Reconnect radio in this cut.

[![Platform](https://img.shields.io/badge/platform-Windows%2010%20%2F%2011-0078D6?logo=windows&logoColor=white)](PC-Requirements)
[![Latest release](https://img.shields.io/github/v/release/N8SDR1/Lyra-SDR-cpp?label=latest&color=2f81f7)](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/latest)
[![Downloads](https://img.shields.io/github/downloads/N8SDR1/Lyra-SDR-cpp/total?color=success)](https://github.com/N8SDR1/Lyra-SDR-cpp/releases)
![Built with](https://img.shields.io/badge/C%2B%2B23-Qt%206%20%C2%B7%20Vulkan-41CD52?logo=qt&logoColor=white)
![License](https://img.shields.io/badge/license-GPL--3.0--or--later-blue)

<a href="https://n8sdr1.github.io/Lyra-SDR-cpp/"><img src="https://n8sdr1.github.io/Lyra-SDR-cpp/app-hero.jpg" width="920" alt="Lyra running live — panadapter, waterfall, tuning cluster, CW console and meters"></a>

<sub>Lyra running live — panadapter, waterfall, tuning cluster, CW console and meters. **[See the full tour →](https://n8sdr1.github.io/Lyra-SDR-cpp/)**</sub>

<sub>Shot on a <b>2560&nbsp;×&nbsp;1440</b> display with every panel open — you'll want a big screen to reproduce it. Lyra needs <b>1600&nbsp;×&nbsp;900</b> for the panels you operate with, and <b>1920&nbsp;×&nbsp;1080</b> to have them all open at once. <a href="PC-Requirements">Full PC requirements →</a></sub>

</div>

> ### ⬇️ [**Download the latest installer →**](https://github.com/N8SDR1/Lyra-SDR-cpp/releases/latest)
> Grab **`Lyra-Setup-X.Y.Z.exe`**, run it, click **▶ Start**, pick your radio.
> The installer adds the Windows Firewall rules so Lyra connects **without
> administrator rights**.

> ⭐ **New in v0.26.0:** WDSP 2.2 with faster, steadier PureSignal (PS 3.0), Drive in watts, pulsed tune, SWR Sweep, KiwiSDR inside Lyra and more. Had the test copy? See **[Test version](Test-Version)** for moving your settings.

**New here? Start with one of these:**
🚀 **[Quick Start](Quick-Start)**  ·  🎙️ **[First Voice Setup](First-Voice-Setup)**  ·  💻 **[PC Requirements](PC-Requirements)**  ·  📻 **[Supported Radios](Supported-Radios)**

---

## What Lyra is

A modern, native replacement for a classic HPSDR console — built from the
ground up in C++23 with a GPU-rendered spectrum and a full transmit chain that
would normally mean wiring an outboard studio rack in front of the radio.
Everything runs on the desktop, on the GPU where it helps, and over a plain
wired Ethernet link to the radio.

## Radio support at a glance

| Radio | Status |
|---|---|
| **Hermes Lite 2** | ✅ Supported (Protocol 1) |
| **Hermes Lite 2+ (AK4951)** | ✅ Supported (Protocol 1) |
| **BrickSDR2** | ✅ Supported (**Protocol 2**). A P1 discovery row is listed but **not opened**. |
| **Brick3SDR** | ✅ **Brick3 Beta Testing** (**Protocol 2**). TX like BrickSDR2 (no dummy-load arm). **SUB** opens a second panadapter. **RX2 jack isolate on TX**. First RF: dummy load. |
| **ANAN-10 / 10E** (P2) | 🚧 BrickSDR2 TX (on-air, classic Alex). Pick model in Settings. |
| **ANAN-100 / 100B / 100D / 200D** (P2) | 🚧 Brick3SDR TX (on-air, independent Enable PA). **100D / 200D**: SUB second pane. |
| ANAN-G2 / G2-1K | 🚧 Dummy-load TX arm (Saturn BPF) |
| ANAN-7000DLE / 8000DLE / Orion MkII / Anvelina-Pro3 | ✅ Protocol 2 TX like Brick3 (Enable PA + MOX + Drive; no Arm Protocol 2 TX). Dummy load on first TX. |
| Brick / classic ANAN still on **Protocol 1** FPGA | ❌ Refused — HL2 TX layout would be wrong. Flash **P2**. |

Full detail (why Open is refused, what TX would do, Brick flash help) on the **[Supported Radios](Supported-Radios)** page.

## Operating system

| OS | Status |
|---|---|
| **Windows 10 (64-bit, v1809+) / Windows 11** | ✅ Supported today |
| **Linux** | 🗺️ On the roadmap — a future version |
| **macOS** | 🗺️ On the roadmap — a future version |

## At a glance — what works now

✅ Full **receive** (WDSP 2.2 NR or NNR, RX EQ, NR-C, CTUN, RIT, APF, BIN) ·
✅ Full **transmit** — SSB / AM / SAM / DSB / FM / CW plus TCI / VAC ·
✅ **Dual panadapters / waterfalls** (RX1 + RX2 on two-converter radios) ·
✅ **SUB / RX2 + SPLIT** (independent) · ✅ **Diversity** (dual-ADC phase/gain) ·
✅ **PureSignal** + Amp View · ✅ native **TX rack** · ✅ **CW** send + **decode**
(Classic / DeepFist) · ✅ dockable Vulkan/D3D11 UI · ✅ **Lyra Remote on the LAN**
(not WAN) · ✅ **ASIO for VAC in test** (v0.25.41, default off; not CMASIO).

See the full checklist on **[Feature Status](Feature-Status)**.
**ASIO for VAC is in test** (v0.25.41, default off). That is not Thetis
CMASIO and not a WING used as the radio mixer —
**[FAQ](FAQ-and-Troubleshooting#can-i-use-cmasio-or-a-behringer-wing--x32-with-lyra)**.

## A studio rack, inside the radio

Lyra ships the kind of transmit audio chain you'd normally wire up as outboard
gear — all native, all in front of the WDSP transmitter:

| 8-band parametric EQ | 5-band Combinator | Speech processing |
|:---:|:---:|:---:|
| [![TX EQ](https://n8sdr1.github.io/Lyra-SDR-cpp/feat-eq.jpg)](https://n8sdr1.github.io/Lyra-SDR-cpp/) | [![TX Combinator](https://n8sdr1.github.io/Lyra-SDR-cpp/feat-combinator.jpg)](https://n8sdr1.github.io/Lyra-SDR-cpp/) | [![TX Speech rack](https://n8sdr1.github.io/Lyra-SDR-cpp/feat-speech.jpg)](https://n8sdr1.github.io/Lyra-SDR-cpp/) |
| Draggable response curve over a live analyzer | Multiband compression, X-Air-style | Noise gate, auto-AGC, de-esser, DX cut-through |
| **PureSignal** | **Amp View** | |
| [![PureSignal](https://n8sdr1.github.io/Lyra-SDR-cpp/feat-puresignal.jpg)](https://n8sdr1.github.io/Lyra-SDR-cpp/) | [![Amp View](https://n8sdr1.github.io/Lyra-SDR-cpp/feat-ampview.jpg)](https://n8sdr1.github.io/Lyra-SDR-cpp/) | |
| Compact PS dock, FB chip, auto-att | Live GetPSDisp plot — Snap / Hold | |

<sub>Screens from the [feature tour](https://n8sdr1.github.io/Lyra-SDR-cpp/). Plus plate reverb, voice keyer, VOX, and save/recall TX profiles — see **[Feature Status](Feature-Status)**.</sub>

## Shipped highlights

✅ **v0.26.0 RR Lyrae** (WDSP 2.2 with faster, steadier PureSignal (PS 3.0); DIV AUTO; Drive and Tune in watts; pulsed tune; SWR Sweep; AGC gain slider and AGC per band; KiwiSDR inside Lyra; Send on air; Audio Scope; VOX and voice keyer on every radio) · ✅ **v0.25.57 M56** (instant replay and Save 2 min; play recordings inside Lyra; record your own TX audio; correct watts on ANAN-7000DLE / 8000DLE class radios; many small fixes) · ✅ **v0.25.56 M56** (crash when changing the Rate fixed; finer panadapter and waterfall detail as you zoom; mouse wheel no longer changes settings by accident) · ✅ **v0.25.55 M56** (MIDI controllers without a helper program; TX monitor plays your finished audio and works without a VAC; RX Out / Mon Out; asks about unsaved profile changes on exit) · ✅ **v0.25.54 Ring Nebula** (PureSignal on the Anvelina-Pro3 with an external sampler; receive DSP buttons over TCI) · ✅ **v0.25.53 Ring Nebula** (MON TX on Protocol 2 radios; Radio speaker on every Protocol 2 radio) · ✅ **v0.25.52 Double Double** (no receive-audio burst at key-down on Protocol 2; Mic Hold; Line In for ANAN / Orion; Mic Boost reaches the radio) · ✅ **v0.25.51 Double Double** (session recorder: no stutter, record gain + level meter, snapshots up to 60 a minute) · ✅ **v0.25.50 Double Double** (PureSignal with an external amplifier sampler on Protocol 2; calibrates in voice; clean Tune key-up on Protocol 2) · ✅ **v0.25.49 Double Double** (radio-lost detection; CAT `PS0;` while lost; Lyra-to-Lyra Reconnect radio) · ✅ **v0.25.48 Double Double** (HamQSL hourly; PROP 80–10 m; Settings first-open without stalling the radio) · ✅ **v0.25.47 Jugum** (TCI audio independent of AF; VAC with one device; User Guide search) · ✅ **v0.25.46 Jugum** (TCI/CAT start no longer stops a P2 radio; startup / exit crash fixes; Mouse wheel / USB tuning knob settings) · ✅ **v0.25.45 Jugum** (mouse wheel after a drop-down; Mode list close) · ✅ **v0.25.44 Alathfar** (QRV double-click Lyra+Hz spots; QRV board opt-in; WDSP 2.11; ASIO for VAC still in **test**) · ✅ **v0.25.43 Alya** (QRV board opt-in) · ✅ **v0.25.42 Aladfar** (WDSP 2.11 + CW NNR models; ASIO for VAC still in **test**) · ✅ **v0.25.41 Sulafat** (ASIO for VAC in **test**; default off; not CMASIO) · ✅ **v0.25.40 Sheliak** (previous public build — ANAN / Brick3 filters on Filters / BCD; HiDPI already in 0.25.39) · ✅ **v0.25.39 Sheliak** (HiDPI display, ANAN blank model, log on-screen; DeepFist already in 0.25.38) · ✅ **v0.25.38 Sheliak** (DeepFist CW pitch lock ±80 Hz + earlier commit; Classic unchanged; N9BC original decoder) · ✅ **v0.25.37 Sheliak** (7000DLE / 8000DLE TX, Xvtr on-air RF on BYTE0–4, Metis STOP) · ✅ **v0.25.36 Sheliak** (eight Xvtr slots, SWL J16 rows, digital-mode ALC) · ✅ **v0.25.35 Sheliak** (GEN RF1 / Alt + LNA per slot, RPT drops on band change) · ✅ **v0.25.34 Sheliak** (HL2 IO board sequencer + detection) · ✅ **v0.25.33 Sheliak** (stability upgrade for Protocol 2) · ✅ **OC on P2** · ✅ **USB-BCD FTDI** · ✅ **Parked Help balloon** · ✅ **v0.25.28 Sheliak** · ✅ **Pico RX fcodes** (GitHub #23) · ✅ **PureSignal dock ON** · ✅ **VFO LED digit vs Step** (GitHub #22) · ✅ **Helios TX SWR** · ✅ **View → Freq Cal** (GitHub #21) · ✅ **v0.25.22** (long return point) · ✅ **HL2 RF1 / Alt RX** · ✅ **Helios / Sonar / Cluster** meters · ✅ **Lyra Remote** (separate browser desk) · ✅ **PureSignal** (HL2 coupler / Brick ADC0 /
Brick3 PS jack) · ✅ **VAC2** · ✅ **SUB / SPLIT** (second pan on Brick3 /
100D; RX2 jack isolate on TX) · ✅ **Diversity** (Brick3 / 100D / 200D —
RX2 jack / Ext1, not ANT2; not a second VFO) · ✅ **Band stack** (three
frequencies per chip) · ✅ **Separate RX / TX filter lows** · 🚧 **ANAN-10…200D** P2
(10/10E = Brick2 TX; 100-series = Brick3 TX; G2 dummy-load) ·
✅ **7000DLE / 8000DLE / Orion MkII / Anvelina-Pro3** (P2 TX, no Arm Protocol 2 TX) · 🗺️ **Linux, then macOS**.

Details, ordering, and status on the **[Roadmap](Roadmap)**.

---

## Documentation

- 🚀 **[Quick Start](Quick-Start)** — box on the desk to first signal in five minutes.
- 🎙️ **[First Voice Setup](First-Voice-Setup)** — your first phone contact (SSB / AM / FM).
- 💻 **[PC Requirements](PC-Requirements)** — CPU / GPU / video spec, in detail.
- 📖 **[User Guide](User-Guide)** — the full operator's manual (also built into the app: **Help → User Guide**), including **[second receiver / SUB](User-Guide#second-receiver-sub--rx2--how-it-works)** on HL2, BrickSDR2, and Brick3SDR.
- 🙏 **[Credits](Credits)** — DeskHPSDR, Heiko, Anton, testers, upstream.
- 🔗 **[SDRLogger+ Combo](SDRLogger-Plus-Combo)** — the two-way link with the companion logger (RST from RX1).
- 🌐 **[Lyra Remote](Lyra-Remote)** — the browser desk (separate download).
- ❓ **[FAQ &amp; Troubleshooting](FAQ-and-Troubleshooting)**

## Companion app — SDRLogger+

**[SDRLogger+](https://n8sdr1.github.io/SDRLoggerPlus/)** is Lyra's sister
application — a modern contest/DX logger by the same developer. Connect it to
Lyra over TCI and flip on the **[Combo link](SDRLogger-Plus-Combo)** and the two
work as one: copy a call once in Lyra's CW console and it lands in the log with a
callbook lookup, the operator's name comes back to your `{NAME}` macro, RST-Rcvd
auto-fills from Lyra's **RX1** calibrated S-meter (SUB RST is not Combo yet), and a `{LOG}` macro logs the QSO as you
send 73. HL2, BrickSDR2, and Brick3SDR **SUB / RX2** and **SPLIT** are on the same TCI socket —
see **[Combo](SDRLogger-Plus-Combo)** and **[User Guide → Second receiver](User-Guide#second-receiver-sub--rx2--how-it-works)**.
→ **[Get SDRLogger+](https://n8sdr1.github.io/SDRLoggerPlus/)**

## Companion page — Lyra Remote

**[Lyra Remote](Lyra-Remote)** is a browser desk for the Lyra that is already
running. It is a separate package. Lyra does not host the page, and the
installer does not contain it.

Download the page from
**[Lyra Remote releases](https://github.com/N8SDR1/Lyra-Remote/releases)**.
How it works is in the
**[Lyra Remote wiki](https://github.com/N8SDR1/Lyra-Remote/wiki)**.
On the radio computer, **Settings → Remote** is the password and the voice
session.

## Contributors

- **Rick Langford (N8SDR)** — project author, architecture, bench operator.
- **Brent Crier (N9BC)** — co-contributor and tester.
- **Timmy Davis (KC8TYK)** — tester (v0.1 tester flight).
- **W5UDX** — DSP2024P Plate Reverb presets and verification.

**Special thanks:** **Heiko (DL1BZ)** — DeskHPSDR, again — and
**Anton (linoobs)** — BrickSDR FPGA / Protocol 2 flash help.

Full attribution, **reference projects** (DeskHPSDR, pihpsdr, Quisk,
linHPSDR, HL2 gateware), WDSP / Thetis / fldigi:
**[Credits](Credits)** · [CREDITS.md](https://github.com/N8SDR1/Lyra-SDR-cpp/blob/main/CREDITS.md).

## Links

- **[Releases](https://github.com/N8SDR1/Lyra-SDR-cpp/releases)** — installers + release notes
- **[Discord](https://discord.gg/BwjsQvjcSc)** — live help, logs, testers
- **[Facebook group](https://www.facebook.com/groups/1994335921523916)** — screenshots, on-air reports, “will it Open”
- **[Report a bug / request a feature](https://github.com/N8SDR1/Lyra-SDR-cpp/issues)**
- **[README](https://github.com/N8SDR1/Lyra-SDR-cpp/blob/main/README.md)** — features + build from source
- **License:** GPL-3.0-or-later (WDSP-compatible) — see [NOTICE](https://github.com/N8SDR1/Lyra-SDR-cpp/blob/main/NOTICE.md)

---

*Lyra is built by Rick Langford (N8SDR) for the Hermes Lite 2 and HPSDR community. 73.*
