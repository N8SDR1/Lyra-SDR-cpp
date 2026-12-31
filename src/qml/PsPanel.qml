// Lyra — PureSignal dock (P5).
// ON / 2-tone / live GetPSInfo / Reset. Dock ON is the daily
// switch (first ON records coupler attestation). Dummy load first.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    implicitHeight: 44
    implicitWidth: 900
    color: "#101820"
    border.color: "#2a4a5a"

    readonly property int lyraMinWidth:  body.implicitWidth + 24
    readonly property int lyraMinHeight: body.implicitHeight + 16

    readonly property color cText:    "#cdd9e5"
    readonly property color cMuted:   "#8a9aac"
    readonly property color cOn:      "#ff9a3c"
    readonly property color cMox:     "#d11515"
    readonly property color cMoxEdge: "#ff8080"
    readonly property color cFbOk:    "#3ecf6a"
    readonly property color cFbHot:   "#e23d3d"
    readonly property color cFbLow:   "#2ec4d4"

    // Mode combo (focused RX). TXA can still be USB while this reads DIGU.
    readonly property bool digitalMode: {
        var rx2 = Stream.subEnabled && Stream.focusedRx === 2
        var m = String(rx2 ? Prefs.modeRx2 : Prefs.mode).toUpperCase()
        return m === "DIGU" || m === "DIGL" || m === "DRM"
            || m === "CWL" || m === "CWU" || m === "FM"
    }
    readonly property bool txNow: DeskLink.deskSide ? DeskLink.moxLit : Stream.moxActive
    readonly property bool liveOn: Stream.psLiveArmed && !root.digitalMode
    readonly property bool digitalLock: Stream.psDigitalLockout || root.digitalMode

    function fbZoneColor() {
        if (!(root.txNow && root.liveOn))
            return root.cMuted
        var fb = Number(Stream.psFeedbackLevel)
        if (fb > 181)
            return root.cFbHot
        if (fb >= 129)
            return root.cFbOk
        return root.cFbLow
    }

    RowLayout {
        id: body
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.topMargin: 8
        anchors.bottomMargin: 8
        anchors.rightMargin: 18
        spacing: 10

        Label {
            text: qsTr("PS")
            color: root.cOn
            font.bold: true
            font.pixelSize: 13
            HoverHandler { id: psLblHov }
            // Help on the name — ON / 2-tone / Voice / Reset bubbles
            // cover the next lamp (same GitHub #24 pattern as TUN/MOX).
            ToolTip.visible: psLblHov.hovered && Prefs.tooltipsEnabled
            ToolTip.delay: 600
            ToolTip.text: root.digitalLock
                ? qsTr("PureSignal stays off in DIGU / DIGL / DRM / CWL / CWU / FM. ON comes back when you leave those modes. Dummy load first.")
                : qsTr("ON arms PureSignal (first ON records the coupler). 2-tone and Voice key a dummy-load test. Reset restarts cal without changing ATT. Hover ATT / FB for the live numbers.")
        }

        Button {
            id: onBtn
            focusPolicy: Qt.NoFocus
            implicitWidth: 56
            implicitHeight: 26
            text: root.liveOn ? qsTr("ON") : qsTr("OFF")
            font.bold: true
            font.pixelSize: 12
            enabled: !root.digitalLock
            onClicked: {
                if (DeskLink.deskSide)
                    DeskLink.requestRemotePsArm(!root.liveOn)
                else
                    Stream.setPsArmed(!Stream.psArmed)
            }
            background: Rectangle {
                radius: 4
                color: root.liveOn ? "#30200c" : "#161e28"
                border.color: root.liveOn ? root.cOn : "#2a3a4a"
                border.width: 2
            }
            contentItem: Text {
                text: onBtn.text
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                color: root.liveOn ? root.cOn : root.cText
                font: onBtn.font
            }
        }

        Button {
            id: twoToneBtn
            focusPolicy: Qt.NoFocus
            implicitWidth: 72
            implicitHeight: 26
            text: qsTr("2-tone")
            font.bold: true
            font.pixelSize: 12
            enabled: DeskLink.deskSide
                     ? (root.liveOn && !(DeskLink.tuneLit && !DeskLink.twoToneLit))
                     : (root.liveOn
                        && (!Stream.tuneEnabled || Stream.twoToneEnabled))
            onClicked: {
                if (DeskLink.deskSide) {
                    DeskLink.requestRemoteTwoTone(!DeskLink.twoToneLit)
                } else if (!Stream.twoToneEnabled) {
                    Stream.setTwoToneEnabled(true)
                    Stream.requestMox(true)
                } else {
                    Stream.requestMox(false)
                    Stream.setTwoToneEnabled(false)
                }
            }
            background: Rectangle {
                radius: 4
                color: (DeskLink.deskSide ? DeskLink.twoToneLit : Stream.twoToneEnabled) ? "#302044" : "#161e28"
                border.color: (DeskLink.deskSide ? DeskLink.twoToneLit : Stream.twoToneEnabled) ? "#d68cff" : "#2a3a4a"
                border.width: 2
            }
            contentItem: Text {
                text: twoToneBtn.text
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                color: (DeskLink.deskSide ? DeskLink.twoToneLit : Stream.twoToneEnabled) ? "#d68cff" : root.cText
                font: twoToneBtn.font
            }
        }

        Button {
            id: noiseBtn
            focusPolicy: Qt.NoFocus
            implicitWidth: 72
            implicitHeight: 26
            text: qsTr("Voice")
            font.bold: true
            font.pixelSize: 12
            enabled: !DeskLink.deskSide && root.liveOn
                     && (!Stream.tuneEnabled || Stream.noiseEnabled)
            onClicked: {
                if (!Stream.noiseEnabled) {
                    Stream.setNoiseEnabled(true)
                    Stream.requestMox(true)
                } else {
                    Stream.requestMox(false)
                    Stream.setNoiseEnabled(false)
                }
            }
            background: Rectangle {
                radius: 4
                color: Stream.noiseEnabled ? "#103038" : "#161e28"
                border.color: Stream.noiseEnabled ? "#2ec4d4" : "#2a3a4a"
                border.width: 2
            }
            contentItem: Text {
                text: noiseBtn.text
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                color: Stream.noiseEnabled ? "#2ec4d4" : root.cText
                font: noiseBtn.font
            }
        }

        LyraSpinBox {
            id: noiseDb
            from: -12
            to: 3
            stepSize: 1
            editable: true
            value: Stream.psNoiseLevelDb
            implicitWidth: 72
            enabled: !DeskLink.deskSide && root.liveOn
            onValueModified: Stream.psNoiseLevelDb = value
        }

        Rectangle {
            id: attChip
            implicitHeight: 26
            implicitWidth: attTxt.implicitWidth + 16
            radius: 4
            color: root.txNow && root.liveOn ? "#30200c" : "transparent"
            border.color: root.txNow && root.liveOn ? root.cOn : "#2a3a4a"
            border.width: root.txNow && root.liveOn ? 2 : 1
            HoverHandler { id: attHover }
            Label {
                id: attTxt
                anchors.centerIn: parent
                text: qsTr("ATT %1 dB").arg(Number(Stream.psAutoAttDb))
                color: root.txNow && root.liveOn ? root.cOn : root.cMuted
                font.bold: root.txNow && root.liveOn
                font.pixelSize: 12
            }
            ToolTip.text: qsTr("PS auto-att, remembered per TX band. In voice it steps only after a calibration, from the engine's FB (window 128–181), so it does not chase the FB chip while you talk. During 2-tone it follows the live FB. 0 dB is normal when FB is already in-band. Brick/Hermes: ADC0 0…31 dB. HL2: TX step-att −28…+31 dB.")
            ToolTip.delay: 800
            ToolTip.visible: attHover.hovered && Prefs.tooltipsEnabled
        }

        Rectangle {
            id: fbChip
            implicitHeight: 26
            implicitWidth: fbTxt.implicitWidth + 16
            radius: 4
            color: "transparent"
            border.color: root.fbZoneColor()
            border.width: root.txNow && root.liveOn ? 2 : 1
            HoverHandler { id: fbHover }
            Label {
                id: fbTxt
                anchors.centerIn: parent
                text: qsTr("FB %1").arg(Stream.psFeedbackLevel)
                color: root.fbZoneColor()
                font.bold: root.txNow && root.liveOn
                font.pixelSize: 12
            }
            ToolTip.text: qsTr("Coupler FB. Teal below 129 (low), green 129–181, red above 181 (hot).")
            ToolTip.delay: 800
            ToolTip.visible: fbHover.hovered && Prefs.tooltipsEnabled
        }

        Rectangle {
            id: overChip
            visible: Stream.psOverdriven
            implicitHeight: 26
            implicitWidth: overTxt.implicitWidth + 16
            radius: 4
            color: "#3a1210"
            border.color: "#ff5a3c"
            border.width: 2
            HoverHandler { id: overHover }
            Label {
                id: overTxt
                anchors.centerIn: parent
                text: qsTr("OVER-DRIVE")
                color: "#ff8a6c"
                font.bold: true
                font.pixelSize: 12
            }
            ToolTip.text: qsTr("PureSignal stopped correcting because the amplifier is over-driven: the corrected signal can no longer reach the top of the drive range. Reduce drive. Turn this warning off in Settings → Hardware → Transmit.")
            ToolTip.delay: 300
            ToolTip.visible: overHover.hovered && Prefs.tooltipsEnabled
        }

        Rectangle {
            id: psNoteChip
            readonly property bool stopped: Stream.psStoppedOverdrive
            visible: stopped || Stream.psLevelLow
            implicitHeight: 26
            implicitWidth: psNoteTxt.implicitWidth + 16
            radius: 4
            color: stopped ? "#3a1210" : "#33280c"
            border.color: stopped ? "#ff5a3c" : "#ffb347"
            border.width: 2
            HoverHandler { id: psNoteHover }
            Label {
                id: psNoteTxt
                anchors.centerIn: parent
                text: psNoteChip.stopped ? qsTr("PS OFF: OVER-DRIVE") : qsTr("RAISE LEVEL")
                color: psNoteChip.stopped ? "#ff8a6c" : "#ffcf80"
                font.bold: true
                font.pixelSize: 12
            }
            ToolTip.text: psNoteChip.stopped
                ? qsTr("PureSignal switched itself off: the amplifier was over-driven on three calibrations in a row. Reduce drive, then turn PureSignal on again.")
                : qsTr("PureSignal cannot recalibrate because your audio does not quite reach the top of the drive range. Talk up a little, or raise the level.")
            ToolTip.delay: 300
            ToolTip.visible: psNoteHover.hovered && Prefs.tooltipsEnabled
        }

        Button {
            id: resetBtn
            focusPolicy: Qt.NoFocus
            implicitWidth: 64
            implicitHeight: 26
            text: qsTr("Reset")
            font.pixelSize: 12
            enabled: root.liveOn
            onClicked: {
                if (DeskLink.deskSide)
                    DeskLink.requestRemotePsReset()
                else
                    Stream.resetPureSignal()
            }
            background: Rectangle {
                radius: 4
                color: "#161e28"
                border.color: "#2a3a4a"
                border.width: 2
            }
            contentItem: Text {
                text: resetBtn.text
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignVCenter
                color: root.cText
                font: resetBtn.font
            }
        }
    }
}
