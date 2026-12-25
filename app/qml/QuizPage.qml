import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Number sequences (or Harder Sequences), the probability / EV drill or Counting Sprint: a timed set of typed
// answers.
Page {
    id: page
    property string kind: "sequences"
    readonly property bool probability: kind === "probability"
    readonly property bool counting: kind === "counting"
    readonly property bool harder: kind === "sequences-hard"
    // Questions in sentences rather than a row of numbers.
    readonly property bool wordy: probability || counting
    title: probability ? "Probability & EV" : counting ? "Counting Sprint" : harder ? "Harder Sequences" : "Number Sequences"
    background: PageBackground {}

    property bool newBest: false
    readonly property string statsKey: kind
    readonly property bool inGame: game.running

    function handleBack() {
        if (game.running) {
            game.reset()
            return true
        }
        return false
    }

    function begin() {
        newBest = false
        game.start()
        page.forceActiveFocus()
    }

    function gradeColor(grade) {
        return grade === "correct" ? Theme.accent : grade === "close" ? Theme.warning
             : grade === "wrong" ? Theme.danger : Theme.textMuted
    }

    QuizGame {
        id: game
        kind: page.kind
        onAnswered: (grade) => {
            feedbackFlash.color = page.gradeColor(grade)
            flash.restart()
        }
        onGameOver: page.newBest = StatsStore.record(page.statsKey, score, {
            correct: correct, close: close, wrong: wrong, skipped: skipped, seconds: elapsedSeconds
        })
    }

    focus: true
    Keys.onPressed: (event) => {
        if (!game.running)
            return
        const t = event.text
        if (event.key >= Qt.Key_0 && event.key <= Qt.Key_9)
            game.pressKey(String(event.key - Qt.Key_0))
        else if (t === "." || t === ",")
            game.pressKey(".")
        else if (t === "/")
            game.pressKey("/")
        else if (t === "-" || t === "\u2212")
            game.pressKey("-")
        else if (event.key === Qt.Key_Delete
                 || (event.key === Qt.Key_Backspace && (event.modifiers & Qt.ControlModifier)))
            game.pressKey("clear")
        else if (event.key === Qt.Key_Backspace)
            game.pressKey("back")
        else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            if (!event.isAutoRepeat)
                game.submit()
        } else if (event.key === Qt.Key_Tab) {
            if (!event.isAutoRepeat)
                game.skip()
        }
        else if (event.key === Qt.Key_Escape)
            game.stop()
        else
            return
        event.accepted = true
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: game.running ? 1 : game.finished ? 2 : 0

        // ---- Set-up ----
        ActionScaffold {
            primaryText: "Start"
            onPrimaryClicked: page.begin()

            GameHeader {
                gameKey: page.kind
                statsKey: page.statsKey
                format: v => v.toFixed(0) + " / " + game.maxScore
                description: page.counting
                      ? "15 counting problems in 8 minutes, easy to hard: arrangements, committees, grid paths, "
                        + "stars and bars, inclusion-exclusion and derangements. Type the exact whole number; "
                        + "skipping costs nothing."
                      : page.probability
                      ? "12 probability and expected-value questions in 8 minutes. Half are Exact: give "
                        + "percentages to one decimal place, other answers to two. Half are Estimates: a sensible "
                        + "estimate is enough: within 20% (at least 5 points), or 10% for a value, for full marks. Full marks score 2, "
                        + "nearly right scores 1."
                      : page.harder
                      ? "15 harder sequences in 10 minutes. Each rule takes a second look: differences that are "
                        + "Fibonacci numbers or cubes, three sequences taking turns, cycles of three operations, running "
                        + "totals of primes and squares, factorials, products of neighbouring primes and more."
                      : "20 number sequences in 10 minutes. Find the next term. Rules range from second "
                        + "differences to interleaved sequences, recurrences, alternating operations, geometric, primes, digit sums and Collatz."
            }

            SectionCard {
                title: "Key formulas"
                visible: page.counting
                Repeater {
                    model: [
                        "Orders of n things: n!.   Ordered picks: nPk = n! ÷ (n − k)!",
                        "Choices: C(n, k) = n! ÷ (k! (n − k)!)",
                        "Repeated letters: n! ÷ (a! b! …).   Round a table: (n − 1)!",
                        "Right/up grid paths to (a, b): C(a + b, a)",
                        "n identical things to k people: C(n + k − 1, k − 1); at least one each: C(n − 1, k − 1)",
                        "Inclusion-exclusion: |A ∪ B| = |A| + |B| − |A ∩ B|",
                        "Derangements: D(n) = (n − 1)(D(n − 1) + D(n − 2)): 1, 2, 9, 44, 265",
                        "k ones in n bits, none adjacent: C(n − k + 1, k)"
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

            SectionCard {
                visible: !page.counting
                title: page.probability ? "What comes up" : "Tips"
                Label {
                    Layout.fillWidth: true
                    text: page.probability
                          ? "Exact: dice totals, coin-pattern waiting times, reroll games, Kelly betting, fair "
                            + "gambler's ruin, Bayes with counts, card and urn draws, three dice, biased coins, "
                            + "expected maxima and products.\n"
                            + "Estimate: at least one six, birthdays, coin flips and runs, coupon collector, Bayes "
                            + "with rates, aces in a hand, gambler's ruin, the normal curve, matching hats and more.\n"
                            + "Each question says which kind it is. Percentage answers are typed as a number "
                            + "(37.5 for 37.5%)."
                          : page.harder
                          ? "Take the differences, and the differences of those. Then try every second and every "
                            + "third term on its own, a rule using the previous two terms, and squares, cubes, "
                            + "primes and factorials hiding under a small shift. Big jumps usually mean multiplying."
                          : "Look at the differences first, then the differences of those. If they jump about, "
                            + "try odd and even places separately, or a rule using the previous two terms."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }
        }

        // ---- Playing ----
        Item {
            id: play
            readonly property bool wide: width > height * 1.2

            GridLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.gutter
                anchors.rightMargin: Theme.gutter
                anchors.topMargin: 4
                anchors.bottomMargin: Theme.gutter
                columns: play.wide && Theme.usesOnScreenKeypad ? 2 : 1
                columnSpacing: 24
                rowSpacing: 10

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 10

                    PlayHeader {
                        progressText: "Q " + Math.min(game.index + 1, game.total) + " / " + game.total
                                      + (game.topic !== "" ? "  ·  " + game.topic : "")
                        timeLeft: game.timeLeft
                        timeTotal: game.durationSeconds
                        scoreLabel: "Score"
                        scoreText: game.score
                        onEndClicked: game.stop()
                    }

                    // The previous answer, so mistakes are seen straight away.
                    Label {
                        Layout.fillWidth: true
                        visible: game.last.text !== undefined
                        text: game.last.text === undefined ? ""
                              : (game.last.grade === "skipped" ? "Skipped" : game.last.grade === "correct" ? "✓" : game.last.grade === "close" ? "≈ Close" : "✕")
                                + "  ·  answer " + game.last.answer
                        color: page.gradeColor(game.last.grade)
                        font.pixelSize: 12
                        elide: Text.ElideRight
                    }

                    Item {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: 60

                        Label {
                            anchors.centerIn: parent
                            width: parent.width
                            horizontalAlignment: Text.AlignHCenter
                            text: game.question
                            wrapMode: Text.WordWrap
                            font.pixelSize: page.wordy ? Math.max(15, Math.min(20, play.width * 0.045))
                                                       : Math.max(20, Math.min(34, play.width * 0.065))
                            font.bold: !page.wordy
                            fontSizeMode: Text.Fit
                            height: parent.height
                            verticalAlignment: Text.AlignVCenter
                            minimumPixelSize: 13
                            color: Theme.text
                        }
                    }

                    Rectangle {
                        id: feedback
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
                                text: game.input === "" ? (game.percent ? "Answer in % or as a fraction" : (Theme.usesOnScreenKeypad ? "Answer" : "Type your answer"))
                                                        : game.input + (game.percent && game.input.indexOf("/") < 0 ? " %" : "")
                                color: game.input === "" ? Theme.textMuted : Theme.text
                                font.pixelSize: game.input === "" ? Math.min(20, feedback.height * 0.4) : Math.min(28, feedback.height * 0.5)
                                font.bold: game.input !== ""
                            }
                            TypingCaret {
                                anchors.verticalCenter: parent.verticalCenter
                                active: game.input !== ""
                                fontSize: answerText.font.pixelSize
                            }
                        }
                        // A tinted overlay flashes the verdict, so the box keeps its own colour binding.
                        Rectangle {
                            id: feedbackFlash
                            anchors.fill: parent
                            radius: parent.radius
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
                    fractions: page.kind === "probability"
                    Layout.fillWidth: true
                    Layout.fillHeight: play.wide
                    Layout.maximumWidth: play.wide ? play.width * 0.45 : 480
                    Layout.preferredHeight: play.wide ? -1 : Math.max(210, Math.min(320, play.height * 0.42))
                    Layout.alignment: Qt.AlignHCenter
                    rowSpacing: play.height < 420 ? 6 : 8
                    columnSpacing: rowSpacing
                    onKeyTapped: (key) => game.pressKey(key)
                    onSubmitted: game.submit()
                    onSkipped: game.skip()
                }
            }
        }

        // ---- Results ----
        ActionScaffold {
            primaryText: "Play again"
            secondaryText: "Back to set-up"
            onPrimaryClicked: page.begin()
            onSecondaryClicked: game.reset()

            ResultHeader {
                label: "Score out of " + game.maxScore
                value: game.score
                highlight: page.newBest
                caption: StatsStore.revision >= 0 ? "Best " + StatsStore.best(page.statsKey).toFixed(0) : ""
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Correct"; value: game.correct; valueColor: Theme.accent }
                StatTile { visible: page.probability; label: "Close"; value: game.close; valueColor: Theme.warning }
                StatTile { label: "Wrong"; value: game.wrong; valueColor: Theme.danger }
                StatTile { label: "Skipped"; value: game.skipped }
            }

            SectionCard {
                title: "Review"
                spacing: 12
                Repeater {
                    model: game.review
                    ColumnLayout {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        spacing: 3
                        Label {
                            Layout.fillWidth: true
                            text: (index + 1) + ".  " + modelData.text
                            wrapMode: Text.WordWrap
                            font.pixelSize: 14
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                text: "Answer " + modelData.answer
                                color: Theme.accent
                                font.bold: true
                            }
                            Item { Layout.fillWidth: true }
                            Label {
                                text: modelData.grade === "skipped" ? "skipped"
                                      : (modelData.grade === "close" ? "close: " : modelData.grade === "wrong" ? "you: " : "✓ ") + modelData.given
                                color: page.gradeColor(modelData.grade)
                                font.bold: modelData.grade !== "skipped"
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.explanation
                            color: Theme.textMuted
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }
                    }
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
