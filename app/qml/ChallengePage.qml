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
    readonly property bool mixed: game && game.tag === "MOCK"
    readonly property int duration: mixed ? game.seconds : 180
    readonly property var instructions: ({
        routes: "Count paths through a point by multiplying the ways to get there by the ways to finish. To avoid it, subtract that count from all paths.",
        samples: "Count subsets of each colour. Multiply those counts and divide by the number of ways to draw the whole sample.",
        logic: "A gap of one place means consecutive finishes. Join clues at a shared runner, then fit the line into four positions.",
        maths: "Work out the product or percentage first. Then apply the final addition or subtraction.",
        pattern: "Look for alternating steps, or separate the odd and even positions into two series.",
        shift: "Recover the total from the original mean. Adjust the total and check whether the number of readings changes.",
        trace: "Track the running value one step at a time. Check which branch applies on each iteration."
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
        remaining = duration
        deadline = Date.now() + duration * 1000
        phase = 1
        forceActiveFocus()
    }
    function finish() {
        if (!inGame)
            return
        phase = 2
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

    // Wake at the next displayed second. The deadline still governs every submission,
    // including a tap just after waking the device or resuming a backgrounded app.
    Timer {
        id: clockTick
        function refresh() {
            stop()
            if (!page.inGame)
                return
            const ms = Math.max(0, page.deadline - Date.now())
            page.remaining = Math.ceil(ms / 1000)
            if (!ms)
                page.finish()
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
        if (event.key >= Qt.Key_1 && event.key <= Qt.Key_4)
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
                format: v => v.toFixed(0) + " / 10"
                description: "10 questions in " + Theme.clock(page.duration)
                             + ". One point for each correct answer. Skip to move on. Review every solution at the end."
            }
            SectionCard {
                title: page.mixed ? "Two rounds, one clock" : "How to solve it"
                Label {
                    Layout.fillWidth: true
                    text: page.mixed ? page.game.subtitle + " Aim for " + (page.duration / 10)
                                       + " seconds per question." : page.instructions[page.mode] || ""
                    color: Theme.text
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    visible: page.mixed
                    text: "Original practice. Real assessments vary by role. Difficulty has not been calibrated against employer tests."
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
                    progressText: "Q " + Math.min(page.answers.length + 1, 10) + " / 10"
                    timeTotal: page.duration
                    timeLeft: page.remaining
                    scoreLabel: page.mixed || page.compact ? "" : "Right"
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
                        text: page.question ? (page.mixed ? "Round " + (page.answers.length < 5 ? 1 : 2)
                                                + "  ·  " + page.question.kind : "Progress") : ""
                        elide: Text.ElideRight
                    }
                    // Marks distinguish skips without giving away the mock's answers.
                    Row {
                        spacing: 4
                        Repeater {
                            model: 10
                            Rectangle {
                                required property int index
                                width: page.width < 390 ? 7 : 10
                                height: 7
                                radius: 2
                                color: index < page.answers.length
                                       ? (page.answers[index] < 0 ? Theme.warning : page.accent) : Theme.surfaceHigh
                                border.color: index === page.answers.length ? Theme.text : "transparent"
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
                GridLayout {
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
                            font.pixelSize: 21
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
                        model: page.mixed ? [0, 5] : []
                        StatTile {
                            required property int modelData
                            label: page.paper[modelData].kind
                            value: page.roundScore(modelData)
                            valueColor: Theme.accent
                        }
                    }
                }
                Repeater {
                    model: page.paper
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
}
