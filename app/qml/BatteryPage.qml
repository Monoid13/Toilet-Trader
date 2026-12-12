import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Battery: five short, unrelated games back to back, each scored out of 100. Target (reach a number from four),
// Code Match, Hidden Figure, Balloon and Window. Each opens with its rules; its clock starts on Go.
Page {
    id: page
    title: "Battery"
    background: PageBackground {}

    readonly property string statsKey: "battery"
    readonly property var partRules: [
        "Combine all four numbers with + − × ÷ to make the target. Tap a number, an operation, then another number: "
            + "the two become one. Every step must be a whole number, not below zero. Undo steps back; Skip gives a new "
            + "puzzle. 12.5 points a solve.",
        "A code appears with four near copies of it. Tap the one that matches exactly: look-alike characters (S and 5, "
            + "O and 0, B and 8) and swapped neighbours are the traps. +4 for a right answer, −4 for a wrong one.",
        "A figure is hidden. It has a shape, a colour and a fill. Build a guess and you are told how many of the three "
            + "it shares with the hidden one. Find it in as few guesses as you can: 6 points for a first-guess find, one "
            + "fewer for each extra guess. Then the next one.",
        "Eight balloons. Each pump adds a point to the balloon; each balloon bursts at a random pump from 1 to 32. Bank "
            + "it to keep its points; a burst loses them. Stopping around 16 is best on average.",
        "Tap inside the window. Every hit moves it and makes it smaller; a miss makes it a step bigger again. 2.5 points "
            + "a hit."
    ]
    readonly property var partGlyphs: ["24", "A0", "▲?", "◉", "▣"]
    readonly property var figureColors: ["#3DDC97", "#5AA9FF", "#FFB454", "#FF6B6B"]

    // 0 set-up, 1 playing, 2 results
    property int phase: 0
    readonly property bool inGame: phase === 1
    property bool newBest: false

    property int part: 0
    // Within a part: "intro" (rules and Go), "play", "done" (the part's score)
    property string step: "intro"
    property double partStartMs: 0
    property real timeLeft: 0
    readonly property int partSeconds: kit.batterySeconds(part)
    // Per part: { raw, score, detail }
    property var partResults: []
    readonly property int total: partResults.reduce((s, r) => s + r.score, 0)

    // Raw tallies of the part in play.
    property real raw: 0
    property string detail: ""
    property string flashText: ""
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
        partResults = []
        part = 0
        step = "intro"
        phase = 1
        page.forceActiveFocus()
    }

    function go() {
        raw = 0
        detail = ""
        flashText = ""
        switch (part) {
        case 0: target.reset(); break
        case 1: code.next(); code.right = 0; code.wrong = 0; break
        case 2: figure.reset(); break
        case 3: balloon.reset(); break
        case 4: windowGame.reset(); break
        }
        step = "play"
        partStartMs = Date.now()
        timeLeft = partSeconds
        tick.restart()
    }

    function endPart() {
        if (step !== "play")
            return
        tick.stop()
        switch (part) {
        case 0: raw = target.solved; detail = target.solved + " solved, " + target.skipped + " skipped"; break
        case 1: raw = code.right - code.wrong; detail = code.right + " right, " + code.wrong + " wrong"; break
        case 2: raw = figure.points; detail = figure.found + " found in " + figure.totalGuesses + " guesses"; break
        case 3: raw = balloon.banked; detail = balloon.banked + " banked from " + balloon.index + " balloons, " + balloon.burstsCount + " burst"; break
        case 4: raw = windowGame.hits; detail = windowGame.hits + (windowGame.hits === 1 ? " hit, " : " hits, ") + windowGame.misses + (windowGame.misses === 1 ? " miss" : " misses"); break
        }
        const r = partResults.slice()
        r.push({ name: kit.batteryName(part), raw: raw, score: kit.batteryScore(part, raw), detail: detail })
        partResults = r
        step = "done"
    }

    function nextPart() {
        if (part + 1 < 5) {
            part += 1
            step = "intro"
        } else {
            phase = 2
            const details = {}
            for (let i = 0; i < partResults.length; ++i)
                details["part" + i] = partResults[i].score
            newBest = StatsStore.record(statsKey, total, details)
        }
    }

    function showFlash(text, good) {
        flashText = text
        flashColor = good ? Theme.accent : Theme.danger
        flashTimer.restart()
    }

    GameKit { id: kit }

    Timer {
        id: tick
        interval: 100
        repeat: true
        onTriggered: {
            page.timeLeft = Math.max(0, page.partSeconds - (Date.now() - page.partStartMs) / 1000)
            if (page.timeLeft <= 0)
                page.endPart()
        }
    }

    Timer {
        id: flashTimer
        interval: 900
        onTriggered: page.flashText = ""
    }

    // ---- Part state ----

    // 1. Target
    QtObject {
        id: target
        property var puzzle: ({ numbers: [], target: 0, solution: "" })
        // Tiles: [{ value, id }]
        property var tiles: []
        property var history: []
        property int pickA: -1
        property string op: ""
        property int solved: 0
        property int skipped: 0

        function reset() {
            solved = 0
            skipped = 0
            fresh()
        }
        function fresh() {
            puzzle = kit.targetPuzzle()
            tiles = puzzle.numbers.map(v => v)
            history = []
            pickA = -1
            op = ""
        }
        function restart() {
            tiles = puzzle.numbers.map(v => v)
            history = []
            pickA = -1
            op = ""
        }
        function tapTile(i) {
            if (pickA < 0 || op === "") {
                pickA = pickA === i ? -1 : i
                return
            }
            if (i === pickA) {
                pickA = -1
                op = ""
                return
            }
            const v = kit.targetCombine(tiles[pickA], tiles[i], op)
            if (v < 0) {
                page.showFlash(op === "/" ? "Not a whole number" : "Below zero", false)
                return
            }
            history = history.concat([tiles.slice()])
            const next = []
            for (let k = 0; k < tiles.length; ++k)
                if (k !== pickA && k !== i)
                    next.push(tiles[k])
            next.splice(Math.min(pickA, i), 0, v)
            tiles = next
            pickA = -1
            op = ""
            if (tiles.length === 1) {
                if (tiles[0] === puzzle.target) {
                    solved += 1
                    page.showFlash("Solved! " + solved, true)
                    fresh()
                } else {
                    page.showFlash(tiles[0] + " is not " + puzzle.target + ": try again", false)
                    restart()
                }
            }
        }
        function undo() {
            if (history.length === 0)
                return
            tiles = history[history.length - 1]
            history = history.slice(0, -1)
            pickA = -1
            op = ""
        }
        function skip() {
            skipped += 1
            page.showFlash("One way: " + puzzle.solution, false)
            fresh()
        }
    }

    // 2. Code Match
    QtObject {
        id: code
        property var item: ({ code: "", choices: [], correct: 0 })
        property int right: 0
        property int wrong: 0
        function next() { item = kit.codeItem() }
        function choose(i) {
            if (i === item.correct) {
                right += 1
                page.showFlash("✓", true)
            } else {
                wrong += 1
                page.showFlash("✕  It was " + item.choices[item.correct], false)
            }
            next()
        }
    }

    // 3. Hidden Figure
    QtObject {
        id: figure
        property var hidden: ({ shape: 0, colour: 0, fill: 0 })
        property var guess: ({ shape: 0, colour: 0, fill: 0 })
        // Guesses at the current figure: [{ shape, colour, fill, matches }]
        property var guesses: []
        property int found: 0
        property int points: 0
        property int totalGuesses: 0
        function reset() {
            found = 0
            points = 0
            totalGuesses = 0
            fresh()
        }
        function fresh() {
            hidden = kit.hiddenFigure()
            guesses = []
        }
        function set(key, value) {
            const g = Object.assign({}, guess)
            g[key] = value
            guess = g
        }
        function submit() {
            const m = (guess.shape === hidden.shape ? 1 : 0) + (guess.colour === hidden.colour ? 1 : 0) + (guess.fill === hidden.fill ? 1 : 0)
            totalGuesses += 1
            guesses = [Object.assign({ matches: m }, guess)].concat(guesses)
            if (m === 3) {
                const p = kit.figurePoints(guesses.length)
                points += p
                found += 1
                page.showFlash("Found in " + guesses.length + "  ·  +" + p, true)
                fresh()
            }
        }
    }

    // 4. Balloon
    QtObject {
        id: balloon
        property var bursts: []
        property int index: 0
        property int pumps: 0
        property int banked: 0
        property int burstsCount: 0
        function reset() {
            bursts = kit.burstPoints()
            index = 0
            pumps = 0
            banked = 0
            burstsCount = 0
        }
        function pump() {
            if (index >= bursts.length)
                return
            pumps += 1
            if (pumps >= bursts[index]) {
                burstsCount += 1
                page.showFlash("Burst at " + pumps + "! Lost it", false)
                nextBalloon()
            }
        }
        function bank() {
            if (index >= bursts.length || pumps === 0)
                return
            banked += pumps
            page.showFlash("+" + pumps + "  (it would have burst at " + bursts[index] + ")", true)
            nextBalloon()
        }
        function nextBalloon() {
            pumps = 0
            index += 1
            if (index >= bursts.length)
                page.endPart()
        }
    }

    // 5. Window
    QtObject {
        id: windowGame
        property int level: 0
        property int hits: 0
        property int misses: 0
        property real side: 0.32
        property real cx: 0.5
        property real cy: 0.5
        function reset() {
            level = 0
            hits = 0
            misses = 0
            move()
        }
        function move() {
            side = kit.windowSide(level)
            const spot = kit.windowSpot(side)
            cx = spot.x
            cy = spot.y
        }
        function hit() {
            hits += 1
            level += 1
            move()
        }
        function miss() {
            misses += 1
            level = Math.max(0, level - 1)
            side = kit.windowSide(level)
        }
    }

    focus: true
    Keys.onPressed: (event) => {
        if (page.phase !== 1)
            return
        if (page.step !== "play") {
            if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Space) {
                page.step === "intro" ? page.go() : page.nextPart()
                event.accepted = true
            }
            return
        }
        if (page.part === 1 && event.key >= Qt.Key_1 && event.key <= Qt.Key_4) {
            code.choose(event.key - Qt.Key_1)
            event.accepted = true
        } else if (page.part === 3 && (event.key === Qt.Key_Space || event.key === Qt.Key_P)) {
            balloon.pump()
            event.accepted = true
        } else if (page.part === 3 && (event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_B)) {
            balloon.bank()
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
                gameKey: "battery"
                statsKey: page.statsKey
                format: v => v.toFixed(0) + " / 500"
                description: "Five short games back to back, like the gamified batteries trading firms screen with: "
                             + "reach a target from four numbers, pick the code that matches exactly, deduce a hidden "
                             + "figure, pump and bank balloons, and tap inside a shrinking window. About nine minutes, "
                             + "each game scored out of 100."
            }

            SectionCard {
                title: "The five games"
                Repeater {
                    model: 5
                    RowLayout {
                        required property int index
                        Layout.fillWidth: true
                        spacing: 10
                        AppIcon {
                            Layout.alignment: Qt.AlignTop
                            size: 36
                            glyph: page.partGlyphs[index]
                            tint: Theme.blue
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                text: (index + 1) + ".  " + kit.batteryName(index) + "  ·  " + Theme.clock(kit.batterySeconds(index))
                                font.bold: true
                            }
                            Label {
                                Layout.fillWidth: true
                                text: page.partRules[index]
                                color: Theme.textMuted
                                font.pixelSize: 12
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                }
            }

            SectionCard {
                title: "What it tests"
                Label {
                    Layout.fillWidth: true
                    text: "Switching between unrelated tasks under time, and arriving cold: the first seconds of every "
                          + "game go on working out the rules, and that is paid five times over. Read each game's rules "
                          + "before pressing Go; its clock only starts then."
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
                    progressText: (page.part + 1) + " / 5  ·  " + kit.batteryName(page.part)
                    timeLeft: page.step === "play" ? page.timeLeft : page.partSeconds
                    timeTotal: page.partSeconds
                    scoreLabel: "Total"
                    scoreText: page.total
                    endEnabled: page.step === "play"
                    onEndClicked: page.endPart()
                }

                Label {
                    Layout.fillWidth: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    horizontalAlignment: Text.AlignHCenter
                    text: page.flashText
                    color: page.flashColor
                    font.pixelSize: 14
                    font.bold: true
                    elide: Text.ElideRight
                    Layout.preferredHeight: 20
                }

                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.maximumWidth: Theme.maxContentWidth
                    Layout.alignment: Qt.AlignHCenter
                    currentIndex: page.step === "intro" ? 0 : page.step === "done" ? 1 : 2 + page.part

                    // Intro: the rules, then Go.
                    ColumnLayout {
                        spacing: 16
                        Item { Layout.fillHeight: true }
                        AppIcon {
                            Layout.alignment: Qt.AlignHCenter
                            size: 72
                            glyph: page.partGlyphs[page.part]
                            tint: Theme.blue
                        }
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: "Game " + (page.part + 1) + ": " + kit.batteryName(page.part)
                            font.pixelSize: 22
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: page.partRules[page.part]
                            color: Theme.textMuted
                            font.pixelSize: 15
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: Theme.clock(page.partSeconds) + " on the clock, starting on Go"
                            color: Theme.orange
                            font.pixelSize: 13
                        }
                        AccentButton {
                            Layout.alignment: Qt.AlignHCenter
                            Layout.preferredWidth: 220
                            implicitHeight: 52
                            text: "Go"
                            focusPolicy: Qt.NoFocus
                            onClicked: page.go()
                        }
                        Item { Layout.fillHeight: true }
                    }

                    // Done: the part's score.
                    ColumnLayout {
                        spacing: 14
                        Item { Layout.fillHeight: true }
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: kit.batteryName(page.part)
                            color: Theme.textMuted
                            font.pixelSize: 16
                        }
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: page.partResults.length > page.part ? page.partResults[page.part].score + " / 100" : ""
                            color: Theme.accent
                            font.pixelSize: 44
                            font.bold: true
                        }
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: page.detail
                            color: Theme.textMuted
                            font.pixelSize: 14
                        }
                        AccentButton {
                            Layout.alignment: Qt.AlignHCenter
                            Layout.preferredWidth: 220
                            implicitHeight: 52
                            text: page.part + 1 < 5 ? "Next game" : "See results"
                            focusPolicy: Qt.NoFocus
                            onClicked: page.nextPart()
                        }
                        Item { Layout.fillHeight: true }
                    }

                    // 1. Target
                    ColumnLayout {
                        spacing: 14
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: "Make " + target.puzzle.target
                            font.pixelSize: 34
                            font.bold: true
                            color: Theme.orange
                        }
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: "Solved " + target.solved + "  ·  use all four numbers"
                            color: Theme.textMuted
                            font.pixelSize: 13
                        }
                        Item { Layout.fillHeight: true }
                        RowLayout {
                            Layout.alignment: Qt.AlignHCenter
                            spacing: 12
                            Repeater {
                                model: target.tiles
                                AbstractButton {
                                    id: tile
                                    required property int modelData
                                    required property int index
                                    readonly property bool picked: target.pickA === index
                                    implicitWidth: Math.min(96, (play.width - 2 * Theme.gutter - 36) / 4)
                                    implicitHeight: implicitWidth
                                    focusPolicy: Qt.NoFocus
                                    onPressed: target.tapTile(index)
                                    background: Rectangle {
                                        radius: Theme.radius
                                        color: tile.picked ? Theme.tint(Theme.accent, 0.2) : Theme.surfaceHigh
                                        border.color: tile.picked ? Theme.accent : Theme.border
                                        border.width: tile.picked ? 2 : 1
                                    }
                                    contentItem: Label {
                                        text: tile.modelData
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                        font.pixelSize: 28
                                        font.bold: true
                                    }
                                }
                            }
                        }
                        RowLayout {
                            Layout.alignment: Qt.AlignHCenter
                            spacing: 12
                            Repeater {
                                model: [["+", "+"], ["-", "−"], ["*", "×"], ["/", "÷"]]
                                AbstractButton {
                                    id: opButton
                                    required property var modelData
                                    readonly property bool chosen: target.op === modelData[0]
                                    implicitWidth: 64
                                    implicitHeight: 56
                                    enabled: target.pickA >= 0
                                    focusPolicy: Qt.NoFocus
                                    onPressed: target.op = modelData[0]
                                    background: Rectangle {
                                        radius: Theme.radiusSmall
                                        color: opButton.chosen ? Theme.accent : Theme.surface
                                        border.color: Theme.border
                                        opacity: opButton.enabled ? 1 : 0.45
                                    }
                                    contentItem: Label {
                                        text: opButton.modelData[1]
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                        font.pixelSize: 26
                                        font.bold: true
                                        color: opButton.chosen ? Theme.accentText : Theme.text
                                    }
                                }
                            }
                        }
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: target.pickA < 0 ? "Tap a number" : target.op === "" ? "Now an operation" : "Now the second number"
                            color: Theme.textMuted
                            font.pixelSize: 13
                        }
                        Item { Layout.fillHeight: true }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10
                            AccentButton { Layout.fillWidth: true; implicitHeight: 46; outlined: true; text: "Undo"; enabled: target.history.length > 0; focusPolicy: Qt.NoFocus; onClicked: target.undo() }
                            AccentButton { Layout.fillWidth: true; implicitHeight: 46; outlined: true; text: "Skip"; focusPolicy: Qt.NoFocus; onClicked: target.skip() }
                        }
                    }

                    // 2. Code Match
                    ColumnLayout {
                        spacing: 12
                        Item { Layout.fillHeight: true }
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: "Find this code"
                            color: Theme.textMuted
                            font.pixelSize: 13
                        }
                        Rectangle {
                            Layout.alignment: Qt.AlignHCenter
                            implicitWidth: codeLabel.implicitWidth + 40
                            implicitHeight: codeLabel.implicitHeight + 20
                            radius: Theme.radiusSmall
                            color: Theme.surfaceHigh
                            border.color: Theme.orange
                            Label {
                                id: codeLabel
                                anchors.centerIn: parent
                                text: code.item.code
                                font.pixelSize: 34
                                font.bold: true
                                font.family: "DejaVu Sans Mono"
                                color: Theme.orange
                            }
                        }
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: code.right + " right  ·  " + code.wrong + " wrong"
                            color: Theme.textMuted
                            font.pixelSize: 13
                        }
                        Item { Layout.fillHeight: true }
                        GridLayout {
                            Layout.fillWidth: true
                            columns: 2
                            rowSpacing: 10
                            columnSpacing: 10
                            Repeater {
                                model: code.item.choices
                                AbstractButton {
                                    id: codeChoice
                                    required property string modelData
                                    required property int index
                                    Layout.fillWidth: true
                                    implicitHeight: 64
                                    focusPolicy: Qt.NoFocus
                                    onPressed: code.choose(index)
                                    background: Rectangle {
                                        radius: Theme.radiusSmall
                                        color: codeChoice.down ? Theme.border : Theme.surface
                                        border.color: Theme.border
                                    }
                                    contentItem: Label {
                                        text: codeChoice.modelData
                                        horizontalAlignment: Text.AlignHCenter
                                        verticalAlignment: Text.AlignVCenter
                                        font.pixelSize: 24
                                        font.family: "DejaVu Sans Mono"
                                    }
                                }
                            }
                        }
                    }

                    // 3. Hidden Figure
                    ColumnLayout {
                        spacing: 10
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: "Found " + figure.found + "  ·  " + figure.points + " points  ·  guess " + (figure.guesses.length + 1)
                            color: Theme.textMuted
                            font.pixelSize: 13
                        }
                        // The guess being built.
                        RowLayout {
                            Layout.alignment: Qt.AlignHCenter
                            spacing: 16
                            Rectangle {
                                implicitWidth: 84
                                implicitHeight: 84
                                radius: Theme.radiusSmall
                                color: Theme.surfaceHigh
                                border.color: Theme.border
                                MatrixFigure {
                                    anchors.fill: parent
                                    anchors.margins: 10
                                    shape: figure.guess.shape
                                    count: 1
                                    fill: figure.guess.fill
                                    colourIndex: figure.guess.colour
                                }
                            }
                            AccentButton {
                                implicitWidth: 120
                                implicitHeight: 52
                                text: "Guess"
                                focusPolicy: Qt.NoFocus
                                onClicked: figure.submit()
                            }
                        }
                        // Pickers: shape, colour, fill.
                        Repeater {
                            model: [{ key: "shape", count: 4 }, { key: "colour", count: 4 }, { key: "fill", count: 3 }]
                            RowLayout {
                                id: pickerRow
                                required property var modelData
                                Layout.alignment: Qt.AlignHCenter
                                spacing: 8
                                Repeater {
                                    model: pickerRow.modelData.count
                                    AbstractButton {
                                        id: option
                                        required property int index
                                        readonly property bool on: figure.guess[pickerRow.modelData.key] === index
                                        implicitWidth: 52
                                        implicitHeight: 52
                                        focusPolicy: Qt.NoFocus
                                        onPressed: figure.set(pickerRow.modelData.key, index)
                                        background: Rectangle {
                                            radius: 10
                                            color: Theme.surface
                                            border.color: option.on ? Theme.accent : Theme.border
                                            border.width: option.on ? 2 : 1
                                        }
                                        contentItem: MatrixFigure {
                                            shape: pickerRow.modelData.key === "shape" ? option.index : pickerRow.modelData.key === "fill" ? 1 : 0
                                            count: 1
                                            fill: pickerRow.modelData.key === "fill" ? option.index : 0
                                            colourIndex: pickerRow.modelData.key === "colour" ? option.index : 1
                                        }
                                    }
                                }
                            }
                        }
                        // Guesses so far at this figure, latest first.
                        ListView {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            clip: true
                            spacing: 4
                            model: figure.guesses
                            delegate: RowLayout {
                                required property var modelData
                                width: ListView.view.width
                                spacing: 10
                                MatrixFigure {
                                    implicitWidth: 30
                                    implicitHeight: 30
                                    shape: modelData.shape
                                    count: 1
                                    fill: modelData.fill
                                    colourIndex: modelData.colour
                                }
                                Label {
                                    Layout.fillWidth: true
                                    text: modelData.matches + " of 3 match"
                                    color: modelData.matches === 0 ? Theme.danger : modelData.matches === 2 ? Theme.warning : Theme.text
                                }
                            }
                        }
                    }

                    // 4. Balloon
                    ColumnLayout {
                        spacing: 12
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: "Balloon " + Math.min(balloon.index + 1, 8) + " / 8  ·  banked " + balloon.banked
                            color: Theme.textMuted
                            font.pixelSize: 13
                        }
                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Rectangle {
                                readonly property real maxSide: Math.min(parent.width, parent.height)
                                width: maxSide * (0.18 + 0.8 * balloon.pumps / 32)
                                height: width * 1.1
                                radius: width / 2
                                anchors.centerIn: parent
                                color: Theme.tint(Theme.danger, 0.85)
                                Behavior on width { enabled: Theme.animate; NumberAnimation { duration: 90 } }
                                Label {
                                    anchors.centerIn: parent
                                    text: balloon.pumps
                                    font.pixelSize: 28
                                    font.bold: true
                                    color: "white"
                                }
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10
                            AccentButton { Layout.fillWidth: true; implicitHeight: 56; text: "Pump"; focusPolicy: Qt.NoFocus; onClicked: balloon.pump() }
                            AccentButton { Layout.fillWidth: true; implicitHeight: 56; outlined: true; text: "Bank " + balloon.pumps; enabled: balloon.pumps > 0; focusPolicy: Qt.NoFocus; onClicked: balloon.bank() }
                        }
                    }

                    // 5. Window
                    Rectangle {
                        id: arena
                        radius: Theme.radiusSmall
                        color: Theme.surface
                        border.color: Theme.border
                        readonly property real unit: Math.min(width, height)
                        MouseArea {
                            anchors.fill: parent
                            onPressed: (mouse) => {
                                const s = windowGame.side * arena.unit
                                const x0 = windowGame.cx * arena.width - s / 2, y0 = windowGame.cy * arena.height - s / 2
                                if (mouse.x >= x0 && mouse.x <= x0 + s && mouse.y >= y0 && mouse.y <= y0 + s)
                                    windowGame.hit()
                                else
                                    windowGame.miss()
                            }
                        }
                        Rectangle {
                            readonly property real s: windowGame.side * arena.unit
                            width: s
                            height: s
                            x: windowGame.cx * arena.width - s / 2
                            y: windowGame.cy * arena.height - s / 2
                            radius: 4
                            color: Theme.tint(Theme.blue, 0.35)
                            border.color: Theme.blue
                            border.width: 2
                        }
                        Label {
                            anchors.top: parent.top
                            anchors.horizontalCenter: parent.horizontalCenter
                            anchors.topMargin: 8
                            text: windowGame.hits + (windowGame.hits === 1 ? " hit" : " hits") + "  ·  " + windowGame.misses + (windowGame.misses === 1 ? " miss" : " misses")
                            color: Theme.textMuted
                            font.pixelSize: 13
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
                label: "Points out of 500"
                value: page.total
                highlight: page.newBest
                caption: StatsStore.revision >= 0 && StatsStore.hasScores(page.statsKey)
                         ? "Best " + StatsStore.best(page.statsKey).toFixed(0) : ""
            }

            SectionCard {
                title: "By game"
                Repeater {
                    model: page.partResults
                    ColumnLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 2
                        RowLayout {
                            Layout.fillWidth: true
                            Label { Layout.fillWidth: true; text: modelData.name; font.bold: true }
                            Label { text: modelData.score + " / 100"; font.bold: true; color: modelData.score >= 70 ? Theme.accent : modelData.score >= 40 ? Theme.warning : Theme.danger }
                        }
                        Label { Layout.fillWidth: true; text: modelData.detail; color: Theme.textMuted; font.pixelSize: 12 }
                    }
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
