import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Arrow Game: 60 seconds of five-arrow rows. Answer the way the centre arrow points and ignore the others;
// when the arrows are red, answer the opposite way. +1 for a right answer, −1 for a wrong one.
Page {
    id: page
    title: "Arrow Game"
    background: PageBackground {}

    readonly property string statsKey: "arrows"
    readonly property int durationSeconds: 60

    // 0 set-up, 1 playing, 2 results
    property int phase: 0
    readonly property bool inGame: phase === 1
    property bool newBest: false

    property var trials: []
    property int index: 0
    readonly property var trial: trials.length > index ? trials[index] : null
    property double startMs: 0
    property double shownMs: 0
    property real timeLeft: durationSeconds
    // Per answer: { right, ms, red, congruent }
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

    function begin() {
        newBest = false
        trials = kit.arrowTrials(400)
        index = 0
        answers = []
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
        a.push({ right: ok, ms: now - shownMs, red: trial.red, congruent: trial.centreLeft === trial.flanksLeft })
        answers = a
        flashColor = ok ? Theme.accent : Theme.danger
        flash.restart()
        index = index + 1 < trials.length ? index + 1 : 0
        shownMs = now
    }

    function finish() {
        tick.stop()
        phase = 2
        newBest = StatsStore.record(statsKey, score, { right: rightCount, wrong: wrongCount })
    }

    function averageMs(list) {
        const ok = list.filter(a => a.right)
        return ok.length ? Math.round(ok.reduce((s, a) => s + a.ms, 0) / ok.length) : 0
    }

    function accuracy(list) {
        return list.length ? Math.round(100 * list.filter(a => a.right).length / list.length) + "%" : "–"
    }

    GameKit { id: kit }

    Timer {
        id: tick
        interval: 100
        repeat: true
        onTriggered: {
            page.timeLeft = Math.max(0, page.durationSeconds - (Date.now() - page.startMs) / 1000)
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
                gameKey: "arrows"
                statsKey: page.statsKey
                format: v => v.toFixed(0)
                description: "60 seconds of arrows. Answer the way the centre arrow points and ignore the ones either "
                             + "side of it. When the arrows are red, give the opposite answer. A right answer scores +1, "
                             + "a wrong one −1."
            }

            SectionCard {
                title: "How to play"
                Repeater {
                    model: [
                        "Tap ← or → (or press the arrow keys). The next row comes straight away.",
                        "Half the time the outer arrows point the other way from the centre, to pull you wrong.",
                        "About a third of the rows are red: then answer the opposite of the centre arrow.",
                        "Accuracy first: a wrong answer cancels a right one, so speed only pays while you stay right."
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
                    progressText: "#" + (page.answers.length + 1)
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
                        width: Math.min(parent.width, 560)
                        height: Math.min(parent.height, 240)
                        radius: Theme.radiusLarge
                        color: page.trial && page.trial.red ? Theme.tint(Theme.danger, 0.10) : Theme.surface
                        border.color: page.trial && page.trial.red ? Theme.danger : Theme.border
                        border.width: 2

                        Row {
                            anchors.centerIn: parent
                            spacing: stage.width * 0.02
                            Repeater {
                                model: 5
                                Label {
                                    required property int index
                                    readonly property bool pointsLeft: index === 2 ? (page.trial ? page.trial.centreLeft : true)
                                                                             : (page.trial ? page.trial.flanksLeft : true)
                                    text: pointsLeft ? "←" : "→"
                                    color: page.trial && page.trial.red ? Theme.danger : Theme.text
                                    font.pixelSize: Math.min(stage.width / 7.5, stage.height * 0.55)
                                    font.bold: true
                                }
                            }
                        }

                        Rectangle {
                            id: flashOverlay
                            anchors.fill: parent
                            radius: parent.radius
                            color: page.flashColor
                            opacity: 0
                        }
                        SequentialAnimation {
                            id: flash
                            PropertyAction { target: flashOverlay; property: "opacity"; value: 0.22 }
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
                            implicitHeight: Math.max(72, Math.min(120, page.height * 0.14))
                            focusPolicy: Qt.NoFocus
                            onPressed: page.answer(modelData)
                            background: Rectangle {
                                radius: Theme.radius
                                color: answerButton.down ? Theme.border : Theme.surfaceHigh
                                border.color: Theme.border
                            }
                            contentItem: Label {
                                text: answerButton.modelData ? "←" : "→"
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                                font.pixelSize: 40
                                font.bold: true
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
                value: page.score
                highlight: page.newBest
                caption: StatsStore.revision >= 0 && StatsStore.hasScores(page.statsKey)
                         ? "Best " + StatsStore.best(page.statsKey).toFixed(0) : ""
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Right"; value: page.rightCount; valueColor: Theme.accent }
                StatTile { label: "Wrong"; value: page.wrongCount; valueColor: Theme.danger }
                StatTile { label: "Accuracy"; value: page.accuracy(page.answers) }
            }

            SectionCard {
                title: "Where it went wrong"
                Repeater {
                    model: [
                        { name: "Outer arrows agree", list: page.answers.filter(a => a.congruent && !a.red) },
                        { name: "Outer arrows disagree", list: page.answers.filter(a => !a.congruent && !a.red) },
                        { name: "Red (answer the opposite)", list: page.answers.filter(a => a.red) }
                    ]
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 10
                        Label { Layout.fillWidth: true; text: modelData.name; elide: Text.ElideRight }
                        Label { text: modelData.list.length + " rows"; color: Theme.textMuted; font.pixelSize: 12 }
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
                    text: "Times are the average for right answers. Most people slow down when the outer arrows disagree, "
                          + "and slow down more on red rows: the gap is the cost of overriding the first impulse."
                    color: Theme.textMuted
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "Recent scores"
                LineChart {
                    Layout.fillWidth: true
                    series: StatsStore.revision >= 0 ? [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.accent }] : []
                }
            }
        }
    }
}
