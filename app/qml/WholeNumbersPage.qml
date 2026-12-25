import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Whole Numbers: 15 puzzles in 8 minutes with whole-number answers. Type the answer; +1 if right, and skipping
// costs nothing.
Page {
    id: page
    title: "Whole Numbers"
    background: PageBackground {}

    readonly property string statsKey: "wholenumbers"
    readonly property int durationSeconds: kit.wholeNumbersSeconds()

    // 0 set-up, 1 playing, 2 results
    property int phase: 0
    readonly property bool inGame: phase === 1
    onInGameChanged: if (!inGame) TopicLog.flush()
    property bool newBest: false

    property var paper: []
    property int index: 0
    readonly property var puzzle: paper.length > index ? paper[index] : null
    property string input: ""
    property double startMs: 0
    property real timeLeft: durationSeconds
    // Per puzzle reached: { given ("" for a skip), right, i (the puzzle's index) }
    property var answers: []
    readonly property int rightCount: answers.filter(a => a.right).length
    readonly property int skippedCount: answers.filter(a => a.given === "").length
    readonly property var last: answers.length > 0 ? answers[answers.length - 1] : null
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
        paper = kit.wholeNumbersPaper()
        index = 0
        input = ""
        answers = []
        startMs = Date.now()
        timeLeft = durationSeconds
        phase = 1
        tick.restart()
        page.forceActiveFocus()
    }

    function record(given) {
        if (phase !== 1 || !puzzle)
            return
        const ok = given !== "" && String(Number(given)) === puzzle.answer
        const a = answers.slice()
        kit.answered(index, -1, given.replace("-", "−"))
        a.push({ given: given, right: ok, i: index })
        answers = a
        flashColor = given === "" ? Theme.textMuted : ok ? Theme.accent : Theme.danger
        flash.restart()
        input = ""
        if (index + 1 < paper.length)
            index = index + 1
        else
            finish()
    }

    function submit() {
        if (input === "" || input === "-")
            return
        record(input)
    }

    function key(k) {
        if (phase !== 1)
            return
        if (k === "back")
            input = input.slice(0, -1)
        else if (k === "clear")
            input = ""
        else if (k === "-")
            input = input.startsWith("-") ? input.slice(1) : "-" + input
        else if (/^[0-9]$/.test(k) && input.replace("-", "").length < 9)
            input = (input === "0" ? "" : input === "-0" ? "-" : input) + k
    }

    function finish() {
        if (phase !== 1)
            return
        tick.stop()
        phase = 2
        newBest = StatsStore.record(statsKey, rightCount, { right: rightCount, skipped: skippedCount })
    }

    GameKit { id: kit }

    Timer {
        id: tick
        interval: 200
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
        const t = event.text
        if (event.key >= Qt.Key_0 && event.key <= Qt.Key_9)
            page.key(String(event.key - Qt.Key_0))
        else if (t === "-" || t === "−")
            page.key("-")
        else if (event.key === Qt.Key_Delete
                 || (event.key === Qt.Key_Backspace && (event.modifiers & Qt.ControlModifier)))
            page.key("clear")
        else if (event.key === Qt.Key_Backspace)
            page.key("back")
        else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            if (!event.isAutoRepeat)
                page.submit()
        } else if (event.key === Qt.Key_Tab) {
            if (!event.isAutoRepeat)
                page.record("")
        } else if (event.key === Qt.Key_Escape)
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
                gameKey: "wholenumbers"
                statsKey: page.statsKey
                format: v => v.toFixed(0) + " / 15"
                description: "15 puzzles in 8 minutes, no calculator. Every answer is a whole number and every "
                             + "puzzle has exactly one. Type it; a right answer scores 1 and skipping costs nothing."
            }

            SectionCard {
                title: "What comes up"
                Repeater {
                    model: [
                        "1–5: items and costs, two numbers from their sum and product, ages, consecutive numbers, a ratio split.",
                        "6–10: equations like 7x + 11y = 100 in whole numbers, digit puzzles, a missing digit for divisibility, remainders, reversed digits.",
                        "11–15: three kinds of coins, x² − y² = N, small cryptarithms such as AB + BA, counting the solutions of an equation, counting multiples.",
                        "Unless a puzzle says otherwise, every unknown is a whole number of at least 1."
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

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 10

                    PlayHeader {
                        progressText: "Q " + Math.min(page.index + 1, page.paper.length) + " / " + page.paper.length
                                      + (page.puzzle ? "  ·  " + page.puzzle.kindName : "")
                        timeLeft: page.timeLeft
                        timeTotal: page.durationSeconds
                        scoreLabel: "Right"
                        scoreText: page.rightCount
                        onEndClicked: page.finish()
                    }

                    // The previous answer, so a slip is seen straight away.
                    Label {
                        Layout.fillWidth: true
                        visible: page.last !== null
                        text: page.last === null ? ""
                              : (page.last.given === "" ? "Skipped" : page.last.right ? "✓" : "✕")
                                + "  ·  answer " + page.paper[page.last.i].answer
                        color: page.last === null || page.last.given === "" ? Theme.textMuted
                               : page.last.right ? Theme.accent : Theme.danger
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: 60
                        Label {
                            anchors.fill: parent
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            text: page.puzzle ? page.puzzle.prompt : ""
                            wrapMode: Text.WordWrap
                            font.pixelSize: Math.max(16, Math.min(22, play.width * 0.048))
                            fontSizeMode: Text.Fit
                            minimumPixelSize: 13
                            color: Theme.text
                        }
                    }

                    Rectangle {
                        id: answerBox
                        Layout.fillWidth: true
                        implicitHeight: Math.max(48, Math.min(60, play.height * 0.085))
                        radius: 12
                        color: Theme.surface
                        border.color: Theme.accent
                        border.width: 2
                        Row {
                            anchors.centerIn: parent
                            spacing: 3
                            Label {
                                id: answerText
                                text: page.input === "" ? (Theme.usesOnScreenKeypad ? "Answer" : "Type your answer")
                                                        : page.input.replace("-", "−")
                                color: page.input === "" ? Theme.textMuted : Theme.text
                                font.pixelSize: Math.min(28, answerBox.height * 0.5)
                                font.bold: page.input !== ""
                            }
                            TypingCaret {
                                anchors.verticalCenter: parent.verticalCenter
                                active: page.input !== ""
                                fontSize: answerText.font.pixelSize
                            }
                        }
                        Rectangle {
                            id: feedbackFlash
                            anchors.fill: parent
                            radius: parent.radius
                            color: page.flashColor
                            opacity: 0
                        }
                        SequentialAnimation {
                            id: flash
                            PropertyAction { target: feedbackFlash; property: "opacity"; value: 0.4 }
                            PauseAnimation { duration: 140 }
                            NumberAnimation { target: feedbackFlash; property: "opacity"; to: 0; duration: 220 }
                        }
                    }

                    KeyHints {}
                }

                AnswerKeypad {
                    visible: Theme.usesOnScreenKeypad
                    Layout.fillWidth: true
                    Layout.maximumWidth: 480
                    Layout.preferredHeight: Math.max(210, Math.min(320, play.height * 0.42))
                    Layout.alignment: Qt.AlignHCenter
                    rowSpacing: play.height < 420 ? 6 : 8
                    columnSpacing: rowSpacing
                    onKeyTapped: (k) => page.key(k)
                    onSubmitted: page.submit()
                    onSkipped: page.record("")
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
                label: "Score out of 15"
                value: page.rightCount
                highlight: page.newBest
                caption: StatsStore.revision >= 0 && StatsStore.hasScores(page.statsKey)
                         ? "Best " + StatsStore.best(page.statsKey).toFixed(0) : ""
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Right"; value: page.rightCount; valueColor: Theme.accent }
                StatTile { label: "Wrong"; value: page.answers.length - page.rightCount - page.skippedCount; valueColor: Theme.danger }
                StatTile { label: "Skipped"; value: page.skippedCount }
            }

            Repeater {
                model: [1, 2, 3]
                SectionCard {
                    id: tierCard
                    required property int modelData
                    title: "Tier " + modelData + "   ·   "
                           + page.answers.filter(a => a.right && page.paper[a.i].tier === modelData).length + " / 5"
                    spacing: 12
                    Repeater {
                        model: page.paper.map((p, i) => ({ p: p, a: page.answers.find(a => a.i === i), n: i + 1 }))
                                          .filter(x => x.p.tier === tierCard.modelData)
                        ColumnLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            spacing: 2
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.n + ".  " + modelData.p.prompt
                                    wrapMode: Text.WordWrap
                                    font.pixelSize: 13
                                }
                                Label {
                                    text: !modelData.a || modelData.a.given === "" ? "–" : modelData.a.right ? "✓" : "✕"
                                    font.bold: true
                                    color: !modelData.a || modelData.a.given === "" ? Theme.textMuted
                                           : modelData.a.right ? Theme.accent : Theme.danger
                                }
                            }
                            Label {
                                Layout.fillWidth: true
                                text: "Answer " + modelData.p.answer + "   ·   you: "
                                      + (!modelData.a ? "not reached" : modelData.a.given === "" ? "skipped" : modelData.a.given.replace("-", "−"))
                                color: modelData.a && modelData.a.right ? Theme.textMuted : Theme.warning
                                font.pixelSize: 12
                            }
                            Label {
                                Layout.fillWidth: true
                                text: modelData.p.working
                                color: Theme.textMuted
                                font.pixelSize: 12
                                wrapMode: Text.WordWrap
                            }
                        }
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
