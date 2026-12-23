import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Hold'em Lab's lobby: set up a table and sit down, or train a skill.
Page {
    id: page
    title: "Hold'em Lab"
    background: PageBackground {}

    readonly property var summary: PokerData.revision >= 0 ? PokerData.summary() : ({})
    readonly property var s: PokerData.settings
    readonly property var lineups: PokerData.lineups()
    readonly property var glyphs: ({ preflop: "A♠", equity: "%", potodds: "÷", outs: "#", showdown: "♛",
                                     flop: "3♦", turn: "4♣", river: "5♥" })
    readonly property var tableSizes: [2, 3, 6, 9]

    function open(name, props) {
        page.StackView.view.push(Qt.resolvedUrl(name + ".qml"), props || {})
    }

    property Component headerActions: ToolButton {
        text: "⚙"
        font.pixelSize: 22
        focusPolicy: Qt.NoFocus
        Accessible.name: "Poker settings"
        onClicked: page.open("PokerSettingsPage")
    }

    component Heading: Label {
        Layout.fillWidth: true
        Layout.topMargin: 6
        color: Theme.textMuted
        font.family: Theme.fontMono
        font.pixelSize: Theme.fontLabel
        font.bold: true
        font.letterSpacing: Theme.labelSpacing
        font.capitalization: Font.AllUppercase
    }

    component Tile: AbstractButton {
        id: tile
        property string glyph: ""
        property string note: ""
        property color tint: "#58D68D"
        Layout.fillWidth: true
        Layout.preferredWidth: 10
        implicitHeight: 66
        scale: down ? 0.98 : 1
        Accessible.name: text
        background: Rectangle {
            radius: Theme.radius
            color: tile.down ? Theme.surfaceHigh : Theme.card
            border.color: Theme.border
        }
        contentItem: RowLayout {
            spacing: 10
            Rectangle {
                Layout.leftMargin: 6
                implicitWidth: 40
                implicitHeight: 40
                radius: 10
                color: Theme.tint(tile.tint, 0.16)
                border.color: Theme.tint(tile.tint, 0.5)
                Label { anchors.centerIn: parent; text: tile.glyph; color: tile.tint; font.pixelSize: 17; font.bold: true }
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.preferredWidth: 10
                Layout.rightMargin: 6
                spacing: 1
                Label { Layout.fillWidth: true; text: tile.text; font.pixelSize: 13; font.bold: true; wrapMode: Text.WordWrap; maximumLineCount: 2; elide: Text.ElideRight }
                Label { Layout.fillWidth: true; visible: text !== ""; text: tile.note; color: Theme.textMuted; font.pixelSize: 11; elide: Text.ElideRight }
            }
        }
    }

    PageColumn {
        anchors.fill: parent

        // ---- the table ----
        Item {
            Layout.fillWidth: true
            implicitHeight: 168
            PokerFelt { anchors.fill: parent; rail: 13 }
            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                y: 26
                spacing: -10
                PlayingCard { code: "As"; cardWidth: 46; rotation: -8 }
                PlayingCard { code: "Kh"; cardWidth: 46; rotation: 8 }
            }
            Column {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 26
                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: page.summary.hands > 0 ? page.summary.hands + " hands played" : "No-limit Texas Hold'em"
                    font.bold: true
                    font.pixelSize: 15
                }
                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: page.summary.hands > 0
                    text: (page.summary.bb100 >= 0 ? "+" : "−") + Math.abs(page.summary.bb100 || 0).toFixed(1) + " bb/100"
                          + (page.summary.accuracy >= 0 ? "  ·  " + Math.round(page.summary.accuracy * 100) + "% good decisions" : "")
                    color: "#D8F0E2"
                    font.pixelSize: 12
                }
            }
        }

        SegmentedChoice {
            model: ["Cash game", "Tournament"]
            currentIndex: page.s.mode === "tournament" ? 1 : 0
            onActivated: (index) => PokerData.setSetting("mode", index === 1 ? "tournament" : "cash")
        }
        SegmentedChoice {
            model: ["2 seats", "3 seats", "6 seats", "9 seats"]
            currentIndex: page.tableSizes.indexOf((page.s.numOpponents || 5) + 1)
            onActivated: (index) => PokerData.setSetting("numOpponents", page.tableSizes[index] - 1)
        }
        SegmentedChoice {
            model: ["Soft", "Mixed", "Tough", "Sharks"]
            currentIndex: page.lineups.findIndex(l => l.key === page.s.lineup)
            onActivated: (index) => PokerData.setSetting("lineup", page.lineups[index].key)
        }
        AccentButton {
            text: "Take a seat"
            onClicked: page.open("PokerTablePage")
        }

        // ---- training ----
        Heading { text: "Drills" }
        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 8
            rowSpacing: 8
            Repeater {
                model: page.summary.drills || []
                Tile {
                    required property var modelData
                    text: modelData.title
                    glyph: page.glyphs[modelData.key] || "?"
                    tint: ["flop", "turn", "river", "preflop"].indexOf(modelData.key) >= 0 ? "#58D68D" : Theme.blue
                    note: modelData.attempts > 0 ? Math.round(100 * modelData.correct / modelData.attempts) + "% of " + modelData.attempts
                                                 : "New"
                    onClicked: page.open("PokerDrillPage", { kind: modelData.key, title: modelData.title })
                }
            }
        }

        Heading { text: "Study" }
        GridLayout {
            Layout.fillWidth: true
            columns: 2
            columnSpacing: 8
            rowSpacing: 8
            Tile { text: "Beginner's course"; glyph: "♣"; tint: Theme.warning; note: "12 chapters"; onClicked: page.open("PokerLearnPage") }
            Tile { text: "Opening hands"; glyph: "▦"; tint: Theme.warning; note: "Charts by seat"; onClicked: page.open("PokerRangesPage") }
            Tile { text: "Poker maths"; glyph: "÷"; tint: Theme.warning; note: "In the Learn tab"
                   onClicked: page.open("LearnModulePage", { moduleId: "poker" }) }
            Tile { text: "Stats & history"; glyph: "↗"; tint: Theme.warning; note: "Every hand replayed"; onClicked: page.open("PokerStatsPage") }
        }
    }
}
