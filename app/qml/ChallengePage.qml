import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

Page {
    id: page
    required property string mode
    readonly property var game: GameCatalog.find(mode)
    title: !game ? "" : mixed && width < 400 ? game.shortName : game.name
    background: PageBackground {}
    readonly property bool mixed: game && game.tag === "MOCK"
    readonly property var plan: kit.challengePlan(mode)
    readonly property bool separate: plan.secondSeconds > 0
    readonly property int duration: separate && answers.length >= plan.split ? plan.secondSeconds : plan.seconds
    readonly property string formatText: {
        if (separate)
            return plan.split + " in " + Theme.clock(plan.seconds) + ", then "
                   + (plan.count - plan.split) + " in " + Theme.clock(plan.secondSeconds)
        return plan.count + " questions" + (plan.seconds ? " in " + Theme.clock(plan.seconds) : " · Untimed")
    }
    property bool revealed: false
    readonly property bool showChoices: !plan.discussion || revealed
    readonly property var instructions: ({
        routes: "Count paths through a point by multiplying the ways to get there by the ways to finish. To avoid it, subtract that count from all paths.",
        samples: "Count the draws that fit the question. If you know something about the draw, restrict the sample space first. For estimates, choose the closest percentage.",
        logic: "Join clues at a shared runner. A gap of one place means consecutive finishes. Check the order against every clue.",
        maths: "Break products into tens and units. For a percentage change, first identify which amount represents 100%.",
        pattern: "Look for alternating steps, or separate the odd and even positions into two series.",
        shift: "Recover the total from the original mean. Weight each group mean by its size when estimating a combined mean.",
        trace: "Write the starting value at step zero. Recheck the rule after each update. If a value repeats, look for a cycle."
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
    readonly property bool compact: height < 390
    readonly property color accent: game ? game.tint : Theme.accent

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
        revealed = false
        remaining = plan.seconds
        deadline = Date.now() + plan.seconds * 1000
        phase = 1
        forceActiveFocus()
    }
    function finish() {
        if (!inGame)
            return
        phase = 2
        // Keep old and new histories on the same ten-point scale.
        newBest = StatsStore.record(mode, 10 * score / paper.length, {
            total: paper.length,
            right: score, skipped: answers.filter(a => a === -1).length,
            unreached: paper.length - answers.length + answers.filter(a => a === -2).length
        })
    }
    function roundScore(section) {
        const offset = section === 0 ? 0 : plan.split
        const end = section === 0 ? plan.split : paper.length
        let count = 0
        for (let i = offset; i < end && i < answers.length; ++i)
            if (paper[i].correct === answers[i])
                ++count
        return count + " / " + (end - offset)
    }
    function levelScore(level) {
        let total = 0, correct = 0
        for (let i = 0; i < paper.length; ++i) {
            if (paper[i].level !== level)
                continue
            ++total
            if (paper[i].correct === answers[i])
                ++correct
        }
        return correct + " / " + total
    }
    function startSecond(start) {
        deadline = start + plan.secondSeconds * 1000
        revealed = false
        clockTick.refresh()
    }
    function expire() {
        if (separate && answers.length < plan.split) {
            // Preserve the original deadline across suspension. Unreached
            // questions count separately from deliberate skips.
            answers = answers.concat(Array(plan.split - answers.length).fill(-2))
            startSecond(deadline)
        } else {
            finish()
        }
    }
    function submit(choice) {
        if (!inGame || !question)
            return
        if (duration && Date.now() >= deadline) {
            expire()
            return
        }
        if (!showChoices && choice >= 0)
            return
        if (question.correct === choice)
            ++score
        answers = answers.concat([choice])
        revealed = false
        if (answers.length === paper.length)
            finish()
        else if (separate && answers.length === plan.split)
            startSecond(Date.now())
    }

    // Wake at the next displayed second. The deadline still governs every submission,
    // including a tap just after waking the device or resuming a backgrounded app.
    Timer {
        id: clockTick
        function refresh() {
            stop()
            if (!page.inGame || !page.duration)
                return
            const ms = Math.max(0, page.deadline - Date.now())
            page.remaining = Math.ceil(ms / 1000)
            if (!ms)
                page.expire()
            else if (Qt.application.state !== Qt.ApplicationSuspended) {
                interval = (ms % 1000) || 1000
                start()
            }
        }
        onTriggered: refresh()
    }
    onInGameChanged: clockTick.refresh()
    Connections {
        target: Qt.application
        function onStateChanged() { clockTick.refresh() }
    }
    Keys.onPressed: event => {
        if (!page.inGame || event.isAutoRepeat)
            return
        if (!page.showChoices && (event.key === Qt.Key_Space || event.key === Qt.Key_Return))
            page.revealed = true
        else if (event.key >= Qt.Key_1 && event.key <= Qt.Key_4)
            page.submit(event.key - Qt.Key_1)
        else if (event.key === Qt.Key_Tab)
            page.submit(-1)
        // Let Main handle Escape like Back, including the optional leave dialog.
        // Only End, timeout or completing the paper should save an attempt.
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
                format: v => v.toFixed(page.mixed ? 1 : 0) + " / 10"
                description: page.formatText + ". One point per correct answer."
                             + (page.mixed ? " History is scaled to 10." : " Review every solution at the end.")
            }
            SectionCard {
                title: !page.mixed ? "How to solve it" : page.plan.discussion ? "Think aloud" : "Practice format"
                Label {
                    Layout.fillWidth: true
                    text: page.mixed ? page.game.subtitle
                                     : page.instructions[page.mode] || ""
                    color: Theme.text
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    visible: page.mixed
                    text: (page.plan.discussion ? "Solve first, then reveal the choices to check your answer. " : "")
                          + "Unofficial practice. Formats vary by role and year. Scores do not predict a hiring result."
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
                spacing: page.compact ? 4 : 10
                PlayHeader {
                    progressText: "Q" + Math.min(page.answers.length + 1, page.plan.count) + "/" + page.plan.count
                    progress: page.answers.length / page.plan.count
                    timeTotal: page.duration
                    timeLeft: page.remaining
                    scoreLabel: page.mixed || page.compact || page.width < 360 ? "" : "Right"
                    scoreText: page.mixed ? "" : String(page.score)
                    onEndClicked: page.finish()
                    AccentButton {
                        visible: page.compact
                        Layout.fillWidth: false
                        implicitHeight: 40
                        focusPolicy: Qt.NoFocus
                        variant: "text"
                        font.pixelSize: Theme.fontBody
                        text: "Skip"
                        onClicked: page.submit(-1)
                    }
                }
                RowLayout {
                    visible: !page.compact
                    Layout.fillWidth: true
                    spacing: 10
                    Label {
                        Layout.fillWidth: true
                        font.bold: true
                        font.pixelSize: Theme.fontBody
                        color: page.accent
                        text: !page.question ? "" : (page.separate ? (page.answers.length < page.plan.split ? "1/2  " : "2/2  ") : "")
                              + (page.mixed ? page.question.kind + "  ·  " : "") + page.question.level
                        elide: Text.ElideRight
                    }
                    // Marks distinguish skips without giving away the mock's answers.
                    Row {
                        visible: page.plan.count <= 10
                        spacing: 4
                        Repeater {
                            model: parent.visible ? page.plan.count : 0
                            Rectangle {
                                required property int index
                                width: page.width < 390 ? 5 : 10
                                height: 7
                                radius: 2
                                readonly property bool skipped: index < page.answers.length && page.answers[index] < 0
                                color: index < page.answers.length && !skipped ? page.accent : Theme.surfaceHigh
                                border.color: skipped ? Theme.warning : index === page.answers.length ? Theme.text : "transparent"
                            }
                        }
                    }
                }
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.minimumHeight: 40
                    color: Theme.surface
                    radius: Theme.radius
                    border.color: Theme.border
                    Flickable {
                        id: promptView
                        anchors.fill: parent
                        anchors.margins: page.compact ? 5 : 16
                        contentWidth: width
                        contentHeight: Math.max(height, prompt.implicitHeight)
                        interactive: contentHeight > height
                        clip: true
                        boundsBehavior: Flickable.StopAtBounds
                        ScrollIndicator.vertical: ScrollIndicator {}
                        Label {
                            id: prompt
                            width: promptView.width
                            y: Math.max(0, (promptView.height - implicitHeight) / 2)
                            horizontalAlignment: Text.AlignHCenter
                            text: page.question ? page.question.prompt : ""
                            onTextChanged: {
                                promptView.cancelFlick()
                                promptView.contentY = 0
                            }
                            color: Theme.text
                            wrapMode: Text.WordWrap
                            lineHeight: 1.12
                            font.pixelSize: text.length < 38 ? 32 : page.compact ? 15
                                            : Math.max(17, Math.min(22, page.width * 0.05))
                        }
                    }
                }
                AccentButton {
                    visible: !page.showChoices
                    focusPolicy: Qt.NoFocus
                    text: "Reveal choices"
                    onClicked: page.revealed = true
                }
                GridLayout {
                    visible: page.showChoices
                    columns: page.height < 390 && page.width >= 540 ? 4 : 2
                    Layout.fillWidth: true
                    uniformCellWidths: true
                    columnSpacing: 8
                    rowSpacing: 8
                    Repeater {
                        model: 4
                        AccentButton {
                            required property int index
                            focusPolicy: Qt.NoFocus
                            variant: "outlined"
                            implicitHeight: page.compact ? 48 : 58
                            horizontalPadding: 6
                            font.pixelSize: text.length >= 8 ? 17 : 21
                            font.family: Theme.fontMono
                            text: page.question ? page.question.choices[index] : ""
                            background: Rectangle {
                                radius: Theme.radius
                                color: parent.down ? Theme.surfaceHigh : Theme.surface
                                border.color: Theme.tint(page.accent, parent.down ? 1 : 0.48)
                            }
                            Label {
                                visible: !Theme.usesOnScreenKeypad && parent.width >= 150
                                anchors.left: parent.left
                                anchors.leftMargin: 9
                                anchors.verticalCenter: parent.verticalCenter
                                text: parent.index + 1
                                font.family: Theme.fontMono
                                font.pixelSize: 12
                                color: page.accent
                            }
                            onClicked: page.submit(index)
                        }
                    }
                }
                AccentButton {
                    focusPolicy: Qt.NoFocus
                    variant: "text"
                    visible: !page.compact
                    text: Theme.usesOnScreenKeypad ? "Skip" : "Skip  ·  Tab"
                    onClicked: page.submit(-1)
                }
            }
        }

        // Only allocate the solution cards and recap while reviewing. Replaying
        // also starts with a fresh scroll position and no previous result bindings.
        Loader {
            active: page.phase === 2
            sourceComponent: ActionScaffold {
                id: recap
                property int first: 0
                readonly property int end: Math.min(first + 10, page.paper.length)
                primaryText: "Play again"
                secondaryText: "Back to set-up"
                onPrimaryClicked: page.begin()
                onSecondaryClicked: page.phase = 0
                ResultHeader {
                    label: "Score out of " + page.paper.length
                    value: page.score
                    highlight: page.newBest
                    caption: page.answers.filter(a => a >= 0).length + " of " + page.paper.length + " answered"
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    Repeater {
                        model: page.mixed ? (page.plan.split < page.plan.count ? [0, 1] : []) : ["Warm-up", "Core", "Stretch"]
                        StatTile {
                            required property var modelData
                            label: page.mixed ? page.game.topics[modelData] : modelData
                            value: page.mixed ? page.roundScore(modelData) : page.levelScore(modelData)
                            valueColor: Theme.accent
                        }
                    }
                }
                RowLayout {
                    visible: page.paper.length > 10
                    Layout.fillWidth: true
                    AccentButton {
                        variant: "text"
                        text: "Previous"
                        enabled: recap.first > 0
                        onClicked: recap.first -= 10
                    }
                    Label {
                        text: (recap.first + 1) + "–" + recap.end
                        horizontalAlignment: Text.AlignHCenter
                        Layout.fillWidth: true
                    }
                    AccentButton {
                        variant: "text"
                        text: "Next"
                        enabled: recap.end < page.paper.length
                        onClicked: recap.first += 10
                    }
                }
                Repeater {
                    model: page.paper.slice(recap.first, recap.end)
                    SectionCard {
                        id: review
                        required property int index
                        required property var modelData
                        readonly property int position: recap.first + index
                        readonly property int pick: position < page.answers.length ? page.answers[position] : -2
                        title: (position + 1) + ".  " + (page.mixed ? modelData.kind : modelData.level)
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
}
