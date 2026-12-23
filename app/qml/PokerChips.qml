import QtQuick
import QtQuick.Controls

// A little stack of chips with the amount beside it. Bigger bets (in big blinds) get taller stacks.
Row {
    id: chips
    property int amount: 0
    property int bigBlind: 2
    property real chipSize: 16
    property bool prominent: false

    readonly property real blinds: amount / Math.max(1, bigBlind)
    readonly property int count: blinds < 1 ? 1 : blinds < 4 ? 2 : blinds < 15 ? 3 : blinds < 50 ? 4 : 5
    readonly property color tone: blinds < 1 ? "#E8E8EC" : blinds < 4 ? "#D33A47" : blinds < 15 ? "#2F6FDB"
                                                 : blinds < 50 ? "#22262E" : "#8E44C9"
    spacing: 4

    Item {
        anchors.verticalCenter: parent.verticalCenter
        width: chips.chipSize
        height: chips.chipSize * 0.72 + (chips.count - 1) * chips.chipSize * 0.2
        Repeater {
            model: chips.count
            Rectangle {
                required property int index
                y: (chips.count - 1 - index) * chips.chipSize * 0.2
                width: chips.chipSize
                height: chips.chipSize * 0.72
                radius: height / 2
                color: chips.tone
                border.color: chips.blinds < 1 ? "#8D93A0" : "#F2F2F2"
                border.width: 1.5
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width * 0.5
                    height: parent.height * 0.5
                    radius: height / 2
                    color: "transparent"
                    border.color: "#80FFFFFF"
                }
            }
        }
    }
    Rectangle {
        anchors.verticalCenter: parent.verticalCenter
        width: value.implicitWidth + 12
        height: value.implicitHeight + 4
        radius: height / 2
        color: "#B0061009"
        Label {
            id: value
            anchors.centerIn: parent
            text: chips.amount
            color: "#FFE9B0"
            font.bold: true
            font.pixelSize: chips.prominent ? 17 : 12
        }
    }
}
