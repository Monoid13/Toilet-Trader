import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// On desktop, where the on-screen keypad is hidden, a line of key chips saying what the keyboard does:
// [Enter] submit  [Tab] skip ... It takes the keypad's place and is hidden whenever the keypad shows.
Item {
    id: hints
    // [[key, action], ...]
    property var keys: [["Enter", "submit"], ["Tab", "skip"], ["Del", "clear"], ["Esc", "end"]]

    visible: !Theme.usesOnScreenKeypad
    implicitWidth: flow.implicitWidth
    implicitHeight: Math.max(56, flow.implicitHeight + 12)
    Layout.fillWidth: true
    Layout.preferredHeight: visible ? implicitHeight : 0
    Layout.alignment: Qt.AlignHCenter

    Flow {
        id: flow
        anchors.verticalCenter: parent.verticalCenter
        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(parent.width, implicitRowWidth)
        spacing: 14
        // The width of everything on one line, so a short list stays centred.
        readonly property real implicitRowWidth: {
            let w = 0
            for (let i = 0; i < repeater.count; ++i) {
                const item = repeater.itemAt(i)
                if (item)
                    w += item.implicitWidth + (i > 0 ? spacing : 0)
            }
            return Math.ceil(w) + 1
        }

        Repeater {
            id: repeater
            model: hints.keys
            Row {
                required property var modelData
                spacing: 6
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    implicitWidth: Math.max(26, keyLabel.implicitWidth + 14)
                    implicitHeight: 24
                    radius: 6
                    color: Theme.surfaceHigh
                    border.color: Theme.border
                    Label {
                        id: keyLabel
                        anchors.centerIn: parent
                        text: modelData[0]
                        color: Theme.text
                        font.pixelSize: Theme.fontLabel
                        font.bold: true
                    }
                }
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    text: modelData[1]
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontLabel
                }
            }
        }
    }
}
