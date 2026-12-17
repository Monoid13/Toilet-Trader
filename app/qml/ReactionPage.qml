import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep
import "Practice.mjs" as Practice

// Reaction Time: the panel turns green after an unpredictable wait; tap (or press Space) as fast as you can.
// Five rounds, averaged. Tapping before green restarts the round.
Page {
    id: page
    title: "Reaction Time"
    background: PageBackground {}

    readonly property string statsKey: "reaction"
    readonly property int rounds: 5

    // 0 set-up, 1 playing, 2 results
    property int phase: 0
    readonly property bool inGame: phase === 1
    property bool newBest: false

    // In play: "wait" (dark, waiting for green), "go" (green), "early" (tapped too soon), "done" (showing a time)
    property string state_: "wait"
    property double goMs: 0
    property var times: []
    property int falseStarts: 0
    property int lastMs: 0
    readonly property real average: times.length ? times.reduce((s, t) => s + t, 0) / times.length : 0
    readonly property int points: Practice.reactionPoints(average)

    function handleBack() {
        if (phase === 1) {
            wait.stop()
            pause.stop()
            phase = 0
            return true
        }
        return false
    }

    function begin() {
        newBest = false
        times = []
        falseStarts = 0
        phase = 1
        armRound()
        page.forceActiveFocus()
    }

    function armRound() {
        state_ = "wait"
        wait.interval = Practice.reactionDelay(kit)
        wait.restart()
    }

    function tap() {
        if (phase !== 1)
            return
        if (state_ === "wait") {
            wait.stop()
            falseStarts += 1
            state_ = "early"
            pause.restart()
        } else if (state_ === "go") {
            lastMs = Date.now() - goMs
            const t = times.slice()
            t.push(lastMs)
            times = t
            state_ = "done"
            pause.restart()
        }
    }

    function afterPause() {
        if (state_ === "done" && times.length >= rounds) {
            phase = 2
            newBest = StatsStore.record(statsKey, points, { averageMs: average, falseStarts: falseStarts })
            return
        }
        armRound()
    }

    readonly property var kit: Practice.practiceRandom()

    Timer {
        id: wait
        onTriggered: {
            page.state_ = "go"
            page.goMs = Date.now()
        }
    }

    Timer {
        id: pause
        interval: 1200
        onTriggered: page.afterPause()
    }

    focus: true
    Keys.onPressed: (event) => {
        if (page.phase !== 1)
            return
        if (event.key === Qt.Key_Space || event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            if (!event.isAutoRepeat)
                page.tap()
            event.accepted = true
        }
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: page.phase

        // ---- Set-up ----
        ActionScaffold {
            primaryText: "Start"
            onPrimaryClicked: page.begin()

            GameHeader {
                gameKey: "reaction"
                statsKey: page.statsKey
                format: v => v.toFixed(0) + " / 100"
                description: "The panel turns green after an unpredictable wait: tap it (or press Space) as fast as "
                             + "you can. Five rounds, averaged. Tapping before green restarts the round, so there is "
                             + "no gaming the wait."
            }

            SectionCard {
                title: "Scoring"
                Label {
                    Layout.fillWidth: true
                    text: "Points come from your average: 100 at 200 ms or faster, one fewer for every 3 ms over that, "
                          + "and 0 at 500 ms. Most people average 250-300 ms on a phone; touch screens and mice add a "
                          + "little delay of their own."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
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
                    progressText: "Round " + Math.min(page.times.length + 1, page.rounds) + " / " + page.rounds
                    progress: page.times.length / page.rounds
                    scoreLabel: "Avg"
                    scoreText: page.times.length ? Math.round(page.average) + " ms" : "–"
                    endVisible: false
                }

                AbstractButton {
                    id: panel
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    focusPolicy: Qt.NoFocus
                    onPressed: page.tap()
                    background: Rectangle {
                        radius: Theme.radiusLarge
                        color: page.state_ === "go" ? "#22B573" : page.state_ === "early" ? Theme.tint(Theme.danger, 0.35)
                               : Theme.surfaceHigh
                        border.color: Theme.border
                    }
                    contentItem: ColumnLayout {
                        spacing: 8
                        Item { Layout.fillHeight: true }
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: page.state_ === "go" ? "Tap!" : page.state_ === "early" ? "Too soon!"
                                  : page.state_ === "done" ? page.lastMs + " ms" : "Wait for green…"
                            color: page.state_ === "go" ? "#04130C" : Theme.text
                            font.pixelSize: 40
                            font.bold: true
                        }
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: page.state_ === "early" ? "The round starts again." : page.state_ === "wait" ? "Tap only when it turns green" : ""
                            color: Theme.textMuted
                            font.pixelSize: 14
                        }
                        Item { Layout.fillHeight: true }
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
                label: "Average reaction"
                value: Math.round(page.average) + " ms"
                highlight: page.newBest
                caption: page.points + " / 100 points"
                         + (StatsStore.revision >= 0 && StatsStore.hasScores(page.statsKey)
                            ? "  ·  best " + StatsStore.best(page.statsKey).toFixed(0) : "")
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Fastest"; value: page.times.length ? Math.min(...page.times) + " ms" : "–"; valueColor: Theme.accent }
                StatTile { label: "Slowest"; value: page.times.length ? Math.max(...page.times) + " ms" : "–" }
                StatTile { label: "Too soon"; value: page.falseStarts; valueColor: page.falseStarts > 0 ? Theme.danger : Theme.text }
            }

            SectionCard {
                title: "Rounds"
                Repeater {
                    model: page.times
                    RowLayout {
                        required property int modelData
                        required property int index
                        Layout.fillWidth: true
                        Label { Layout.fillWidth: true; text: "Round " + (index + 1) }
                        Label { text: modelData + " ms"; font.bold: true }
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
