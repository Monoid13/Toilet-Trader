import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Fair Price: 20 bets in 10 minutes, no going back. Pick the fair price (the expected payoff) of each bet from five
// prices. +1 for the right one; −1 for a wrong one with negative marking; 0 for a skip.
Page {
    id: page
    title: "Fair Price"
    background: PageBackground {}

    property bool negativeMarking: true
    readonly property string statsKey: negativeMarking ? "fairprice" : "fairprice-nopenalty"
    readonly property int durationSeconds: kit.fairPriceSeconds()
    readonly property int paceSeconds: 30

    // 0 set-up, 1 playing, 2 results
    property int phase: 0
    readonly property bool inGame: phase === 1
    onInGameChanged: if (!inGame) TopicLog.flush()
    property bool newBest: false

    property var paper: []
    property int index: 0
    readonly property var bet: paper.length > index ? paper[index] : null
    property double startMs: 0
    property double shownMs: 0
    property real timeLeft: durationSeconds
    // Per bet answered or skipped: { pick (−1 for a skip), right, ms, i (the bet's index) }
    property var answers: []
    readonly property int rightCount: answers.filter(a => a.right).length
    readonly property int skippedCount: answers.filter(a => a.pick < 0).length
    readonly property int wrongCount: answers.length - rightCount - skippedCount
    readonly property int score: rightCount - (negativeMarking ? wrongCount : 0)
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
        paper = kit.fairPricePaper()
        index = 0
        answers = []
        startMs = Date.now()
        shownMs = startMs
        timeLeft = durationSeconds
        phase = 1
        tick.restart()
        page.forceActiveFocus()
    }

    function choose(i) {
        if (phase !== 1 || !bet || i >= bet.choices.length)
            return
        const now = Date.now()
        const ok = i === bet.correct
        const a = answers.slice()
        kit.answered(index, i)
        a.push({ pick: i, right: ok, ms: now - shownMs, i: index })
        answers = a
        flashColor = i < 0 ? Theme.textMuted : ok ? Theme.accent : Theme.danger
        flash.restart()
        shownMs = now
        if (index + 1 < paper.length)
            index = index + 1
        else
            finish()
    }

    function finish() {
        if (phase !== 1)
            return
        tick.stop()
        phase = 2
        newBest = StatsStore.record(statsKey, score, {
            right: rightCount, wrong: wrongCount, skipped: skippedCount, negative: negativeMarking
        })
    }

    function tierAccuracy(tier) {
        const list = answers.filter(a => paper[a.i].tier === tier)
        return list.length ? list.filter(a => a.right).length + " / " + list.length : "–"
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
        // 1-5 or A-E pick a price; Tab or Space skips.
        if (event.key >= Qt.Key_1 && event.key <= Qt.Key_5)
            page.choose(event.key - Qt.Key_1)
        else if (event.key >= Qt.Key_A && event.key <= Qt.Key_E)
            page.choose(event.key - Qt.Key_A)
        else if (event.key === Qt.Key_Tab || event.key === Qt.Key_Space)
            page.choose(-1)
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
                gameKey: "fairprice"
                statsKey: page.statsKey
                format: v => (v < 0 ? "−" : "") + Math.abs(v).toFixed(0) + " / 20"
                formatAverage: v => (v < 0 ? "−" : "") + Math.abs(v).toFixed(1)
                description: "20 bets in 10 minutes, no going back. Each bet is a game on dice, cards, coins or a "
                             + "bag of balls and what it pays. Pick its fair price, the payoff you expect on average, "
                             + "from five prices."
            }

            SectionCard {
                title: "Options"
                Switch {
                    Layout.fillWidth: true
                    text: "Negative marking"
                    checked: page.negativeMarking
                    onToggled: page.negativeMarking = checked
                }
                Label {
                    Layout.fillWidth: true
                    text: page.negativeMarking
                          ? "Right +1, wrong −1, skipped 0. A guess costs you: skip what you can't price."
                          : "Right +1, wrong and skipped 0."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "What comes up"
                Repeater {
                    model: [
                        "Bets 1–7 pay a fixed amount on an event: two dice totalling 10 or more, two cards the same colour, coins, cards of a group or suit.",
                        "Bets 8–14 pay a varying amount: the difference or the smaller of two dice, call-like payoffs such as $4 a point above 8, a bet that can lose, balls drawn from a bag.",
                        "Bets 15–20 add conditioning and choices: a price after one die is seen, keep the roll or take a fixed amount, roll until high, pay to reroll.",
                        "The wrong prices come from real mistakes: with replacement instead of without, the complement, forgetting the strike, ignoring what you were told.",
                        "A negative price means you should be paid to take the bet. Keys: 1–5 or A–E answer, Tab skips, Esc ends."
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
                    progressText: "Bet " + Math.min(page.index + 1, page.paper.length) + " / " + page.paper.length
                    timeLeft: page.timeLeft
                    timeTotal: page.durationSeconds
                    onEndClicked: page.finish()
                    Label { text: "✓ " + page.rightCount; color: Theme.accent; font.bold: true }
                    Label { text: "✕ " + page.wrongCount; color: Theme.danger; font.bold: true }
                    Label { text: "» " + page.skippedCount; color: Theme.textMuted; font.bold: true }
                }

                // Pace: where you are against 30 seconds a bet.
                Label {
                    Layout.fillWidth: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    readonly property real target: (page.durationSeconds - page.timeLeft) / page.paceSeconds
                    readonly property int ahead: page.index - Math.floor(target)
                    text: (page.bet ? page.bet.kindName.toUpperCase() + "   ·   " : "")
                          + (ahead >= 0 ? "On pace (+" + ahead + ")" : "Behind pace by " + (-ahead))
                    color: ahead >= 0 ? Theme.textMuted : Theme.orange
                    font.pixelSize: 12
                }

                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    Layout.minimumHeight: 90
                    radius: Theme.radius
                    color: Theme.surface
                    border.color: Theme.border

                    Label {
                        anchors.centerIn: parent
                        width: parent.width - 32
                        horizontalAlignment: Text.AlignHCenter
                        text: page.bet ? page.bet.prompt : ""
                        wrapMode: Text.WordWrap
                        font.pixelSize: Math.max(17, Math.min(24, play.width / 22))
                        color: Theme.text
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
                        PropertyAction { target: feedbackFlash; property: "opacity"; value: 0.3 }
                        PauseAnimation { duration: 100 }
                        NumberAnimation { target: feedbackFlash; property: "opacity"; to: 0; duration: 220 }
                    }
                }

                // Five prices, then Skip: one per row on phones and narrow windows, three to a row along the bottom
                // on desktop.
                GridLayout {
                    id: choiceGrid
                    readonly property bool rows3: Theme.desktop && play.width >= 560
                    Layout.fillWidth: true
                    Layout.fillHeight: false
                    Layout.maximumWidth: rows3 ? Theme.maxContentWidth : 480
                    Layout.preferredHeight: rows3 ? Math.max(120, Math.min(190, play.height * 0.24))
                                                  : Math.max(280, Math.min(400, play.height * 0.5))
                    Layout.alignment: Qt.AlignHCenter
                    columns: rows3 ? 3 : 1
                    rowSpacing: play.height < 520 ? 6 : 8
                    columnSpacing: 8

                    Repeater {
                        model: page.bet ? page.bet.choices : []
                        AbstractButton {
                            id: choice
                            required property string modelData
                            required property int index
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.preferredWidth: 1
                            Layout.minimumHeight: 44
                            focusPolicy: Qt.NoFocus
                            onClicked: page.choose(index)
                            background: Rectangle {
                                radius: 12
                                color: choice.down ? Theme.border : Theme.surface
                                border.color: Theme.border
                            }
                            contentItem: RowLayout {
                                spacing: 12
                                Rectangle {
                                    Layout.leftMargin: 10
                                    implicitWidth: 30
                                    implicitHeight: 30
                                    radius: 15
                                    color: Theme.tint(Theme.accent, 0.15)
                                    Label {
                                        anchors.centerIn: parent
                                        text: "ABCDE"[choice.index]
                                        color: Theme.accent
                                        font.bold: true
                                        font.pixelSize: 14
                                    }
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: choice.modelData
                                    font.pixelSize: Math.max(18, Math.min(24, choice.height * 0.42))
                                    font.bold: true
                                    color: Theme.text
                                    elide: Text.ElideRight
                                }
                            }
                        }
                    }

                    AccentButton {
                        Layout.fillWidth: true
                        Layout.fillHeight: choiceGrid.rows3
                        Layout.preferredWidth: 1
                        Layout.minimumHeight: 44
                        implicitHeight: 44
                        outlined: true
                        cornerRadius: choiceGrid.rows3 ? 12 : Math.min(height / 2, 26)
                        font.pixelSize: 15
                        focusPolicy: Qt.NoFocus
                        text: "Skip"
                        onClicked: page.choose(-1)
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
                label: page.negativeMarking ? "Score out of 20 (negative marking)" : "Score out of 20"
                value: (page.score < 0 ? "−" : "") + Math.abs(page.score)
                highlight: page.newBest
                caption: StatsStore.revision >= 0 && StatsStore.hasScores(page.statsKey)
                         ? "Best " + StatsStore.best(page.statsKey).toFixed(0) : ""
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Right"; value: page.rightCount; valueColor: Theme.accent }
                StatTile { label: "Wrong"; value: page.wrongCount; valueColor: Theme.danger }
                StatTile { label: "Skipped"; value: page.skippedCount }
            }
            RowLayout {
                spacing: 10
                StatTile { label: "Fixed payouts"; value: page.tierAccuracy(1) }
                StatTile { label: "Varying payouts"; value: page.tierAccuracy(2) }
                StatTile { label: "Conditioning"; value: page.tierAccuracy(3) }
            }
            RowLayout {
                spacing: 10
                StatTile { label: "Reached"; value: page.answers.length + " / " + page.paper.length }
                StatTile {
                    label: "Sec / bet"
                    value: page.answers.length ? (page.answers.reduce((s, a) => s + a.ms, 0) / 1000 / page.answers.length).toFixed(1) : "–"
                }
            }

            SectionCard {
                title: "Wrong and skipped"
                visible: page.rightCount < page.answers.length
                spacing: 12
                Repeater {
                    model: page.answers.filter(a => !a.right).map(a => ({ a: a, b: page.paper[a.i], n: a.i + 1 }))
                    ColumnLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 2
                        Label {
                            Layout.fillWidth: true
                            text: modelData.n + ".  " + modelData.b.prompt
                            wrapMode: Text.WordWrap
                            font.pixelSize: 13
                        }
                        Label {
                            Layout.fillWidth: true
                            text: "Fair " + modelData.b.fair + "   ·   you: "
                                  + (modelData.a.pick < 0 ? "skipped"
                                                          : modelData.b.choices[modelData.a.pick] + " (" + modelData.b.mistakes[modelData.a.pick] + ")")
                            color: modelData.a.pick < 0 ? Theme.textMuted : Theme.warning
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData.b.working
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
                    series: StatsStore.revision >= 0 ? [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.warning }] : []
                }
            }
        }
    }
}
