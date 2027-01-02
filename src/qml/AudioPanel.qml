// Lyra — DSP + AUDIO dock panel.
//
// Laid out to match old Lyra's DSP+AUDIO panel: THREE rows.
//   Row 1 — LEVELS:  LNA · Auto · AF · Vol · MUTE · Bal · Out
//   Row 2 — DSP:     [NB BIN NR ANF LMS SQ APF NF] · notch counter · AGC
//                    · SQ threshold
//   Row 3 — NR:      NR Mode · AEPF · NPE · Cap · source · DSP Settings…
//
// The SQ threshold sits on row 2 beside the AGC readout rather than with
// the other conditional sliders on row 3.  Row 3 carries LMS / NB / APF /
// BIN, all of which appear only when their block is engaged, so with
// several on at once they squeeze each other; row 2 has the headroom and
// the slider lands under the SQ toggle that summons it.
//
// Controls whose WDSP backend is wired ship live (Vol, MUTE, NR enable,
// NR Mode 1-4, AEPF, NPE, AGC-mode cycle).  Controls whose backend is
// still being ported render PRESENT-BUT-DISABLED with an "arrives in a
// later build" tooltip — the geometry matches old Lyra now so nothing
// reflows as each backend lands.  Context property WdspEngine is
// provided by the host.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    implicitHeight: 118
    implicitWidth: 860
    color: "#101820"
    border.color: "#2a4a5a"

    // Honest floor, measured from the content — NOT the same thing as the
    // implicit size above, which is only a preferred size.  MainWindow pushes
    // these to Qt as the dock's real minimum, so a row can't come up too small
    // and quietly clip controls off the edge.  Derived from the layout rather
    // than hard-coded so it stays true as the panel changes.
    readonly property int lyraMinWidth:  body.implicitWidth + 16
    readonly property int lyraMinHeight: body.implicitHeight + 16

    readonly property color cAccent: "#00e5ff"
    readonly property color cText:   "#cdd9e5"
    readonly property color cMuted:  "#8a9aac"
    readonly property color cDim:    "#5a7080"
    readonly property color cOn:     "#ff9a3c"   // "engaged" orange (old-Lyra dsp_btn)
    // QQuickWidget: a direct Stream.subEnabled binding can stay stale after
    // the SUB click (same lesson as PanadapterPanel). Vol2/MUTE2 must track
    // the signal so RX2 gain is reachable when SUB is on.
    property bool subOn: false
    // ComboBox onActivated fires at first bind (index −1 → 0).  Ignore
    // until after this panel has finished loading so FFT/profile picks
    // cannot wipe a just-restored NR-C profile.
    property bool nrcCombosLive: false

    // Small toggle button matching old Lyra's dsp_btn (orange when on).
    component DspToggle: Button {
        id: btn
        property string note: ""
        implicitWidth: 42
        implicitHeight: 24
        checkable: true
        font.pixelSize: 12
        ToolTip.visible: false
        LyraHoverHelp {
            title: btn.text
            text: btn.note
            hovered: btn.hovered && btn.note.length > 0
        }
        background: Rectangle {
            radius: 3
            color: btn.checked ? "#3a2a14" : "#161e28"
            border.color: btn.checked ? "#ff9a3c"
                          : (btn.enabled ? "#2a3a4a" : "#1c2630")
        }
        contentItem: Text {
            text: btn.text
            color: !btn.enabled ? "#5a7080"
                   : (btn.checked ? "#ff9a3c" : "#cdd9e5")
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            font: btn.font
            // A custom contentItem drops the style's default eliding, so a
            // squeezed toggle paints its label out over its neighbours.
            elide: Text.ElideRight
            clip: true
        }
    }

    Component.onCompleted: subOn = Stream.subEnabled
    Timer {
        interval: 800
        running: true
        repeat: false
        onTriggered: root.nrcCombosLive = true
    }
    Connections {
        target: Stream
        function onSubEnabledChanged() { root.subOn = Stream.subEnabled }
    }

    ColumnLayout {
        id: body
        anchors.fill: parent
        anchors.margins: 8
        spacing: 5

        // ── Row 1 — LEVELS ──────────────────────────────────────────
        RowLayout {
            spacing: 8
            Layout.fillWidth: true

            Label {
                text: FrontEnd.label; color: root.cMuted
                HoverHandler { id: feLblHov }
                LyraHoverHelp {
                    title: FrontEnd.label
                    text: lnaSlider.helpText
                    hovered: feLblHov.hovered
                }
            }
            LyraSlider {
                id: lnaSlider
                helpTitle: FrontEnd.label
                helpText: FrontEnd.p2Active
                    ? qsTr("ATT — Protocol 2 ADC step attenuation, 0…31 dB, remembered per band. Higher = more pad. Auto Step walks this pad on overload. The S-meter adds ATT so the reading stays true-to-source.")
                    : qsTr("LNA — RF input gain on the HL2 AD9866 PGA, −12…+48 dB. Higher = more sensitivity; back off on strong bands. Auto rides the overload edge. S-meter compensates.")
                // 120 -> 100: the A-ATT state cue is wider than the 10 px
                // overload dot it replaces, which pushed the Out button off
                // the right edge of row 1.  Trimmed here and on Vol rather
                // than shrinking the readouts.
                Layout.preferredWidth: 90
                from: FrontEnd.minimum; to: FrontEnd.maximum
                stepSize: 1; snapMode: Slider.SnapAlways
                value: FrontEnd.value
                onMoved: FrontEnd.setValue(value)
                WheelHandler {
                    onWheel: (ev) => FrontEnd.setValue(
                        FrontEnd.value + (ev.angleDelta.y > 0 ? 1 : -1))
                }
            }
            Label {
                text: (!FrontEnd.p2Active && FrontEnd.value > 0 ? "+" : "")
                      + FrontEnd.value + qsTr(" dB")
                color: root.cText; font.family: "Consolas"; Layout.preferredWidth: 48
            }
            Button {
                id: autoBtn
                text: FrontEnd.p2Active ? qsTr("Step") : qsTr("Auto")
                checkable: true
                checked: FrontEnd.autoEnabled
                enabled: FrontEnd.autoAvailable
                visible: true
                onToggled: FrontEnd.setAutoEnabled(checked)
                implicitWidth: 46; implicitHeight: 24
                background: Rectangle {
                    radius: 3
                    color: autoBtn.checked ? "#3a2a14" : "#161e28"
                    border.color: autoBtn.checked ? root.cOn : "#2a3a4a"
                    border.width: 1
                }
                contentItem: Text {
                    text: autoBtn.text
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    color: autoBtn.checked ? root.cOn : root.cText
                    font.pixelSize: 12
                    elide: Text.ElideRight
                    clip: true
                }
                LyraHoverHelp {
                    title: FrontEnd.p2Active ? qsTr("Step") : qsTr("Auto")
                    text: FrontEnd.p2Active
                        ? qsTr("Auto Step walks the 0…31 dB ADC pad on overload.")
                        : qsTr("Auto-LNA rides the HL2 PGA on the overload edge.")
                    hovered: autoBtn.hovered
                }
            }
            LyraComboBox {
                id: adcCombo
                helpTitle: qsTr("ADC")
                helpText: qsTr("Which Protocol 2 ADC this receiver uses.")
                visible: FrontEnd.p2Active
                Layout.preferredWidth: 58
                model: [qsTr("ADC1"), qsTr("ADC2")]
                currentIndex: FrontEnd.adcIndex
                onActivated: FrontEnd.setAdcIndex(currentIndex)
            }
            // ADC-overload ladder, or the auto-attenuator state cue.
            //
            // Three rungs (silent / amber "seen recently" / red "confirmed
            // and attenuating") come from Stream.adcOverloadTier.  When
            // Auto is engaged the alarm is REPLACED by an A-ATT state cue
            // rather than shown alongside it: the reference suppresses the
            // overload warning entirely while the auto-attenuator owns the
            // front end and repurposes the preamp label instead, on the
            // reasoning that a red alarm for something actively being
            // handled is noise.  What the operator wants there is "the
            // automation is engaged", which is what A-ATT says.
            Item {
                implicitWidth: FrontEnd.autoEnabled ? aattLabel.implicitWidth : 10
                implicitHeight: 14
                Layout.alignment: Qt.AlignVCenter

                // Auto engaged — state cue, no alarm.
                Label {
                    id: aattLabel
                    anchors.centerIn: parent
                    visible: FrontEnd.autoEnabled
                    text: qsTr("A-ATT")
                    color: root.cOn
                    font.family: "Consolas"
                    font.pixelSize: 12
                }

                // Auto off — the operator owns the gain, so show the ladder.
                Rectangle {
                    anchors.centerIn: parent
                    visible: !FrontEnd.autoEnabled
                    width: 10; height: 10; radius: 5
                    color: FrontEnd.overloadTier === 2 ? "#ff4040"
                         : FrontEnd.overloadTier === 1 ? "#e0a828"
                                                        : "#26323c"
                    border.width: 1
                    border.color: FrontEnd.overloadTier === 2 ? "#ff8080"
                                : FrontEnd.overloadTier === 1 ? "#f5c860"
                                                               : "#33424e"
                }

                LyraHoverHelp {
                    title: FrontEnd.autoEnabled ? qsTr("A-ATT") : qsTr("Overload")
                    text: FrontEnd.autoEnabled
                        ? (FrontEnd.p2Active
                           ? qsTr("A-ATT — Auto Step is walking the 0…31 dB ADC pad. Overload alarm is hidden while it is engaged.")
                           : qsTr("A-ATT — Auto-LNA is managing the HL2 PGA. Overload alarm is hidden while it is engaged."))
                        : (FrontEnd.p2Active
                           ? qsTr("G2 ADC overload — amber: clipped recently; red: sustained clipping. Selected ADC peak: %1 / 32768.")
                               .arg(FrontEnd.adcPeak)
                           : qsTr("ADC overload — amber: clipped recently; red: sustained. Reduce LNA or enable Auto."))
                    hovered: ovLampMa.containsMouse
                }
                MouseArea { id: ovLampMa; anchors.fill: parent; hoverEnabled: true }
            }

            Item { width: 12 }

            Label {
                text: qsTr("AF"); color: root.cMuted
                HoverHandler { id: afLblHov }
                LyraHoverHelp {
                    title: qsTr("AF")
                    text: afSlider.helpText
                    hovered: afLblHov.hovered
                }
            }
            LyraSlider {
                id: afSlider
                helpTitle: qsTr("AF")
                helpText: qsTr("AF makeup gain (0…+40 dB) — pre-Volume output trim. Set a comfortable level here, then ride Vol on top.")
                Layout.preferredWidth: 76
                from: 0; to: 40; stepSize: 1; snapMode: Slider.SnapAlways
                value: WdspEngine.afGainDb
                onMoved: WdspEngine.setAfGainDb(value)
                WheelHandler {
                    onWheel: (ev) => WdspEngine.setAfGainDb(Math.max(0, Math.min(40,
                        Math.round(WdspEngine.afGainDb) + (ev.angleDelta.y > 0 ? 1 : -1))))
                }
            }
            Label { text: "+" + Math.round(WdspEngine.afGainDb) + qsTr(" dB")
                    color: root.cText; font.family: "Consolas"
                    Layout.preferredWidth: 44 }

            Item { width: 10 }

            // ── Volume + MUTE — LIVE (RX1) ──
            Label {
                text: qsTr("Vol"); color: root.cMuted
                HoverHandler { id: volLblHov }
                LyraHoverHelp {
                    title: qsTr("Vol")
                    text: volSlider.helpText
                    hovered: volLblHov.hovered
                }
            }
            LyraSlider {
                id: volSlider
                helpTitle: qsTr("Vol")
                helpText: qsTr("RX1 volume. MUTE next to it silences without moving this slider.")
                // Shorten when Vol2 is on the row so MUTE/Bal still fit.
                Layout.preferredWidth: 70
                from: 0.0; to: 1.0
                value: WdspEngine.volume
                onMoved: WdspEngine.setVolume(value)
                WheelHandler {
                    onWheel: (ev) => {
                        var nv = WdspEngine.volume
                                 + (ev.angleDelta.y > 0 ? 0.02 : -0.02)
                        WdspEngine.setVolume(Math.max(0.0, Math.min(1.0, nv)))
                    }
                }
            }
            Label {
                text: WdspEngine.volume <= 0.0
                      ? qsTr("-∞ dB")
                      : Math.round(WdspEngine.volumeDb) + qsTr(" dB")
                color: root.cText; font.family: "Consolas"
                Layout.preferredWidth: 44
            }
            Button {
                id: muteBtn
                text: WdspEngine.muted ? qsTr("MUTED") : qsTr("MUTE")
                checkable: true
                checked: WdspEngine.muted
                onToggled: WdspEngine.setMuted(checked)
                implicitWidth: 66; implicitHeight: 24
                LyraHoverHelp {
                    title: qsTr("MUTE")
                    text: qsTr("Silence RX1 without moving the volume slider.")
                    hovered: muteBtn.hovered
                }
            }

            Label {
                text: qsTr("Vol2"); color: root.cMuted
                HoverHandler { id: vol2LblHov }
                LyraHoverHelp {
                    title: qsTr("Vol2")
                    text: qsTr("RX2 volume. MUTE2 silences without moving this slider.")
                    hovered: vol2LblHov.hovered
                }
            }
            LyraSlider {
                helpTitle: qsTr("Vol2")
                helpText: qsTr("RX2 volume. MUTE2 silences without moving this slider.")
                Layout.preferredWidth: 70
                from: 0.0; to: 1.0
                value: WdspEngine.volumeRx2
                onMoved: WdspEngine.setVolumeRx2(value)
                WheelHandler {
                    onWheel: (ev) => {
                        var nv = WdspEngine.volumeRx2
                                 + (ev.angleDelta.y > 0 ? 0.02 : -0.02)
                        WdspEngine.setVolumeRx2(Math.max(0.0, Math.min(1.0, nv)))
                    }
                }
            }
            Label {
                text: WdspEngine.volumeRx2 <= 0.0
                      ? qsTr("-∞ dB")
                      : Math.round(WdspEngine.volumeDbRx2) + qsTr(" dB")
                color: root.cText; font.family: "Consolas"
                Layout.preferredWidth: 44
            }
            Button {
                id: mute2Btn
                text: WdspEngine.mutedRx2 ? qsTr("MUTED") : qsTr("MUTE2")
                checkable: true
                checked: WdspEngine.mutedRx2
                onToggled: WdspEngine.setMutedRx2(checked)
                implicitWidth: 66; implicitHeight: 24
                LyraHoverHelp {
                    title: qsTr("MUTE2")
                    text: qsTr("Silence RX2 without moving the Vol2 slider.")
                    hovered: mute2Btn.hovered
                }
            }

            Item { width: 10 }

            Label {
                text: qsTr("Bal"); color: root.cMuted
                HoverHandler { id: balLblHov }
                LyraHoverHelp {
                    title: qsTr("Bal")
                    text: balSlider.helpText
                    hovered: balLblHov.hovered
                }
            }
            LyraSlider {
                id: balSlider
                helpTitle: qsTr("Bal")
                helpText: root.subOn
                    ? qsTr("Pan RX1 (left) vs RX2 (right). Centre = both equal; snaps to centre.")
                    : qsTr("Stereo balance — pan left/right. Centre = both equal; snaps to centre near the middle.")
                Layout.preferredWidth: 76
                from: -1.0; to: 1.0
                value: WdspEngine.balance
                // Snap to dead-centre near 0 so it's easy to recentre.
                onMoved: WdspEngine.setBalance(Math.abs(value) < 0.06 ? 0.0 : value)
                WheelHandler {
                    onWheel: (ev) => WdspEngine.setBalance(Math.max(-1, Math.min(1,
                        (Math.round(WdspEngine.balance * 20)
                         + (ev.angleDelta.y > 0 ? 1 : -1)) / 20)))
                }
            }

            Item { width: 10 }

            // ── TX monitor (#90) — MON toggle + Monitor level ──
            Button {
                id: monBtn
                text: qsTr("MON TX")
                checkable: true
                checked: WdspEngine.monEnabled
                onToggled: WdspEngine.setMonEnabled(checked)
                implicitWidth: 60; implicitHeight: 24
                background: Rectangle {
                    radius: 3
                    color: monBtn.checked ? "#3a2a14" : "#161e28"
                    border.color: monBtn.checked ? root.cOn : "#2a3a4a"
                    border.width: 1
                }
                contentItem: Text {
                    text: monBtn.text
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    color: monBtn.checked ? root.cOn : root.cText
                    font.pixelSize: 12
                    elide: Text.ElideRight
                    clip: true
                }
                LyraHoverHelp {
                    title: qsTr("MON TX")
                    text: qsTr("Hear your processed TX while you transmit. Mon Out picks where it plays; the slider sets the level.")
                    hovered: monBtn.hovered
                }
            }
            LyraSlider {
                id: monSlider
                helpTitle: qsTr("MON TX")
                helpText: qsTr("Hear your processed TX while you transmit. Mon Out picks where it plays; the slider sets the level.")
                Layout.preferredWidth: 72
                from: 0.0; to: 1.0
                enabled: WdspEngine.monEnabled
                value: WdspEngine.monVolume
                onMoved: WdspEngine.setMonVolume(value)
                WheelHandler {
                    onWheel: (ev) => {
                        var nv = WdspEngine.monVolume
                                 + (ev.angleDelta.y > 0 ? 0.02 : -0.02)
                        WdspEngine.setMonVolume(Math.max(0.0, Math.min(1.0, nv)))
                    }
                }
            }
            Label {
                text: WdspEngine.monVolume <= 0.0
                      ? qsTr("-∞ dB")
                      : Math.round(20 * Math.log(WdspEngine.monVolume) / Math.LN10) + qsTr(" dB")
                color: WdspEngine.monEnabled ? root.cText : root.cDim
                font.family: "Consolas"; Layout.preferredWidth: 48
            }
            // Where MON TX plays; follows the receive output unless set.
            DevicePicker {
                text: qsTr("Mon Out")
                implicitWidth: 60
                heading: qsTr("TX monitor output")
                current: WdspEngine.monitorOutputIndex
                highlight: WdspEngine.monitorOutputIndex > 0
                onOpening: choices = WdspEngine.monitorOutputs()
                onPicked: (i) => WdspEngine.setMonitorOutput(i)
                helpText: {
                    var i = WdspEngine.monitorOutputIndex
                    return qsTr("MON TX plays on: ")
                         + (WdspEngine.monitorOutputs()[i] || "?")
                         + qsTr(". Receive audio is not affected.")
                }
            }

            Item { Layout.fillWidth: true }

            // Receive output, one click (also Settings → Audio).  Index 0
            // is the radio's own jack.
            DevicePicker {
                text: qsTr("RX Out")
                implicitWidth: 56
                heading: qsTr("Receive output")
                current: WdspEngine.audioDeviceIndex
                onOpening: choices = WdspEngine.audioOutputDevices()
                onPicked: (i) => WdspEngine.setAudioOutputDevice(i)
                helpText: {
                    var i = WdspEngine.audioDeviceIndex
                    return qsTr("Receive audio plays on: ")
                         + (WdspEngine.audioOutputDevices()[i] || "?")
                         + qsTr(". Click to switch.")
                }
            }
        }

        // ── Row 2 — DSP toggles + AGC readout ───────────────────────
        RowLayout {
            spacing: 4
            Layout.fillWidth: true

            Label {
                text: qsTr("DSP"); color: root.cAccent; font.bold: true
                HoverHandler { id: dspLblHov }
                LyraHoverHelp {
                    title: qsTr("DSP")
                    text: qsTr("NB impulse blanker · BIN binaural · NR EMNR · NNR neural · ANF auto-notch · LMS enhancer · SQ squelch · APF CW peak · NF manual notches (right-click spectrum). Strength sliders appear when a block is on. NR-C is captured-profile NR (📷 Cap).")
                    hovered: dspLblHov.hovered
                }
            }

            DspToggle {
                text: "NB"
                checked: WdspEngine.nbEnabled
                onToggled: WdspEngine.setNbEnabled(checked)
                note: qsTr("Noise Blanker — impulse-noise suppression (ignition / power-line / lightning) on the raw IQ. Strength slider on the row below.")
            }
            DspToggle {
                text: "BIN"
                checked: WdspEngine.binEnabled
                onToggled: WdspEngine.setBinEnabled(checked)
                note: qsTr("Binaural — pseudo-stereo soundstage widening for headphones (weak CW/SSB seems to lift out of the noise). Depth slider on the row below.")
            }
            DspToggle {
                text: "NR"
                checked: WdspEngine.nrEnabled
                onToggled: WdspEngine.setNrEnabled(checked)
                note: qsTr("Noise Reduction (EMNR). Mode / AEPF / NPE on the row below. Turns NNR off — do not run both.")
            }
            DspToggle {
                text: "NNR"
                checked: WdspEngine.nnrEnabled
                enabled: WdspEngine.nnrAvailable
                onToggled: WdspEngine.setNnrEnabled(checked)
                note: qsTr("Neural NR (WDSP 2.10). Model + mask-floor slider on the row below. Adds ~51 ms. Turns EMNR off — do not run both. NR-C is independent.")
            }
            DspToggle {
                text: "ANF"
                checked: WdspEngine.anfEnabled
                onToggled: WdspEngine.setAnfEnabled(checked)
                note: qsTr("Auto Notch — LMS predictor that nulls carriers / heterodynes.")
            }
            DspToggle {
                text: "LMS"
                checked: WdspEngine.lmsEnabled
                onToggled: WdspEngine.setLmsEnabled(checked)
                note: qsTr("LMS line enhancer — lifts CW / tones above broadband noise. Strength slider on the row below.")
            }
            DspToggle {
                text: "SQ"
                checked: WdspEngine.squelchEnabled
                onToggled: WdspEngine.setSquelchEnabled(checked)
                note: qsTr("All-mode squelch — mutes between transmissions (SSB/CW/DIG via SSQL, FM, AM). Threshold slider on the row below.")
            }
            DspToggle {
                text: "APF"
                checked: WdspEngine.apfEnabled
                onToggled: WdspEngine.setApfEnabled(checked)
                note: qsTr("Audio Peak Filter — a narrow peak on the CW pitch to lift a CW tone out of the noise. CW modes only (no effect in SSB/AM/FM).")
            }
            DspToggle {
                text: "NF"
                checked: WdspEngine.notchEnabled
                onToggled: WdspEngine.setNotchEnabled(checked)
                note: qsTr("Manual notches — right-click the spectrum to drop one; drag to move, wheel to widen, right-click it to remove.")
            }

            Label {
                text: WdspEngine.notches.length === 1
                      ? qsTr("1 notch")
                      : WdspEngine.notches.length + qsTr(" notches")
                color: WdspEngine.notches.length > 0 ? root.cText : root.cDim
                opacity: WdspEngine.notches.length > 0 ? 0.9 : 0.6
                font.family: "Consolas"; font.pixelSize: 10
                Layout.preferredWidth: 80
            }

            Item { width: 12 }

            // ── AGC readout — the WHOLE cell is one click target that
            // cycles Off → Fast → Med → Slow.  Hover highlights it so it
            // reads as a button; thr + gain are live (gain = WDSP
            // RXA_AGC_GAIN action, dB).
            Rectangle {
                id: agcCell
                Layout.preferredHeight: 26
                implicitWidth: agcRow.implicitWidth + 16
                // agcRow is anchors.centerIn, not filled, so it keeps its
                // implicit width when the layout squeezes this cell — and
                // without a clip the AGC readout paints straight out over the
                // DSP toggles beside it.  Clip so it degrades instead.
                clip: true
                radius: 4
                color: agcMa.containsMouse ? "#16242e" : "transparent"
                border.width: 1
                // Latched Auto AGC-T lights the cell border orange (engaged
                // state cue, same "engaged orange" as Auto-LNA / MON).  Hover
                // blue when not latched; otherwise no border.
                border.color: WdspEngine.autoAgcThresh ? root.cOn
                            : agcMa.containsMouse       ? "#2a4a5a"
                            :                             "transparent"
                Row {
                    id: agcRow
                    anchors.centerIn: parent
                    spacing: 6
                    Label { text: qsTr("AGC"); color: root.cAccent; font.bold: true
                            anchors.verticalCenter: parent.verticalCenter
                            HoverHandler { id: agcLblHov }
                            LyraHoverHelp {
                                title: qsTr("AGC")
                                text: qsTr("Left-click: cycle Off → Fast → Med → Slow. Wheel: threshold ±1 dB (Auto stays on and moves its offset). Right-click: Auto, type the threshold, or have AGC remembered for each band and mode. Lower (more negative) = more weak-signal gain.")
                                hovered: agcLblHov.hovered || agcMa.containsMouse
                            }
                    }
                    Label { text: WdspEngine.agcMode.toUpperCase()
                            color: root.cAccent; font.family: "Consolas"; font.bold: true
                            anchors.verticalCenter: parent.verticalCenter
                            width: 38 }
                    Label { text: qsTr("thr"); color: root.cMuted; font.pixelSize: 9
                            anchors.verticalCenter: parent.verticalCenter }
                    Label { text: Math.round(WdspEngine.agcThreshDb) + qsTr(" dBFS")
                            color: root.cText; font.family: "Consolas"
                            anchors.verticalCenter: parent.verticalCenter }
                    Label { text: qsTr("gain"); color: root.cMuted; font.pixelSize: 9
                            anchors.verticalCenter: parent.verticalCenter }
                    Label { text: WdspEngine.agcMode === "off"
                                  ? "—" : Math.round(WdspEngine.agcGainDb) + qsTr(" dB")
                            color: "#50d0ff"; font.family: "Consolas"
                            anchors.verticalCenter: parent.verticalCenter
                            width: 48 }
                }
                MouseArea {
                    id: agcMa
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    cursorShape: Qt.PointingHandCursor
                    onClicked: (m) => {
                        if (m.button === Qt.RightButton) { agcThrPopup.open(); return }
                        var order = ["off", "fast", "med", "slow"]
                        var i = order.indexOf(WdspEngine.agcMode)
                        WdspEngine.setAgcMode(order[(i + 1) % order.length])
                    }
                }
                // Wheel over the whole cell nudges the AGC knee (same idiom as
                // the LNA slider's wheel).  Left-click still cycles mode.
                WheelHandler {
                    onWheel: (ev) => {
                        var d = ev.angleDelta.y > 0 ? 1 : -1
                        // Auto stays on: the wheel moves its offset.
                        if (WdspEngine.autoAgcThresh)
                            WdspEngine.setAutoAgcMarginDb(WdspEngine.autoAgcMarginDb + d)
                        else
                            WdspEngine.setAgcThreshDb(WdspEngine.agcThreshDb + d)
                    }
                }
                Popup {
                    id: agcThrPopup
                    popupType: (typeof Prefs !== "undefined" && Prefs.popupsInPanel) ? Popup.Item : Popup.Window
                    x: 0; y: parent.height + 2
                    padding: 8
                    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
                    background: Rectangle { color: "#0c141c"; radius: 6
                                            border.color: "#2a4a5a"; border.width: 1 }
                    Column {
                    spacing: 6
                    Row {
                        spacing: 8
                        Label { text: qsTr("AGC thr"); color: root.cMuted
                                anchors.verticalCenter: parent.verticalCenter }
                        LyraSpinBox {
                            from: -160; to: 2; stepSize: 1
                            value: Math.round(WdspEngine.agcThreshDb)
                            onValueModified: WdspEngine.setAgcThreshDb(value)
                        }
                        Label { text: qsTr("dBFS"); color: root.cMuted
                                anchors.verticalCenter: parent.verticalCenter }
                        Button {
                            id: autoAgcBtn
                            text: qsTr("Auto")
                            checkable: true
                            checked: WdspEngine.autoAgcThresh
                            onToggled: WdspEngine.setAutoAgcThresh(checked)
                            implicitHeight: 24; implicitWidth: 48
                            anchors.verticalCenter: parent.verticalCenter
                            background: Rectangle {
                                radius: 3
                                color: autoAgcBtn.checked ? "#3a2a14" : "#161e28"
                                border.color: autoAgcBtn.checked ? root.cOn : "#2a3a4a"
                                border.width: 1
                            }
                                contentItem: Text {
                                text: autoAgcBtn.text
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                color: autoAgcBtn.checked ? root.cOn : root.cText
                                font.pixelSize: 12
                            }
                        }
                        // Auto offset (dB): raises the knee above the floor.
                        // Higher offset = lower max-gain.  The AGC slider
                        // moves the same number.  Persists.
                        Label { text: qsTr("off"); color: root.cMuted
                                visible: WdspEngine.autoAgcThresh
                                anchors.verticalCenter: parent.verticalCenter }
                        LyraSpinBox {
                            visible: WdspEngine.autoAgcThresh
                            from: -30; to: 60; stepSize: 1
                            value: Math.round(WdspEngine.autoAgcMarginDb)
                            onValueModified: WdspEngine.setAutoAgcMarginDb(value)
                            anchors.verticalCenter: parent.verticalCenter
                        }
                        // Resulting AGC max-gain — the reference-comparable
                        // number (their auto lands ~55-57).
                        Label {
                            visible: WdspEngine.autoAgcThresh
                            text: qsTr("max ") + (isNaN(WdspEngine.agcMaxGainDb)
                                    ? "—" : Math.round(WdspEngine.agcMaxGainDb) + qsTr(" dB"))
                            color: root.cText; font.family: "Consolas"
                            anchors.verticalCenter: parent.verticalCenter
                        }
                    }
                    CheckBox {
                        id: agcMemChk
                        visible: AgcMemory !== null
                        text: qsTr("Remember for each band and mode")
                        checked: AgcMemory ? AgcMemory.enabled : false
                        onToggled: if (AgcMemory) AgcMemory.setEnabled(checked)
                        font.pixelSize: 11
                        contentItem: Text {
                            text: agcMemChk.text; color: root.cText
                            font: agcMemChk.font
                            leftPadding: agcMemChk.indicator.width + 6
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                    }
                }
            }

            // ── AGC gain slider — the most gain AGC may use (same scale as
            // TCI agc_gain).  In Auto the handle follows the noise; dragging
            // it moves Auto's offset and Auto stays on.
            LyraSlider {
                id: agcGainSlider
                readonly property bool hasGain: !isNaN(WdspEngine.agcMaxGainDb)
                helpTitle: qsTr("AGC gain")
                helpText: WdspEngine.autoAgcThresh
                    ? qsTr("Auto is on: the handle follows the band noise. Drag it left if there is too much hiss, right if weak signals are too quiet. Auto stays on and remembers it.")
                    : qsTr("The most gain AGC may use. Left = less hiss between signals, right = weak signals come up louder. For Auto, right-click the AGC box.")
                Layout.preferredWidth: 90
                enabled: hasGain && WdspEngine.agcMode !== "off"
                from: -20; to: 120; stepSize: 1
                value: hasGain ? Math.round(WdspEngine.agcMaxGainDb) : 0
                onMoved: WdspEngine.setAgcSliderDb(value)
                WheelHandler {
                    onWheel: (ev) => WdspEngine.setAgcSliderDb(
                        agcGainSlider.value + (ev.angleDelta.y > 0 ? 1 : -1))
                }
            }
            Label {
                text: agcGainSlider.hasGain && WdspEngine.agcMode !== "off"
                      ? Math.round(WdspEngine.agcMaxGainDb) + qsTr(" dB") : "—"
                color: WdspEngine.autoAgcThresh ? root.cOn : root.cText
                font.family: "Consolas"
                Layout.preferredWidth: 46
            }

            // Squelch threshold — appears only when SQ is engaged.  Lives
            // here rather than on row 3 with the other conditional sliders:
            // row 3 already carries LMS / NB / APF / BIN and they crowd each
            // other once several DSP blocks are on together.
            Item { width: 8; visible: WdspEngine.squelchEnabled }
            Label {
                text: qsTr("SQ:"); color: root.cText; font.pixelSize: 11
                visible: WdspEngine.squelchEnabled
                HoverHandler { id: sqLblHov }
                LyraHoverHelp {
                    title: qsTr("SQ")
                    text: sqSlider.helpText
                    hovered: sqLblHov.hovered
                }
            }
            LyraSlider {
                id: sqSlider
                helpTitle: qsTr("SQ")
                helpText: qsTr("Squelch threshold — higher = tighter. Typical 10–30. Routes to SSQL / FM-SQ / AM-SQ by mode.")
                visible: WdspEngine.squelchEnabled
                from: 0; to: 100; stepSize: 1
                value: Math.round(WdspEngine.squelchThreshold * 100)
                Layout.preferredWidth: 96
                onMoved: WdspEngine.setSquelchThreshold(value / 100.0)
                WheelHandler {
                    onWheel: (ev) => WdspEngine.setSquelchThreshold(Math.max(0, Math.min(100,
                        Math.round(WdspEngine.squelchThreshold * 100) + (ev.angleDelta.y > 0 ? 1 : -1))) / 100.0)
                }
            }
            Label { visible: WdspEngine.squelchEnabled
                    text: Math.round(WdspEngine.squelchThreshold * 100)
                    color: "#50d0ff"; font.family: "Consolas"; font.bold: true
                    Layout.preferredWidth: 26 }

            Item { Layout.fillWidth: true }

            // ── CW sidetone monitor (#105) — gateware HW sidetone level,
            // visible only in CW.  This is "how loud you hear your own CW
            // while keying."  Deliberately SEPARATE from the MON TX monitor
            // (host post-rack tap) — it drives the radio's hardware sidetone
            // (Stream.cwSidetoneLevel, 0-127), not the MON circuit.  Sits on
            // row 2's right edge, under the MON TX slider on row 1.
            RowLayout {
                spacing: 4
                visible: WdspEngine.mode === "CWL" || WdspEngine.mode === "CWU"
                Label {
                    text: qsTr("CW MON")
                    color: root.cMuted; font.pixelSize: 11
                    Layout.alignment: Qt.AlignVCenter
                    HoverHandler { id: cwMonLblHov }
                    LyraHoverHelp {
                        title: qsTr("CW MON")
                        text: qsTr("CW sidetone level (0–127) — how loud you hear your own CW while keying. Hardware sidetone; separate from MON TX.")
                        hovered: cwMonLblHov.hovered
                    }
                }
                LyraSlider {
                    id: cwMonSlider
                    helpTitle: qsTr("CW MON")
                    helpText: qsTr("CW sidetone level (0–127) — how loud you hear your own CW while keying. Hardware sidetone; separate from MON TX.")
                    Layout.preferredWidth: 80
                    from: 0; to: 127; stepSize: 1
                    value: Stream.cwSidetoneLevel
                    onMoved: Stream.cwSidetoneLevel = Math.round(value)
                    WheelHandler {
                        onWheel: (ev) => Stream.cwSidetoneLevel =
                            Math.max(0, Math.min(127, Stream.cwSidetoneLevel
                                     + (ev.angleDelta.y > 0 ? 2 : -2)))
                    }
                }
                Label {
                    text: Stream.cwSidetoneLevel
                    color: root.cText; font.family: "Consolas"
                    Layout.preferredWidth: 28
                }
            }
        }

        // ── Row 3 — NR character + reference ────────────────────────
        RowLayout {
            spacing: 6
            Layout.fillWidth: true

            Label {
                text: qsTr("NR Mode:"); color: root.cText; font.pixelSize: 11
                visible: !WdspEngine.nnrEnabled
                HoverHandler { id: nrModeLblHov }
                LyraHoverHelp {
                    title: qsTr("NR Mode")
                    text: nrModeSlider.helpText
                    hovered: nrModeLblHov.hovered
                }
            }
            LyraSlider {
                id: nrModeSlider
                helpTitle: qsTr("NR Mode")
                helpText: qsTr("NR mode 1–4 (WDSP EMNR): 1 Wiener+SPP · 2 Wiener · 3 MMSE-LSA (default) · 4 trained")
                visible: !WdspEngine.nnrEnabled
                from: 1; to: 4; stepSize: 1; snapMode: Slider.SnapAlways
                value: WdspEngine.nrMode
                Layout.preferredWidth: 96
                onMoved: WdspEngine.setNrMode(Math.round(value))
                WheelHandler {
                    onWheel: (ev) => WdspEngine.setNrMode(Math.max(1, Math.min(4,
                        WdspEngine.nrMode + (ev.angleDelta.y > 0 ? 1 : -1))))
                }
            }
            Label { visible: !WdspEngine.nnrEnabled
                    text: WdspEngine.nrMode; color: "#50d0ff"
                    font.family: "Consolas"; font.bold: true
                    Layout.preferredWidth: 16 }

            Label {
                text: qsTr("NNR Model:"); color: root.cText; font.pixelSize: 11
                visible: WdspEngine.nnrEnabled
                HoverHandler { id: nnrModelLblHov }
                LyraHoverHelp {
                    title: qsTr("NNR Model")
                    text: qsTr("WDSP NNR model: Standard = slot 0 (lighter CPU). Premium = slot 1 (heavier).")
                    hovered: nnrModelLblHov.hovered
                }
            }
            LyraComboBox {
                id: nnrModelCombo
                helpTitle: qsTr("NNR Model")
                helpText: qsTr("WDSP NNR model: Standard = slot 0 (lighter CPU). Premium = slot 1 (heavier).")
                visible: WdspEngine.nnrEnabled
                model: [qsTr("Standard"), qsTr("Premium")]
                currentIndex: WdspEngine.nnrModel
                onActivated: WdspEngine.setNnrModel(currentIndex)
                Layout.preferredWidth: 110
                font.pixelSize: 11
            }

            Label {
                text: qsTr("Mask:"); color: root.cText; font.pixelSize: 11
                visible: WdspEngine.nnrEnabled
                HoverHandler { id: maskLblHov }
                LyraHoverHelp {
                    title: qsTr("Mask")
                    text: nnrMaskSlider.helpText
                    hovered: maskLblHov.hovered
                }
            }
            LyraSlider {
                id: nnrMaskSlider
                helpTitle: qsTr("Mask")
                helpText: qsTr("NNR mask floor (dB): −10 least suppression, −50 most. Try −25 to −40.")
                visible: WdspEngine.nnrEnabled
                from: -10; to: -50; stepSize: 1; snapMode: Slider.SnapAlways
                value: WdspEngine.nnrMaskFloorDb
                Layout.preferredWidth: 96
                onMoved: WdspEngine.setNnrMaskFloorDb(value)
                WheelHandler {
                    onWheel: (ev) => WdspEngine.setNnrMaskFloorDb(Math.max(-50, Math.min(-10,
                        Math.round(WdspEngine.nnrMaskFloorDb)
                        + (ev.angleDelta.y > 0 ? -1 : 1))))
                }
            }
            Label { visible: WdspEngine.nnrEnabled
                    text: Math.round(WdspEngine.nnrMaskFloorDb)
                    color: "#50d0ff"; font.family: "Consolas"; font.bold: true
                    Layout.preferredWidth: 32 }

            Item { width: 8; visible: !WdspEngine.nnrEnabled }
            CheckBox {
                id: aepfCheck
                visible: !WdspEngine.nnrEnabled
                text: qsTr("AEPF")
                checked: WdspEngine.aepfEnabled
                onToggled: WdspEngine.setAepfEnabled(checked)
                font.pixelSize: 11
                // Explicit label: the default CheckBox contentItem's text
                // colour went invisible on the dark panel after a controls-
                // style change, so the "AEPF" name vanished (the indicator
                // tick still drew).  Render it in the panel text colour, offset
                // past the tick, so the label is back.
                contentItem: Text {
                    text: aepfCheck.text
                    color: root.cText
                    font: aepfCheck.font
                    verticalAlignment: Text.AlignVCenter
                    leftPadding: aepfCheck.indicator
                                 ? aepfCheck.indicator.width + 4 : 0
                }
                LyraHoverHelp {
                    title: qsTr("AEPF")
                    text: qsTr("Anti-musical-noise post-filter on EMNR. Sits next to NPE.")
                    hovered: aepfCheck.hovered
                }
            }

            Item { width: 6; visible: !WdspEngine.nnrEnabled }
            Label {
                text: qsTr("NPE:"); color: root.cText; font.pixelSize: 11
                visible: !WdspEngine.nnrEnabled
                HoverHandler { id: npeLblHov }
                LyraHoverHelp {
                    title: qsTr("NPE")
                    text: qsTr("EMNR noise-power estimator: OSMS or MCRA. AEPF (left) is the anti-musical-noise smoother.")
                    hovered: npeLblHov.hovered
                }
            }
            LyraComboBox {
                id: npeCombo
                helpTitle: qsTr("NPE")
                helpText: qsTr("EMNR noise-power estimator: OSMS or MCRA. AEPF (left) is the anti-musical-noise smoother.")
                visible: !WdspEngine.nnrEnabled
                model: ["OSMS", "MCRA"]
                currentIndex: WdspEngine.npeMethod
                onActivated: WdspEngine.setNpeMethod(currentIndex)
                Layout.preferredWidth: 86
                font.pixelSize: 11
            }

            // LMS strength — appears only when LMS is engaged (old-Lyra idiom).
            Item { width: 8; visible: WdspEngine.lmsEnabled }
            Label {
                text: qsTr("LMS:"); color: root.cText; font.pixelSize: 11
                visible: WdspEngine.lmsEnabled
                HoverHandler { id: lmsLblHov }
                LyraHoverHelp {
                    title: qsTr("LMS")
                    text: lmsSlider.helpText
                    hovered: lmsLblHov.hovered
                }
            }
            LyraSlider {
                id: lmsSlider
                helpTitle: qsTr("LMS")
                helpText: qsTr("LMS strength — more taps + harder prediction. 0 subtle · 50 WDSP default · 100 full.")
                visible: WdspEngine.lmsEnabled
                from: 0; to: 100; stepSize: 1
                value: Math.round(WdspEngine.lmsStrength * 100)
                Layout.preferredWidth: 104
                onMoved: WdspEngine.setLmsStrength(value / 100.0)
                WheelHandler {
                    onWheel: (ev) => WdspEngine.setLmsStrength(Math.max(0, Math.min(100,
                        Math.round(WdspEngine.lmsStrength * 100) + (ev.angleDelta.y > 0 ? 2 : -2))) / 100.0)
                }
            }
            Label { visible: WdspEngine.lmsEnabled
                    text: Math.round(WdspEngine.lmsStrength * 100) + "%"
                    color: "#50d0ff"; font.family: "Consolas"; font.bold: true
                    Layout.preferredWidth: 34 }

            // NB strength — appears only when NB is engaged.
            Item { width: 8; visible: WdspEngine.nbEnabled }
            Label {
                text: qsTr("NB:"); color: root.cText; font.pixelSize: 11
                visible: WdspEngine.nbEnabled
                HoverHandler { id: nbLblHov }
                LyraHoverHelp {
                    title: qsTr("NB")
                    text: nbSlider.helpText
                    hovered: nbLblHov.hovered
                }
            }
            LyraSlider {
                id: nbSlider
                helpTitle: qsTr("NB")
                helpText: qsTr("Noise-blanker strength — higher = more aggressive impulse blanking. Back off if it chews CW/SSB transients.")
                visible: WdspEngine.nbEnabled
                from: 0; to: 100; stepSize: 1
                value: Math.round(WdspEngine.nbStrength * 100)
                Layout.preferredWidth: 104
                onMoved: WdspEngine.setNbStrength(value / 100.0)
                WheelHandler {
                    onWheel: (ev) => WdspEngine.setNbStrength(Math.max(0, Math.min(100,
                        Math.round(WdspEngine.nbStrength * 100) + (ev.angleDelta.y > 0 ? 2 : -2))) / 100.0)
                }
            }
            Label { visible: WdspEngine.nbEnabled
                    text: Math.round(WdspEngine.nbStrength * 100) + "%"
                    color: "#50d0ff"; font.family: "Consolas"; font.bold: true
                    Layout.preferredWidth: 34 }

            // APF gain — appears only when APF is on; stepped in 3 dB
            // increments so it's a quick few-choice pick (3…18 dB).
            Item { width: 8; visible: WdspEngine.apfEnabled }
            Label {
                text: qsTr("APF:"); color: root.cText; font.pixelSize: 11
                visible: WdspEngine.apfEnabled
                HoverHandler { id: apfLblHov }
                LyraHoverHelp {
                    title: qsTr("APF")
                    text: apfSlider.helpText
                    hovered: apfLblHov.hovered
                }
            }
            LyraSlider {
                id: apfSlider
                helpTitle: qsTr("APF")
                helpText: qsTr("APF peak gain — how hard the CW peak lifts the tone (3–18 dB).")
                visible: WdspEngine.apfEnabled
                from: 3; to: 18; stepSize: 3; snapMode: Slider.SnapAlways
                value: WdspEngine.apfGainDb
                Layout.preferredWidth: 96
                onMoved: WdspEngine.setApfGainDb(value)
                WheelHandler {
                    onWheel: (ev) => WdspEngine.setApfGainDb(Math.max(3, Math.min(18,
                        WdspEngine.apfGainDb + (ev.angleDelta.y > 0 ? 3 : -3))))
                }
            }
            Label { visible: WdspEngine.apfEnabled
                    text: Math.round(WdspEngine.apfGainDb) + qsTr(" dB")
                    color: "#50d0ff"; font.family: "Consolas"; font.bold: true
                    Layout.preferredWidth: 40 }

            // BIN depth — appears only when BIN is on (0 = mono … 100 = full).
            Item { width: 8; visible: WdspEngine.binEnabled }
            Label {
                text: qsTr("BIN:"); color: root.cText; font.pixelSize: 11
                visible: WdspEngine.binEnabled
                HoverHandler { id: binLblHov }
                LyraHoverHelp {
                    title: qsTr("BIN")
                    text: binSlider.helpText
                    hovered: binLblHov.hovered
                }
            }
            LyraSlider {
                id: binSlider
                helpTitle: qsTr("BIN")
                helpText: qsTr("Binaural depth — soundstage width on headphones (0 = mono, 100 = full Hilbert pair).")
                visible: WdspEngine.binEnabled
                from: 0; to: 100; stepSize: 5
                value: Math.round(WdspEngine.binDepth * 100)
                Layout.preferredWidth: 96
                onMoved: WdspEngine.setBinDepth(value / 100.0)
                WheelHandler {
                    onWheel: (ev) => WdspEngine.setBinDepth(Math.max(0, Math.min(100,
                        Math.round(WdspEngine.binDepth * 100) + (ev.angleDelta.y > 0 ? 5 : -5))) / 100.0)
                }
            }
            Label { visible: WdspEngine.binEnabled
                    text: Math.round(WdspEngine.binDepth * 100) + "%"
                    color: "#50d0ff"; font.family: "Consolas"; font.bold: true
                    Layout.preferredWidth: 34 }

            Item { width: 10 }
            Rectangle { Layout.preferredWidth: 1; Layout.preferredHeight: 20
                        color: "#2a3a4a" }
            Item { width: 4 }

            // ── Captured noise profile — Lyra's IQ-domain spectral NR ──
            // 📷 Cap averages the band's noise spectrum (do it on a quiet
            // frequency); NR-C applies it (Wiener subtraction, pre-WDSP);
            // profiles are named + saved, tagged with rate + FFT size.
            Button {
                id: capBtn
                implicitHeight: 24; implicitWidth: 72; font.pixelSize: 12
                text: WdspEngine.noiseCapturing
                      ? (Math.round(WdspEngine.noiseCaptureProgress * 100) + "%")
                      : qsTr("📷 Cap")
                onClicked: WdspEngine.noiseCapturing
                           ? WdspEngine.cancelNoiseCapture()
                           : WdspEngine.startNoiseCaptureDefault()
                background: Rectangle {
                    radius: 3
                    color: WdspEngine.noiseCapturing ? "#3a2a14" : "#161e28"
                    border.color: WdspEngine.noiseCapturing ? "#ff9a3c" : "#2a3a4a"
                }
                contentItem: Text {
                    text: capBtn.text
                    color: WdspEngine.noiseCapturing ? "#ff9a3c" : "#cdd9e5"
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    font: capBtn.font
                    elide: Text.ElideRight
                    clip: true
                }
                LyraHoverHelp {
                    title: qsTr("Cap")
                    text: qsTr("Capture band noise on a quiet frequency. Click again to cancel.")
                    hovered: capBtn.hovered
                }
            }

            LyraComboBox {
                id: durCombo
                implicitHeight: 24; Layout.preferredWidth: 58; font.pixelSize: 11
                model: ["3 s", "5 s", "10 s"]
                property var secs: [3.0, 5.0, 10.0]
                currentIndex: secs.indexOf(WdspEngine.noiseCaptureSeconds)
                onActivated: (i) => {
                    if (!root.nrcCombosLive)
                        return
                    WdspEngine.setNoiseCaptureSeconds(secs[i])
                }
            }

            LyraComboBox {
                id: fftCombo
                implicitHeight: 24; Layout.preferredWidth: 74; font.pixelSize: 11
                model: ["2048", "4096", "8192"]
                property var sizes: [2048, 4096, 8192]
                currentIndex: sizes.indexOf(WdspEngine.noiseFftSize)
                onActivated: (i) => {
                    if (!root.nrcCombosLive)
                        return
                    if (i < 0 || i >= sizes.length)
                        return
                    if (sizes[i] === WdspEngine.noiseFftSize)
                        return
                    // Bind-time ComboBox fires can land after restore; never
                    // wipe a just-loaded profile unless the operator picked
                    // a different FFT size.
                    WdspEngine.setNoiseFftSize(sizes[i])
                }
            }

            DspToggle {
                text: qsTr("NR-C")
                implicitWidth: 48
                // Not checkable: onToggled at dock load wrote OFF into
                // QSettings after autoload had already turned NR-C on.
                checkable: false
                checked: WdspEngine.noiseApplyEnabled
                onClicked: WdspEngine.setNoiseApply(!WdspEngine.noiseApplyEnabled)
                note: qsTr("Apply the captured noise profile to RX audio (IQ-domain "
                    + "spectral subtraction, before WDSP). The panadapter stays uncleaned "
                    + "so strong stations keep a sharp shape. Capture or load a profile first.")
            }

            // Tune button — Strength / Floor / Smoothing (visible when applying).
            Button {
                id: tuneBtn
                implicitWidth: 32; implicitHeight: 24
                visible: WdspEngine.noiseApplyEnabled
                onClicked: tunePop.open()
                background: Rectangle {
                    radius: 3
                    color: tunePop.opened ? "#16242e" : "#161e28"
                    border.color: root.cAccent
                }
                contentItem: Text {
                    text: "⚙"          // ⚙
                    color: root.cAccent
                    font.pixelSize: 15; font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                Popup {
                    id: tunePop
                    // Own top-level window so it isn't clipped to the panel's
                    // QQuickWidget rect (Qt 6.8+; the panel is a short dock).
                    popupType: (typeof Prefs !== "undefined" && Prefs.popupsInPanel) ? Popup.Item : Popup.Window
                    y: -implicitHeight - 6           // pop ABOVE (panel sits low)
                    x: tuneBtn.width - width         // right-align to the button
                    width: 300; padding: 12
                    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
                    background: Rectangle { color: "#0c141c"; radius: 6
                                            border.color: root.cAccent }
                    contentItem: ColumnLayout {
                        spacing: 8
                        RowLayout {
                            Layout.fillWidth: true
                            Label { text: qsTr("Captured-profile NR"); color: root.cAccent
                                    font.bold: true; font.pixelSize: 12; Layout.fillWidth: true }
                            Button {
                                implicitWidth: 22; implicitHeight: 20
                                onClicked: tunePop.close()
                                background: Rectangle { radius: 3; color: "transparent"
                                                        border.color: "#2a4a5a" }
                                contentItem: Text { text: "✕"; color: root.cMuted
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter }
                            }
                        }
                        RowLayout { spacing: 8; Layout.fillWidth: true
                            Label { text: qsTr("Strength"); color: root.cText
                                    font.pixelSize: 11; Layout.preferredWidth: 68 }
                            LyraSlider { Layout.fillWidth: true
                                from: 1.0; to: 5.0; stepSize: 0.1
                                value: WdspEngine.noiseStrength
                                onMoved: WdspEngine.setNoiseStrength(value) }
                            Label { text: WdspEngine.noiseStrength.toFixed(1) + "×"
                                    color: "#50d0ff"; font.family: "Consolas"
                                    Layout.preferredWidth: 38 }
                        }
                        RowLayout { spacing: 8; Layout.fillWidth: true
                            Label { text: qsTr("Floor"); color: root.cText
                                    font.pixelSize: 11; Layout.preferredWidth: 68
                                    HoverHandler { id: floorLblHov }
                                    LyraHoverHelp {
                                        title: qsTr("Floor")
                                        text: qsTr("Deepest any bin may drop, before AGC. More negative = more audible hiss cut. Default −24 dB.")
                                        hovered: floorLblHov.hovered
                                    }
                            }
                            LyraSlider { Layout.fillWidth: true
                                helpTitle: qsTr("Floor")
                                helpText: qsTr("Deepest any bin may drop, before AGC. More negative = more audible hiss cut. Default −24 dB.")
                                from: -30; to: -3; stepSize: 1
                                value: WdspEngine.noiseFloorDb
                                onMoved: WdspEngine.setNoiseFloorDb(value) }
                            Label { text: Math.round(WdspEngine.noiseFloorDb) + qsTr(" dB")
                                    color: "#50d0ff"; font.family: "Consolas"
                                    Layout.preferredWidth: 44 }
                        }
                        RowLayout { spacing: 8; Layout.fillWidth: true
                            Label { text: qsTr("Smoothing"); color: root.cText
                                    font.pixelSize: 11; Layout.preferredWidth: 68 }
                            LyraSlider { Layout.fillWidth: true
                                from: 0; to: 95; stepSize: 5
                                value: Math.round(WdspEngine.noiseSmoothing * 100)
                                onMoved: WdspEngine.setNoiseSmoothing(value / 100.0) }
                            Label { text: Math.round(WdspEngine.noiseSmoothing * 100) + "%"
                                    color: "#50d0ff"; font.family: "Consolas"
                                    Layout.preferredWidth: 38 }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: qsTr("Deeper Floor + higher Strength = more cut "
                                + "(watch for 'twinkle'); raise Smoothing to tame it.")
                            color: root.cText; font.pixelSize: 10; wrapMode: Text.WordWrap
                        }
                    }
                }
            }

            LyraComboBox {
                id: profCombo
                implicitHeight: 24; Layout.preferredWidth: 150; font.pixelSize: 11
                model: WdspEngine.noiseProfiles
                displayText: count > 0 ? currentText : qsTr("(no profiles)")
                onActivated: (i) => {
                    if (!root.nrcCombosLive)
                        return
                    var n = textAt(i)
                    if (n === WdspEngine.noiseActiveProfile)
                        return
                    WdspEngine.loadProfileOrWarn(n)
                    currentIndex = WdspEngine.noiseProfiles
                                   .indexOf(WdspEngine.noiseActiveProfile)
                }
                Component.onCompleted: currentIndex =
                    WdspEngine.noiseProfiles.indexOf(WdspEngine.noiseActiveProfile)
                Connections {
                    target: WdspEngine
                    function onNoiseProfilesChanged() {
                        profCombo.currentIndex = WdspEngine.noiseProfiles
                            .indexOf(WdspEngine.noiseActiveProfile)
                    }
                    function onNoiseSettingsChanged() {
                        profCombo.currentIndex = WdspEngine.noiseProfiles
                            .indexOf(WdspEngine.noiseActiveProfile)
                    }
                }
            }

            Button {
                text: qsTr("Save"); implicitHeight: 24; implicitWidth: 50
                font.pixelSize: 11
                enabled: WdspEngine.noiseProfileValid
                opacity: enabled ? 1.0 : 0.45
                onClicked: WdspEngine.promptSaveProfile()
            }
            Button {
                text: qsTr("Del"); implicitHeight: 24; implicitWidth: 44
                font.pixelSize: 11
                enabled: WdspEngine.noiseActiveProfile.length > 0
                opacity: enabled ? 1.0 : 0.45
                onClicked: if (WdspEngine.noiseActiveProfile.length > 0)
                               WdspEngine.deleteNoiseProfile(WdspEngine.noiseActiveProfile)
            }

            Item { Layout.fillWidth: true }
        }
    }

    // Save-name prompt + rate-mismatch warning are NATIVE dialogs
    // (WdspEngine.promptSaveProfile / loadProfileOrWarn) — QML Popups are
    // clipped to this panel's QQuickWidget, so they can't be used here.
}
