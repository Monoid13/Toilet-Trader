import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Two Rules: 90 seconds of digits. Where the digit sits says which rule to answer by: top, odd or even; bottom,
// under or over 5; and in the last 30 seconds a middle ring, prime or not. +1 for a right answer, −1 for a wrong one.
Page {
    id: page
    title: "Two Rules"
    background: PageBackground {}

    readonly property string statsKey: "tworules"
    readonly property int durationSeconds: kit.twoRulesSeconds()
    readonly property int phaseSeconds: 30
    readonly property var ruleNames: ["Odd or even", "Under or over 5", "Prime or not"]
    readonly property var ruleColors: [Theme.blue, Theme.accent, Theme.orange]

    // 0 set-up, 1 playing, 2 results
    property int phase: 0
    readonly property bool inGame: phase === 1
    property bool newBest: false

    property var trials: []
    property int index: 0
    // 0, 1 or 2: a new set of trials every 30 seconds.
    property int block: 0
    readonly property var trial: trials.length > index ? trials[index] : null
    property int lastRule: -1
    property double startMs: 0
    property double shownMs: 0
    property real timeLeft: durationSeconds
    // Per answer: { right, ms, rule, switched, incongruent }
    property var answers: []
    readonly property int rightCount: answers.filter(a => a.right).length
    readonly property int wrongCount: answers.length - rightCount
    readonly property int score: rightCount - wrongCount
    property color flashColor: Theme.accent

    function handleBack() {
        if (phase === 1) {
            tick.stop()
            phase = 0
            return true
        }
        return false
    }

    function startBlock(b) {
        block = b
        trials = kit.switchTrials(b, 400)
        index = 0
    }

    function begin() {
        newBest = false
        answers = []
        lastRule = -1
        startBlock(0)
        startMs = Date.now()
        shownMs = startMs
        timeLeft = durationSeconds
        phase = 1
        tick.restart()
        page.forceActiveFocus()
    }

    function answer(left) {
        if (phase !== 1 || !trial)
            return
        const now = Date.now()
        const ok = left === trial.answerLeft
        const a = answers.slice()
        a.push({ right: ok, ms: now - shownMs, rule: trial.rule, switched: lastRule >= 0 && lastRule !== trial.rule,
                 incongruent: trial.incongruent })
        answers = a
        lastRule = trial.rule
        flashColor = ok ? Theme.accent : Theme.danger
        flash.restart()
        index = index + 1 < trials.length ? index + 1 : 0
        shownMs = now
    }

    function finish() {
        if (phase !== 1)
            return
        tick.stop()
        phase = 2
        newBest = StatsStore.record(statsKey, score, { right: rightCount, wrong: wrongCount, switchCostMs: switchCost() })
    }

    function averageMs(list) {
        const ok = list.filter(a => a.right)
        return ok.length ? Math.round(ok.reduce((s, a) => s + a.ms, 0) / ok.length) : 0
    }

    function accuracy(list) {
        return list.length ? Math.round(100 * list.filter(a => a.right).length / list.length) + "%" : "–"
    }

    // Mean time on right switch answers less mean time on right repeat answers.
    function switchCost() {
        const sw = averageMs(answers.filter(a => a.switched)), rep = averageMs(answers.filter(a => !a.switched))
        return sw > 0 && rep > 0 ? sw - rep : 0
    }

    GameKit { id: kit }

    Timer {
        id: tick
        interval: 100
        repeat: true
        onTriggered: {
            const elapsed = (Date.now() - page.startMs) / 1000
            page.timeLeft = Math.max(0, page.durationSeconds - elapsed)
            const b = Math.min(2, Math.floor(elapsed / page.phaseSeconds))
            if (b !== page.block && page.timeLeft > 0) {
                page.startBlock(b)
                page.shownMs = Date.now()
            }
            if (page.timeLeft <= 0)
                page.finish()
        }
    }

    focus: true
    Keys.onPressed: (event) => {
        if (page.phase !== 1)
            return
        if (event.key === Qt.Key_Left || event.key === Qt.Key_A)
            page.answer(true)
        else if (event.key === Qt.Key_Right || event.key === Qt.Key_D)
            page.answer(false)
        else if (event.key === Qt.Key_Escape)
            page.finish()
        else
            return
        event.accepted = true
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: page.phase

        // ---- Set-up ----
        ActionScaffold {
            primaryText: "Start"
            onPrimaryClicked: page.begin()

            GameHeader {
                gameKey: "tworules"
                statsKey: page.statsKey
                format: v => (v < 0 ? "−" : "") + Math.abs(v).toFixed(0)
                formatAverage: v => (v < 0 ? "−" : "") + Math.abs(v).toFixed(1)
                description: "90 seconds of digits from 1 to 9 (never 5). Where the digit appears tells you the rule. "
                             + "A right answer scores +1, a wrong one −1."
            }

            SectionCard {
                title: "The rules"
                Repeater {
                    model: [
                        "Top band: odd ← or even →.",
                        "Bottom band: under 5 ← or over 5 →.",
                        "From 60 seconds, a ring in the middle: prime ← or not prime → (2, 3 and 7 are the primes here).",
                        "For the first 30 seconds the rule changes every two digits; then it changes at random, more often near the end.",
                        "Often the two rules disagree about a digit, to pull you wrong. Keys: ← / → or A / D; Esc ends."
                    ]
                    Label {
                        required property string modelData
                        Layout.fillWidth: true
                        text: "•  " + modelData
                        color: Theme.textMuted
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        // ---- Playing ----
        Item {
            id: play
            ColumnLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.gutter
                anchors.rightMargin: Theme.gutter
                anchors.topMargin: 4
                anchors.bottomMargin: Theme.gutter
                spacing: 10

                PlayHeader {
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    progressText: "#" + (page.answers.length + 1) + "  ·  part " + (page.block + 1) + " / 3"
                    timeLeft: page.timeLeft
                    timeTotal: page.durationSeconds
                    scoreLabel: "Score"
                    scoreText: page.score
                    endEnabled: page.phase === 1
                    onEndClicked: page.finish()
                }

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    Rectangle {
                        id: stage
                        anchors.centerIn: parent
                        width: Math.min(parent.width, 420)
                        height: Math.min(parent.height, 460)
                        radius: Theme.radiusLarge
                        color: Theme.surface

                        readonly property real band: height / 3

                        // Top band: odd or even. The outer bands reach under the middle one so only their outer
                        // corners show rounded.
                        Rectangle {
                            x: 0; y: 0
                            width: parent.width; height: stage.band + radius
                            radius: stage.radius
                            color: Theme.tint(Theme.blue, page.trial && page.trial.rule === 0 ? 0.16 : 0.05)
                            Label {
                                anchors.left: parent.left; anchors.top: parent.top; anchors.margins: 10
                                text: "ODD ←   → EVEN"
                                color: Theme.blue
                                font.pixelSize: 11
                                font.bold: true
                            }
                        }
                        // Middle band: prime or not, from 60 seconds.
                        Rectangle {
                            x: 0; y: stage.band
                            width: parent.width; height: stage.band
                            z: 1
                            color: page.block === 2 ? Qt.tint(Theme.surface, Theme.tint(Theme.orange, page.trial && page.trial.rule === 2 ? 0.14 : 0.04))
                                                    : Theme.surface
                            Label {
                                anchors.left: parent.left; anchors.top: parent.top; anchors.margins: 10
                                visible: page.block === 2
                                text: "PRIME ←   → NOT PRIME"
                                color: Theme.orange
                                font.pixelSize: 11
                                font.bold: true
                            }
                        }
                        // Bottom band: under or over 5.
                        Rectangle {
                            x: 0; y: 2 * stage.band - radius
                            width: parent.width; height: stage.band + radius
                            radius: stage.radius
                            color: Theme.tint(Theme.accent, page.trial && page.trial.rule === 1 ? 0.16 : 0.05)
                            Label {
                                anchors.left: parent.left; anchors.bottom: parent.bottom; anchors.margins: 10
                                text: "UNDER 5 ←   → OVER 5"
                                color: Theme.accent
                                font.pixelSize: 11
                                font.bold: true
                            }
                        }

                        // The digit, in its band; a ring marks the prime rule.
                        Item {
                            z: 2
                            width: parent.width
                            height: stage.band
                            y: page.trial ? (page.trial.rule === 0 ? 0 : page.trial.rule === 2 ? stage.band : 2 * stage.band) : stage.band
                            Rectangle {
                                anchors.centerIn: parent
                                visible: page.trial !== null && page.trial.rule === 2
                                width: Math.min(parent.height * 0.9, 120)
                                height: width
                                radius: width / 2
                                color: "transparent"
                                border.color: Theme.orange
                                border.width: 3
                            }
                            Label {
                                anchors.centerIn: parent
                                text: page.trial ? page.trial.digit : ""
                                font.pixelSize: Math.min(parent.height * 0.62, 72)
                                font.bold: true
                                color: page.trial ? page.ruleColors[page.trial.rule] : Theme.text
                            }
                        }

                        Rectangle {
                            id: flashOverlay
                            z: 3
                            anchors.fill: parent
                            radius: parent.radius
                            color: page.flashColor
                            opacity: 0
                        }
                        // The outline, over the bands.
                        Rectangle {
                            z: 4
                            anchors.fill: parent
                            radius: parent.radius
                            color: "transparent"
                            border.color: Theme.border
                            border.width: 2
                        }
                        SequentialAnimation {
                            id: flash
                            PropertyAction { target: flashOverlay; property: "opacity"; value: 0.2 }
                            NumberAnimation { target: flashOverlay; property: "opacity"; to: 0; duration: 180 }
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 12
                    Repeater {
                        model: [true, false]
                        AbstractButton {
                            id: answerButton
                            required property bool modelData
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            implicitHeight: Math.max(84, Math.min(130, page.height * 0.15))
                            focusPolicy: Qt.NoFocus
                            onPressed: page.answer(modelData)
                            background: Rectangle {
                                radius: Theme.radius
                                color: answerButton.down ? Theme.border : Theme.surfaceHigh
                                border.color: Theme.border
                            }
                            // The labels stay on the buttons: one line per rule.
                            contentItem: ColumnLayout {
                                spacing: 2
                                Label {
                                    Layout.alignment: Qt.AlignHCenter
                                    text: answerButton.modelData ? "←" : "→"
                                    font.pixelSize: 26
                                    font.bold: true
                                }
                                Label {
                                    Layout.alignment: Qt.AlignHCenter
                                    text: answerButton.modelData ? "Odd" : "Even"
                                    color: Theme.blue
                                    font.pixelSize: 13
                                    font.bold: true
                                }
                                Label {
                                    Layout.alignment: Qt.AlignHCenter
                                    text: answerButton.modelData ? "Under 5" : "Over 5"
                                    color: Theme.accent
                                    font.pixelSize: 13
                                    font.bold: true
                                }
                                Label {
                                    Layout.alignment: Qt.AlignHCenter
                                    visible: page.block === 2
                                    text: answerButton.modelData ? "Prime" : "Not prime"
                                    color: Theme.orange
                                    font.pixelSize: 13
                                    font.bold: true
                                }
                            }
                        }
                    }
                }
            }
        }

        // ---- Results ----
        ActionScaffold {
            primaryText: "Play again"
            secondaryText: "Back to set-up"
            onPrimaryClicked: page.begin()
            onSecondaryClicked: page.phase = 0

            ResultHeader {
                label: "Score"
                value: (page.score < 0 ? "−" : "") + Math.abs(page.score)
                highlight: page.newBest
                caption: StatsStore.revision >= 0 && StatsStore.hasScores(page.statsKey)
                         ? "Best " + StatsStore.best(page.statsKey).toFixed(0) : ""
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Right"; value: page.rightCount; valueColor: Theme.accent }
                StatTile { label: "Wrong"; value: page.wrongCount; valueColor: Theme.danger }
                StatTile {
                    label: "Switch cost"
                    value: page.phase === 2 ? (page.switchCost() >= 0 ? "+" : "−") + Math.abs(page.switchCost()) + " ms" : ""
                }
            }

            SectionCard {
                title: "Repeat and switch"
                Repeater {
                    model: [
                        { name: "Rule repeated", list: page.answers.filter(a => !a.switched) },
                        { name: "Rule switched", list: page.answers.filter(a => a.switched) },
                        { name: "Rules disagree", list: page.answers.filter(a => a.incongruent) }
                    ]
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 10
                        Label { Layout.fillWidth: true; text: modelData.name; elide: Text.ElideRight }
                        Label { text: modelData.list.length + " digits"; color: Theme.textMuted; font.pixelSize: 12 }
                        Label { Layout.preferredWidth: 56; horizontalAlignment: Text.AlignRight; text: page.accuracy(modelData.list); font.bold: true }
                        Label {
                            Layout.preferredWidth: 64
                            horizontalAlignment: Text.AlignRight
                            text: page.averageMs(modelData.list) > 0 ? page.averageMs(modelData.list) + " ms" : "–"
                            color: Theme.textMuted
                        }
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: "Times are the average for right answers. The switch cost is how much slower you are when the "
                          + "rule has just changed: the smaller, the better."
                    color: Theme.textMuted
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "By rule"
                Repeater {
                    model: [0, 1, 2]
                    RowLayout {
                        required property int modelData
                        readonly property var list: page.answers.filter(a => a.rule === modelData)
                        Layout.fillWidth: true
                        visible: list.length > 0
                        spacing: 10
                        Label { Layout.fillWidth: true; text: page.ruleNames[modelData]; color: page.ruleColors[modelData]; elide: Text.ElideRight }
                        Label { text: list.length + " digits"; color: Theme.textMuted; font.pixelSize: 12 }
                        Label { Layout.preferredWidth: 56; horizontalAlignment: Text.AlignRight; text: page.accuracy(list); font.bold: true }
                    }
                }
            }

            SectionCard {
                title: "Recent scores"
                LineChart {
                    Layout.fillWidth: true
                    series: StatsStore.revision >= 0 ? [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.blue }] : []
                }
            }
        }
    }
}
