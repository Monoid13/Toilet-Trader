import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// One poker drill, set on the felt: the cards where they would lie at a table, the answers pinned to the bottom,
// then what was right and why. Keys on desktop: 1 to 4 answer, Enter submits or moves on.
Page {
    id: page
    property string kind: "preflop"
    title: "Drill"
    background: PageBackground {}

    readonly property var q: drill.question
    readonly property var r: drill.result
    readonly property bool answered: r.correct !== undefined
    readonly property bool decision: q.decision === true
    readonly property bool betting: decision || kind === "preflop"
    property int guess: 50
    property int outs: 8
    property int asked: 0
    property int hits: 0

    // The buttons at the bottom: [{ label, value, fill }]
    readonly property var options: {
        if (betting)
            return (q.choices || []).map(c => ({ label: c.label, value: c.value, fill: optionColor(c.label) }))
        if (kind === "potodds")
            return (q.options || []).map(o => ({ label: o + "%", value: o, fill: "#2B65B8" }))
        if (kind === "showdown")
            return (q.hands || []).map((h, i) => ({ label: "Player " + (i + 1), value: i, fill: "#2B65B8" }))
                .concat([{ label: "Split pot", value: -1, fill: "#5B4A8A" }])
        return []
    }

    function optionColor(label) {
        return /^fold/i.test(label) ? "#A32638" : /^(call|check)/i.test(label) ? "#2B65B8" : "#23804D"
    }

    function choose(value) {
        if (answered)
            return
        drill.answer(value)
        Qt.callLater(showVerdict)
        asked += 1
        if (r.correct)
            hits += 1
    }

    // Brings the verdict into view when it lands below the fold.
    function showVerdict() {
        const target = Math.min(verdict.y, body.contentHeight - body.height)
        if (verdict.y + 120 > body.contentY + body.height && target > body.contentY) {
            toVerdict.to = target
            toVerdict.restart()
        }
    }

    NumberAnimation { id: toVerdict; target: body; property: "contentY"; duration: Theme.reduceMotion ? 0 : 250; easing.type: Easing.OutCubic }

    function submit() {
        if (answered)
            drill.next()
        else if (kind === "equity")
            choose(guess)
        else if (kind === "outs")
            choose(outs)
    }

    Repeater {
        model: 4
        Item {
            required property int index
            Shortcut {
                sequence: String(parent.index + 1)
                enabled: !page.answered && parent.index < page.options.length
                onActivated: page.choose(page.options[parent.index].value)
            }
        }
    }
    Shortcut { sequences: ["Return", "Enter"]; enabled: page.answered || page.options.length === 0; onActivated: page.submit() }

    PokerDrill {
        id: drill
        kind: page.kind
        onQuestionChanged: { page.guess = 50; page.outs = 8; body.contentY = 0 }
    }

    component Tagged: Column {
        property string label: ""
        property var cards: []
        property real cardWidth: 40
        spacing: 3
        CardRow { anchors.horizontalCenter: parent.horizontalCenter; cards: parent.cards; cardWidth: parent.cardWidth }
        Label {
            anchors.horizontalCenter: parent.horizontalCenter
            text: parent.label
            font.pixelSize: 11
            font.bold: true
            color: "#DDF3E6"
        }
    }

    PageColumn {
        id: body
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: bar.top

        RowLayout {
            Layout.fillWidth: true
            Label {
                Layout.fillWidth: true
                text: (page.q.prompt || "") + (page.kind === "preflop" ? " " + page.q.hand + "." : "")
                wrapMode: Text.WordWrap
                font.pixelSize: 16
                font.bold: true
            }
            Label {
                visible: page.asked > 0
                Layout.alignment: Qt.AlignTop
                text: page.hits + "/" + page.asked
                color: Theme.accent
                font.family: Theme.fontMono
                font.bold: true
            }
        }

        // ---- the table ----
        Item {
            id: scene
            Layout.fillWidth: true
            visible: page.kind !== "potodds" || (page.q.pot || 0) > 0
            implicitHeight: page.kind === "potodds" ? 180 : page.kind === "outs" ? 220 : 250
            readonly property real big: Math.min(58, width * 0.15)
            readonly property real small: Math.min(44, width * 0.115)

            PokerFelt { anchors.fill: parent; rail: 13 }

            // Preflop: six seats clockwise, you at the bottom. Everyone who acted before you has folded, except
            // whoever opened.
            Repeater {
                model: page.kind === "preflop" ? 6 : 0
                Rectangle {
                    id: dot
                    required property int index
                    readonly property var order: ["LJ", "HJ", "CO", "BTN", "SB", "BB"]
                    readonly property int heroAt: order.indexOf(page.q.heroPos)
                    readonly property int at: (heroAt + index) % 6
                    readonly property string pos: order[at]
                    readonly property bool opener: pos === page.q.openerPos
                    readonly property bool gone: at < heroAt && !opener
                    readonly property real angle: Math.PI / 2 + index * Math.PI / 3
                    visible: index > 0
                    width: 46
                    height: 26
                    radius: 8
                    x: scene.width / 2 + Math.cos(angle) * (scene.width / 2 - 34) - width / 2
                    y: scene.height / 2 + Math.sin(angle) * (scene.height / 2 - 24) - height / 2
                    color: gone ? "#80101820" : "#F00C1420"
                    border.color: opener ? "#FFB454" : "#4A5670"
                    border.width: opener ? 2 : 1
                    Label {
                        anchors.centerIn: parent
                        text: dot.pos
                        font.pixelSize: 11
                        font.bold: true
                        opacity: dot.gone ? 0.45 : 1
                    }
                    PokerChips {
                        readonly property real bb: dot.opener ? 2.5 : dot.pos === "BB" ? 1 : dot.pos === "SB" ? 0.5 : 0
                        visible: bb > 0 && !dot.gone
                        amount: bb * 2
                        bigBlind: 2
                        chipSize: 14
                        x: dot.width / 2 - width / 2 + (scene.width / 2 - dot.x - dot.width / 2) * 0.36
                        y: dot.height / 2 - height / 2 + (scene.height / 2 - dot.y - dot.height / 2) * 0.42
                    }
                }
            }

            // The board, an opponent's hand above it, yours below.
            Tagged {
                visible: page.kind === "equity"
                anchors.horizontalCenter: parent.horizontalCenter
                y: 16
                cards: page.q.villain || []
                cardWidth: scene.small
                label: "Opponent"
            }
            Row {
                visible: page.kind === "showdown"
                anchors.horizontalCenter: parent.horizontalCenter
                y: 30
                spacing: Math.min(30, scene.width * 0.045)
                Repeater {
                    model: page.kind === "showdown" ? page.q.hands || [] : []
                    Tagged {
                        required property int index
                        required property var modelData
                        cards: modelData
                        cardWidth: Math.min(44, scene.width * 0.105)
                        label: "Player " + (index + 1)
                    }
                }
            }
            CardRow {
                id: board
                visible: page.kind !== "preflop" && (page.q.board || []).length > 0
                anchors.horizontalCenter: parent.horizontalCenter
                y: page.kind === "showdown" ? parent.height * 0.52 : page.kind === "equity" ? (parent.height - height) / 2 + 2 : 38
                cards: page.q.board || []
                slots: 5
                cardWidth: scene.small
            }
            PokerChips {
                visible: page.decision
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.top: board.bottom
                anchors.topMargin: 8
                amount: page.q.pot || 0
                chipSize: 18
                prominent: true
            }
            Row {
                visible: page.kind === "potodds"
                anchors.centerIn: parent
                spacing: 44
                Repeater {
                    model: [["Pot", page.q.pot || 0], ["Bet", page.q.toCall || 0]]
                    Column {
                        id: heap
                        required property var modelData
                        spacing: 6
                        PokerChips { amount: heap.modelData[1]; chipSize: 24; prominent: true }
                        Label { anchors.horizontalCenter: parent.horizontalCenter; text: heap.modelData[0]; font.pixelSize: 12; color: "#DDF3E6" }
                    }
                }
            }
            CardRow {
                visible: page.kind !== "showdown" && page.kind !== "potodds"
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 12
                cards: page.q.hero || []
                cardWidth: page.kind === "equity" ? scene.small * 1.1 : scene.big
            }
        }

        // ---- how the hand went ----
        SectionCard {
            visible: page.decision
            spacing: 6
            Label {
                Layout.fillWidth: true
                text: "You are " + (page.q.position || "") + " with " + (page.q.stack || 0) + " behind"
                font.bold: true
                wrapMode: Text.WordWrap
            }
            Repeater {
                model: page.q.story || []
                Label {
                    required property int index
                    required property string modelData
                    Layout.fillWidth: true
                    text: modelData
                    wrapMode: Text.WordWrap
                    font.pixelSize: 13
                    color: index === (page.q.story || []).length - 1 ? Theme.text : Theme.textMuted
                }
            }
        }

        // ---- result ----
        SectionCard {
            id: verdict
            visible: page.answered
            Label {
                text: page.r.correct ? "✓ Correct" : "✗ Not quite"
                color: page.r.correct ? Theme.accent : Theme.danger
                font.bold: true
                font.pixelSize: 18
            }
            Repeater {
                model: page.r.explanation || []
                Label {
                    required property int index
                    required property string modelData
                    Layout.fillWidth: true
                    text: modelData
                    color: index === 0 ? Theme.text : Theme.textMuted
                    font.pixelSize: index === 0 ? 14 : 13
                    wrapMode: Text.WordWrap
                }
            }
            Label {
                text: "Streak " + (page.r.streak || 0) + "  ·  best " + (page.r.bestStreak || 0)
                color: Theme.textMuted
                font.pixelSize: 12
            }
        }
    }

    // ---- answers ----
    Rectangle {
        id: bar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: controls.implicitHeight + 24
        color: "#E60B0F17"
        Rectangle { width: parent.width; height: 1; color: "#40C79A4B" }

        ColumnLayout {
            id: controls
            anchors.horizontalCenter: parent.horizontalCenter
            y: 12
            width: Math.min(parent.width - Theme.gutter * 2, Theme.maxContentWidth)
            spacing: 8

            GridLayout {
                Layout.fillWidth: true
                visible: !page.answered && page.options.length > 0
                columns: page.betting || page.width >= 600 ? Math.max(1, page.options.length) : 2
                columnSpacing: 8
                rowSpacing: 8
                Repeater {
                    model: page.answered ? [] : page.options
                    PokerActionButton {
                        required property var modelData
                        // "Bet 13 (1/3 pot)" becomes BET over "13 (1/3 pot)".
                        readonly property var parts: page.betting ? modelData.label.match(/^(\S+)\s*(.*)$/) : null
                        text: parts ? parts[1] : modelData.label
                        caption: parts ? parts[2] : ""
                        fill: modelData.fill
                        onClicked: page.choose(modelData.value)
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                visible: !page.answered && page.kind === "equity"
                Slider {
                    Layout.fillWidth: true
                    from: 0
                    to: 100
                    stepSize: 1
                    value: page.guess
                    focusPolicy: Qt.NoFocus
                    onMoved: page.guess = Math.round(value)
                }
                Label {
                    Layout.preferredWidth: 60
                    horizontalAlignment: Text.AlignRight
                    text: page.guess + "%"
                    font.bold: true
                    font.pixelSize: 20
                }
            }
            RowLayout {
                Layout.alignment: Qt.AlignHCenter
                visible: !page.answered && page.kind === "outs"
                spacing: 18
                RoundButton { text: "−"; focusPolicy: Qt.NoFocus; enabled: page.outs > 0; onClicked: page.outs-- }
                Label {
                    Layout.preferredWidth: 90
                    horizontalAlignment: Text.AlignHCenter
                    text: page.outs + (page.outs === 1 ? " out" : " outs")
                    font.pixelSize: 20
                    font.bold: true
                }
                RoundButton { text: "+"; focusPolicy: Qt.NoFocus; enabled: page.outs < 25; onClicked: page.outs++ }
            }
            AccentButton {
                visible: page.answered || page.options.length === 0
                focusPolicy: Qt.NoFocus
                text: page.answered ? "Next question" : "Submit"
                onClicked: page.submit()
            }
        }
    }
}
