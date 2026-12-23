import QtQuick
import QtQuick.Controls

// One opponent at the table: a disc with their initial, a plate with name and stack, their cards and what they
// just did. (x, y) of the page's layout is the centre of the seat.
Item {
    id: pod
    property var seat: ({})
    property real cardWidth: 32
    property var winCards: []
    readonly property bool folded: seat.folded === true || seat.inHand === false
    readonly property var cards: seat.cards || []
    readonly property bool facing: cards.length === 2 && cards[0] !== "??"
    // 0 → 1 as the hole cards arrive from the dealer; the page drives it.
    property real dealt: 1
    property point dealFrom: Qt.point(0, 0)
    // Speech bubbles near the right edge open to the left.
    property bool bubbleLeft: false

    readonly property color actionColor: {
        const f = (seat.flash || "").toLowerCase()
        if (seat.won > 0) return "#FFD45E"
        if (f.indexOf("all-in") >= 0) return "#FF5C7A"
        if (f.indexOf("fold") === 0) return "#7C879A"
        if (f.indexOf("check") === 0) return "#8EC5FF"
        if (f.indexOf("call") === 0) return "#58D68D"
        return "#FFB454"
    }

    implicitWidth: 78
    implicitHeight: 72
    opacity: seat.out ? 0.3 : 1

    // Whose turn it is glows.
    Rectangle {
        anchors.fill: plate
        anchors.margins: -4
        radius: plate.radius + 4
        color: "transparent"
        border.color: pod.seat.won > 0 ? "#FFD45E" : "#FFC861"
        border.width: 3
        visible: pod.seat.toAct === true || pod.seat.won > 0
        SequentialAnimation on opacity {
            running: Theme.animate && pod.visible && pod.seat.toAct === true
            loops: Animation.Infinite
            NumberAnimation { from: 1; to: 0.35; duration: 550 }
            NumberAnimation { from: 0.35; to: 1; duration: 550 }
        }
    }

    Rectangle {
        id: avatar
        anchors.horizontalCenter: parent.horizontalCenter
        width: 42
        height: 42
        radius: 21
        visible: !pod.facing
        opacity: pod.folded ? 0.45 : 1
        border.color: "#E6D3A8"
        border.width: 2
        gradient: Gradient {
            GradientStop { position: 0; color: Qt.lighter(pod.seat.color || "#4DA8FF", 1.25) }
            GradientStop { position: 1; color: Qt.darker(pod.seat.color || "#4DA8FF", 1.5) }
        }
        Label {
            anchors.centerIn: parent
            anchors.verticalCenterOffset: -3
            text: (pod.seat.name || "?").charAt(0)
            color: "white"
            font.pixelSize: 18
            font.bold: true
        }
    }

    // Hole cards: two backs tucked behind the plate, or turned face up at the showdown.
    Row {
        id: hole
        visible: pod.cards.length > 0
        readonly property real w: pod.facing ? pod.cardWidth : pod.cardWidth * 0.72
        spacing: pod.facing ? 2 : -w * 0.45
        x: (pod.facing ? (pod.width - width) / 2 : pod.width / 2 + 8) + pod.dealFrom.x * (1 - pod.dealt)
        y: (pod.facing ? plate.y - w * 1.4 + 3 : 8) + pod.dealFrom.y * (1 - pod.dealt)
        opacity: pod.dealt <= 0 ? 0 : 1
        rotation: (1 - pod.dealt) * 160
        Repeater {
            model: 2
            PlayingCard {
                required property int index
                code: pod.cards[index] || "??"
                cardWidth: hole.w
                flips: true
                rotation: pod.facing ? 0 : (index === 0 ? -8 : 8)
                highlighted: pod.winCards.indexOf(code) >= 0
                dimmed: pod.winCards.length > 0 && !highlighted
            }
        }
    }

    Rectangle {
        id: plate
        anchors.bottom: parent.bottom
        width: parent.width
        height: 34
        radius: 9
        color: "#EE0C1420"
        border.color: pod.folded ? "#2B3340" : "#4A5670"
        Column {
            anchors.centerIn: parent
            width: parent.width - 8
            opacity: pod.folded ? 0.55 : 1
            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: pod.seat.name || ""
                font.pixelSize: 11
                font.bold: true
                color: "#E8EDF5"
                elide: Text.ElideRight
            }
            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: pod.seat.allIn && !pod.seat.won ? "ALL-IN" : (pod.seat.stack !== undefined ? pod.seat.stack : "")
                font.pixelSize: 12
                font.bold: true
                color: pod.seat.allIn && !pod.seat.won ? "#FF7D93" : "#FFD98A"
            }
        }
        // Time left to act.
        Rectangle {
            visible: pod.seat.thinking === true
            x: 6
            anchors.bottom: parent.bottom
            anchors.bottomMargin: 2
            height: 2
            radius: 1
            width: (parent.width - 12) * (1 - (pod.seat.thinkProgress || 0))
            color: "#FFC861"
        }
    }

    // What they just did, or what they won with.
    Rectangle {
        readonly property string say: pod.seat.won > 0 ? "+" + pod.seat.won
                                      : pod.seat.handName ? "" : (pod.seat.flash || "").replace(/ \(.*\)/, "")
        visible: say !== ""
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: plate.top
        anchors.bottomMargin: -6
        width: Math.min(sayLabel.implicitWidth + 12, pod.width + 14)
        height: 17
        radius: 8.5
        color: pod.actionColor
        Label {
            id: sayLabel
            anchors.centerIn: parent
            width: parent.width - 8
            horizontalAlignment: Text.AlignHCenter
            text: parent.say
            color: "#10141C"
            font.pixelSize: 10
            font.bold: true
            elide: Text.ElideRight
        }
    }
    Rectangle {
        visible: !!pod.seat.handName || pod.seat.equity >= 0
        // Centred, but a long name grows inward from the edge of the screen.
        x: width <= pod.width ? (pod.width - width) / 2 : pod.bubbleLeft ? pod.width - width : 0
        anchors.top: plate.bottom
        anchors.topMargin: 2
        width: Math.min(handLabel.implicitWidth + 10, pod.width + 26)
        height: handLabel.implicitHeight + 3
        radius: 6
        color: "#D0061009"
        Label {
            id: handLabel
            anchors.centerIn: parent
            width: Math.min(implicitWidth, pod.width + 18)
            horizontalAlignment: Text.AlignHCenter
            text: pod.seat.handName || Math.round((pod.seat.equity || 0) * 100) + "% to win"
            color: "#FFFFFF"
            font.pixelSize: 10
            wrapMode: Text.WordWrap
            maximumLineCount: 2
            elide: Text.ElideRight
        }
    }
    Column {
        visible: !pod.folded && !pod.seat.handName && !(pod.seat.equity >= 0)
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: plate.bottom
        anchors.topMargin: 1
        width: pod.width + 8
        Repeater {
            model: [[pod.seat.position || "", pod.seat.profile || ""].filter(x => x !== "").join(" · "),
                    pod.width > 80 && pod.seat.hud !== "no reads yet" ? pod.seat.hud || "" : ""]
            Label {
                required property string modelData
                width: parent.width
                visible: modelData !== ""
                horizontalAlignment: Text.AlignHCenter
                text: modelData
                font.pixelSize: 9
                color: "#C0D8CC"
                elide: Text.ElideRight
            }
        }
    }

    // Table talk.
    Rectangle {
        visible: !!pod.seat.chat
        x: pod.bubbleLeft ? pod.width - width : 0
        y: -height + 4
        z: 5
        width: Math.min(chat.implicitWidth + 14, 130)
        height: chat.implicitHeight + 8
        radius: 9
        color: "#F4F1EA"
        Label {
            id: chat
            anchors.centerIn: parent
            width: Math.min(implicitWidth, 116)
            text: pod.seat.chat || ""
            color: "#20242C"
            font.pixelSize: 11
            wrapMode: Text.WordWrap
        }
    }
}
