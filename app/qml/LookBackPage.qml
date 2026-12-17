import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep
import "Practice.mjs" as Practice

// Look Back: three blocks, 1-back, 2-back and 3-back. Letters flash one at a time; tap MATCH when the letter is
// the same as the one N before it. Score = 100 × (hits − false alarms) ÷ targets, never below 0.
Page {
    id: page
    title: "Look Back"
    background: PageBackground {}

    readonly property string statsKey: "lookback"
    readonly property int showMs: 600
    readonly property int stepMs: 2200 // 0.6 s letter + 1.6 s gap

    // 0 set-up, 1 playing, 2 results
    property int phase: 0
    readonly property bool inGame: phase === 1
    property bool newBest: false

    property var blocks: []
    property int blockIndex: 0
    readonly property var block: blocks.length > blockIndex ? blocks[blockIndex] : null
    // Between blocks: waiting for the player to start the next.
    property bool running: false
    property double blockStartMs: 0
    property int item: -1          // the letter on now (or last shown), -1 before the first
    property bool letterVisible: false
    property bool pressedThisItem: false
    // Per block: { n, hits, misses, falseAlarms, lures, targets }
    property var results: []
    property var current: ({ hits: 0, misses: 0, falseAlarms: 0, lures: 0 })
    property color flashColor: Theme.accent

    readonly property int totalHits: results.reduce((s, r) => s + r.hits, 0)
    readonly property int totalFalse: results.reduce((s, r) => s + r.falseAlarms, 0)
    readonly property int totalTargets: results.reduce((s, r) => s + r.targets, 0)
    readonly property int score: Practice.lookBackScore(totalHits, totalFalse, totalTargets)

    function handleBack() {
        if (phase === 1) {
            tick.stop()
            running = false
            phase = 0
            return true
        }
        return false
    }

    function begin() {
        newBest = false
        blocks = Practice.lookBackBlocks(kit)
        blockIndex = 0
        results = []
        running = false
        item = -1
        phase = 1
        page.forceActiveFocus()
    }

    function startBlock() {
        if (phase !== 1 || running || !block)
            return
        current = { hits: 0, misses: 0, falseAlarms: 0, lures: 0 }
        item = -1
        pressedThisItem = false
        letterVisible = false
        blockStartMs = Date.now()
        running = true
        tick.restart()
        page.forceActiveFocus()
    }

    function closeItem(i) {
        // A target that went by without a tap is a miss.
        if (i >= 0 && block.target[i] && !pressedThisItem) {
            const c = Object.assign({}, current)
            c.misses += 1
            current = c
        }
    }

    function endBlock(early) {
        tick.stop()
        closeItem(item)
        running = false
        letterVisible = false
        // Ended early: only the letters shown so far count.
        const targets = block.target.slice(0, early ? item + 1 : block.letters.length).filter(t => t).length
        const r = results.slice()
        r.push({ n: block.n, hits: current.hits, misses: current.misses, falseAlarms: current.falseAlarms,
                 lures: current.lures, targets: targets, items: block.letters.length })
        results = r
        item = -1
        if (blockIndex + 1 < blocks.length)
            blockIndex = blockIndex + 1
        else
            finish()
    }

    function match() {
        if (phase !== 1)
            return
        if (!running) {
            startBlock()
            return
        }
        if (item < 0 || pressedThisItem)
            return
        pressedThisItem = true
        const c = Object.assign({}, current)
        const hit = block.target[item]
        if (hit) {
            c.hits += 1
        } else {
            c.falseAlarms += 1
            if (block.lure[item])
                c.lures += 1
        }
        current = c
        flashColor = hit ? Theme.accent : Theme.danger
        flash.restart()
    }

    function finish() {
        tick.stop()
        running = false
        phase = 2
        const sum = k => results.reduce((s, r) => s + r[k], 0)
        newBest = StatsStore.record(statsKey, score, {
            hits: sum("hits"), misses: sum("misses"), falseAlarms: sum("falseAlarms"), lures: sum("lures")
        })
    }

    function endEarly() {
        if (running)
            endBlock(true)
        if (phase === 1)
            finish()
    }

    readonly property var kit: Practice.practiceRandom()

    Timer {
        id: tick
        interval: 30
        repeat: true
        onTriggered: {
            const elapsed = Date.now() - page.blockStartMs
            const i = Math.floor(elapsed / page.stepMs)
            if (i >= page.block.letters.length) {
                page.endBlock()
                return
            }
            if (i !== page.item) {
                page.closeItem(page.item)
                page.item = i
                page.pressedThisItem = false
            }
            page.letterVisible = elapsed - i * page.stepMs < page.showMs
        }
    }

    focus: true
    Keys.onPressed: (event) => {
        if (page.phase !== 1)
            return
        if (event.key === Qt.Key_Space || event.key === Qt.Key_M) {
            if (!event.isAutoRepeat)
                page.match()
        } else if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter) && !page.running) {
            page.startBlock()
        } else if (event.key === Qt.Key_Escape) {
            page.endEarly()
        } else {
            return
        }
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
                gameKey: "lookback"
                statsKey: page.statsKey
                format: v => v.toFixed(0) + " / 100"
                description: "Letters flash up one at a time. Tap MATCH when the letter is the same as the one N "
                             + "letters before it. Three blocks: 1-back, 2-back, then 3-back, about three minutes in all."
            }

            SectionCard {
                title: "How it works"
                Repeater {
                    model: [
                        "Each letter shows for 0.6 seconds, then a 1.6-second gap. You can tap any time until the next letter.",
                        "In 2-back, tap when the letter matches the one two before: B D B is a match on the second B.",
                        "About 30% of letters are matches. Some are near misses: the same as the letter one place too near or too far back. Don't tap those.",
                        "Score: 100 × (matches caught − wrong taps) ÷ matches. Missed matches and wrong taps both cost you.",
                        "Keys: Space or M for MATCH; Enter starts each block; Esc ends."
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
                    progressText: page.block ? "Block " + (page.blockIndex + 1) + " / 3  ·  " + page.block.n + "-back" : ""
                    progress: page.block ? (page.running ? Math.max(0, page.item + 1) / page.block.letters.length : 0) : 0
                    scoreLabel: "Caught"
                    scoreText: page.current.hits
                    onEndClicked: page.endEarly()
                }

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    // The letter tile.
                    Rectangle {
                        id: tile
                        visible: page.running
                        anchors.centerIn: parent
                        width: Math.min(parent.width, parent.height, 260)
                        height: width
                        radius: Theme.radiusLarge
                        color: Theme.surface
                        border.color: Theme.border
                        border.width: 2
                        Label {
                            anchors.centerIn: parent
                            visible: page.letterVisible && page.item >= 0
                            text: page.block && page.item >= 0 ? page.block.letters[page.item] : ""
                            font.pixelSize: tile.width * 0.55
                            font.bold: true
                            color: Theme.text
                        }
                        Label {
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.bottom: parent.bottom
                            anchors.bottomMargin: 10
                            text: page.block ? page.block.n + "-back" : ""
                            color: Theme.textMuted
                            font.pixelSize: 13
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
                            PropertyAction { target: flashOverlay; property: "opacity"; value: 0.25 }
                            NumberAnimation { target: flashOverlay; property: "opacity"; to: 0; duration: 220 }
                        }
                    }

                    // Between blocks.
                    ColumnLayout {
                        visible: !page.running && page.block !== null
                        anchors.centerIn: parent
                        width: Math.min(parent.width, 420)
                        spacing: 10
                        Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: page.block ? page.block.n + "-back" : ""
                            font.pixelSize: 40
                            font.bold: true
                            color: Theme.accent
                        }
                        Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            wrapMode: Text.WordWrap
                            text: page.block
                                  ? (page.block.n === 1 ? "Tap MATCH when the letter is the same as the one just before it."
                                                        : "Tap MATCH when the letter is the same as the one " + page.block.n + " letters before it.")
                                  : ""
                            color: Theme.textMuted
                            font.pixelSize: 15
                        }
                        Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            visible: page.results.length > 0
                            readonly property var lastBlock: page.results.length > 0 ? page.results[page.results.length - 1] : null
                            text: lastBlock ? "Last block: " + lastBlock.hits + " of " + lastBlock.targets + " caught, "
                                              + lastBlock.falseAlarms + " wrong taps" : ""
                            color: Theme.textMuted
                            font.pixelSize: 13
                        }
                    }
                }

                AccentButton {
                    Layout.fillWidth: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    implicitHeight: Math.max(72, Math.min(110, page.height * 0.13))
                    focusPolicy: Qt.NoFocus
                    font.pixelSize: 22
                    text: page.running ? "MATCH" : (page.block ? "Start " + page.block.n + "-back" : "")
                    onPressed: page.match()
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
                label: "Score out of 100"
                value: page.score
                highlight: page.newBest
                caption: StatsStore.revision >= 0 && StatsStore.hasScores(page.statsKey)
                         ? "Best " + StatsStore.best(page.statsKey).toFixed(0) : ""
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Caught"; value: page.totalHits + " / " + page.totalTargets; valueColor: Theme.accent }
                StatTile { label: "Wrong taps"; value: page.totalFalse; valueColor: Theme.danger }
                StatTile { label: "Near misses"; value: page.results.reduce((s, r) => s + r.lures, 0) }
            }

            SectionCard {
                title: "By block"
                Repeater {
                    model: page.results
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 10
                        Label { Layout.preferredWidth: 60; text: modelData.n + "-back"; font.bold: true }
                        Label {
                            Layout.fillWidth: true
                            text: "Caught " + modelData.hits + " / " + modelData.targets + "  ·  wrong taps " + modelData.falseAlarms
                                  + (modelData.lures > 0 ? " (" + modelData.lures + " near misses)" : "")
                            color: Theme.textMuted
                            font.pixelSize: 13
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.preferredWidth: 44
                            horizontalAlignment: Text.AlignRight
                            text: Practice.lookBackScore(modelData.hits, modelData.falseAlarms, modelData.targets)
                            font.bold: true
                        }
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: "Each block scores 100 × (caught − wrong taps) ÷ matches. A near miss is a letter that matches "
                          + "one place too near or too far back: tapping it means you lost count."
                    color: Theme.textMuted
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "Recent scores"
                LineChart {
                    Layout.fillWidth: true
                    series: StatsStore.revision >= 0 ? [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.orange }] : []
                }
            }
        }
    }
}
