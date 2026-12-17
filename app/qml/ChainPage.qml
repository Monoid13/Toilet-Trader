import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep
import "Practice.mjs" as Practice

// Chain Arithmetic: a start number, then one operation at a time; keep the running total and type the end.
Page {
    id: page
    title: "Chain Arithmetic"
    background: PageBackground {}

    property bool newBest: false
    readonly property string statsKey: "chain"
    readonly property bool inGame: game.running
    readonly property var paces: [1500, 1000, 700]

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
        return grade === "correct" ? Theme.accent : grade === "wrong" ? Theme.danger : Theme.textMuted
    }

    // "37  + 15 → 52  × 3 → 156 ..."
    function chainText(c) {
        if (!c || c.steps === undefined)
            return ""
        let s = String(c.start)
        for (let i = 0; i < c.steps.length; ++i)
            s += "   " + c.steps[i].text + " → " + c.steps[i].value
        return s
    }

    readonly property var game: new Practice.ChainGame(Practice.practiceRandom(), page.refresh)
    readonly property var lastChain: game.last || ({})

    Timer {
        id: stepTimer
        onTriggered: page.game.advance()
    }

    function refresh(delay, grade, done) {
        stepTimer.stop()
        gameChanged()
        if (grade === "correct") {
            showFlash.color = Theme.accent
            flash.restart()
        }
        if (delay > 0) {
            stepTimer.interval = delay
            stepTimer.start()
        }
        if (done)
            newBest = StatsStore.record(statsKey, game.score, {
                correct: game.correct, wrong: game.wrong, skipped: game.skipped, pace: game.paceMs
            })
    }

    focus: true
    Keys.onPressed: (event) => {
        if (!game.running)
            return
        const key = event.key
        if (key === Qt.Key_Escape) {
            game.stop()
            event.accepted = true
            return
        }
        // Tab must never move the focus to the app bar mid-game.
        if (key === Qt.Key_Backtab)
            event.accepted = true
        if (game.phase === "reveal") {
            if (key === Qt.Key_Return || key === Qt.Key_Enter || key === Qt.Key_Space) {
                if (!event.isAutoRepeat)
                    game.next()
                event.accepted = true
            } else if (key === Qt.Key_Tab) {
                event.accepted = true
            }
            return
        }
        if (game.phase !== "answer") {
            if (key === Qt.Key_Tab)
                event.accepted = true
            return
        }
        if (key >= Qt.Key_0 && key <= Qt.Key_9)
            game.pressKey(String(key - Qt.Key_0))
        else if (key === Qt.Key_Delete || (key === Qt.Key_Backspace && (event.modifiers & Qt.ControlModifier)))
            game.pressKey("clear")
        else if (key === Qt.Key_Backspace)
            game.pressKey("back")
        else if (key === Qt.Key_Return || key === Qt.Key_Enter) {
            if (!event.isAutoRepeat)
                game.submit()
        } else if (key === Qt.Key_Tab) {
            if (!event.isAutoRepeat)
                game.skip()
        } else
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
                gameKey: "chain"
                statsKey: page.statsKey
                format: v => v.toFixed(0) + " / 12"
                description: "A start number, then one operation at a time flashing past. Keep the running total in "
                             + "your head and type where it ends up. 12 chains of 4, 6 and 8 steps."
            }

            SectionCard {
                title: "Pace"
                ChoiceChips {
                    model: ["Slow (1.5 s)", "Normal (1 s)", "Fast (0.7 s)"]
                    currentIndex: Math.max(0, page.paces.indexOf(game.paceMs))
                    onActivated: (index) => game.paceMs = page.paces[index]
                }
            }

            SectionCard {
                title: "How it goes"
                Repeater {
                    model: [
                        "Chains 1–4: add and subtract two-digit numbers, 4 steps.",
                        "Chains 5–8: also × and ÷ by 2 to 5, 6 steps. Divisions always come out exact.",
                        "Chains 9–12: also × and ÷ by 6 to 9 and three-digit numbers, 8 steps.",
                        "The total always stays between 1 and 999. A wrong answer shows the chain with its running totals."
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
            readonly property bool wide: width > height * 1.2
            readonly property bool compact: height < 500

            GridLayout {
                anchors.fill: parent
                anchors.leftMargin: Theme.gutter
                anchors.rightMargin: Theme.gutter
                anchors.topMargin: 4
                anchors.bottomMargin: Theme.gutter
                columns: play.wide && Theme.usesOnScreenKeypad && game.phase === "answer" ? 2 : 1
                columnSpacing: 24
                rowSpacing: 10

                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    spacing: play.compact ? 6 : 10

                    PlayHeader {
                        progressText: "Chain " + Math.min(game.index + 1, game.total) + " / " + game.total
                                      + "  ·  " + game.stepCount + " steps"
                        progress: game.total > 0 ? (game.index + (game.phase === "reveal" ? 1 : 0)) / game.total : 0
                        scoreLabel: "Right"
                        scoreText: game.score
                        onEndClicked: game.stop()
                    }

                    // The chain going past, one number or step at a time.
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.minimumHeight: 80
                        visible: game.phase !== "reveal"
                        radius: Theme.radius
                        color: Theme.surface
                        border.color: Theme.border

                        ColumnLayout {
                            anchors.centerIn: parent
                            width: parent.width - 24
                            spacing: play.compact ? 4 : 10
                            Label {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: game.phase === "answer" ? "Where does it end up?"
                                      : game.stepIndex < 0 ? "Start" : "Step " + Math.min(game.stepIndex + 1, game.stepCount) + " of " + game.stepCount
                                color: Theme.textMuted
                                font.pixelSize: Theme.fontBody
                            }
                            Label {
                                Layout.fillWidth: true
                                horizontalAlignment: Text.AlignHCenter
                                text: game.phase === "answer" ? "= ?" : game.showText
                                color: game.stepIndex < 0 && game.phase !== "answer" ? Theme.accent : Theme.text
                                font.pixelSize: Math.max(36, Math.min(72, play.width * 0.14, play.height * 0.14))
                                font.bold: true
                            }
                            Row {
                                Layout.alignment: Qt.AlignHCenter
                                spacing: 6
                                Repeater {
                                    model: game.stepCount
                                    Rectangle {
                                        required property int index
                                        width: 10
                                        height: 10
                                        radius: 5
                                        color: game.phase === "answer" || index <= game.stepIndex ? Theme.accent : Theme.surfaceHigh
                                        border.color: Theme.border
                                    }
                                }
                            }
                        }
                        // A tinted overlay flashes after a right answer.
                        Rectangle {
                            id: showFlash
                            anchors.fill: parent
                            radius: parent.radius
                            opacity: 0
                        }
                        SequentialAnimation {
                            id: flash
                            PropertyAction { target: showFlash; property: "opacity"; value: 0.3 }
                            PauseAnimation { duration: 140 }
                            NumberAnimation { target: showFlash; property: "opacity"; to: 0; duration: 220 }
                        }
                    }

                    Rectangle {
                        id: answerBox
                        Layout.fillWidth: true
                        visible: game.phase === "answer"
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
                                text: game.input === "" ? (Theme.usesOnScreenKeypad ? "Answer" : "Type your answer") : game.input
                                color: game.input === "" ? Theme.textMuted : Theme.text
                                font.pixelSize: Math.min(28, answerBox.height * 0.5)
                                font.bold: game.input !== ""
                            }
                            TypingCaret {
                                anchors.verticalCenter: parent.verticalCenter
                                active: game.input !== ""
                                fontSize: answerText.font.pixelSize
                            }
                        }
                    }

                    KeyHints {
                        visible: !Theme.usesOnScreenKeypad && game.phase === "answer"
                    }

                    // After a wrong or skipped answer: the chain with its running totals.
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        visible: game.phase === "reveal"
                        radius: Theme.radius
                        color: Theme.surface
                        border.color: page.gradeColor(page.lastChain.grade)
                        border.width: 2

                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 12
                            spacing: 6
                            Label {
                                Layout.fillWidth: true
                                text: page.lastChain.grade === "skipped" ? "Skipped" : "✕ It ends at " + page.lastChain.answer
                                color: page.gradeColor(page.lastChain.grade)
                                font.pixelSize: 16
                                font.bold: true
                            }
                            Label {
                                Layout.fillWidth: true
                                visible: (page.lastChain.given || "") !== ""
                                text: "You: " + (page.lastChain.given || "")
                                color: Theme.danger
                                font.pixelSize: Theme.fontBody
                            }
                            Flickable {
                                id: chainList
                                Layout.fillWidth: true
                                Layout.fillHeight: true
                                contentWidth: width
                                contentHeight: chainColumn.implicitHeight
                                clip: true
                                boundsBehavior: Flickable.StopAtBounds
                                ScrollIndicator.vertical: ScrollIndicator {}
                                ColumnLayout {
                                    id: chainColumn
                                    width: chainList.width
                                    spacing: 2
                                    RowLayout {
                                        Layout.fillWidth: true
                                        Label { Layout.fillWidth: true; text: "Start"; color: Theme.textMuted; font.pixelSize: Theme.fontBody }
                                        Label { text: page.lastChain.start !== undefined ? page.lastChain.start : ""; font.bold: true; font.pixelSize: Theme.fontBody }
                                    }
                                    Repeater {
                                        model: game.phase === "reveal" && page.lastChain.steps !== undefined ? page.lastChain.steps : []
                                        RowLayout {
                                            required property var modelData
                                            Layout.fillWidth: true
                                            Label { Layout.fillWidth: true; text: modelData.text; font.pixelSize: Theme.fontBody }
                                            Label { text: "→  " + modelData.value; color: Theme.accent; font.bold: true; font.pixelSize: Theme.fontBody }
                                        }
                                    }
                                }
                            }
                            AccentButton {
                                Layout.fillWidth: true
                                implicitHeight: 44
                                focusPolicy: Qt.NoFocus
                                text: game.index + 1 >= game.total ? "See results" : "Continue"
                                onClicked: game.next()
                            }
                        }
                    }
                }

                AnswerKeypad {
                    visible: Theme.usesOnScreenKeypad && game.phase === "answer"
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
                label: "Right out of 12"
                value: game.score
                highlight: page.newBest
                caption: StatsStore.revision >= 0 ? "Best " + StatsStore.best(page.statsKey).toFixed(0) : ""
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Right"; value: game.correct; valueColor: Theme.accent }
                StatTile { label: "Wrong"; value: game.wrong; valueColor: Theme.danger }
                StatTile { label: "Skipped"; value: game.skipped }
            }

            SectionCard {
                title: "Review"
                visible: game.review.length > 0
                spacing: 10
                Repeater {
                    model: game.review
                    ColumnLayout {
                        id: chainItem
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 2
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: chainItem.modelData.number + ".  Ends at " + chainItem.modelData.answer
                                font.pixelSize: Theme.fontBody
                                font.bold: true
                            }
                            Label {
                                text: chainItem.modelData.grade === "skipped" ? "skipped"
                                      : (chainItem.modelData.grade === "correct" ? "✓ " : "you: ") + chainItem.modelData.given
                                color: page.gradeColor(chainItem.modelData.grade)
                                font.bold: chainItem.modelData.grade !== "skipped"
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: page.chainText(chainItem.modelData)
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
