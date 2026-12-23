import QtQuick
import QtQuick.Controls
import QuantPrep

// A playing card from a code such as "As" or "Td". "??" draws the back. Large cards have corner indexes and a
// big suit, like a real deck; small ones just the rank and suit, so they stay readable.
Item {
    id: card
    property string code: ""
    property real cardWidth: 40
    property bool fourColor: PokerData.settings.fourColor === true
    property bool dimmed: false
    property bool highlighted: false
    // Turns over when the back changes to a face.
    property bool flips: false

    // What is drawn now: it lags `code` until a turning card is edge-on.
    property string shown: ""
    property real turn: 1
    readonly property bool hidden: shown.length < 2 || shown.charAt(0) === "?"
    readonly property string rank: hidden ? "" : (shown.charAt(0) === "T" ? "10" : shown.charAt(0))
    readonly property int suit: hidden ? 0 : "cdhs".indexOf(shown.charAt(1))
    readonly property var suitGlyphs: ["♣", "♦", "♥", "♠"]
    readonly property bool roomy: cardWidth >= 34
    readonly property color ink: fourColor ? ["#1E8E3E", "#1A73E8", "#D93025", "#1B1D22"][suit]
                                           : suit === 1 || suit === 2 ? "#C8202F" : "#1B1D22"

    implicitWidth: cardWidth
    implicitHeight: Math.round(cardWidth * 1.4)
    transform: Scale { origin.x: card.width / 2; xScale: card.turn }

    Component.onCompleted: shown = code
    onCodeChanged: {
        const facing = code.length >= 2 && code.charAt(0) !== "?"
        if (flips && Theme.animate && facing && hidden)
            flip.restart()
        else
            shown = code
    }
    SequentialAnimation {
        id: flip
        NumberAnimation { target: card; property: "turn"; to: 0; duration: 110; easing.type: Easing.InQuad }
        ScriptAction { script: card.shown = card.code }
        NumberAnimation { target: card; property: "turn"; to: 1; duration: 140; easing.type: Easing.OutQuad }
    }

    // Shadow
    Rectangle {
        x: 1
        y: Math.max(1, card.cardWidth * 0.04)
        width: parent.width
        height: parent.height
        radius: face.radius
        color: "#50000000"
    }
    Rectangle {
        id: face
        anchors.fill: parent
        radius: Math.max(3, card.cardWidth * 0.1)
        color: "#FBFAF5"
        border.color: card.highlighted ? "#FFD45E" : "#B9BDC6"
        border.width: card.highlighted ? Math.max(2, card.cardWidth * 0.05) : 1

        // Back
        Rectangle {
            visible: card.hidden
            anchors.fill: parent
            anchors.margins: Math.max(2, card.cardWidth * 0.07)
            radius: face.radius * 0.7
            clip: true
            gradient: Gradient {
                GradientStop { position: 0; color: "#B3283D" }
                GradientStop { position: 1; color: "#7A1426" }
            }
            Rectangle {
                anchors.centerIn: parent
                width: parent.width * 0.52
                height: width
                rotation: 45
                color: "transparent"
                border.color: "#66FFFFFF"
                border.width: 1
                Rectangle {
                    anchors.centerIn: parent
                    width: parent.width * 0.5
                    height: width
                    color: "#55FFFFFF"
                }
            }
        }

        // Small face
        Column {
            visible: !card.hidden && !card.roomy
            anchors.centerIn: parent
            spacing: -card.cardWidth * 0.12
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: card.rank
                color: card.ink
                font.pixelSize: Math.max(6, card.cardWidth * (card.rank.length > 1 ? 0.5 : 0.6))
                font.bold: true
            }
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: card.suitGlyphs[card.suit] || ""
                color: card.ink
                font.pixelSize: Math.max(6, card.cardWidth * 0.52)
            }
        }

        // Large face
        Column {
            visible: !card.hidden && card.roomy
            x: card.cardWidth * 0.09
            y: card.cardWidth * 0.03
            spacing: -card.cardWidth * 0.1
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: card.rank
                color: card.ink
                font.pixelSize: Math.max(6, card.cardWidth * (card.rank.length > 1 ? 0.36 : 0.44))
                font.letterSpacing: card.rank.length > 1 ? -card.cardWidth * 0.04 : 0
                font.bold: true
            }
            Label {
                anchors.horizontalCenter: parent.horizontalCenter
                text: card.suitGlyphs[card.suit] || ""
                color: card.ink
                font.pixelSize: Math.max(6, card.cardWidth * 0.3)
            }
        }
        Label {
            visible: !card.hidden && card.roomy
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.rightMargin: card.cardWidth * 0.08
            anchors.bottomMargin: -card.cardWidth * 0.02
            text: card.suitGlyphs[card.suit] || ""
            color: card.ink
            font.pixelSize: Math.max(6, card.cardWidth * 0.68)
        }
    }

    // Out of play: shaded rather than see-through, so nothing shows behind it.
    Rectangle {
        anchors.fill: parent
        radius: face.radius
        color: "#0C1512"
        opacity: card.dimmed ? 0.58 : 0
        Behavior on opacity { enabled: Theme.animate; NumberAnimation { duration: Theme.motionMedium } }
    }
}
