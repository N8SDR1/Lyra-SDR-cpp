// Small button that opens a titled list and reports the row picked.
// Used by the Audio panel for the receive output and the TX monitor output.
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Button {
    id: root
    property string heading: ""
    property string helpText: ""
    property var    choices: []        // list of names
    property int    current: 0
    property bool   highlight: false   // set to something other than default
    signal opening()                   // refresh `choices` here
    signal picked(int index)

    implicitWidth: 46; implicitHeight: 24
    onClicked: { root.opening(); popup.open() }
    background: Rectangle {
        radius: 3; color: "#161e28"
        border.color: root.highlight ? "#ff9a3c" : "#2a3a4a"
    }
    contentItem: Text {
        text: root.text
        color: root.highlight ? "#ff9a3c" : "#cdd9e5"
        font.pixelSize: 12
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
        clip: true
    }
    LyraHoverHelp {
        title: root.heading
        text: root.helpText
        hovered: root.hovered
    }
    Popup {
        id: popup
        // Its own top-level window, so the list is not clipped to the panel.
        popupType: (typeof Prefs !== "undefined" && Prefs.popupsInPanel) ? Popup.Item : Popup.Window
        x: root.width - width
        y: root.height + 2
        width: 248
        padding: 1
        focus: true
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
        background: Rectangle { color: "#0d141b"; border.color: "#00e5ff"; radius: 4 }
        contentItem: ColumnLayout {
            spacing: 0
            Label {
                Layout.fillWidth: true
                text: root.heading
                color: "#00e5ff"; font.bold: true; font.pixelSize: 11
                leftPadding: 8; topPadding: 5; bottomPadding: 5
                background: Rectangle { color: "#11202b" }
            }
            ListView {
                id: rows
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(count * 26, 8 * 26)
                clip: true
                model: root.choices
                ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }
                delegate: ItemDelegate {
                    id: row
                    required property int index
                    required property string modelData
                    readonly property bool on: index === root.current
                    width: rows.width
                    height: 26
                    onClicked: { root.picked(index); popup.close() }
                    contentItem: Text {
                        text: (row.on ? "▶  " : "      ") + row.modelData
                        color: row.on ? "#00e5ff" : "#cdd9e5"
                        font.pixelSize: 12
                        font.bold: row.on
                        elide: Text.ElideRight
                        verticalAlignment: Text.AlignVCenter
                    }
                    background: Rectangle {
                        color: row.on ? "#13222c" : (row.hovered ? "#162230" : "transparent")
                    }
                }
            }
        }
    }
}
