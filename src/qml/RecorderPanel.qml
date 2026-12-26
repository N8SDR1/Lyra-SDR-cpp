// Lyra — Session Recorder panel (#201, RECORDER_DESIGN.md).
//
// Opt-in dockable tool window (View → Recorder; NOT in the default shipped
// layout).  Compact operate surface: a small Record/Stop button + live
// elapsed timer, a snapshot on/off toggle with its rate, and a Settings
// shortcut.  The heavy config (path, split, storage cap) and the Sessions
// list live on Settings → Recording.  The always-visible "● REC" status-bar
// chip (MainWindow) is the independent "don't forget it's running" light.
//
// Bindings: Recorder (recording / elapsedMs / snapshotsOn / snapshotsPerMin /
// toggle() / requestSettings()) — exposed as a context property by
// MainWindow::makeQuick.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    implicitWidth: 300
    implicitHeight: 196
    color: "#0d141b"
    border.color: "#2a4a5a"

    readonly property color cAccent: "#00e5ff"
    readonly property color cText:   "#cdd9e5"
    readonly property color cMuted:  "#8a9aac"
    readonly property color cRed:    "#e67878"

    readonly property bool recording: Recorder ? Recorder.recording : false
    readonly property real peakDb: Recorder ? Recorder.peakDb : -90
    readonly property bool clipping: Recorder ? Recorder.clipping : false
    // Meter scale: -48 dBFS .. 0 dBFS.
    function meterFrac(db) { return Math.max(0, Math.min(1, (db + 48) / 48)) }

    function hhmmss(ms) {
        var s = Math.floor((ms || 0) / 1000)
        var h = Math.floor(s / 3600)
        var m = Math.floor((s % 3600) / 60)
        var ss = s % 60
        function p(n) { return (n < 10 ? "0" : "") + n }
        return p(h) + ":" + p(m) + ":" + p(ss)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 10
        spacing: 8

        // ── Title + status dot + Settings shortcut ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Text { text: "Session recorder"; color: root.cText
                   font.pixelSize: 14; font.bold: true }
            Item { Layout.fillWidth: true }
            Rectangle {
                width: 10; height: 10; radius: 5
                color: root.recording ? root.cRed : "#33414d"
                SequentialAnimation on opacity {
                    running: root.recording; loops: Animation.Infinite
                    NumberAnimation { from: 1.0; to: 0.25; duration: 700 }
                    NumberAnimation { from: 0.25; to: 1.0; duration: 700 }
                }
            }
            ToolButton {
                text: "⚙"
                font.pixelSize: 15
                implicitWidth: 26; implicitHeight: 26
                ToolTip.visible: hovered
                ToolTip.text: "Recording settings — folder, limits, sessions"
                onClicked: if (Recorder) Recorder.requestSettings()
            }
        }

        // ── Small Record/Stop button + live timer ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 10
            Button {
                id: recBtn
                implicitHeight: 28
                padding: 6
                text: root.recording ? "■ Stop" : "● Rec"
                enabled: Recorder !== null
                onClicked: if (Recorder) Recorder.toggle()
                contentItem: Text {
                    text: recBtn.text; color: "#04121a"
                    font.pixelSize: 13; font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    implicitWidth: 66
                    radius: 6
                    color: root.recording ? root.cRed : root.cAccent
                    opacity: recBtn.down ? 0.8 : 1.0
                }
            }
            Text {
                text: root.hhmmss(Recorder ? Recorder.elapsedMs : 0)
                color: root.recording ? root.cRed : root.cMuted
                font.pixelSize: 22; font.bold: true
                font.family: "Consolas, Menlo, monospace"
            }
            Item { Layout.fillWidth: true }
            Button {
                id: playBtn
                implicitHeight: 28
                padding: 6
                text: "▶ Play…"
                enabled: Recorder !== null
                onClicked: if (Recorder) Recorder.requestPlayer()
                ToolTip.visible: hovered
                ToolTip.text: "Play a recording on a PC sound device"
                contentItem: Text {
                    text: playBtn.text; color: root.cText
                    font.pixelSize: 13
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                }
                background: Rectangle {
                    implicitWidth: 66
                    radius: 6
                    color: "#18232d"
                    border.color: "#2a4a5a"
                    opacity: playBtn.down ? 0.7 : 1.0
                }
            }
        }

        // ── Recorded level: peak bar + CLIP light ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Text { text: "Level"; color: root.cMuted; font.pixelSize: 12
                   Layout.preferredWidth: 34 }
            Rectangle {
                id: meterBg
                Layout.fillWidth: true
                implicitHeight: 12
                radius: 3
                color: "#18232d"
                border.color: "#2a3a46"
                Rectangle {
                    x: 1; y: 1
                    height: parent.height - 2
                    width: Math.max(0, (parent.width - 2) * root.meterFrac(root.peakDb))
                    radius: 2
                    color: root.peakDb > -1 ? root.cRed
                         : root.peakDb > -6 ? "#e6c060" : "#5fd08a"
                }
                // -6 dBFS tick
                Rectangle {
                    x: 1 + (parent.width - 2) * root.meterFrac(-6)
                    y: 1; width: 1; height: parent.height - 2
                    color: "#4a5a66"
                }
            }
            Text {
                text: root.recording && root.peakDb > -89
                      ? root.peakDb.toFixed(0) + " dB" : "--"
                color: root.cMuted; font.pixelSize: 11
                font.family: "Consolas, Menlo, monospace"
                Layout.preferredWidth: 42
                horizontalAlignment: Text.AlignRight
            }
            Rectangle {
                implicitWidth: 34; implicitHeight: 16; radius: 3
                color: root.clipping ? root.cRed : "#2a1c1c"
                border.color: root.clipping ? root.cRed : "#4a2e2e"
                Text { anchors.centerIn: parent; text: "CLIP"
                       color: root.clipping ? "#04121a" : "#6a4a4a"
                       font.pixelSize: 10; font.bold: true }
                ToolTip.visible: clipMouse.containsMouse
                ToolTip.text: "Lights when the recording reaches full scale. "
                              + "Lower Gain if it comes on."
                MouseArea { id: clipMouse; anchors.fill: parent; hoverEnabled: true }
            }
        }

        // ── Record gain (dB, 0.5 dB steps; SpinBox counts half-dB) ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            Text { text: "Gain"; color: root.cMuted; font.pixelSize: 12
                   Layout.preferredWidth: 34 }
            SpinBox {
                id: gainSpin
                from: -48; to: 24          // -24 .. +12 dB
                stepSize: 1
                value: Recorder ? Math.round(Recorder.recordTrimDb * 2) : -6
                editable: true
                implicitWidth: 104
                implicitHeight: 26
                font.pixelSize: 12
                textFromValue: function(v, locale) {
                    return (v / 2).toFixed(1) + " dB"
                }
                valueFromText: function(text, locale) {
                    return Math.round(parseFloat(text) * 2)
                }
                onValueModified: if (Recorder) Recorder.recordTrimDb = value / 2
                ToolTip.visible: hovered
                ToolTip.text: "Recording level.  AF gain and Volume are not "
                              + "in the recording, so this sets it on its own."
            }
            Item { Layout.fillWidth: true }
            CheckBox {
                id: txChk
                text: "My TX audio"
                checked: Recorder ? Recorder.recordTxOn : false
                onToggled: if (Recorder) Recorder.recordTxOn = checked
                ToolTip.visible: hovered
                ToolTip.text: "Also record your own overs, in line with the "
                              + "receive audio.  Your signal is not changed."
                contentItem: Text {
                    text: txChk.text; color: root.cText; font.pixelSize: 12
                    leftPadding: txChk.indicator.width + 6
                    verticalAlignment: Text.AlignVCenter
                }
            }
        }

        // ── Snapshots: on/off + rate ──
        RowLayout {
            Layout.fillWidth: true
            spacing: 6
            CheckBox {
                id: snapChk
                text: "Snapshots"
                checked: Recorder ? Recorder.snapshotsOn : true
                onToggled: if (Recorder) Recorder.snapshotsOn = checked
                contentItem: Text {
                    text: snapChk.text; color: root.cText; font.pixelSize: 12
                    leftPadding: snapChk.indicator.width + 6
                    verticalAlignment: Text.AlignVCenter
                }
            }
            Item { Layout.fillWidth: true }
            SpinBox {
                id: rateSpin
                from: 1; to: 120
                value: Recorder ? Recorder.snapshotsPerMin : 5
                enabled: snapChk.checked
                implicitWidth: 66
                implicitHeight: 26
                font.pixelSize: 12
                onValueModified: if (Recorder) Recorder.snapshotsPerMin = value
            }
            Text { text: "/ min"; color: root.cMuted; font.pixelSize: 12 }
        }

        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: "Records RX audio + snapshots to a session folder. ⚙ for path, "
                  + "auto-split, storage cap and the sessions list."
            color: root.cMuted; font.pixelSize: 11
        }

        Item { Layout.fillHeight: true }
    }
}
