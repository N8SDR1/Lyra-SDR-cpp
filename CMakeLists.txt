# Lyra — Hermes Lite 2 / 2+ SDR transceiver, native C++ rebuild.
#
# Architecture (operator-locked 2026-05-20):
#   * C++23 (no Python, no GIL, anywhere)
#   * Qt 6 (Qt Quick / QML, RHI for graphics — Vulkan/Metal/OpenGL)
#   * Native UDP + OS threads for the wire path
#   * WDSP linked directly (lands in a later commit; Step 1 = window + discovery only)
#   * GPL v3+ (matches the existing Python Lyra tree + WDSP)
#
# Step 1 scope (this skeleton):
#   * Builds clean with MSVC v143 + Qt 6.11.1 MSVC 2022 64-bit binding
#   * Opens a Qt Quick window
#   * C++ UDP discovery thread broadcasts HPSDR Protocol 1 discovery
#     packets on every local NIC and surfaces any HL2 / HL2+ replies
#     in the window — proving the wire path can talk to the radio
#     from C++ with NO Python / NO GIL in the loop.

cmake_minimum_required(VERSION 3.21)

project(Lyra
    VERSION 0.26.0
    DESCRIPTION "Lyra RR Lyrae — Hermes Lite 2/2+ SDR transceiver (C++23 / Qt6 rebuild)"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

# Qt 6 — bring in only the modules Step 1 needs.  More land later
# (Multimedia for audio output, Quick3D for the panadapter, etc.).
# Widgets + QuickWidgets: the app shell is a QMainWindow + QDockWidget
# dock framework (movable/floatable/snappable panels + save/restore
# layout, matching the proven Python-Lyra UX), and the Vulkan
# panadapter/waterfall scene-graph content is embedded INSIDE docks via
# QQuickWidget.  All native C++ — no Python, no GIL anywhere.
find_package(Qt6 6.11 REQUIRED COMPONENTS Core Gui Quick Network Multimedia Widgets QuickWidgets ShaderTools WebSockets SerialPort)

# Vulkan SDK -- optional at compile time (Qt RHI dynamically loads
# the Vulkan runtime via the loader at app launch), but having the
# headers installed silences the Qt-side WrapVulkanHeaders warning
# every configure pass.  Operator-side install steps:
#   1. https://vulkan.lunarg.com/sdk/home#windows -> SDK Installer
#   2. Default install location; restart shell so VULKAN_SDK env
#      var is set.
# If the SDK is absent we silently skip -- Lyra still runs (Qt RHI
# falls back to D3D12 -> OpenGL transparently per FEATURES.md §0).
find_package(Vulkan QUIET)

# --- PortAudio (#158 device-layer rebuild, DL-0) ----------------------
# Vendored PortAudio 19.7.0 SOURCE (third_party/portaudio) — the SAME
# version the reference bundles — static-linked into lyra.exe.  This is
# the full-duplex host-audio engine for the IVAC device layer: ONE
# duplex stream + one callback doing both directions on one clock
# (replacing the two independent Qt streams).  Static (PA_BUILD_SHARED_LIBS
# OFF) so there is no extra DLL to ship; tests/examples off.  MIT-licensed
# (third_party/portaudio/LICENSE.txt; notice retained in NOTICE.md/
# CREDITS.md — distinct from the WDSP no-attribution posture).
set(PA_BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(PA_BUILD_TESTS       OFF CACHE BOOL "" FORCE)
set(PA_BUILD_EXAMPLES    OFF CACHE BOOL "" FORCE)
# ASIO host support (docs/architecture/asio_vac_plan.md).  The Steinberg
# ASIO SDK 2.3.4 host files are vendored in third_party/asiosdk (GPL v3
# option, see LYRA-NOTES.md).  Defining ASIO::host here makes PortAudio
# skip its own SDK lookup / internet download.  Compiled in, but OFF at
# run time until the operator ticks "Enable ASIO devices" — no ASIO
# driver is loaded otherwise (PaLyra_SetAsioEnabled, pa_win_hostapis.c).
option(LYRA_WITH_ASIO "Build ASIO host support (opt-in at run time)" ON)
if(WIN32 AND LYRA_WITH_ASIO)
    set(LYRA_ASIOSDK "${CMAKE_CURRENT_SOURCE_DIR}/third_party/asiosdk")
    add_library(ASIO::host INTERFACE IMPORTED)
    target_sources(ASIO::host INTERFACE
        "${LYRA_ASIOSDK}/common/asio.cpp"
        "${LYRA_ASIOSDK}/host/asiodrivers.cpp"
        "${LYRA_ASIOSDK}/host/pc/asiolist.cpp")
    target_include_directories(ASIO::host INTERFACE
        "${LYRA_ASIOSDK}/common"
        "${LYRA_ASIOSDK}/host"
        "${LYRA_ASIOSDK}/host/pc")
    target_link_libraries(ASIO::host INTERFACE ole32 uuid)
    set(PA_USE_ASIO ON CACHE BOOL "" FORCE)
else()
    set(PA_USE_ASIO OFF CACHE BOOL "" FORCE)
endif()
add_subdirectory(third_party/portaudio EXCLUDE_FROM_ALL)

# --- ONNX Runtime (DeepFist neural CW decoder) ------------------------
# Prebuilt CPU ONNX Runtime (MIT, Microsoft) vendored under
# third_party/onnxruntime.  Only the API headers + license are committed;
# the ~11 MB DLL + import lib live in lib/ (git-ignored, repopulated per
# third_party/onnxruntime/README.md).  Imported as a SHARED lib: link the
# import lib, ship onnxruntime.dll next to lyra.exe.  Used by
# src/dsp/deepfist/ to run the DeepFist CNN+CTC CW model (DeepFist is MIT,
# © Brent Crier — permissive inside Lyra's GPLv3).
set(ORT_DIR ${CMAKE_CURRENT_SOURCE_DIR}/third_party/onnxruntime)
add_library(onnxruntime SHARED IMPORTED)
set_target_properties(onnxruntime PROPERTIES
    IMPORTED_IMPLIB               ${ORT_DIR}/lib/onnxruntime.lib
    IMPORTED_LOCATION             ${ORT_DIR}/lib/onnxruntime.dll
    INTERFACE_INCLUDE_DIRECTORIES ${ORT_DIR}/include)

qt_standard_project_setup(REQUIRES 6.5)

qt_add_executable(lyra
    src/main.cpp
    src/hl2_discovery.h
    src/hl2_discovery.cpp
    src/hl2_stream.h
    src/hl2_stream.cpp
    src/wdsp_native.h
    src/wdsp_native.cpp
    src/wdsp_engine.h
    src/wdsp_engine.cpp
    src/dsp/Diversity.h
    src/dsp/Diversity.cpp
    src/wdsp_engine_rx2.cpp
    src/mic_source.h
    src/mic_source.cpp
    src/win_perf.cpp
    src/hid_vfo_wheel.cpp
    # Multi-rig Stage 1 — per-family capability descriptor (inert
    # scaffolding; see docs/architecture/multi_rig_design.md).
    src/rig/RadioCapabilities.h
    src/rig/RadioCapabilities.cpp
    # Multi-rig Stage 2 — rig registry + identity (inert; seeded/routed
    # in Stage 3).
    src/rig/RigRegistry.h
    src/rig/RigRegistry.cpp
    # Multi-rig Stage 3 — active-rig key routing + snapshot-gated migration.
    src/rig/RigScope.h
    src/rig/RigScope.cpp
    # TX-rip Phase 1 step 1c-a — wire/ empty skeletons.  Populated
    # in Phase 2 per docs/TX_ARCHITECTURAL_MAPPING.md §3 / §5.4 / §8.
    src/wire/RadioNet.h
    src/wire/RadioNet.cpp
    src/wire/CMaster.h
    src/wire/CMaster.cpp
    # P0.d — cmbuffs.{h,c} DIRECT PORT (verbatim: `cmb, *CMB` twin
    # typedef, malloc0/_aligned_free, the CMB ring + cm_main pump
    # thread at the central producer/consumer hand-off between the
    # Inbound() producer and the cmdata consumer → xcmaster →
    # fexchange0 + xilv → wire).  Supersedes the Phase-C retrofit
    # and its operator-rejected deviations.
    src/wire/CmBuffs.h
    src/wire/CmBuffs.cpp
    # P1 — obbuffs.{h,c} DIRECT PORT (verbatim: `obb, *OBB` twin
    # typedef, file-scope obp four-alias bank, calloc/free 2014-era
    # idioms kept as the reference ships them).  The TX-OUT seam:
    # OutBound producer → ring → ob_main pump → sendOutbound
    # (DEFERRED to P2).  Dormant until P3 registers OutBound and a
    # caller creates the rings.
    src/wire/ObBuffs.h
    src/wire/ObBuffs.cpp
    # P2.c — network.c PARTIAL DIRECT PORT (sendOutbound verbatim,
    # network.c:1237-1341): the consumer-side hand-off ob_main calls
    # — P1-branch outLRbufp/outIQbufp memcpy + semaphore handshake
    # LIVE; ETH branch DEFERRED (Protocol 2/ANAN = v0.4).  Dormant
    # until P3/P4.
    src/wire/Network.cpp
    # P4.a — networkproto1.c PARTIAL DIRECT PORT
    # (sendProtocol1Samples verbatim, networkproto1.c:1204-1267):
    # the EP2 writer thread.  DORMANT until P4.b starts it.
    src/wire/NetworkProto1.cpp
    # P0.d — cmsetup.{h,c} DIRECT PORT (verbatim: the five cmMAX*
    # sizing macros, the stream/channel-id helpers rxid/txid/sp0id/
    # stype/chid/inid/mixinid/getbuffsize, SetRadioStructure +
    # set_cmdefault_rates configuration surface).
    src/wire/cmsetup.h
    src/wire/cmsetup.cpp
    # P0.a — WDSP call table: the single operator-approved linkage
    # seam for the ChannelMaster direct port (function pointers
    # carrying the WDSP exports' exact names, resolved once from the
    # loaded wdsp.dll; includes the full PureSignal entry-point
    # family).  See src/wire/wdspcalls.h preamble for the seam
    # rationale + per-entry signature citations.
    src/wire/wdspcalls.h
    src/wire/wdspcalls.cpp
    # P0.b — ChannelMaster family common header (reference cmcomm.h
    # surface: complex typedef + PORT + malloc0 ported verbatim from
    # wdsp/utilities.c:37-43, which is NOT a DLL export).  Grows to
    # the full reference cmcomm.h umbrella in P0.d.
    src/wire/cmcomm.h
    src/wire/cmcomm.cpp
    # P0.b — ilv.{h,c} DIRECT PORT (verbatim: `ilv, *ILV` twin
    # typedef, raw Outbound fn ptr, pcm->xmtr[].pilv setters,
    # malloc0/_aligned_free).  Supersedes the retired src/wdsp/ILV
    # retrofit and its operator-rejected deviations.
    src/wire/ILV.h
    src/wire/ILV.cpp
    # txgain.{h,c} DIRECT PORT (NR0V/ChannelMaster) — the TX-output
    # fixed-gain + amp-protect block for PS-safe HL2 power control.
    src/wire/TxGain.cpp
    # P0.c — aamix.{h,c} DIRECT PORT (verbatim: `aamix, *AAMIX` twin
    # typedef, raw Outbound fn ptr, paamix[] bank private to the .cpp,
    # RESAMPLE public-ABI typedef at wire/resample.h).  Supersedes the
    # retired src/wdsp/AAMix retrofit + src/wdsp/Resample.h.
    src/wire/resample.h
    src/wire/AAMix.h
    src/wire/AAMix.cpp
    # #158 Stage 1 — ivac.{h,c} DIRECT PORT (verbatim: `ivac, *IVAC`
    # twin typedef, file-static pvac[] bank in the .cpp, the two
    # rmatchV rings via the wire/wdspcalls.h seam + the ported AAMix
    # instance, full SetIVAC* surface).  Wire-INERT: the engine +
    # setters compile but nothing calls them yet (no Qt audio, no
    # radio wiring — Stage 2+).  PortAudio device I/O + GetIVACControlFlag
    # deferred; see src/wire/Ivac.h preamble + IVAC_PORT_PLAN.md.
    src/wire/Ivac.h
    src/wire/Ivac.cpp
    src/wire/RbpFilter.h
    src/wire/RbpFilter.cpp
    src/wire/FrameComposer.h
    src/wire/FrameComposer.cpp
    src/wire/Hl2IoBoard.h
    src/wire/Hl2IoBoard.cpp
    src/wire/Ep6RecvThread.h
    src/wire/Ep6RecvThread.cpp
    src/wire/Router.h
    src/wire/Router.cpp
    src/wire/MetisFrame.h
    src/wire/MetisFrame.cpp
    src/wire/ForceCandC.h
    src/wire/ForceCandC.cpp
    # P2 TX: fail-closed safety, packet encoders, native DUC-IQ writer,
    # 48 kHz CMaster pump, and bounded CMaster-to-writer IQ FIFO.
    src/wire/P2TxSafety.h
    src/wire/P2TxSafety.cpp
    src/wire/P2TxPackets.h
    src/wire/P2TxPackets.cpp
    src/wire/P2TxFifo.h
    src/wire/P2TxFifo.cpp
    src/wire/P2TxCmaster.h
    src/wire/P2TxCmaster.cpp
    src/wire/P2TxPump.h
    src/wire/P2TxPump.cpp
    src/wire/P2TxWriter.h
    src/wire/P2TxWriter.cpp
    src/wire/P2NativeUdp.h
    src/wire/P2NativeUdp.cpp
    # Protocol 2 (Saturn / ANAN G2) Phase B — control-plane session
    # (general packet + HP run-bit keepalive + status stream parse).
    # WIRE-INERT in the app today: compiled so it tracks the tree, but
    # nothing in lyra.exe opens a P2 session yet.  Bench-driven via the
    # test_p2_session console tool below.  References: KD4YAL Saturn
    # p2app (radio side) + Thetis network.c (client side) — see
    # P2Session.h preamble.
    src/wire/P2Session.h
    src/wire/P2Session.cpp
    # P2 Phase D — app-side bridge: P2Session on its own thread feeding
    # DDC0 IQ into router 0 (the same sink the EP6 path uses → WdspEngine
    # feedIq → full RX chain + panadapter + audio out).  HL2Stream stays
    # the tuning authority; the bridge follows rx1FreqChanged.  RX-only.
    src/wire/P2RxBridge.h
    src/wire/P2RxBridge.cpp
    # Hardware model catalog (Layer 1 of the radio-profile stack) —
    # Thetis clsHardwareSpecific.cs as a data table: per-marketed-model
    # ADC/BPF/telemetry/calibration/PA-gain capability rows, keyed by
    # the Thetis model strings.  See docs/P2_HARDWARE_PROFILES_PLAN.md.
    src/hardware/HardwareCatalog.h
    src/hardware/HardwareCatalog.cpp
    src/hardware/ActiveFrontEndModel.h
    src/hardware/ActiveFrontEndModel.cpp
    # (src/radioprofile/{RadioProfile.h,RadioProfileStore.{h,cpp}}
    # RETIRED 2026-07-20 — the identity-layer fold agreed with N8SDR:
    # hardwareModelKey/trxAntenna/audioRoute/firstSeen/lastSeen moved
    # onto rig::RigProfile (src/rig/RigRegistry.h), the shared multi-
    # rig identity store, retiring this JSON-backed parallel one.
    # See docs/architecture/p2_identity_reconciliation.md Part 1.
    # TX-rip Phase 1 step 1c-b — wdsp/ empty skeletons.  Populated
    # in Phase 2 per docs/TX_ARCHITECTURAL_MAPPING.md §6.
    # (src/wdsp/TxChannel.{h,cpp} RETIRED 2026-06-12 — the P0.d
    # verbatim create_xmtr in src/wire/CMaster.cpp opens the WDSP
    # TXA channel itself through the wire/wdspcalls.h seam; the
    # runtime-DLL RAII carve-out the class existed for is gone.)
    src/wdsp/ChannelLifecycle.h
    # (Stage B src/wdsp/AAMix.{h,cpp} + src/wdsp/Resample.h RETIRED
    # 2026-06-11 — replaced by the P0.c verbatim direct port at
    # src/wire/AAMix.{h,cpp} + src/wire/resample.h above.)
    # (Stage C src/wdsp/ILV.{h,cpp} RETIRED 2026-06-11 — replaced by
    # the P0.b verbatim direct port at src/wire/ILV.{h,cpp} above.)
    # TX-rip Phase 1 step 1c-c — dsp/ empty skeletons.  Populated
    # in Phase 2 per docs/TX_ARCHITECTURAL_MAPPING.md §3.
    src/dsp/StreamThread.h
    src/dsp/StreamThread.cpp
    src/dsp/StreamRing.h
    src/dsp/StreamRegistry.h
    src/dsp/StreamRegistry.cpp
    # #50 / #59 — native parametric EQ (RBJ biquad cascade; Lyra-native,
    # not a WDSP port).  Pre-WDSP-TXA mic rack stage (TX) + post-RXA (RX).
    src/dsp/ParamEq.h
    src/dsp/ParamEq.cpp
    # #50 Stage-2b — live mic-spectrum analyzer behind the EQ curve.
    src/dsp/EqAnalyzer.h
    src/dsp/EqAnalyzer.cpp
    # #88 — native TX speech pre-processor (Auto-AGC leveller + De-esser),
    # a pre-EQ rack stage.
    src/dsp/SpeechProcessor.h
    src/dsp/SpeechProcessor.cpp
    # #51 — native 5-band Combinator (multiband comp + SBC).  Wire-inert
    # until the model/panel/wire stages land.
    src/dsp/Combinator.h
    src/dsp/Combinator.cpp
    # #52 — native Plate reverb (Schroeder-Moorer).  Wire-inert until the
    # model/panel/wire stages land.
    src/dsp/Plate.h
    src/dsp/Plate.cpp
    # #175 — TX Waterfall callsign Auto-ID raster generator (increment 1).
    # Pure text→audio; wire-inert until the keyed-burst orchestration lands.
    src/dsp/WaterfallId.h
    src/dsp/WaterfallId.cpp
    # #173 CW-5a — native real-time CW decoder (IQ + AFC + matched filter +
    # adaptive floor + Bayesian dit/dah/Farnsworth classifier).  CW-mode-gated
    # RX tap; Lyra-native DSP, no Qt in the core.
    src/dsp/CwDecoder.h
    src/dsp/CwDecoder.cpp
    src/dsp/cw_fldigi/gfft.h
    src/dsp/cw_fldigi/fldigi_cw.h
    src/dsp/cw_fldigi/fldigi_cw.cpp
    src/dsp/FreqCalMeasure.h
    src/dsp/FreqCalMeasure.cpp
    # DeepFist neural CW decoder (second, selectable CW engine)
    src/dsp/deepfist/DeepFistResampler.h
    src/dsp/deepfist/DeepFistResampler.cpp
    src/dsp/deepfist/DeepFistSpectrogram.h
    src/dsp/deepfist/DeepFistSpectrogram.cpp
    src/dsp/deepfist/DeepFistConditioner.h
    src/dsp/deepfist/DeepFistConditioner.cpp
    src/dsp/deepfist/DeepFistCtc.h
    src/dsp/deepfist/DeepFistCtc.cpp
    src/dsp/deepfist/DeepFistCommit.h
    src/dsp/deepfist/DeepFistCommit.cpp
    src/dsp/deepfist/DeepFistScp.h
    src/dsp/deepfist/DeepFistScp.cpp
    src/dsp/deepfist/DeepFistRescore.h
    src/dsp/deepfist/DeepFistRescore.cpp
    src/dsp/deepfist/DeepFistModel.h
    src/dsp/deepfist/DeepFistModel.cpp
    src/dsp/deepfist/NeuralCwDecoder.h
    src/dsp/deepfist/NeuralCwDecoder.cpp
    # Phase 3 — RBN-confirmed local callsign list (WdspEngine::ensureCwScpLocal /
    # cwNoteConfirmedCall).
    src/dsp/deepfist/ScpLocal.h
    src/dsp/deepfist/ScpLocal.cpp
    # Phase 2 — opt-in CW training-harvest capture (WdspEngine::setCwCaptureEnabled).
    src/dsp/deepfist/CwHarvestRing.h
    src/dsp/deepfist/CwHarvestIo.h
    src/dsp/deepfist/CwHarvestIo.cpp
    src/dsp/deepfist/CwCaptureHarvester.h
    src/dsp/deepfist/CwCaptureHarvester.cpp
    # CW Auto arbiter — engine-agnostic ownership state machine (Phase 1).
    src/dsp/CwArbiter.h
    src/dsp/CwArbiter.cpp
    src/dsp/ZeroBeat.h
    src/dsp/ZeroBeat.cpp
    # (Stage 7.1 TxIqRing RETIRED 2026-06-09 — wrong-architecture
    # post-TXA placement per audit Agent F; replaced by the Thetis-
    # faithful pre-TXA CMB ring + cm_main pump thread at src/wire/
    # CmBuffs.{h,cpp} — see Phase C commit message.  Files deleted
    # from tree.)
    # TX-rip Phase 1 step 1c-d — tx/ empty skeletons.  Populated
    # in Phase 2 per docs/TX_ARCHITECTURAL_MAPPING.md §5.
    src/tx/PttFsm.h
    src/tx/PttFsm.cpp
    src/tx/KeydownSequence.h
    src/tx/KeydownSequence.cpp
    src/tx/KeyupSequence.h
    src/tx/KeyupSequence.cpp
    src/tx/AttOnTxPolicy.h
    src/tx/AttOnTxPolicy.cpp
    src/tx/TrSequencing.h
    src/tx/MoxEdgeFade.h
    src/tx/MoxEdgeFade.cpp
    # #105 CW-3a — host CW morse engine + keyer pump (FSM wiring follows).
    src/tx/CwMorse.h
    src/tx/CwMorse.cpp
    src/tx/CwKeyer.h
    src/tx/CwKeyer.cpp
    # #91 VOX — pure voice-operated-TX decision gate (threshold + open-
    # delay + hang + anti-VOX); HL2Stream owns the taps + PttSource::Vox.
    src/tx/VoxDetector.h
    src/tx/VoxDetector.cpp
    src/tx/VoxKeyGate.h
    src/tx/MicLevelMeter.h
    src/tx/PhrotLearn.h
    src/tx/PhrotLearn.cpp
    src/phrotlearnbox.h
    src/phrotlearnbox.cpp
    src/tx/PowerRun.h
    src/tx/PowerRun.cpp
    src/powercurvebox.h
    src/powercurvebox.cpp
    src/drivewatts.h
    src/drivewatts.cpp
    src/tx/CwKeyerConfig.h
    src/tx/PaddleKey.h
    src/tx/ClipRecorderPlayer.h
    src/tx/ClipRecorderPlayer.cpp
    src/tx/WavIo.h
    src/tx/WavIo.cpp
    src/tx/ClipBank.h
    src/tx/ClipBank.cpp
    src/tx/VoiceKeyer.h
    src/tx/VoiceKeyer.cpp
    src/tx/ClipRecorder.h
    src/tx/ClipRecorder.cpp
    # Session Recorder (#201) — RX/TX audio + timed pan/waterfall snapshots.
    # Headless engine (RT-safe ring + writer thread) + streaming WAV writer;
    # UI panel/status-chip + Settings tab + offline MP4 export land on top.
    src/recorder/WavStreamWriter.h
    src/recorder/WavStreamWriter.cpp
    src/recorder/RecorderEngine.h
    src/recorder/RecorderEngine.cpp
    src/recorder/SessionConverter.h
    src/recorder/SessionConverter.cpp
    src/recorder/SessionReader.h
    src/recorder/SessionReader.cpp
    src/playerdialog.h
    src/playerdialog.cpp
    # TX-rip Phase 1 step 1c-e — tci/ empty skeletons (4 NEW
    # components; TciServer.{h,cpp} stays at top level and is
    # rewritten in-place in Phase 2 per §10.2 / §7).  Populated
    # in Phase 2 per docs/TX_ARCHITECTURAL_MAPPING.md §7.
    src/tci/TciListener.h
    src/tci/TciListener.cpp
    src/tci/TciTxSupervisorThread.h
    src/tci/TciTxSupervisorThread.cpp
    src/tci/TciKeyWatch.h
    src/tci/TciTxBridge.h
    src/tci/TciTxBridge.cpp
    src/tci/TciTxStereoMode.h
    # COM-port features (#171-adjacent) — serial PTT input + Kenwood CAT
    # serial server.  See docs/architecture/com_port_design.md.
    src/cat/SerialPtt.h
    src/cat/SerialPtt.cpp
    src/cat/SerialCwKey.h
    src/cat/SerialCwKey.cpp
    src/cat/CatServer.h
    src/cat/CatServer.cpp
    # TX/RX operator Profiles (Stage 0 — model/store/manager; UI wires
    # in next).  See docs/architecture/PROFILE_MODEL_STAGE0_DESIGN.md.
    src/profile/Profile.h
    src/profile/Profile.cpp
    src/profile/ProfileBindings.h
    src/profile/ProfileStore.h
    src/profile/ProfileStore.cpp
    src/profile/ProfileManager.h
    src/profile/ProfileManager.cpp
    src/profile/CompanionLauncher.h
    src/profile/CompanionLauncher.cpp
    src/appsstore.h
    src/appsstore.cpp
    src/webreceivers.h
    src/webreceivers.cpp
    src/kiwidialog.h
    src/kiwidialog.cpp
    src/kiwi/KiwiProtocol.h
    src/kiwi/KiwiProtocol.cpp
    src/kiwi/KiwiAudio.h
    src/kiwi/KiwiAudio.cpp
    src/kiwi/KiwiReceiver.h
    src/kiwi/KiwiReceiver.cpp
    src/profileui.h
    src/profileui.cpp
    # #158 DL-5 — src/ivac_audio.{h,cpp} (the Qt two-stream device layer)
    # RETIRED: the device layer is the reference's single full-duplex
    # PortAudio stream in wire/Ivac (DL-2); enumeration is PortAudio (DL-3).
    # TX-rip Phase 1 step 1c-f — ps/ empty skeletons (Rule 10:
    # present from v0.2 but empty/inert; v0.3 PureSignal fills).
    # Populated in Phase 2 per docs/TX_ARCHITECTURAL_MAPPING.md §9.
    src/ps/CalcCffi.h
    src/ps/PsCalcThread.h
    src/ps/PsCalcThread.cpp
    src/ps/PsCorrNumbers.h
    src/ps/PsFsm.h
    src/ps/PsFsm.cpp
    src/testcopy.cpp
    src/testcopy.h
    src/ps/DdcMap.h
    src/ps/DdcMap.cpp
    src/iqstft.h
    src/iqstft.cpp
    src/capturedprofile.h
    src/capturedprofile.cpp
    src/noisereducer.h
    src/noisereducer.cpp
    src/panadapter.h
    src/panadapter.cpp
    src/waterfall.h
    src/waterfall.cpp
    src/freqdisplay.h
    src/freqdisplay.cpp
    src/autoscale.h
    src/mainwindow.h
    src/mainwindow.cpp
    src/dockdragcontroller.h
    src/dockdragcontroller.cpp
    src/swrsweeppanel.h
    src/swrsweeppanel.cpp
    src/tx/SwrSweep.h
    src/tx/SwrSweep.cpp
    src/audioscopepanel.h
    src/audioscopepanel.cpp
    src/dsp/AudioScope.h
    src/dsp/AudioScope.cpp
    src/chipmenu.h
    src/chipmenu.cpp
    src/panelrack.h
    src/panelrack.cpp
    src/prefs.h
    src/prefs.cpp
    src/settingsdialog.h
    src/settingsdialog.cpp
    src/WaterfallIdController.h
    src/WaterfallIdController.cpp
    src/CwMacroModel.h
    src/CwMacroModel.cpp
    src/palettes.h
    src/palettes.cpp
    src/bands.h
    src/bands.cpp
    src/oc/OcControl.h
    src/oc/OcControl.cpp
    src/bandplan.h
    src/bandplan.cpp
    src/statusbus.h
    src/timesync.h
    src/timesync.cpp
    src/bandmemory.h
    src/bandmemory.cpp
    src/agcmemory.h
    src/agcmemory.cpp
    src/backup.h
    src/backup.cpp
    src/genslots.h
    src/genslots.cpp
    src/xvtr_math.h
    src/xvtrslots.h
    src/xvtrslots.cpp
    src/time_stations.h
    src/time_stations.cpp
    src/memorystore.h
    src/memorystore.cpp
    src/eibistore.h
    src/eibistore.cpp
    src/tci_server.h
    src/tci_server.cpp
    src/midi/MidiEngine.h
    src/midi/MidiEngine.cpp
    src/midi/BackgroundList.h
    src/midi/MidiLights.h
    src/midi/MidiLights.cpp
    src/midi/MidiController.h
    src/midi/MidiController.cpp
    src/midi/MidiPage.h
    src/midi/MidiPage.cpp
    src/keys/KeyShortcuts.h
    src/keys/KeyShortcuts.cpp
    src/keys/KeysPage.h
    src/keys/KeysPage.cpp
    src/desk_link.h
    src/desk_link.cpp
    src/spotstore.h
    src/spotstore.cpp
    src/spothole_feeder.h
    src/spothole_feeder.cpp
    src/dxcluster_feeder.h
    src/dxcluster_feeder.cpp
    src/dxcc.h
    src/dxcc.cpp
    src/metermodel.h
    src/metermodel.cpp
    # Tuner panel — native manual-ATU tuning memory (Tuner Reminder, built in).
    src/tunermemory.h
    src/tunermemory.cpp
    # #50 / #59 — parametric-EQ model (bridges dsp/ParamEq to EqPanel.qml).
    src/eqmodel.h
    src/eqmodel.cpp
    # #88 — speech-rack model (bridges dsp/SpeechProcessor to SpeechPanel.qml).
    src/speechmodel.h
    src/speechmodel.cpp
    # #51 — combinator model (bridges dsp/Combinator to CombinatorPanel.qml).
    src/combinatormodel.h
    src/combinatormodel.cpp
    # #52 — plate model (bridges dsp/Plate to PlatePanel.qml).
    src/platemodel.h
    src/platemodel.cpp
    src/usb_bcd.h
    src/usb_bcd.cpp
    src/help.h
    src/help.cpp
    src/helphint.h
    src/helphint.cpp
    src/helpcard.h
    src/helpcard.cpp
    src/helpdialog.h
    src/helpdialog.cpp
    src/logbuffer.h
    src/logbuffer.cpp
    src/logdialog.h
    src/logdialog.cpp
    src/updatechecker.h
    src/updatechecker.cpp
    src/grid.h
    src/grid.cpp
    src/wxservice.h
    src/wxservice.cpp
    src/wxindicator.h
    src/wxindicator.cpp
    src/solarservice.h
    src/solarservice.cpp
    src/solarpanel.h
    src/solarpanel.cpp
    src/ncdxffollow.h
    src/ncdxffollow.cpp
    src/qrv/QrvProtocol.h
    src/qrv/QrvProtocol.cpp
    src/qrv/QrvClient.h
    src/qrv/QrvClient.cpp
    src/qrv/QrvPanel.h
    src/qrv/QrvPanel.cpp
)

# QML module — keeps Main.qml inside the binary as a Qt resource so
# we don't have to ship loose .qml files alongside the .exe.
qt_add_qml_module(lyra
    URI Lyra
    VERSION 1.0
    QML_FILES
        src/qml/LyraSlider.qml
        src/qml/LyraSpinBox.qml
        src/qml/LyraComboBox.qml
        src/qml/LyraHoverHelp.qml
        src/qml/DevicePicker.qml
        src/qml/PanadapterPanel.qml
        src/qml/Rx2PanadapterPanel.qml
        src/qml/TuningPanel.qml
        src/qml/AudioPanel.qml
        src/qml/TxPanel.qml
        src/qml/PsPanel.qml
        src/qml/AmpViewPanel.qml
        src/qml/DiversityPanel.qml
        src/qml/EqPanel.qml
        src/qml/RxEqPanel.qml
        src/qml/SpeechPanel.qml
        src/qml/CwConsolePanel.qml
        src/qml/CwDecoderPanel.qml
        src/qml/CalibrationPanel.qml
        src/qml/VoiceKeyerPanel.qml
        src/qml/RecorderPanel.qml
        src/qml/TrashCan.qml
        src/qml/CombinatorPanel.qml
        src/qml/PlatePanel.qml
        src/qml/ProfilePanel.qml
        src/qml/DisplayPanel.qml
        src/qml/BandPanel.qml
        src/qml/MemoryRecallPopup.qml
        src/qml/ModeFilterPanel.qml
        src/qml/MeterPanel.qml
        src/qml/TunerPanel.qml
        src/qml/HorizonArc.qml
        src/qml/PlasmaBar.qml
        src/qml/VerticalLadder.qml
        src/qml/MeterInk.js
        src/qml/MeterSonar.qml
        src/qml/LyraHelios.qml
        src/qml/MeterCluster.qml
    RESOURCES
        src/assets/watermarks/lyra-watermark.jpg
        src/assets/logo/lyra-icon-128.png
        src/assets/logo/lyra-icon-256.png
)

# In-app User Guide: bundle the markdown so the HelpDialog can load it
# at ":/help/USER_GUIDE.md" (rendered in a QTextBrowser).  This is the
# user-facing help the per-panel "?" badges open.
qt_add_resources(lyra "lyra_help"
    PREFIX "/help"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/docs/help"
    FILES
        docs/help/USER_GUIDE.md
)

# DXCC prefix→ISO table (pre-baked from cty.dat) for labelling TCI spots
# with their country, e.g. "US WE7CAT".  Loaded at ":/data/dxcc_prefix.csv".
qt_add_resources(lyra "lyra_data"
    PREFIX "/data"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/data"
    FILES
        data/dxcc_prefix.csv
        data/midi/ctr2-max.json
        data/midi/hercules-djcontrol-compact.json
)

# ASIO Compatible logo (Steinberg artwork, unaltered) — the ASIO Usage
# Guidelines require it in every dialog that enables / configures ASIO.
if(WIN32 AND LYRA_WITH_ASIO)
    qt_add_resources(lyra "lyra_asio"
        PREFIX "/asio"
        BASE "${CMAKE_CURRENT_SOURCE_DIR}/third_party/asiosdk/logo"
        FILES
            third_party/asiosdk/logo/ASIO-compatible-logo-white-transparent-RGB.png
    )
endif()

# Panadapter shaders: qsb-compiles GLSL → SPIR-V/MSL/HLSL/GLSL and
# embeds the .qsb in the binary at ":/shaders/<name>.qsb".  QML uses
# them as layer.effect ShaderEffects (glow/glass).  Cross-platform by
# construction (one GLSL source, all RHI backends).
qt_add_shaders(lyra "lyra_panadapter_shaders"
    PREFIX "/shaders"
    BASE "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders"
    FILES
        src/shaders/glow.frag
        src/shaders/watermark.frag
)

target_link_libraries(lyra PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::Network
    Qt6::Multimedia
    Qt6::Widgets
    Qt6::QuickWidgets
    Qt6::WebSockets
    Qt6::SerialPort
    # #158 DL-0 — vendored static PortAudio (full-duplex IVAC device
    # layer).  Carries its own PUBLIC include dir (portaudio.h) + the
    # Windows host-API system libs (winmm/ole32/uuid/setupapi) as
    # transitive static-link deps.
    portaudio
    # DeepFist neural CW decoder — ONNX Runtime (prebuilt CPU, MIT).
    onnxruntime
)

# TX-rip Phase 1 step 1c — put `src/` on the include path so the
# new namespace subdirs (src/wire/, src/wdsp/, src/dsp/, src/tx/,
# src/tci/, src/ps/) are reachable as `#include "wire/X.h"` etc.
# from anywhere in the tree.  Same-dir relative includes inside
# each subdir continue to work because CMake auto-adds the
# current source file's directory.
target_include_directories(lyra PRIVATE src)

# Single source of truth for the app version + release repo: the
# project(... VERSION ...) above flows to code as LYRA_VERSION, and the
# GitHub repo coordinates as LYRA_REPO_OWNER/LYRA_REPO_NAME.  The About
# dialog and the update checker both read these (no hardcoded strings).
# Settings / app-data identity.  A side-by-side test build can set
# -DLYRA_APP_NAME=Lyra-cpp-ASIO so it reads and writes its own registry
# key and app-data folders and never touches the normal Lyra settings.
set(LYRA_APP_NAME "Lyra-cpp" CACHE STRING "Settings / app-data name")
# The DSP engine DLLs to bundle. A test build can point this at another set.
set(LYRA_NATIVE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/_native" CACHE PATH
    "Folder with wdsp.dll and its companions")
target_compile_definitions(lyra PRIVATE
    LYRA_VERSION="${PROJECT_VERSION}"
    LYRA_VERSION_NAME="RR Lyrae"
    LYRA_REPO_OWNER="N8SDR1"
    LYRA_REPO_NAME="Lyra-SDR-cpp"
    LYRA_APP_NAME="${LYRA_APP_NAME}"
)

# Embed the application icon into lyra.exe (Explorer / taskbar / shortcut
# icon) via a Windows resource script.
if(WIN32)
    target_sources(lyra PRIVATE src/lyra.rc)
endif()

# Step 2b: HL2Stream uses raw WinSock2 (sendto/recvfrom from
# dedicated OS threads -- one shared native socket) and Win32
# CreateWaitableTimerExW (HIGH_RESOLUTION 380 Hz EP2 keepalive
# cadence).  Link ws2_32 for WinSock2.  CreateWaitableTimerExW is
# in kernel32 which the MSVC toolchain links by default.
if(WIN32)
    # ws2_32:   WinSock2.
    # winmm:    timeBeginPeriod (1 ms scheduler tick for the EP2
    #           keepalive cadence when no audio is flowing).
    # iphlpapi: GetUdpStatisticsEx — Task #48 diagnostic, snapshot
    #           system-wide UDP RX counters at stream start/close
    #           so we can tell whether EP6 seq-error drops happen
    #           in the kernel UDP buffer or upstream (NIC ring).
    target_link_libraries(lyra PRIVATE ws2_32 winmm iphlpapi user32)
endif()

# Step 3a: bundle the WDSP DSP engine DLLs (`wdsp.dll` +
# `libfftw3-3.dll` + `libfftw3f-3.dll` + `rnnoise.dll` +
# `specbleach.dll`) into a `_native/` subdirectory next to
# `lyra.exe` at build time.  WdspNative::load() resolves them
# from that path via AddDllDirectory + LoadLibraryExW.
#
# Provenance: DLLs originate from the upstream WDSP source
# (Warren Pratt NR0V, GPL v3+ -- link-compatible with Lyra's
# GPL v3+ license).  Bundled as binaries because the Python
# tree's _native/ already has the matching set (MSVC-built,
# x64) and re-building from source is an orthogonal task --
# CLAUDE.md §14 documents the toolchain.
# `copy_directory` auto-creates the destination directory + copies
# all files in one step.  Doing per-file `copy_if_different` calls
# fails on first build because the `_native/` dest dir doesn't
# exist yet (CMake's per-file copy doesn't create parent dirs).
add_custom_command(TARGET lyra POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:lyra>/_native"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${LYRA_NATIVE_DIR}"
        "$<TARGET_FILE_DIR:lyra>/_native"
    COMMENT "Bundling WDSP DLLs into _native/"
    VERBATIM)

# DeepFist neural CW decoder — ship onnxruntime.dll next to lyra.exe (a
# load-time import, so it must sit beside the exe, not in _native/) and copy
# the trained model into models/ next to the exe.  The model is git-ignored;
# if it isn't present locally the copy is skipped and the neural engine simply
# reports "model not found" at runtime (classic decoder unaffected).
if(WIN32)
    add_custom_command(TARGET lyra POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${ORT_DIR}/lib/onnxruntime.dll" "$<TARGET_FILE_DIR:lyra>"
        COMMENT "Bundling onnxruntime.dll next to lyra.exe"
        VERBATIM)
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/models/deepfist.onnx")
    add_custom_command(TARGET lyra POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:lyra>/models"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/models/deepfist.onnx"
            "$<TARGET_FILE_DIR:lyra>/models/"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/models/deepfist.onnx.json"
            "$<TARGET_FILE_DIR:lyra>/models/"
        COMMENT "Bundling DeepFist model into models/"
        VERBATIM)
else()
    message(WARNING "DeepFist model not found at models/deepfist.onnx — the "
                    "neural CW decoder will be disabled at runtime. See models/README.md.")
endif()
# MASTER.SCP callsign DB for the CTC-lattice rescorer (optional; rescorer is a
# no-op without it, so no warning when absent).
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/models/MASTER.SCP")
    add_custom_command(TARGET lyra POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:lyra>/models"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/models/MASTER.SCP"
            "$<TARGET_FILE_DIR:lyra>/models/"
        COMMENT "Bundling MASTER.SCP into models/"
        VERBATIM)
endif()

# Auto-deploy the Qt runtime DLLs next to lyra.exe after every build.
# Without this, adding/changing Qt modules (e.g. Widgets +
# QuickWidgets for the dock shell) leaves the .exe unable to find a
# fresh DLL at launch -> the Windows "code execution cannot proceed
# because Qt6XXX.dll was not found" dialog + a black window.  Running
# windeployqt on POST_BUILD keeps the build dir self-contained and
# launchable by double-click.  windeployqt skips DLLs already present,
# so incremental builds stay fast.  Derive its path from Qt6::qmake
# so it tracks whatever Qt kit CMake configured against.
if(WIN32)
    get_target_property(_qmake_exe Qt6::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin_dir "${_qmake_exe}" DIRECTORY)
    find_program(WINDEPLOYQT_EXE windeployqt HINTS "${_qt_bin_dir}")
    if(WINDEPLOYQT_EXE)
        add_custom_command(TARGET lyra POST_BUILD
            COMMAND "${WINDEPLOYQT_EXE}"
                --no-translations --compiler-runtime
                --skip-plugin-types qmltooling
                --qmldir "${CMAKE_CURRENT_SOURCE_DIR}/src/qml"
                "$<TARGET_FILE:lyra>"
            COMMENT "windeployqt: bundling Qt + MSVC runtime DLLs next to lyra.exe"
            VERBATIM)
    endif()
    # Qt 6.11 windeployqt --compiler-runtime often no-ops on VS 2026 (VC145)
    # CRT layout.  Copy the redistributable CRT next to lyra.exe so a clean
    # PC without a system VC++ install can still launch.  Needs vcvars
    # (VCToolsRedistDir) at build time.
    add_custom_command(TARGET lyra POST_BUILD
        COMMAND ${CMAKE_COMMAND}
            "-DDEST_DIR=$<TARGET_FILE_DIR:lyra>"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/copy_msvc_crt.cmake"
        COMMENT "Bundling app-local MSVC CRT next to lyra.exe"
        VERBATIM)
endif()

# MSVC: enable /utf-8 (sane source encoding) and the standards-
# conformant preprocessor (/Zc:preprocessor) — both required for
# clean C++23 + Qt headers on MSVC v143/v144.
if(MSVC)
    target_compile_options(lyra PRIVATE /utf-8 /Zc:preprocessor /W4 /permissive-)
    # GUI-subsystem build: no console window pops up alongside the app on
    # release/full-build installs.  Qt diagnostic output (QML errors,
    # qWarning, qFatal) is captured by LogBuffer into the in-app Log
    # viewer (Help → Show Log…) + a rolling app-data log file instead of
    # the parent console — turn on Settings → Hardware → "verbose debug
    # logging" to capture the full detail.
    set_target_properties(lyra PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

# Install / deploy hint (used later by windeployqt to bundle Qt DLLs
# next to the .exe so the binary runs outside Qt Creator / VS).
install(TARGETS lyra
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION .
)

# --- Unit tests -----------------------------------------------------
# Behavioural test for the Stage-0 profile engine (Profile / ProfileStore
# / ProfileManager).  EXCLUDE_FROM_ALL so the normal `lyra` build is
# untouched; built+run on demand via _build_test_profile.bat (which does
# `cmake --build build --target test_profile`).  Qt Core only — the
# profile units need QObject/QSettings/QJson + moc, so the Qt-free
# scratch-bat pattern won't fit; CMAKE_AUTOMOC (set above) handles the
# ProfileManager Q_OBJECT.
add_executable(test_profile EXCLUDE_FROM_ALL
    scratch/test_profile.cpp
    src/profile/Profile.h
    src/profile/Profile.cpp
    src/profile/ProfileBindings.h
    src/profile/ProfileStore.h
    src/profile/ProfileStore.cpp
    src/profile/ProfileManager.h
    src/profile/ProfileManager.cpp
)
target_include_directories(test_profile PRIVATE src)
target_link_libraries(test_profile PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_profile PRIVATE /utf-8 /Zc:preprocessor)
endif()

# P1 byte+fixed-gain vs P2 byte-only (unity IQ) TX drive split.
add_executable(test_tx_drive_split EXCLUDE_FROM_ALL
    scratch/test_tx_drive_split.cpp
)
target_include_directories(test_tx_drive_split PRIVATE src)
if(MSVC)
    target_compile_options(test_tx_drive_split PRIVATE /utf-8 /Zc:preprocessor)
endif()

# A test copy's backup restored into normal Lyra.
add_executable(test_backup_restore EXCLUDE_FROM_ALL
    scratch/test_backup_restore.cpp
    src/backup.cpp
)
target_include_directories(test_backup_restore PRIVATE src)
target_link_libraries(test_backup_restore PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_backup_restore PRIVATE /utf-8 /Zc:preprocessor)
endif()

add_executable(test_testcopy EXCLUDE_FROM_ALL
    scratch/test_testcopy.cpp
    src/testcopy.cpp
)
target_include_directories(test_testcopy PRIVATE src)
target_link_libraries(test_testcopy PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_testcopy PRIVATE /utf-8 /Zc:preprocessor)
endif()

add_executable(test_ps_att_hunt EXCLUDE_FROM_ALL
    scratch/test_ps_att_hunt.cpp
)
target_include_directories(test_ps_att_hunt PRIVATE src)
if(MSVC)
    target_compile_options(test_ps_att_hunt PRIVATE /utf-8 /Zc:preprocessor)
endif()

add_executable(test_puresignal_ddc_map EXCLUDE_FROM_ALL
    scratch/test_puresignal_ddc_map.cpp
    src/ps/DdcMap.cpp
)
target_include_directories(test_puresignal_ddc_map PRIVATE src)
target_link_libraries(test_puresignal_ddc_map PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_puresignal_ddc_map PRIVATE /utf-8 /Zc:preprocessor)
endif()

add_executable(test_power_coupler EXCLUDE_FROM_ALL
    scratch/test_power_coupler.cpp
    src/hardware/HardwareCatalog.cpp
)
target_include_directories(test_power_coupler PRIVATE src)
target_link_libraries(test_power_coupler PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_power_coupler PRIVATE /utf-8 /Zc:preprocessor)
endif()

add_executable(test_p2_ctune EXCLUDE_FROM_ALL
    scratch/test_p2_ctune.cpp
)
target_include_directories(test_p2_ctune PRIVATE src)
target_link_libraries(test_p2_ctune PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_p2_ctune PRIVATE /utf-8 /Zc:preprocessor)
endif()

# P2 Phase B — Saturn / ANAN G2 control-plane session bench test.
# EXCLUDE_FROM_ALL; `cmake --build build --target test_p2_session`.
# Console tool: opens a P2 session (general + HP run=1), prints the
# radio's 60-byte status stream, tears down with run=0.  Needs a live
# Saturn on the LAN — this is the operator bench gate for Phase B.
add_executable(test_p2_session EXCLUDE_FROM_ALL
    scratch/test_p2_session.cpp
    src/wire/P2Session.h
    src/wire/P2Session.cpp
    src/wire/P2TxSafety.h
    src/wire/P2TxSafety.cpp
    src/wire/P2TxPackets.h
    src/wire/P2TxPackets.cpp
    src/wire/P2TxFifo.h
    src/wire/P2TxFifo.cpp
    src/wire/P2TxPump.h
    src/wire/P2TxPump.cpp
    src/wire/P2TxWriter.h
    src/wire/P2TxWriter.cpp
    src/wire/P2NativeUdp.h
    src/wire/P2NativeUdp.cpp
)
target_include_directories(test_p2_session PRIVATE src)
target_link_libraries(test_p2_session PRIVATE Qt6::Core Qt6::Network)
if(MSVC)
    target_compile_options(test_p2_session PRIVATE /utf-8 /Zc:preprocessor)
endif()

# G2 hardware-profile golden packets: model selection, Alex input/filter/
# antenna words, DDC ADC source and HP ADC attenuation bytes.
add_executable(test_p2_g2_profile EXCLUDE_FROM_ALL
    scratch/test_p2_g2_profile.cpp
    src/wire/P2Session.h
    src/wire/P2Session.cpp
    src/wire/P2TxSafety.h
    src/wire/P2TxSafety.cpp
    src/wire/P2TxPackets.h
    src/wire/P2TxPackets.cpp
    src/wire/P2TxFifo.h
    src/wire/P2TxFifo.cpp
    src/wire/P2TxPump.h
    src/wire/P2TxPump.cpp
    src/wire/P2TxWriter.h
    src/wire/P2TxWriter.cpp
    src/wire/P2NativeUdp.h
    src/wire/P2NativeUdp.cpp
    scratch/p2_tx_cmaster_test_stubs.cpp
)
target_include_directories(test_p2_g2_profile PRIVATE src)
target_link_libraries(test_p2_g2_profile PRIVATE Qt6::Core Qt6::Network)
if(MSVC)
    target_compile_options(test_p2_g2_profile PRIVATE /utf-8 /Zc:preprocessor)
endif()

# P2 TX Phase A: safety prerequisites plus byte-for-byte DUC-specific and
# 240-sample TX-IQ packet encoders. Pure/inert: no UDP send or radio keying.
add_executable(test_p2_tx_packets EXCLUDE_FROM_ALL
    scratch/test_p2_tx_packets.cpp
    src/wire/P2Session.h
    src/wire/P2Session.cpp
    src/wire/P2TxSafety.h
    src/wire/P2TxSafety.cpp
    src/wire/P2TxPackets.h
    src/wire/P2TxPackets.cpp
    src/wire/P2TxFifo.h
    src/wire/P2TxFifo.cpp
    src/wire/P2TxPump.h
    src/wire/P2TxPump.cpp
    src/wire/P2TxWriter.h
    src/wire/P2TxWriter.cpp
    src/wire/P2NativeUdp.h
    src/wire/P2NativeUdp.cpp
    scratch/p2_tx_cmaster_test_stubs.cpp
)
target_include_directories(test_p2_tx_packets PRIVATE src)
target_link_libraries(test_p2_tx_packets PRIVATE Qt6::Core Qt6::Network)
if(MSVC)
    target_compile_options(test_p2_tx_packets PRIVATE /utf-8 /Zc:preprocessor)
endif()

# Diversity D2+D3: packet overlay only. No WDSP, no UI, no socket.
add_executable(test_div_overlay EXCLUDE_FROM_ALL
    scratch/test_div_overlay.cpp
    src/wire/P2Session.h
    src/wire/P2Session.cpp
    src/wire/P2TxSafety.h
    src/wire/P2TxSafety.cpp
    src/wire/P2TxPackets.h
    src/wire/P2TxPackets.cpp
    src/wire/P2TxFifo.h
    src/wire/P2TxFifo.cpp
    src/wire/P2TxPump.h
    src/wire/P2TxPump.cpp
    src/wire/P2TxWriter.h
    src/wire/P2TxWriter.cpp
    src/wire/P2NativeUdp.h
    src/wire/P2NativeUdp.cpp
    scratch/p2_tx_cmaster_test_stubs.cpp
)
target_include_directories(test_div_overlay PRIVATE src)
target_link_libraries(test_div_overlay PRIVATE Qt6::Core Qt6::Network)
if(MSVC)
    target_compile_options(test_div_overlay PRIVATE /utf-8 /Zc:preprocessor)
endif()

# #199 OC Control Stage 1 — pure compute() + change-gate unit test.
# EXCLUDE_FROM_ALL; `cmake --build build --target test_oc_control`.  Links
# OcControl (Q_OBJECT, AUTOMOC) + bands.cpp (amateurBands() band count) +
# Qt6::Core.  Wire-inert — no HL2Stream, no event loop.
add_executable(test_oc_control EXCLUDE_FROM_ALL
    scratch/test_oc_control.cpp
    src/oc/OcControl.h
    src/oc/OcControl.cpp
    src/bands.h
    src/bands.cpp
)
target_include_directories(test_oc_control PRIVATE src)
target_link_libraries(test_oc_control PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_oc_control PRIVATE /utf-8 /Zc:preprocessor)
endif()

# SWR sweep — every stop, against a pretend radio.  EXCLUDE_FROM_ALL.
add_executable(test_swr_sweep EXCLUDE_FROM_ALL
    scratch/test_swr_sweep.cpp
    src/swrsweeppanel.h
    src/swrsweeppanel.cpp
    src/tx/SwrSweep.h
    src/tx/SwrSweep.cpp
    src/bands.h
    src/bands.cpp
)
target_include_directories(test_swr_sweep PRIVATE src)
target_link_libraries(test_swr_sweep PRIVATE Qt6::Widgets)
set_target_properties(test_swr_sweep PROPERTIES AUTOMOC ON)
if(MSVC)
    target_compile_options(test_swr_sweep PRIVATE /utf-8 /Zc:preprocessor)
endif()

# Audio Scope — maths and panel, no radio.  EXCLUDE_FROM_ALL.
add_executable(test_audio_scope EXCLUDE_FROM_ALL
    scratch/test_audio_scope.cpp
    src/audioscopepanel.h
    src/audioscopepanel.cpp
    src/dsp/AudioScope.h
    src/dsp/AudioScope.cpp
)
target_include_directories(test_audio_scope PRIVATE src)
target_link_libraries(test_audio_scope PRIVATE Qt6::Widgets)
set_target_properties(test_audio_scope PROPERTIES AUTOMOC ON)
if(MSVC)
    target_compile_options(test_audio_scope PRIVATE /utf-8 /Zc:preprocessor)
endif()

# Top-row chip menus — no radio.  EXCLUDE_FROM_ALL.
add_executable(test_chipmenu EXCLUDE_FROM_ALL
    scratch/test_chipmenu.cpp
    src/chipmenu.h
    src/chipmenu.cpp
)
target_include_directories(test_chipmenu PRIVATE src)
target_link_libraries(test_chipmenu PRIVATE Qt6::Widgets)
set_target_properties(test_chipmenu PROPERTIES AUTOMOC ON)
if(MSVC)
    target_compile_options(test_chipmenu PRIVATE /utf-8 /Zc:preprocessor)
endif()

# Keyboard shortcuts — no radio.  EXCLUDE_FROM_ALL.
add_executable(test_key_shortcuts EXCLUDE_FROM_ALL
    scratch/test_key_shortcuts.cpp
    src/keys/KeyShortcuts.h
    src/keys/KeyShortcuts.cpp
    src/midi/MidiEngine.h
    src/midi/MidiEngine.cpp
)
target_include_directories(test_key_shortcuts PRIVATE src)
target_link_libraries(test_key_shortcuts PRIVATE Qt6::Core Qt6::Gui)
set_target_properties(test_key_shortcuts PROPERTIES AUTOMOC ON)
if(MSVC)
    target_compile_options(test_key_shortcuts PRIVATE /utf-8 /Zc:preprocessor)
endif()

# MIDI controller engine — no hardware, no radio.  Pass mapping files as
# arguments to check those too.
add_executable(test_midi_engine EXCLUDE_FROM_ALL
    scratch/test_midi_engine.cpp
    src/midi/MidiLights.h
    src/midi/MidiLights.cpp
    src/midi/MidiEngine.h
    src/midi/MidiEngine.cpp
)
target_include_directories(test_midi_engine PRIVATE src)
target_link_libraries(test_midi_engine PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_midi_engine PRIVATE /utf-8 /Zc:preprocessor)
endif()

# HL2 I/O board sequencer — frame-level harness (plan §5): module-level
# driver plus the real write_main_loop_hl2.  EXCLUDE_FROM_ALL.
add_executable(test_hl2_ioboard_frames EXCLUDE_FROM_ALL
    scratch/test_hl2_ioboard_frames.cpp
    scratch/hl2_ioboard_test_stubs.cpp
    src/wire/Hl2IoBoard.h
    src/wire/Hl2IoBoard.cpp
    src/wire/FrameComposer.h
    src/wire/FrameComposer.cpp
    src/wire/RbpFilter.h
    src/wire/RbpFilter.cpp
)
target_include_directories(test_hl2_ioboard_frames PRIVATE src)
target_link_libraries(test_hl2_ioboard_frames PRIVATE Qt6::Core)
set_target_properties(test_hl2_ioboard_frames PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
if(MSVC)
    target_compile_options(test_hl2_ioboard_frames PRIVATE /utf-8 /Zc:preprocessor /W4)
endif()

# HL2 I/O board — every input-change path publishes the snapshot, and only
# HL2Stream::publishIoboardState writes it (plan §5 publish_paths_static).
#   ctest --test-dir build -R hl2_ioboard_publish_paths_static
enable_testing()
add_test(NAME hl2_ioboard_publish_paths_static
         COMMAND ${CMAKE_COMMAND} -DSRC=${CMAKE_SOURCE_DIR}/src
                 -P ${CMAKE_SOURCE_DIR}/scratch/hl2_ioboard_publish_paths.cmake)

# OC SWL rows — the broadcast J16 rows are stamped only by the explicit
# N2ADR accessory pick, never by the first-run / rig-switch default, and
# their TX seed is 0.  Static body scan of hl2_stream.cpp + OcControl.cpp.
#   ctest --test-dir build -R oc_swl_seed_paths_static
add_test(NAME oc_swl_seed_paths_static
         COMMAND ${CMAKE_COMMAND} -DSRC=${CMAKE_SOURCE_DIR}/src
                 -P ${CMAKE_SOURCE_DIR}/scratch/oc_swl_seed_paths.cmake)

add_executable(test_kiwi EXCLUDE_FROM_ALL
    scratch/test_kiwi.cpp
    src/kiwi/KiwiProtocol.h
    src/kiwi/KiwiProtocol.cpp
    src/kiwi/KiwiAudio.h
    src/kiwi/KiwiAudio.cpp
    src/kiwi/KiwiReceiver.h
    src/kiwi/KiwiReceiver.cpp
)
target_include_directories(test_kiwi PRIVATE src)
target_link_libraries(test_kiwi PRIVATE Qt6::Core Qt6::Network
    Qt6::WebSockets Qt6::Multimedia)
if(MSVC)
    target_compile_options(test_kiwi PRIVATE /utf-8 /Zc:preprocessor)
endif()

add_executable(test_web_receivers EXCLUDE_FROM_ALL
    scratch/test_web_receivers.cpp
    src/webreceivers.h
    src/webreceivers.cpp
)
target_include_directories(test_web_receivers PRIVATE src)
target_link_libraries(test_web_receivers PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_web_receivers PRIVATE /utf-8 /Zc:preprocessor)
endif()

add_executable(test_band_jump EXCLUDE_FROM_ALL
    scratch/test_band_jump.cpp
    src/bands.h
    src/bands.cpp
)
target_include_directories(test_band_jump PRIVATE src)
target_link_libraries(test_band_jump PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_band_jump PRIVATE /utf-8 /Zc:preprocessor)
endif()

add_executable(test_qrv EXCLUDE_FROM_ALL
    scratch/test_qrv.cpp
    src/qrv/QrvProtocol.cpp
)
target_include_directories(test_qrv PRIVATE src)
target_link_libraries(test_qrv PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_qrv PRIVATE /utf-8 /Zc:preprocessor)
endif()

# Transverter RF→IF math (header-only).  EXCLUDE_FROM_ALL; no HL2Stream.
add_executable(test_xvtrslots EXCLUDE_FROM_ALL
    scratch/test_xvtrslots.cpp
)
target_include_directories(test_xvtrslots PRIVATE src)
set_target_properties(test_xvtrslots PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
if(MSVC)
    target_compile_options(test_xvtrslots PRIVATE /utf-8 /Zc:preprocessor)
endif()

# #158 Stage 1 — IVAC direct-port engine unit test (verbatim
# ChannelMaster/ivac.c engine + setters; wire-INERT).  EXCLUDE_FROM_ALL
# so the normal `lyra` build is untouched; built+run on demand via
# _build_test_ivac.bat (`cmake --build build --target test_ivac`).  The
# test defines its own cm/pcm globals (so CMaster.cpp is NOT linked) and
# LoadLibrary's wdsp.dll + resolve_wdsp_calls() before create_ivac, so
# it links the same wire/ TUs the engine needs (Ivac + AAMix + cmcomm +
# cmsetup + wdspcalls).  Qt Core only — wire/wdspcalls.cpp uses qWarning.
add_executable(test_ivac EXCLUDE_FROM_ALL
    scratch/test_ivac.cpp
    src/wire/Ivac.h
    src/wire/Ivac.cpp
    src/wire/AAMix.h
    src/wire/AAMix.cpp
    src/wire/cmcomm.h
    src/wire/cmcomm.cpp
    src/wire/cmsetup.h
    src/wire/cmsetup.cpp
    src/wire/wdspcalls.h
    src/wire/wdspcalls.cpp
)
target_include_directories(test_ivac PRIVATE src)
target_link_libraries(test_ivac PRIVATE Qt6::Core portaudio)
if(MSVC)
    target_compile_options(test_ivac PRIVATE /utf-8 /Zc:preprocessor)
endif()

# #89 Stage A — voice-keyer injector core unit test (ClipRecorderPlayer).
# Qt-free / DSP-free by design; EXCLUDE_FROM_ALL so the normal `lyra` build is
# untouched.  Build + run:  cmake --build build --target test_clip_player
add_executable(test_clip_player EXCLUDE_FROM_ALL
    scratch/test_clip_player.cpp
    src/tx/ClipRecorderPlayer.h
    src/tx/ClipRecorderPlayer.cpp
)
target_include_directories(test_clip_player PRIVATE src)
if(MSVC)
    target_compile_options(test_clip_player PRIVATE /utf-8 /Zc:preprocessor)
endif()

# #89 Stage B — WAV I/O unit test (WavIo).  Qt-free; EXCLUDE_FROM_ALL.
# Build + run:  cmake --build build --target test_wav_io
add_executable(test_wav_io EXCLUDE_FROM_ALL
    scratch/test_wav_io.cpp
    src/tx/WavIo.h
    src/tx/WavIo.cpp
)
target_include_directories(test_wav_io PRIVATE src)
if(MSVC)
    target_compile_options(test_wav_io PRIVATE /utf-8 /Zc:preprocessor)
endif()

# SWR check for radio-keyed CW (CwSwrDwell.h).  Qt-free; EXCLUDE_FROM_ALL.
add_executable(test_cw_swr EXCLUDE_FROM_ALL
    scratch/test_cw_swr.cpp
    src/tx/CwSwrDwell.h
)
target_include_directories(test_cw_swr PRIVATE src)
if(MSVC)
    target_compile_options(test_cw_swr PRIVATE /utf-8 /Zc:preprocessor)
endif()

# AGC remembered per band and mode (agcmemory.h).
add_executable(test_agc_memory EXCLUDE_FROM_ALL
    scratch/test_agc_memory.cpp
    src/agcmemory.h
    src/agcmemory.cpp
)
target_include_directories(test_agc_memory PRIVATE src)
target_link_libraries(test_agc_memory PRIVATE Qt6::Core)
set_target_properties(test_agc_memory PROPERTIES AUTOMOC ON)
if(MSVC)
    target_compile_options(test_agc_memory PRIVATE /utf-8 /Zc:preprocessor)
endif()

# Phase rotator "Learn my voice" (PhrotLearn.h), checked with the real engine.
add_executable(test_phrot_learn EXCLUDE_FROM_ALL
    scratch/test_phrot_learn.cpp
    src/tx/PhrotLearn.h
    src/tx/PhrotLearn.cpp
)
target_include_directories(test_phrot_learn PRIVATE src)
target_link_libraries(test_phrot_learn PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_phrot_learn PRIVATE /utf-8 /Zc:preprocessor)
endif()

add_executable(test_phrot_box EXCLUDE_FROM_ALL
    scratch/test_phrot_box.cpp
    src/phrotlearnbox.h
    src/phrotlearnbox.cpp
    src/tx/PhrotLearn.h
    src/tx/PhrotLearn.cpp
)
target_include_directories(test_phrot_box PRIVATE src)
target_link_libraries(test_phrot_box PRIVATE Qt6::Widgets)
set_target_properties(test_phrot_box PROPERTIES AUTOMOC ON)
if(MSVC)
    target_compile_options(test_phrot_box PRIVATE /utf-8 /Zc:preprocessor)
endif()

# Power curve per band (PowerRun.h), against a pretend radio.
add_executable(test_power_run EXCLUDE_FROM_ALL
    scratch/test_power_run.cpp
    src/powercurvebox.h
    src/powercurvebox.cpp
    src/tx/PowerRun.h
    src/tx/PowerRun.cpp
    src/tx/SwrSweep.h
    src/tx/SwrSweep.cpp
    src/bands.h
    src/bands.cpp
)
target_include_directories(test_power_run PRIVATE src)
target_link_libraries(test_power_run PRIVATE Qt6::Widgets)
set_target_properties(test_power_run PROPERTIES AUTOMOC ON)
if(MSVC)
    target_compile_options(test_power_run PRIVATE /utf-8 /Zc:preprocessor)
endif()

# Drive and Tune sliders in watts, with the real TxPanel.qml.
add_executable(test_drive_watts EXCLUDE_FROM_ALL
    scratch/test_drive_watts.cpp
    src/drivewatts.h
    src/drivewatts.cpp
    src/tx/PowerRun.h
    src/tx/PowerRun.cpp
    src/tx/SwrSweep.h
    src/tx/SwrSweep.cpp
)
target_include_directories(test_drive_watts PRIVATE src)
target_compile_definitions(test_drive_watts PRIVATE LYRA_QML="${CMAKE_SOURCE_DIR}/src/qml")
target_link_libraries(test_drive_watts PRIVATE Qt6::Widgets Qt6::Quick Qt6::QuickWidgets Qt6::Qml)
set_target_properties(test_drive_watts PROPERTIES AUTOMOC ON)
if(MSVC)
    target_compile_options(test_drive_watts PRIVATE /utf-8 /Zc:preprocessor)
endif()

# True Peak ALC with the real engine: peaks between samples stay under full.
add_executable(test_true_peak EXCLUDE_FROM_ALL
    scratch/test_true_peak.cpp
)
target_link_libraries(test_true_peak PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_true_peak PRIVATE /utf-8 /Zc:preprocessor)
endif()

# A slow MIDI service must not hold up the window (BackgroundList.h).
add_executable(test_background_list EXCLUDE_FROM_ALL
    scratch/test_background_list.cpp
)
target_include_directories(test_background_list PRIVATE src)
target_link_libraries(test_background_list PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_background_list PRIVATE /utf-8 /Zc:preprocessor)
endif()

# PureSignal correction numbers for Amp View (PsCorrNumbers.h).
add_executable(test_ps_corr_numbers EXCLUDE_FROM_ALL
    scratch/test_ps_corr_numbers.cpp
)
target_include_directories(test_ps_corr_numbers PRIVATE src)
if(MSVC)
    target_compile_options(test_ps_corr_numbers PRIVATE /utf-8 /Zc:preprocessor)
endif()

# Pulsed tune (TunePulse.h), and the pulses the real engine makes.
add_executable(test_tune_pulse EXCLUDE_FROM_ALL
    scratch/test_tune_pulse.cpp
    src/tx/TunePulse.h
)
target_include_directories(test_tune_pulse PRIVATE src)
target_link_libraries(test_tune_pulse PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_tune_pulse PRIVATE /utf-8 /Zc:preprocessor)
endif()

# Instant replay test (InstantReplay.h).  Qt-free; EXCLUDE_FROM_ALL.
# Build + run:  cmake --build build --target test_replay
add_executable(test_replay EXCLUDE_FROM_ALL
    scratch/test_replay.cpp
    src/dsp/InstantReplay.h
)
target_include_directories(test_replay PRIVATE src)
if(MSVC)
    target_compile_options(test_replay PRIVATE /utf-8 /Zc:preprocessor)
endif()

# Recording player test (needs a sound device; plays silent).
# Build + run:  cmake --build build --target test_player
add_executable(test_player EXCLUDE_FROM_ALL
    scratch/test_player.cpp
    src/playerdialog.h
    src/playerdialog.cpp
    src/recorder/SessionReader.h
    src/recorder/SessionReader.cpp
    src/recorder/WavStreamWriter.cpp
    src/recorder/RecorderEngine.h
    src/recorder/RecorderEngine.cpp
)
target_include_directories(test_player PRIVATE src)
target_link_libraries(test_player PRIVATE Qt6::Widgets Qt6::Multimedia)
set_target_properties(test_player PROPERTIES AUTOMOC ON)
if(MSVC)
    target_compile_options(test_player PRIVATE /utf-8 /Zc:preprocessor)
endif()

# Session Recorder (#201) Stage 1 — engine + streaming WAV writer unit test.
# Qt Core only (QSettings isolated to a temp INI); EXCLUDE_FROM_ALL.
# Build + run:  cmake --build build --target test_recorder
add_executable(test_recorder EXCLUDE_FROM_ALL
    scratch/test_recorder.cpp
    src/recorder/WavStreamWriter.h
    src/recorder/WavStreamWriter.cpp
    src/recorder/RecorderEngine.h
    src/recorder/RecorderEngine.cpp
    src/recorder/SessionReader.h
    src/recorder/SessionReader.cpp
)
target_include_directories(test_recorder PRIVATE src)
target_link_libraries(test_recorder PRIVATE Qt6::Core)
set_target_properties(test_recorder PROPERTIES AUTOMOC ON)   # RecorderEngine Q_OBJECT
if(MSVC)
    target_compile_options(test_recorder PRIVATE /utf-8 /Zc:preprocessor)
endif()

# #89 Stage C — recorder capture-core unit test (ClipRecorder).  Qt-free;
# EXCLUDE_FROM_ALL.  Build + run:  cmake --build build --target test_clip_recorder
add_executable(test_clip_recorder EXCLUDE_FROM_ALL
    scratch/test_clip_recorder.cpp
    src/tx/ClipRecorder.h
    src/tx/ClipRecorder.cpp
)
target_include_directories(test_clip_recorder PRIVATE src)
if(MSVC)
    target_compile_options(test_clip_recorder PRIVATE /utf-8 /Zc:preprocessor)
endif()

# #89 Stage B (B3) — clip bank + persistence unit test (ClipBank).  Qt-based
# (QSettings + QStandardPaths, isolated via test mode); EXCLUDE_FROM_ALL.
# Build + run:  cmake --build build --target test_clip_bank
add_executable(test_clip_bank EXCLUDE_FROM_ALL
    scratch/test_clip_bank.cpp
    src/tx/ClipBank.h
    src/tx/ClipBank.cpp
    src/tx/WavIo.h
    src/tx/WavIo.cpp
)
target_include_directories(test_clip_bank PRIVATE src)
target_link_libraries(test_clip_bank PRIVATE Qt6::Core)
set_target_properties(test_clip_bank PROPERTIES AUTOMOC ON)
if(MSVC)
    target_compile_options(test_clip_bank PRIVATE /utf-8 /Zc:preprocessor)
endif()

# #158 DL-5 — the test_ivac_audio target retired with src/ivac_audio.{h,cpp}
# (the Qt two-stream device layer it exercised).  The device layer is now the
# reference's single full-duplex PortAudio stream (wire/Ivac, DL-1/DL-2); the
# DL-0 scratch/test_portaudio + the operator HL2 bench cover it.

# #158 DL-0 — PortAudio link/init smoke for the device-layer rebuild.
# EXCLUDE_FROM_ALL; built on demand via
# `cmake --build build --target test_portaudio`.  Proves the vendored
# static PortAudio (third_party/portaudio) compiles + links + its header
# resolves + it initialises on this host, BEFORE any IVAC device-I/O port
# (DL-1).  No Qt, no Lyra TUs — just the PortAudio surface.
add_executable(test_portaudio EXCLUDE_FROM_ALL scratch/test_portaudio.cpp)
target_link_libraries(test_portaudio PRIVATE portaudio)
if(MSVC)
    target_compile_options(test_portaudio PRIVATE /utf-8 /Zc:preprocessor)
endif()

# Diversity D1 — divEXT rotate math against the bundled wdsp.dll.
# EXCLUDE_FROM_ALL; `cmake --build build --target test_divext`.
# Loads the DLL itself (no WdspNative, no radio, no wire).
add_executable(test_divext EXCLUDE_FROM_ALL scratch/test_divext.cpp)
target_link_libraries(test_divext PRIVATE Qt6::Core)
set_target_properties(test_divext PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
if(MSVC)
    target_compile_options(test_divext PRIVATE /utf-8 /Zc:preprocessor)
endif()

# Automatic diversity: Lyra's DivExt + AutoNull on the shipped wdsp.dll with
# made-up signals.  No radio.
add_executable(test_autonull EXCLUDE_FROM_ALL
    scratch/test_autonull.cpp
    src/dsp/Diversity.h
    src/dsp/Diversity.cpp
    src/wdsp_native.h
    src/wdsp_native.cpp
)
target_include_directories(test_autonull PRIVATE src)
target_link_libraries(test_autonull PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)
set_target_properties(test_autonull PROPERTIES AUTOUIC OFF AUTORCC OFF)
if(MSVC)
    target_compile_options(test_autonull PRIVATE /utf-8 /Zc:preprocessor)
endif()

# #50 / #59 — native parametric EQ engine unit test (Lyra-native RBJ
# biquad cascade; wire-INERT, no Qt — pure C++).  EXCLUDE_FROM_ALL; built
# on demand via `cmake --build build --target test_parameq`.  Verifies the
# cookbook math + that magnitudeDb() matches what process() applies.
add_executable(test_parameq EXCLUDE_FROM_ALL
    scratch/test_parameq.cpp
    src/dsp/ParamEq.h
    src/dsp/ParamEq.cpp
)
target_include_directories(test_parameq PRIVATE src)
if(MSVC)
    target_compile_options(test_parameq PRIVATE /utf-8 /Zc:preprocessor)
endif()

# #88 — native speech pre-processor unit test (Auto-AGC + De-esser).
# EXCLUDE_FROM_ALL; `cmake --build build --target test_speech`.  No Qt.
add_executable(test_speech EXCLUDE_FROM_ALL
    scratch/test_speech.cpp
    src/dsp/SpeechProcessor.h
    src/dsp/SpeechProcessor.cpp
)
target_include_directories(test_speech PRIVATE src)
if(MSVC)
    target_compile_options(test_speech PRIVATE /utf-8 /Zc:preprocessor)
endif()

# #51 — native Combinator unit test (crossover reconstruction + comp + SBC).
# EXCLUDE_FROM_ALL; `cmake --build build --target test_combinator`.  No Qt.
add_executable(test_combinator EXCLUDE_FROM_ALL
    scratch/test_combinator.cpp
    src/dsp/Combinator.h
    src/dsp/Combinator.cpp
)
target_include_directories(test_combinator PRIVATE src)
if(MSVC)
    target_compile_options(test_combinator PRIVATE /utf-8 /Zc:preprocessor)
endif()

# #52 — native Plate reverb unit test (decay tail + bypass + MIX).
# EXCLUDE_FROM_ALL; `cmake --build build --target test_plate`.  No Qt.
add_executable(test_plate EXCLUDE_FROM_ALL
    scratch/test_plate.cpp
    src/dsp/Plate.h
    src/dsp/Plate.cpp
)
target_include_directories(test_plate PRIVATE src)
if(MSVC)
    target_compile_options(test_plate PRIVATE /utf-8 /Zc:preprocessor)
endif()

# #173 CW-5a — native CW decoder unit test (synthetic CW → decode, reset,
# AFC lock).  EXCLUDE_FROM_ALL; `cmake --build build --target test_cw_decoder`.
add_executable(test_cw_decoder EXCLUDE_FROM_ALL
    scratch/test_cw_decoder.cpp
    src/dsp/CwDecoder.h
    src/dsp/CwDecoder.cpp
    src/dsp/cw_fldigi/gfft.h
    src/dsp/cw_fldigi/fldigi_cw.h
    src/dsp/cw_fldigi/fldigi_cw.cpp
)
target_include_directories(test_cw_decoder PRIVATE src)
if(MSVC)
    target_compile_options(test_cw_decoder PRIVATE /utf-8 /Zc:preprocessor)
endif()

# DeepFist neural CW decoder offline bench (synthetic CW -> streaming decode
# -> CER / latency / cost per tone-lock and commit-delay variant).
# EXCLUDE_FROM_ALL; `cmake --build build --target test_cw_neural_bench`, run
# from the repo root so it finds models/.
add_executable(test_cw_neural_bench EXCLUDE_FROM_ALL
    scratch/test_cw_neural_bench.cpp
    src/dsp/deepfist/DeepFistResampler.h
    src/dsp/deepfist/DeepFistResampler.cpp
    src/dsp/deepfist/DeepFistSpectrogram.h
    src/dsp/deepfist/DeepFistSpectrogram.cpp
    src/dsp/deepfist/DeepFistConditioner.h
    src/dsp/deepfist/DeepFistConditioner.cpp
    src/dsp/deepfist/DeepFistCtc.h
    src/dsp/deepfist/DeepFistCtc.cpp
    src/dsp/deepfist/DeepFistCommit.h
    src/dsp/deepfist/DeepFistCommit.cpp
    src/dsp/deepfist/DeepFistModel.h
    src/dsp/deepfist/DeepFistModel.cpp
)
target_include_directories(test_cw_neural_bench PRIVATE src)
target_link_libraries(test_cw_neural_bench PRIVATE onnxruntime)
if(MSVC)
    target_compile_options(test_cw_neural_bench PRIVATE /utf-8 /Zc:preprocessor)
endif()
if(WIN32)
    add_custom_command(TARGET test_cw_neural_bench POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${ORT_DIR}/lib/onnxruntime.dll" "$<TARGET_FILE_DIR:test_cw_neural_bench>")
endif()

# #49 Stage 1 — TX DSP rack save/load round-trip (the four model states the
# TX profile bundle captures).  Qt Core (the models are QObject).
add_executable(test_profile_rack EXCLUDE_FROM_ALL
    scratch/test_profile_rack.cpp
    src/eqmodel.h          src/eqmodel.cpp
    src/dsp/ParamEq.h      src/dsp/ParamEq.cpp
    src/dsp/EqAnalyzer.h   src/dsp/EqAnalyzer.cpp
    src/speechmodel.h      src/speechmodel.cpp
    src/dsp/SpeechProcessor.h src/dsp/SpeechProcessor.cpp
    src/combinatormodel.h  src/combinatormodel.cpp
    src/dsp/Combinator.h   src/dsp/Combinator.cpp
    src/platemodel.h       src/platemodel.cpp
    src/dsp/Plate.h        src/dsp/Plate.cpp
)
target_include_directories(test_profile_rack PRIVATE src)
target_link_libraries(test_profile_rack PRIVATE Qt6::Core)
set_target_properties(test_profile_rack PROPERTIES AUTOMOC ON)
if(MSVC)
    target_compile_options(test_profile_rack PRIVATE /utf-8 /Zc:preprocessor)
endif()

# TX monitor copy of the finished transmit signal: input untouched, level,
# aliasing, stale block.  No Qt.
add_executable(test_monitor_filter EXCLUDE_FROM_ALL scratch/test_monitor_filter.cpp
    src/dsp/MonitorFilter.h)
target_include_directories(test_monitor_filter PRIVATE src)
if(MSVC)
    target_compile_options(test_monitor_filter PRIVATE /utf-8 /Zc:preprocessor)
endif()
add_executable(test_paddle_key EXCLUDE_FROM_ALL scratch/test_paddle_key.cpp
    src/tx/PaddleKey.h src/wire/P2TxPackets.cpp src/wire/P2TxPackets.h)
target_include_directories(test_paddle_key PRIVATE src)
target_link_libraries(test_paddle_key PRIVATE Qt6::Core)
if(MSVC)
    target_compile_options(test_paddle_key PRIVATE /utf-8 /Zc:preprocessor)
endif()
add_executable(test_tci_key_watch EXCLUDE_FROM_ALL scratch/test_tci_key_watch.cpp
    src/tci/TciKeyWatch.h)
target_include_directories(test_tci_key_watch PRIVATE src)
target_link_libraries(test_tci_key_watch PRIVATE Qt6::Core Qt6::Network Qt6::WebSockets)
if(MSVC)
    target_compile_options(test_tci_key_watch PRIVATE /utf-8 /Zc:preprocessor)
endif()
add_executable(test_vox EXCLUDE_FROM_ALL scratch/test_vox_detector.cpp
    src/tx/VoxDetector.cpp src/tx/VoxDetector.h src/tx/VoxKeyGate.h
    src/tx/MicLevelMeter.h)
target_include_directories(test_vox PRIVATE src)
if(MSVC)
    target_compile_options(test_vox PRIVATE /utf-8 /Zc:preprocessor)
endif()
add_executable(test_tx_audio_tap EXCLUDE_FROM_ALL scratch/test_tx_audio_tap.cpp
    src/dsp/TxAudioTap.h)
target_include_directories(test_tx_audio_tap PRIVATE src)
if(MSVC)
    target_compile_options(test_tx_audio_tap PRIVATE /utf-8 /Zc:preprocessor)
endif()
