import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Fold / call / raise button: the action in capitals, the amount under it, and a glow when the coach suggests it.
AbstractButton {
    id: control
    property color fill: "#2E7D4F"
    property string caption: ""
    property bool suggested: false

    Layout.fillWidth: true
    // Equal widths, whatever the labels say.
    Layout.preferredWidth: 100
    implicitHeight: 54
    focusPolicy: Qt.NoFocus
    scale: down ? 0.97 : 1
    Accessible.name: text + " " + caption

    background: Rectangle {
        radius: 12
        opacity: control.enabled ? 1 : 0.4
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.lighter(control.fill, control.down ? 1.0 : 1.22) }
            GradientStop { position: 1; color: Qt.darker(control.fill, 1.25) }
        }
        border.width: control.suggested ? 3 : 1
        border.color: control.suggested ? "#FFE08A" : Qt.lighter(control.fill, 1.5)
    }

    contentItem: Item {
        Column {
            anchors.centerIn: parent
            width: parent.width
            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: control.text
                color: "white"
                opacity: control.enabled ? 1 : 0.6
                font.pixelSize: 15
                font.bold: true
                font.capitalization: Font.AllUppercase
                elide: Text.ElideRight
            }
            Label {
                width: parent.width
                visible: control.caption !== ""
                horizontalAlignment: Text.AlignHCenter
                text: control.caption
                color: "white"
                opacity: 0.85
                font.pixelSize: 12
                elide: Text.ElideRight
            }
        }
    }
}
