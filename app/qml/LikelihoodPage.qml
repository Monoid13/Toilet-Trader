import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Likelihood List: put five events in order from most to least likely. Eight rounds; the chances sit closer
// together as the game goes on. Each pair of events in the right order scores a point, 10 a round.
Page {
    id: page
    title: "Likelihood List"
    background: PageBackground {}

    readonly property string statsKey: "likelihood"
    readonly property int durationSeconds: 6 * 60

    // 0 set-up, 1 playing, 2 results
    property int phase: 0
    readonly property bool inGame: phase === 1
    property bool newBest: false

    property var rounds: []
    property int roundIndex: 0
    readonly property var round: rounds.length > roundIndex ? rounds[roundIndex] : null
    // Indices of the events in the order tapped, most likely first.
    property var order: []
    // After locking in, the round shows the answer until Continue; the clock stops meanwhile.
    property bool reviewing: false
    // Per round played: { order, pairs }
    property var results: []
    readonly property int totalPairs: results.reduce((s, r) => s + r.pairs, 0)
    property real usedMs: 0
    property double clockStartMs: 0
    property real timeLeft: durationSeconds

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
        rounds = kit.likelihoodGame()
        roundIndex = 0
        order = []
        results = []
        reviewing = false
        usedMs = 0
        timeLeft = durationSeconds
        clockStartMs = Date.now()
        phase = 1
        tick.restart()
        page.forceActiveFocus()
    }

    function tapEvent(i) {
        if (phase !== 1 || reviewing)
            return
        const at = order.indexOf(i)
        if (at >= 0)
            order = order.slice(0, at).concat(order.slice(at + 1))
        else
            order = order.concat([i])
    }

    function pairsRight(ord) {
        let right = 0
        for (let a = 0; a < ord.length; ++a)
            for (let b = a + 1; b < ord.length; ++b)
                right += round.events[ord[a]].probability > round.events[ord[b]].probability ? 1 : 0
        return right
    }

    function lockIn() {
        if (phase !== 1 || reviewing || order.length !== round.events.length)
            return
        const r = results.slice()
        r.push({ order: order.slice(), pairs: pairsRight(order) })
        results = r
        usedMs += Date.now() - clockStartMs
        tick.stop()
        reviewing = true
    }

    function proceed() {
        if (!reviewing)
            return
        reviewing = false
        if (roundIndex + 1 >= rounds.length) {
            finish()
            return
        }
        roundIndex += 1
        order = []
        clockStartMs = Date.now()
        tick.restart()
    }

    function finish() {
        tick.stop()
        reviewing = false
        phase = 2
        newBest = StatsStore.record(statsKey, totalPairs, {
            perfect: results.filter(r => r.pairs === 10).length, rounds: results.length,
            seconds: usedMs / 1000
        })
    }

    GameKit { id: kit }

    Timer {
        id: tick
        interval: 100
        repeat: true
        onTriggered: {
            page.timeLeft = Math.max(0, page.durationSeconds - (page.usedMs + Date.now() - page.clockStartMs) / 1000)
            if (page.timeLeft <= 0) {
                page.usedMs = page.durationSeconds * 1000
                page.finish()
            }
        }
    }

    focus: true
    Keys.onPressed: (event) => {
        if (page.phase !== 1)
            return
        if (event.key >= Qt.Key_1 && event.key <= Qt.Key_5)
            page.tapEvent(event.key - Qt.Key_1)
        else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space)
            page.reviewing ? page.proceed() : page.lockIn()
        else if (event.key === Qt.Key_Backspace && !page.reviewing && page.order.length > 0)
            page.order = page.order.slice(0, -1)
        else if (event.key === Qt.Key_Escape)
            page.finish()
        else
            return
        event.accepted = true
    }

    function percentText(p) {
        const v = p * 100
        return v >= 10 ? v.toFixed(1) + "%" : v >= 1 ? v.toFixed(2) + "%" : v >= 0.1 ? v.toFixed(3) + "%" : v.toFixed(4) + "%"
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: page.phase

        // ---- Set-up ----
        ActionScaffold {
            primaryText: "Start"
            onPrimaryClicked: page.begin()

            GameHeader {
                gameKey: "likelihood"
                statsKey: page.statsKey
                format: v => v.toFixed(0) + " / 80"
                description: "Eight rounds of five events: dice, coins, cards, urns, birthdays, poker hands and random "
                             + "numbers. Put each round in order from most likely to least likely. The chances sit "
                             + "further apart at first and closer together later. Six minutes."
            }

            SectionCard {
                title: "How to play"
                Repeater {
                    model: [
                        "Tap the events in order, most likely first: each gets its place number. Tap a numbered one to take it out again.",
                        "When all five have a place, Lock in. The round then shows every chance and the right order; the clock stops until you Continue.",
                        "Keyboard: 1-5 pick events, Backspace takes the last one out, Enter locks in and continues."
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
                title: "Scoring"
                Label {
                    Layout.fillWidth: true
                    text: "Every pair of events in the right order scores a point: 10 a round, 80 in all. Swapping two "
                          + "neighbours costs just 1, so a near miss still scores well. In rounds 1-3 the chances "
                          + "differ by at least a factor of 1.6 from one to the next, in rounds 4-6 by 1.3 and in "
                          + "rounds 7-8 by 1.15."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "Anchors worth knowing"
                Label {
                    Layout.fillWidth: true
                    text: "Two dice: 7 has 6 ways in 36. At least one six in n rolls is 1 − (5/6)ⁿ: about 31%, 52% and "
                          + "67% for 2, 4 and 6 rolls. Birthdays pass 50% at 23 people. Poker: one pair 42%, two pair "
                          + "4.8%, trips 2.1%, a straight 0.39%, a flush 0.20%, a full house 0.14%."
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
                spacing: 8

                PlayHeader {
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    progressText: "Round " + (page.roundIndex + 1) + " / " + page.rounds.length
                    timeLeft: page.timeLeft
                    timeTotal: page.durationSeconds
                    scoreLabel: "Pairs"
                    scoreText: page.totalPairs
                    endEnabled: page.phase === 1
                    onEndClicked: page.finish()
                }

                Label {
                    Layout.fillWidth: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    text: page.reviewing
                          ? (page.results[page.results.length - 1].pairs === 10 ? "Perfect order: 10 / 10"
                             : page.results[page.results.length - 1].pairs + " / 10 pairs in the right order")
                          : "Most likely first  ·  " + (page.order.length < 5 ? "tap #" + (page.order.length + 1) : "lock in when ready")
                    color: page.reviewing ? (page.results[page.results.length - 1].pairs >= 9 ? Theme.accent : Theme.warning) : Theme.orange
                    font.pixelSize: 12
                    font.bold: true
                }

                ScrollView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    contentWidth: availableWidth
                    clip: true

                    ColumnLayout {
                        width: parent.width
                        spacing: 8

                        Repeater {
                            model: page.round ? page.round.events : []
                            AbstractButton {
                                id: eventCard
                                required property var modelData
                                required property int index
                                readonly property int place: page.order.indexOf(index)
                                readonly property int truePlace: page.round ? page.round.ranking.indexOf(index) : -1
                                readonly property bool placedRight: page.reviewing && place === truePlace
                                Layout.fillWidth: true
                                Layout.maximumWidth: Theme.maxContentWidth
                                Layout.alignment: Qt.AlignHCenter
                                implicitHeight: Math.max(64, cardRow.implicitHeight + 20)
                                focusPolicy: Qt.NoFocus
                                onClicked: page.tapEvent(index)
                                background: Rectangle {
                                    radius: Theme.radiusSmall
                                    color: eventCard.place >= 0 && !page.reviewing ? Theme.tint(Theme.blue, 0.12)
                                           : eventCard.down ? Theme.border : Theme.surface
                                    border.color: page.reviewing ? (eventCard.placedRight ? Theme.accent : Theme.danger)
                                                  : eventCard.place >= 0 ? Theme.blue : Theme.border
                                    border.width: eventCard.place >= 0 || page.reviewing ? 2 : 1
                                }
                                contentItem: RowLayout {
                                    id: cardRow
                                    spacing: 12
                                    Rectangle {
                                        Layout.leftMargin: 10
                                        implicitWidth: 34
                                        implicitHeight: 34
                                        radius: 17
                                        color: eventCard.place >= 0 ? Theme.blue : Theme.surfaceHigh
                                        border.color: Theme.border
                                        Label {
                                            anchors.centerIn: parent
                                            text: eventCard.place >= 0 ? eventCard.place + 1 : ""
                                            color: Theme.highlightInk
                                            font.bold: true
                                            font.pixelSize: 16
                                        }
                                    }
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        Layout.rightMargin: 10
                                        spacing: 2
                                        Label {
                                            Layout.fillWidth: true
                                            text: eventCard.modelData.text
                                            wrapMode: Text.WordWrap
                                            font.pixelSize: 15
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            visible: page.reviewing
                                            text: "#" + (eventCard.truePlace + 1) + "  ·  " + eventCard.modelData.working
                                            color: eventCard.placedRight ? Theme.accent : Theme.warning
                                            wrapMode: Text.WordWrap
                                            font.pixelSize: 12
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                RowLayout {
                    Layout.fillWidth: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 10
                    AccentButton {
                        Layout.fillWidth: true
                        implicitHeight: 48
                        outlined: true
                        visible: !page.reviewing
                        text: "Clear"
                        enabled: page.order.length > 0
                        focusPolicy: Qt.NoFocus
                        onClicked: page.order = []
                    }
                    AccentButton {
                        Layout.fillWidth: true
                        implicitHeight: 48
                        text: page.reviewing ? (page.roundIndex + 1 >= page.rounds.length ? "See results" : "Continue") : "Lock in"
                        enabled: page.reviewing || (page.round !== null && page.order.length === page.round.events.length)
                        focusPolicy: Qt.NoFocus
                        onClicked: page.reviewing ? page.proceed() : page.lockIn()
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
                label: "Pairs in order, out of 80"
                value: page.totalPairs
                highlight: page.newBest
                caption: StatsStore.revision >= 0 && StatsStore.hasScores(page.statsKey)
                         ? "Best " + StatsStore.best(page.statsKey).toFixed(0) : ""
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Rounds"; value: page.results.length + " / " + page.rounds.length }
                StatTile { label: "Perfect"; value: page.results.filter(r => r.pairs === 10).length; valueColor: Theme.accent }
                StatTile { label: "Time"; value: Theme.clock(page.usedMs / 1000) }
            }

            SectionCard {
                title: "Every round"
                spacing: 14
                Repeater {
                    model: page.results
                    ColumnLayout {
                        id: roundReview
                        required property var modelData
                        required property int index
                        readonly property var played: page.rounds[index]
                        Layout.fillWidth: true
                        spacing: 4
                        Label {
                            text: "Round " + (roundReview.index + 1) + "  ·  " + roundReview.modelData.pairs + " / 10"
                            color: roundReview.modelData.pairs === 10 ? Theme.accent : Theme.orange
                            font.pixelSize: 12
                            font.bold: true
                        }
                        Repeater {
                            model: roundReview.played.ranking
                            Label {
                                required property int modelData
                                required property int index
                                readonly property var event: roundReview.played.events[modelData]
                                readonly property int yourPlace: roundReview.modelData.order.indexOf(modelData)
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                font.pixelSize: 12
                                color: yourPlace === index ? Theme.text : Theme.warning
                                text: (index + 1) + ".  " + event.text + "  —  " + page.percentText(event.probability)
                                      + (yourPlace === index ? "" : "   (you: #" + (yourPlace + 1) + ")")
                            }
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
