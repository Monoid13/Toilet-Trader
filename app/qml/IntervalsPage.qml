import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Intervals: eighteen quantities, 30 seconds each. Type a lower and an upper bound; a range that holds the truth
// scores 100 × lower / upper, a range that misses scores nothing.
Page {
    id: page
    title: "Intervals"
    background: PageBackground {}

    readonly property string statsKey: "intervals"
    readonly property int questionSeconds: 30

    // 0 set-up, 1 playing, 2 results
    property int phase: 0
    readonly property bool inGame: phase === 1
    property bool newBest: false

    property var paper: []
    property int index: 0
    readonly property var question: paper.length > index ? paper[index] : null
    property string lowerText: ""
    property string upperText: ""
    // 0 typing the lower bound, 1 the upper
    property int field: 0
    property double questionStartMs: 0
    property real timeLeft: questionSeconds
    // Per question: { lower, upper, lowerText, upperText, points, hit, quoted }
    property var answers: []
    readonly property int total: answers.reduce((s, a) => s + a.points, 0)
    readonly property var last: answers.length > 0 ? answers[answers.length - 1] : null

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
        paper = kit.intervalPaper()
        answers = []
        phase = 1
        startQuestion(0)
        page.forceActiveFocus()
    }

    function startQuestion(i) {
        index = i
        lowerText = ""
        upperText = ""
        field = 0
        questionStartMs = Date.now()
        timeLeft = questionSeconds
        tick.restart()
    }

    function submit() {
        if (phase !== 1 || !question)
            return
        const lo = kit.parseBound(lowerText), hi = kit.parseBound(upperText)
        const quoted = lo > 0 && hi > 0
        const points = quoted ? kit.intervalScore(lo, hi, question.truth) : 0
        const a = answers.slice()
        a.push({ lower: Math.min(lo, hi), upper: Math.max(lo, hi), lowerText: lo <= hi ? lowerText : upperText,
                 upperText: lo <= hi ? upperText : lowerText, points: points, hit: points > 0, quoted: quoted })
        answers = a
        if (index + 1 < paper.length)
            startQuestion(index + 1)
        else
            finish()
    }

    function finish() {
        tick.stop()
        phase = 2
        newBest = StatsStore.record(statsKey, total, {
            hits: answers.filter(a => a.hit).length, answered: answers.length
        })
    }

    function endEarly() {
        const a = answers.slice()
        for (let i = answers.length; i < paper.length; ++i)
            a.push({ lower: 0, upper: 0, lowerText: "", upperText: "", points: 0, hit: false, quoted: false })
        answers = a
        finish()
    }

    function key(k) {
        if (phase !== 1)
            return
        let text = field === 0 ? lowerText : upperText
        if (k === "back") {
            text = text.slice(0, -1)
        } else if (k === "clear") {
            text = ""
        } else if (k === "ok") {
            if (field === 0)
                field = 1
            else
                submit()
            return
        } else if (k === "next") {
            field = 1 - field
            return
        } else if (/^[0-9]$/.test(k)) {
            if (text.length >= 12 || /[kMBT]$/.test(text))
                return
            text += k
        } else if (k === ".") {
            if (text.indexOf(".") >= 0 || /[kMBT]$/.test(text))
                return
            text += text === "" ? "0." : "."
        } else if (/^[kMBT]$/.test(k)) {
            if (text === "" || /[kMBT.]$/.test(text))
                return
            text += k
        } else {
            return
        }
        if (field === 0)
            lowerText = text
        else
            upperText = text
    }

    GameKit { id: kit }

    Timer {
        id: tick
        interval: 100
        repeat: true
        onTriggered: {
            page.timeLeft = Math.max(0, page.questionSeconds - (Date.now() - page.questionStartMs) / 1000)
            if (page.timeLeft <= 0)
                page.submit()
        }
    }

    focus: true
    Keys.onPressed: (event) => {
        if (page.phase !== 1)
            return
        const t = event.text
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
            page.key("ok")
        else if (event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab)
            page.key("next")
        else if (event.key === Qt.Key_Backspace)
            page.key("back")
        else if (event.key === Qt.Key_Delete)
            page.key("clear")
        else if (event.key === Qt.Key_Escape)
            page.endEarly()
        else if (/^[0-9.]$/.test(t))
            page.key(t)
        else if (/^[kmbtKMBT]$/.test(t))
            page.key(t.toLowerCase() === "k" ? "k" : t.toUpperCase())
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
                gameKey: "intervals"
                statsKey: page.statsKey
                format: v => v.toFixed(0) + " / 1800"
                description: "Eighteen questions, 30 seconds each, no going back and no calculator. For each, type "
                             + "a lower and an upper bound. If the truth is between them you score lower ÷ upper, out "
                             + "of 100; if it isn't, you score nothing."
            }

            SectionCard {
                title: "What comes up"
                Repeater {
                    model: [
                        "Chances as percentages: dice, coins, cards, urns, birthdays and poker hands (type 31 for 31%).",
                        "Expected values: collecting a full set, the highest or lowest of several dice, waiting for a run of heads, empty boxes.",
                        "Arithmetic too long to finish exactly: big products and quotients, square roots, percentages, compound growth.",
                        "Dots to count by eye, and a grid of 48 numbers to average."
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
                title: "Strategy"
                Label {
                    Layout.fillWidth: true
                    text: "A range twice as wide as it needs to be still scores 50, but a range that misses scores 0, "
                          + "so leave room for your error. If you could work it out exactly, quote it tight. If you can "
                          + "only guess, go wide. Bounds take k, M, B and T for thousand, million, billion and trillion. "
                          + "When the clock runs out, whatever you have typed is submitted."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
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
                spacing: 8

                PlayHeader {
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    progressText: "Q " + Math.min(page.index + 1, page.paper.length) + " / " + page.paper.length
                    timeLeft: page.timeLeft
                    timeTotal: page.questionSeconds
                    scoreLabel: "Score"
                    scoreText: page.total
                    endEnabled: page.phase === 1
                    onEndClicked: page.endEarly()
                }

                // The previous answer.
                Label {
                    Layout.fillWidth: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    visible: page.last !== null
                    text: page.last === null ? ""
                          : (page.last.hit ? "✓ +" + page.last.points : page.last.quoted ? "✕ Missed" : "» No range")
                            + "  ·  truth " + page.paper[page.answers.length - 1].truthText
                    color: page.last && page.last.hit ? Theme.accent : Theme.danger
                    font.pixelSize: 12
                    elide: Text.ElideRight
                }

                Label {
                    Layout.fillWidth: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    text: page.question ? page.question.kindName.toUpperCase() + (page.question.unit === "%" ? "  ·  IN %" : "") : ""
                    color: Theme.orange
                    font.pixelSize: 12
                    font.bold: true
                }
                Label {
                    Layout.fillWidth: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    // Dots and grids put the question here, above the picture; the rest sit in the middle.
                    visible: page.question !== null && page.question.kind >= 3
                    text: page.question ? page.question.prompt : ""
                    wrapMode: Text.WordWrap
                    font.pixelSize: 17
                }

                // Dots or the grid of numbers; otherwise empty space.
                Item {
                    id: visual
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter

                    Label {
                        anchors.centerIn: parent
                        width: parent.width
                        visible: page.question !== null && page.question.kind < 3
                        horizontalAlignment: Text.AlignHCenter
                        text: page.question ? page.question.prompt : ""
                        wrapMode: Text.WordWrap
                        font.pixelSize: page.question && page.question.kind === 2 ? 34 : 21
                        font.bold: page.question !== null && page.question.kind === 2
                    }

                    Rectangle {
                        id: dotBox
                        visible: page.question !== null && page.question.kind === 3
                        readonly property real side: Math.min(visual.width, visual.height)
                        width: side
                        height: side
                        anchors.centerIn: parent
                        radius: Theme.radiusSmall
                        color: Theme.surface
                        border.color: Theme.border
                        Repeater {
                            model: dotBox.visible ? page.question.dots.length / 2 : 0
                            Rectangle {
                                required property int index
                                readonly property real d: Math.max(4, dotBox.side * 0.018)
                                width: d
                                height: d
                                radius: d / 2
                                color: Theme.text
                                x: page.question.dots[2 * index] * dotBox.side - d / 2
                                y: page.question.dots[2 * index + 1] * dotBox.side - d / 2
                            }
                        }
                    }

                    GridLayout {
                        visible: page.question !== null && page.question.kind === 4
                        anchors.centerIn: parent
                        width: Math.min(visual.width, 520)
                        columns: 8
                        rowSpacing: 4
                        columnSpacing: 4
                        Repeater {
                            model: parent.visible ? page.question.grid : []
                            Rectangle {
                                required property int modelData
                                Layout.fillWidth: true
                                implicitHeight: Math.max(24, Math.min(40, (visual.height - 24) / 6))
                                radius: 6
                                color: Theme.surface
                                border.color: Theme.border
                                Label {
                                    anchors.centerIn: parent
                                    text: parent.modelData
                                    font.pixelSize: 14
                                    font.family: "DejaVu Sans Mono"
                                }
                            }
                        }
                    }
                }

                // The two bounds.
                RowLayout {
                    Layout.fillWidth: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    spacing: 10
                    Repeater {
                        model: ["Lower", "Upper"]
                        AbstractButton {
                            id: boundBox
                            required property string modelData
                            required property int index
                            readonly property bool active: page.field === index
                            readonly property string value: index === 0 ? page.lowerText : page.upperText
                            Layout.fillWidth: true
                            implicitHeight: 58
                            focusPolicy: Qt.NoFocus
                            onClicked: page.field = index
                            background: Rectangle {
                                radius: Theme.radiusSmall
                                color: Theme.surface
                                border.color: boundBox.active ? Theme.accent : Theme.border
                                border.width: boundBox.active ? 2 : 1
                            }
                            contentItem: ColumnLayout {
                                spacing: 0
                                Label {
                                    Layout.leftMargin: 12
                                    text: boundBox.modelData
                                    color: boundBox.active ? Theme.accent : Theme.textMuted
                                    font.pixelSize: 11
                                }
                                Label {
                                    Layout.leftMargin: 12
                                    text: boundBox.value + (page.question && page.question.unit === "%" && boundBox.value !== "" ? "%" : "")
                                    font.pixelSize: 20
                                    font.bold: true
                                    TypingCaret {
                                        active: boundBox.active
                                        fontSize: 20
                                        x: parent.contentWidth + 2
                                        anchors.verticalCenter: parent.verticalCenter
                                    }
                                }
                            }
                        }
                    }
                }

                Label {
                    Layout.fillWidth: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    visible: !Theme.usesOnScreenKeypad
                    text: "Type the lower bound, Enter, the upper bound, Enter. Tab switches; k, M, B, T allowed."
                    color: Theme.textMuted
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }

                GridLayout {
                    Layout.fillWidth: true
                    Layout.maximumWidth: 420
                    Layout.alignment: Qt.AlignHCenter
                    visible: Theme.usesOnScreenKeypad
                    columns: 4
                    rowSpacing: 6
                    columnSpacing: 6
                    Repeater {
                        model: ["1", "2", "3", "back", "4", "5", "6", "k", "7", "8", "9", "M", ".", "0", "clear", "ok"]
                        KeypadButton {
                            required property string modelData
                            readonly property var labels: ({ back: "⌫", clear: "C", ok: page.field === 0 ? "Next" : "OK" })
                            label: labels[modelData] !== undefined ? labels[modelData] : modelData
                            emphasised: !/^[0-9]$/.test(modelData) && modelData !== "ok"
                            primary: modelData === "ok"
                            onTapped: page.key(modelData)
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
                label: "Points out of 1800"
                value: page.total
                highlight: page.newBest
                caption: StatsStore.revision >= 0 && StatsStore.hasScores(page.statsKey)
                         ? "Best " + StatsStore.best(page.statsKey).toFixed(0) : ""
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Held the truth"; value: page.answers.filter(a => a.hit).length + " / " + page.paper.length; valueColor: Theme.accent }
                StatTile {
                    label: "Avg per hit"
                    value: {
                        const hits = page.answers.filter(a => a.hit)
                        return hits.length ? (hits.reduce((s, a) => s + a.points, 0) / hits.length).toFixed(0) : "–"
                    }
                }
                StatTile { label: "Missed"; value: page.answers.filter(a => a.quoted && !a.hit).length; valueColor: Theme.danger }
            }

            SectionCard {
                title: "Every question"
                spacing: 12
                Repeater {
                    model: page.answers
                    ColumnLayout {
                        id: review
                        required property var modelData
                        required property int index
                        readonly property var q: page.paper[index]
                        readonly property string unit: q.unit === "%" ? "%" : ""
                        Layout.fillWidth: true
                        spacing: 2
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: (review.index + 1) + ".  " + review.q.prompt
                                wrapMode: Text.WordWrap
                                font.pixelSize: 13
                            }
                            Label {
                                text: review.modelData.points
                                font.bold: true
                                color: review.modelData.hit ? Theme.accent : Theme.danger
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: "Truth " + review.q.truthText + "   ·   you: "
                                  + (review.modelData.quoted ? review.modelData.lowerText + review.unit + " to " + review.modelData.upperText + review.unit
                                                             : "no range")
                            color: review.modelData.hit ? Theme.textMuted : Theme.warning
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            text: review.q.working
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
                    series: StatsStore.revision >= 0 ? [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.blue }] : []
                }
            }
        }
    }
}
