import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep
import "Practice.mjs" as Practice

// Tower: rebuild the target from three towers of lettered floors, moving one top floor at a time, in as few
// moves as you can. Ten levels from 2 moves to 9, each on its own clock.
Page {
    id: page
    title: "Tower"
    background: PageBackground {}

    readonly property string statsKey: "tower"
    readonly property var floorColors: ["#4C7DFF", "#E07A1F", "#1FA971", "#A25BE0", "#E5484D", "#18A3B8"]
    readonly property int capacity: Practice.towerCapacity()

    // 0 set-up, 1 playing, 2 results
    property int phase: 0
    readonly property bool inGame: phase === 1
    property bool newBest: false

    property var levels: []
    property int levelIndex: 0
    readonly property var level: levels.length > levelIndex ? levels[levelIndex] : null
    property var towers: [[], [], []]
    property int moves: 0
    property int selected: -1
    property double levelStartMs: 0
    property double firstMoveMs: -1
    property real timeLeft: 0
    // A solved or timed-out level stays on screen for a moment before the next one.
    property bool pausing: false
    property string bannerText: ""
    property color bannerColor: Theme.accent
    // One entry per level played: { minMoves, moves, solved, planSeconds, seconds, points }
    property var results: []
    readonly property int totalPoints: results.reduce((sum, r) => sum + r.points, 0)

    function handleBack() {
        if (phase === 1) {
            tick.stop()
            advance.stop()
            phase = 0
            return true
        }
        return false
    }

    function begin() {
        newBest = false
        levels = kit.towerGame()
        results = []
        phase = 1
        startLevel(0)
        page.forceActiveFocus()
    }

    function copyTowers(t) {
        return [t[0].slice(), t[1].slice(), t[2].slice()]
    }

    function startLevel(i) {
        levelIndex = i
        towers = copyTowers(levels[i].start)
        moves = 0
        selected = -1
        firstMoveMs = -1
        pausing = false
        levelStartMs = Date.now()
        timeLeft = levels[i].seconds
        tick.restart()
    }

    function sameTowers(a, b) {
        for (let t = 0; t < 3; ++t) {
            if (a[t].length !== b[t].length)
                return false
            for (let k = 0; k < a[t].length; ++k)
                if (a[t][k] !== b[t][k])
                    return false
        }
        return true
    }

    // Tap a tower: the first tap picks up its top floor, the second puts it down on another tower.
    function tapTower(t) {
        if (phase !== 1 || pausing)
            return
        if (selected < 0) {
            if (towers[t].length > 0)
                selected = t
            return
        }
        if (t === selected) {
            selected = -1
            return
        }
        if (towers[t].length >= capacity) {
            // Full: pick this tower up instead, if that is what was meant.
            selected = towers[t].length > 0 ? t : -1
            return
        }
        const next = copyTowers(towers)
        next[t].push(next[selected].pop())
        towers = next
        selected = -1
        moves += 1
        if (firstMoveMs < 0)
            firstMoveMs = Date.now()
        if (sameTowers(towers, level.target))
            finishLevel(true)
    }

    function finishLevel(solved) {
        tick.stop()
        const elapsed = (Date.now() - levelStartMs) / 1000
        const left = solved ? Math.max(0, level.seconds - elapsed) : 0
        const points = Practice.towerPoints(solved, moves, level.minMoves, left, level.seconds)
        const r = results.slice()
        r.push({
            minMoves: level.minMoves, moves: moves, solved: solved, points: points, seconds: level.seconds,
            planSeconds: firstMoveMs < 0 ? elapsed : (firstMoveMs - levelStartMs) / 1000,
            usedSeconds: Math.min(elapsed, level.seconds)
        })
        results = r
        pausing = true
        bannerText = solved ? (moves === level.minMoves ? "Perfect! +" + points : "Solved in " + moves + "  ·  +" + points)
                            : "Time's up"
        bannerColor = solved ? (moves === level.minMoves ? Theme.accent : Theme.warning) : Theme.danger
        advance.restart()
    }

    function next() {
        if (levelIndex + 1 < levels.length) {
            startLevel(levelIndex + 1)
        } else {
            phase = 2
            let planned = 0, perfect = 0
            for (const r of results) {
                planned += r.planSeconds
                perfect += r.solved && r.moves === r.minMoves ? 1 : 0
            }
            newBest = StatsStore.record(statsKey, totalPoints, { perfect: perfect, planSeconds: planned })
        }
    }

    function endEarly() {
        // End finishes the game here: the level in play and the ones after it score nothing.
        tick.stop()
        advance.stop()
        const r = results.slice()
        for (let i = levelIndex + (pausing ? 1 : 0); i < levels.length; ++i)
            r.push({ minMoves: levels[i].minMoves, moves: i === levelIndex ? moves : 0, solved: false, points: 0,
                     seconds: levels[i].seconds, planSeconds: 0, usedSeconds: 0, skipped: true })
        results = r
        levelIndex = levels.length - 1
        next()
    }

    GameKit { id: kit }

    Timer {
        id: tick
        interval: 100
        repeat: true
        onTriggered: {
            page.timeLeft = Math.max(0, page.level.seconds - (Date.now() - page.levelStartMs) / 1000)
            if (page.timeLeft <= 0)
                page.finishLevel(false)
        }
    }

    Timer {
        id: advance
        interval: 1100
        onTriggered: page.next()
    }

    focus: true
    Keys.onPressed: (event) => {
        if (page.phase !== 1)
            return
        if (event.key >= Qt.Key_1 && event.key <= Qt.Key_3)
            page.tapTower(event.key - Qt.Key_1)
        else if (event.key === Qt.Key_Escape)
            page.endEarly()
        else
            return
        event.accepted = true
    }

    // A floor: a rounded block in its colour with its letter.
    component Floor: Rectangle {
        property int floor: 0
        property real size: 40
        radius: Math.min(10, height / 4)
        color: page.floorColors[floor % page.floorColors.length]
        Label {
            anchors.centerIn: parent
            text: "ABCDEF"[parent.floor]
            color: "white"
            font.bold: true
            font.pixelSize: Math.max(10, parent.height * 0.42)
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
                gameKey: "tower"
                statsKey: page.statsKey
                format: v => v.toFixed(0) + " / 1500"
                description: "Three towers of lettered floors and a target to copy. Only the top floor of a tower "
                             + "can move, onto another tower with room, and a tower holds at most " + page.capacity
                             + " floors. Rebuild the target in as few moves as you can. Ten levels, from 2 moves to 9."
            }

            SectionCard {
                title: "How to play"
                Repeater {
                    model: [
                        "Tap a tower to pick up its top floor, then tap the tower to put it on. Tap the same tower again to put it back. On a keyboard, 1, 2 and 3 pick the towers.",
                        "The moves counter shows your moves against the fewest possible. Each level has its own clock: 15 seconds plus 5 for every move the level needs.",
                        "Levels start with 3 floors and end with 6, and every one is new, so there is no set to memorise."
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
                    text: "A level solved in the fewest moves scores 100, and each move over that costs 20, down to 20 "
                          + "for any solve. Up to 50 more comes from the share of the clock you leave. Running out of "
                          + "time scores 0. Most is 1500."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "Getting better"
                Label {
                    Layout.fillWidth: true
                    text: "Work backwards from the target. Its bottom floors have to land first, so find what sits on "
                          + "them now and where that can wait. Full towers are the trap: a floor parked in the wrong "
                          + "place can block the one you need next. Plan the whole level before the first move; the "
                          + "results show how long you looked first."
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

                // End, the score and a bar for the level's clock; the level, moves and time are in large type below.
                PlayHeader {
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    progressText: "Tower"
                    progress: page.level ? page.timeLeft / page.level.seconds : 0
                    scoreLabel: "Score"
                    scoreText: page.totalPoints
                    endEnabled: page.phase === 1
                    onEndClicked: page.endEarly()
                }

                // Level, moves and time in large type.
                RowLayout {
                    Layout.fillWidth: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    Repeater {
                        model: [
                            { label: "Level", value: (page.levelIndex + 1), of: page.levels.length, align: Text.AlignLeft },
                            { label: "Moves", value: page.moves, of: page.level ? page.level.minMoves : 0, align: Text.AlignHCenter },
                            { label: "Time", value: Math.ceil(page.timeLeft) + "s", of: "", align: Text.AlignRight }
                        ]
                        ColumnLayout {
                            required property var modelData
                            Layout.fillWidth: true
                            Layout.preferredWidth: 1
                            spacing: 0
                            Label {
                                Layout.fillWidth: true
                                horizontalAlignment: modelData.align
                                text: modelData.label
                                color: Theme.textMuted
                                font.pixelSize: 12
                            }
                            Label {
                                Layout.fillWidth: true
                                horizontalAlignment: modelData.align
                                textFormat: Text.StyledText
                                text: "<b>" + modelData.value + "</b>" + (modelData.of !== "" ? "<font color='" + Theme.textMuted + "'>/" + modelData.of + "</font>" : "")
                                color: modelData.label === "Moves" && page.level && page.moves > page.level.minMoves ? Theme.warning
                                       : modelData.label === "Time" && page.timeLeft <= 5 ? Theme.danger : Theme.text
                                font.pixelSize: 26
                            }
                        }
                    }
                }

                // The target, small.
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: "Target"
                    color: Theme.textMuted
                    font.pixelSize: 12
                }
                Rectangle {
                    id: targetBox
                    Layout.alignment: Qt.AlignHCenter
                    readonly property real slot: Math.max(14, Math.min(26, (play.height - 40) * 0.05))
                    implicitWidth: Math.min(play.width - 2 * Theme.gutter, 300)
                    implicitHeight: page.capacity * (slot + 4) + 24
                    radius: Theme.radius
                    color: Theme.surface
                    border.color: Theme.border
                    Row {
                        anchors.fill: parent
                        anchors.margins: 10
                        spacing: 8
                        Repeater {
                            model: 3
                            Item {
                                id: targetTower
                                required property int index
                                width: (targetBox.width - 20 - 16) / 3
                                height: parent.height
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    width: parent.width
                                    height: 3
                                    radius: 1.5
                                    color: Theme.border
                                }
                                Repeater {
                                    model: page.level ? page.level.target[targetTower.index] : []
                                    Floor {
                                        required property int index
                                        required property var modelData
                                        floor: modelData
                                        width: targetTower.width
                                        height: targetBox.slot
                                        y: targetTower.height - 6 - (index + 1) * (targetBox.slot + 4)
                                    }
                                }
                            }
                        }
                    }
                }

                Label {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 4
                    text: page.pausing ? page.bannerText : page.selected >= 0 ? "Now tap where it goes" : "Yours"
                    color: page.pausing ? page.bannerColor : page.selected >= 0 ? Theme.accent : Theme.textMuted
                    font.pixelSize: page.pausing ? 16 : 12
                    font.bold: page.pausing
                }

                // Your three towers, big.
                Item {
                    id: board
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.maximumWidth: 640
                    Layout.alignment: Qt.AlignHCenter
                    readonly property real gap: 14
                    readonly property real towerWidth: (width - 2 * gap) / 3
                    readonly property real slot: Math.max(24, Math.min(64, (height - 24) / page.capacity - 8))

                    Repeater {
                        model: 3
                        AbstractButton {
                            id: towerButton
                            required property int index
                            readonly property var floors: page.towers[index]
                            readonly property bool isSelected: page.selected === index
                            readonly property bool full: floors.length >= page.capacity
                            x: index * (board.towerWidth + board.gap)
                            width: board.towerWidth
                            height: board.height
                            focusPolicy: Qt.NoFocus
                            onPressed: page.tapTower(index)
                            background: Rectangle {
                                radius: Theme.radius
                                color: towerButton.isSelected ? Theme.tint(Theme.accent, 0.10) : Theme.surface
                                border.color: towerButton.isSelected ? Theme.accent
                                              : page.selected >= 0 && !towerButton.full ? Theme.tint(Theme.accent, 0.4)
                                              : Theme.border
                                border.width: towerButton.isSelected ? 2 : 1
                            }
                            contentItem: Item {
                                Rectangle {
                                    anchors.bottom: parent.bottom
                                    anchors.bottomMargin: 8
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    width: parent.width - 24
                                    height: 5
                                    radius: 2.5
                                    color: Theme.border
                                }
                                Repeater {
                                    model: towerButton.floors
                                    Floor {
                                        required property int index
                                        required property var modelData
                                        readonly property bool lifted: towerButton.isSelected && index === towerButton.floors.length - 1
                                        floor: modelData
                                        width: parent.width - 24
                                        height: board.slot
                                        x: 12
                                        y: parent.height - 18 - (index + 1) * (board.slot + 8) - (lifted ? 14 : 0)
                                        border.color: lifted ? "white" : "transparent"
                                        border.width: lifted ? 2 : 0
                                        Behavior on y { enabled: Theme.animate; NumberAnimation { duration: Theme.motionFast; easing.type: Easing.OutCubic } }
                                    }
                                }
                            }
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
                label: "Points out of 1500"
                value: page.totalPoints
                highlight: page.newBest
                caption: StatsStore.revision >= 0 && StatsStore.hasScores(page.statsKey)
                         ? "Best " + StatsStore.best(page.statsKey).toFixed(0) : ""
            }

            RowLayout {
                spacing: 10
                StatTile {
                    label: "Solved"
                    value: page.results.filter(r => r.solved).length + " / " + page.results.length
                    valueColor: Theme.accent
                }
                StatTile {
                    label: "In fewest moves"
                    value: page.results.filter(r => r.solved && r.moves === r.minMoves).length
                }
                StatTile {
                    label: "Planning"
                    value: {
                        const played = page.results.filter(r => !r.skipped)
                        return played.length ? (played.reduce((s, r) => s + r.planSeconds, 0) / played.length).toFixed(1) + "s" : "–"
                    }
                }
            }

            SectionCard {
                title: "By level"
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Repeater {
                        model: ["Level", "Fewest", "Yours", "Look", "Points"]
                        Label {
                            required property string modelData
                            required property int index
                            Layout.fillWidth: index === 0
                            Layout.preferredWidth: index === 0 ? -1 : 54
                            horizontalAlignment: index === 0 ? Text.AlignLeft : Text.AlignRight
                            text: modelData
                            color: Theme.textMuted
                            font.pixelSize: 11
                        }
                    }
                }
                Repeater {
                    model: page.results
                    RowLayout {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        spacing: 8
                        Label { Layout.fillWidth: true; text: (index + 1) + (modelData.skipped ? "  ·  not finished" : !modelData.solved ? "  ·  out of time" : "") ; color: modelData.solved ? Theme.text : Theme.textMuted }
                        Label { Layout.preferredWidth: 54; horizontalAlignment: Text.AlignRight; text: modelData.minMoves }
                        Label {
                            Layout.preferredWidth: 54
                            horizontalAlignment: Text.AlignRight
                            text: modelData.solved ? modelData.moves : "–"
                            color: !modelData.solved ? Theme.textMuted : modelData.moves === modelData.minMoves ? Theme.accent : Theme.warning
                        }
                        Label { Layout.preferredWidth: 54; horizontalAlignment: Text.AlignRight; text: modelData.skipped ? "–" : modelData.planSeconds.toFixed(1) + "s"; color: Theme.textMuted }
                        Label { Layout.preferredWidth: 54; horizontalAlignment: Text.AlignRight; text: modelData.points; font.bold: true }
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: "Look is the time before your first move. Longer looks usually mean fewer moves."
                    color: Theme.textMuted
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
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
