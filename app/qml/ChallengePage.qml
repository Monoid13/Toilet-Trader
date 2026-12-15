import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    required property string mode
    readonly property var game: GameCatalog.find(mode)
    title: game ? game.name : ""
    background: PageBackground {}
    readonly property int duration: mode === "imc" ? 120 : mode === "sig" ? 240 : 180
    readonly property bool mixed: ["imc", "sig", "drw"].includes(mode)
    readonly property var instructions: ({
        routes: "Count paths through a point by multiplying the ways to get there by the ways to finish. To avoid it, subtract that count from all paths.",
        samples: "Count subsets of each colour. Multiply those counts and divide by the number of ways to draw the whole sample.",
        logic: "A gap of one place means consecutive finishes. Join clues at a shared runner, then fit the line into four positions.",
        imc: "Start with five Route Count problems, then switch to five Logic Line puzzles. Aim for 12 seconds each.",
        sig: "Start with five Sample Space problems, then apply counting to five Route Count problems. Aim for 24 seconds each.",
        drw: "Start with five Logic Line puzzles, then switch to five Sample Space problems. Aim for 18 seconds each."
    })

    property int phase: 0
    readonly property bool inGame: phase === 1
    property var paper: []
    property var answers: []
    readonly property var question: paper[answers.length] || null
    property int score: 0
    property bool newBest: false
    property double deadline: 0
    property real remaining: duration

    GameKit { id: kit }
    function handleBack() {
        if (!inGame)
            return false
        phase = 0
        return true
    }
    function begin() {
        paper = kit.challengePaper(mode)
        answers = []
        score = 0
        remaining = duration
        deadline = Date.now() + duration * 1000
        phase = 1
        forceActiveFocus()
    }
    function finish() {
        if (!inGame)
            return
        phase = 2
        results.scrollToTop()
        newBest = StatsStore.record(mode, score, {
            right: score, skipped: answers.filter(a => a === -1).length,
            unreached: paper.length - answers.length
        })
    }
    function roundScore(offset) {
        let count = 0
        for (let i = offset; i < offset + 5 && i < answers.length; ++i)
            if (paper[i].correct === answers[i])
                ++count
        return count + " / 5"
    }
    function submit(choice) {
        if (!inGame || !question)
            return
        if (Date.now() >= deadline) {
            finish()
            return
        }
        if (question.correct === choice)
            ++score
        answers = answers.concat([choice])
        if (answers.length === paper.length)
            finish()
    }

    Timer {
        running: page.inGame
        interval: 100
        repeat: true
        onTriggered: {
            page.remaining = Math.max(0, (page.deadline - Date.now()) / 1000)
            if (!page.remaining)
                page.finish()
        }
    }
    Keys.onPressed: event => {
        if (!page.inGame || event.isAutoRepeat)
            return
        if (event.key >= Qt.Key_1 && event.key <= Qt.Key_4)
            page.submit(event.key - Qt.Key_1)
        else if (event.key === Qt.Key_Tab)
            page.submit(-1)
        else if (event.key === Qt.Key_Escape)
            page.finish()
        else
            return
        event.accepted = true
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: page.phase

        ActionScaffold {
            primaryText: "Start"
            onPrimaryClicked: page.begin()
            GameHeader {
                gameKey: page.mode
                statsKey: page.mode
                format: v => v.toFixed(0) + " / 10"
                description: "10 questions in " + (page.duration / 60)
                             + " minutes. One point for each correct answer. Skip to move on. Review every solution at the end."
            }
            SectionCard {
                title: page.mixed ? "Two rounds, one clock" : "How to solve it"
                Label {
                    Layout.fillWidth: true
                    text: page.instructions[page.mode] || ""
                    color: Theme.text
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    visible: page.mixed
                    text: "Unofficial practice. Questions and timings are original to Toilet Trader."
                    color: Theme.textMuted
                    wrapMode: Text.WordWrap
                }
            }
        }

        Item {
            ColumnLayout {
                anchors.centerIn: parent
                width: Math.min(parent.width - 2 * Theme.gutter, Theme.maxContentWidth)
                height: parent.height - Theme.gutter
                spacing: 8
                PlayHeader {
                    progressText: "Q " + Math.min(page.answers.length + 1, 10) + " / 10"
                    timeTotal: page.duration
                    timeLeft: page.remaining
                    scoreLabel: page.mixed ? "" : "Right"
                    scoreText: page.mixed ? "" : String(page.score)
                    onEndClicked: page.finish()
                }
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    color: Theme.accent
                    font.bold: true
                    text: page.question ? (page.mixed ? "Round " + (page.answers.length < 5 ? 1 : 2) + "  ·  " : "")
                                          + page.question.kind : ""
                }
                Label {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 60
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    text: page.question ? page.question.prompt : ""
                    color: Theme.text
                    wrapMode: Text.WordWrap
                    font.pixelSize: Math.max(17, Math.min(23, page.width * 0.052))
                    fontSizeMode: Text.Fit
                    minimumPixelSize: 12
                }
                GridLayout {
                    columns: 2
                    Layout.fillWidth: true
                    uniformCellWidths: true
                    Repeater {
                        model: 4
                        AccentButton {
                            required property int index
                            focusPolicy: Qt.NoFocus
                            variant: "tonal"
                            text: page.question ? (Theme.usesOnScreenKeypad || page.width < 390 ? "" : (index + 1) + "   ·   ")
                                                  + page.question.choices[index] : ""
                            onClicked: page.submit(index)
                        }
                    }
                }
                AccentButton {
                    focusPolicy: Qt.NoFocus
                    variant: "text"
                    text: Theme.usesOnScreenKeypad ? "Skip" : "Skip  ·  Tab"
                    onClicked: page.submit(-1)
                }
            }
        }

        ActionScaffold {
            id: results
            primaryText: "Play again"
            secondaryText: "Back to set-up"
            onPrimaryClicked: page.begin()
            onSecondaryClicked: page.phase = 0
            ResultHeader {
                label: "Score out of 10"
                value: page.score
                highlight: page.newBest
                caption: page.answers.filter(a => a >= 0).length + " of 10 answered"
            }
            RowLayout {
                Layout.fillWidth: true
                visible: page.mixed
                spacing: 8
                Repeater {
                    model: page.mixed && page.phase === 2 ? [0, 5] : []
                    StatTile {
                        required property int modelData
                        label: page.paper[modelData].kind
                        value: page.roundScore(modelData)
                        valueColor: Theme.accent
                    }
                }
            }
            Repeater {
                model: page.phase === 2 ? page.paper : []
                SectionCard {
                    id: review
                    required property int index
                    required property var modelData
                    readonly property int pick: index < page.answers.length ? page.answers[index] : -2
                    title: (index + 1) + ".  " + modelData.kind
                    Label {
                        Layout.fillWidth: true
                        text: review.modelData.prompt
                        wrapMode: Text.WordWrap
                    }
                    Label {
                        Layout.fillWidth: true
                        text: (review.pick === -2 ? "Not reached" : review.pick === -1 ? "Skipped"
                               : "You chose " + review.modelData.choices[review.pick])
                              + "  ·  Answer " + review.modelData.choices[review.modelData.correct]
                        color: review.pick === review.modelData.correct ? Theme.accent : Theme.warning
                        wrapMode: Text.WordWrap
                    }
                    Label {
                        Layout.fillWidth: true
                        text: review.modelData.working
                        color: Theme.textMuted
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }
}
