import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Size Up: 40 pairs of expressions in 2 minutes. Tap the bigger one. +1 for a right answer, −1 for a wrong one.
Page {
    id: page
    title: "Size Up"
    background: PageBackground {}

    readonly property string statsKey: "sizeup"
    readonly property int durationSeconds: kit.sizeUpSeconds()

    // 0 set-up, 1 playing, 2 results
    property int phase: 0
    readonly property bool inGame: phase === 1
    property bool newBest: false

    property var pairs: []
    property int index: 0
    readonly property var pair: pairs.length > index ? pairs[index] : null
    property double startMs: 0
    property double shownMs: 0
    property real timeLeft: durationSeconds
    // Per answer: { right, ms, tier, pickedLeft, i (the pair's index) }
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
        pairs = kit.sizeUpPairs()
        index = 0
        answers = []
        startMs = Date.now()
        shownMs = startMs
        timeLeft = durationSeconds
        phase = 1
        tick.restart()
        page.forceActiveFocus()
    }

    function answer(pickedLeft) {
        if (phase !== 1 || !pair)
            return
        const now = Date.now()
        const ok = pickedLeft === pair.leftBigger
        const a = answers.slice()
        a.push({ right: ok, ms: now - shownMs, tier: pair.tier, pickedLeft: pickedLeft, i: index })
        answers = a
        flashColor = ok ? Theme.accent : Theme.danger
        flash.restart()
        shownMs = now
        if (index + 1 < pairs.length)
            index = index + 1
        else
            finish()
    }

    function finish() {
        if (phase !== 1)
            return
        tick.stop()
        phase = 2
        const ok = answers.filter(a => a.right)
        newBest = StatsStore.record(statsKey, score, {
            right: rightCount, wrong: wrongCount,
            avgMs: ok.length ? Math.round(ok.reduce((s, a) => s + a.ms, 0) / ok.length) : 0
        })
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
                gameKey: "sizeup"
                statsKey: page.statsKey
                format: v => (v < 0 ? "−" : "") + Math.abs(v).toFixed(0) + " / 40"
                formatAverage: v => (v < 0 ? "−" : "") + Math.abs(v).toFixed(1)
                description: "40 pairs in 2 minutes. Two expressions side by side: tap the bigger one. A right "
                             + "answer scores +1, a wrong one −1. The two are never equal."
            }

            SectionCard {
                title: "What comes up"
                Repeater {
                    model: [
                        "Pairs 1–14 differ by at least 10%: two-digit products, fractions against decimals, percentages of numbers, quotients.",
                        "Pairs 15–28 by at least 3%: powers like 3⁷ against 2¹¹, square and cube roots, a percentage against a fraction of a number, near-square products.",
                        "Pairs 29–40 by as little as 0.5%: factorials against powers, 2⁶⁰ against 10¹⁸, close fractions, compound growth such as 1.1⁷ against 2, products of three numbers.",
                        "Tap a card, or press ← / → (A / D). Accuracy first: a wrong answer cancels a right one."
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
                    progressText: Math.min(page.index + 1, page.pairs.length) + " / " + page.pairs.length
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
                    Label {
                        anchors.centerIn: parent
                        width: parent.width
                        horizontalAlignment: Text.AlignHCenter
                        text: "Which is bigger?"
                        color: Theme.textMuted
                        font.pixelSize: 18
                    }
                    Label {
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        visible: page.pair !== null
                        text: page.pair ? (page.pair.tier === 1 ? "At least 10% apart" : page.pair.tier === 2 ? "At least 3% apart"
                                                                                                    : "As little as 0.5% apart") : ""
                        color: page.pair && page.pair.tier === 3 ? Theme.orange : Theme.textMuted
                        font.pixelSize: 12
                    }
                }

                RowLayout {
                    id: cards
                    Layout.fillWidth: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 12
                    Repeater {
                        model: [true, false]
                        AbstractButton {
                            id: card
                            required property bool modelData
                            readonly property string expression: page.pair ? (modelData ? page.pair.leftText : page.pair.rightText) : ""
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            implicitHeight: Math.max(120, Math.min(220, play.height * 0.32))
                            focusPolicy: Qt.NoFocus
                            onPressed: page.answer(modelData)
                            background: Rectangle {
                                radius: Theme.radiusLarge
                                color: card.down ? Theme.border : Theme.surface
                                border.color: Theme.border
                                border.width: 2
                                Rectangle {
                                    id: cardFlash
                                    anchors.fill: parent
                                    radius: parent.radius
                                    color: page.flashColor
                                    opacity: flashLevel.value
                                }
                            }
                            contentItem: ColumnLayout {
                                spacing: 6
                                Label {
                                    Layout.fillWidth: true
                                    Layout.fillHeight: true
                                    text: card.expression
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                    font.pixelSize: Math.max(20, Math.min(40, card.width / 7))
                                    fontSizeMode: Text.HorizontalFit
                                    minimumPixelSize: 14
                                    font.bold: true
                                }
                                Label {
                                    Layout.alignment: Qt.AlignHCenter
                                    Layout.bottomMargin: 8
                                    text: card.modelData ? "←  A" : "D  →"
                                    color: Theme.textMuted
                                    font.pixelSize: 12
                                    visible: Theme.desktop
                                }
                            }
                        }
                    }
                }
            }

            // Both cards flash the verdict together.
            QtObject {
                id: flashLevel
                property real value: 0
            }
            SequentialAnimation {
                id: flash
                PropertyAction { target: flashLevel; property: "value"; value: 0.22 }
                NumberAnimation { target: flashLevel; property: "value"; to: 0; duration: 180 }
            }
        }

        // ---- Results ----
        ActionScaffold {
            primaryText: "Play again"
            secondaryText: "Back to set-up"
            onPrimaryClicked: page.begin()
            onSecondaryClicked: page.phase = 0

            ResultHeader {
                label: "Score out of 40"
                value: (page.score < 0 ? "−" : "") + Math.abs(page.score)
                highlight: page.newBest
                caption: StatsStore.revision >= 0 && StatsStore.hasScores(page.statsKey)
                         ? "Best " + StatsStore.best(page.statsKey).toFixed(0) : ""
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Right"; value: page.rightCount; valueColor: Theme.accent }
                StatTile { label: "Wrong"; value: page.wrongCount; valueColor: Theme.danger }
                StatTile { label: "Reached"; value: page.answers.length + " / " + page.pairs.length }
            }

            SectionCard {
                title: "By tier"
                Repeater {
                    model: [
                        { name: "1–14 (10%+)", list: page.answers.filter(a => a.tier === 1) },
                        { name: "15–28 (3%+)", list: page.answers.filter(a => a.tier === 2) },
                        { name: "29–40 (0.5%+)", list: page.answers.filter(a => a.tier === 3) }
                    ]
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 10
                        Label { Layout.fillWidth: true; text: modelData.name; elide: Text.ElideRight }
                        Label { text: modelData.list.length + " seen"; color: Theme.textMuted; font.pixelSize: 12 }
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
                    text: "Times are the average for right answers."
                    color: Theme.textMuted
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "Wrong answers"
                visible: page.wrongCount > 0
                spacing: 10
                Repeater {
                    model: page.answers.filter(a => !a.right).map(a => ({ a: a, p: page.pairs[a.i] }))
                    ColumnLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 2
                        Label {
                            Layout.fillWidth: true
                            text: modelData.p.leftText + "   vs   " + modelData.p.rightText
                                  + "   ·   bigger: " + (modelData.p.leftBigger ? modelData.p.leftText : modelData.p.rightText)
                            font.pixelSize: 13
                            font.bold: true
                            wrapMode: Text.WordWrap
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
