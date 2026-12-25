import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// A firm's practice assessment, or Quant Maths: sections with their own clocks, played by MockExam. Tests keep every
// verdict for the end; interviews show the working after each answer and stop the clock while it is read.
Page {
    id: page
    required property string mode
    readonly property var game: GameCatalog.find(mode)
    readonly property bool firm: game && game.section === "MOCK ASSESSMENTS"
    title: !game ? "" : firm && width < 400 ? game.shortName : game.name
    background: PageBackground {}

    // -1 plays every section.
    property int part: -1
    property bool newBest: false
    property bool recorded: false
    readonly property bool inGame: exam.running
    readonly property var section: exam.sections[exam.sectionIndex] || ({})
    readonly property bool timed: exam.sections.some(s => s.seconds > 0)

    function begin(which) {
        part = which
        newBest = false
        recorded = false
        play.revealing = false
        exam.start(which)
        forceActiveFocus()
    }

    function handleBack() {
        // The last answer's working is still up: go on to the results.
        if (!exam.running && play.revealing) {
            play.revealing = false
            return true
        }
        if (!exam.running)
            return false
        play.revealing = false
        exam.reset()
        return true
    }

    function number(v) {
        return (v < 0 ? "−" : "") + (Number.isInteger(v) ? Math.abs(v).toFixed(0) : Math.abs(v).toFixed(1))
    }

    function minutes(seconds) {
        return seconds < 60 ? Math.round(seconds) + " s" : (seconds % 60 ? (seconds / 60).toFixed(1) : seconds / 60) + " min"
    }

    // "26 questions in 25 min  ·  −1 if wrong". A section practiced alone can have less time than in the full set.
    function rules(s, alone) {
        return s.count + (s.count === 1 ? " question" : " questions")
               + (s.perQuestion ? ", " + (s.seconds / s.count) + " s each"
                  : alone && s.soloSeconds > 0 ? " in " + minutes(s.soloSeconds)
                  : s.sharesClock ? " on the same clock" : s.seconds > 0 ? " in " + minutes(s.seconds) : "")
               + (s.negative ? "  ·  −1 if wrong" : "")
    }

    // How to type the answers of what is about to be played.
    function precision() {
        const played = exam.sections.filter((s, i) => part < 0 || part === i)
        return [played.some(s => s.rounded) ? "Give two decimals, or three if the answer is below 0.1. Fractions work too. "
                                              + "Percentages to one decimal." : "",
                played.some(s => s.exact) ? "Plain sums need the exact answer." : ""].filter(t => t !== "").join(" ")
    }

    function gradeColor(grade) {
        return grade === "correct" ? Theme.accent : grade === "close" ? Theme.warning
             : grade === "wrong" ? Theme.danger : Theme.textMuted
    }

    MockExam {
        id: exam
        key: page.mode
        onGameOver: {
            // Only whole exams go in the history, on a ten-point scale so papers of any length compare.
            if (exam.part !== -1 || exam.correct + exam.close + exam.wrong === 0)
                return
            page.recorded = true
            page.newBest = StatsStore.record(page.mode, Math.max(0, 10 * exam.net / exam.total), {
                total: exam.total, right: exam.correct, close: exam.close, wrong: exam.wrong,
                skipped: exam.skipped - exam.unreached, unreached: exam.unreached
            })
        }
    }

    Connections {
        target: Qt.application
        function onStateChanged() {
            // Catch up with a clock that ran out while the app was in the background.
            if (Qt.application.state === Qt.ApplicationActive)
                exam.checkClock()
        }
    }

    focus: true
    Keys.onPressed: (event) => {
        if (event.key === Qt.Key_Escape)
            return // like Back, which may ask first
        if (exam.waiting && !play.revealing) {
            if ((event.key === Qt.Key_Return || event.key === Qt.Key_Enter) && !event.isAutoRepeat)
                exam.beginSection()
            event.accepted = event.key === Qt.Key_Return || event.key === Qt.Key_Enter || event.key === Qt.Key_Tab
            return
        }
        if (play.handleKey(event))
            event.accepted = true
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: play.revealing ? 1 : exam.running ? (exam.waiting ? 2 : 1) : exam.finished ? 3 : 0

        // ---- Set-up ----
        ActionScaffold {
            primaryText: page.part < 0 ? "Start" : "Practice section"
            onPrimaryClicked: page.begin(page.part)

            GameHeader {
                gameKey: page.mode
                statsKey: page.mode
                format: v => v.toFixed(1) + " / 10"
                description: page.game ? page.game.about : ""
            }

            SectionCard {
                title: page.firm ? (exam.interview ? "The interview" : "The test") : "The set"
                spacing: 12
                Repeater {
                    model: exam.sections
                    ColumnLayout {
                        id: sectionRow
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        opacity: page.part < 0 || page.part === index ? 1 : 0.4
                        spacing: 2
                        Label {
                            Layout.fillWidth: true
                            text: sectionRow.modelData.name
                            font.pixelSize: Theme.fontTitle
                            font.bold: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            text: page.rules(sectionRow.modelData, page.part === sectionRow.index)
                            color: Theme.textMuted
                            font.pixelSize: Theme.fontBody
                            wrapMode: Text.WordWrap
                        }
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: (exam.interview ? "You see the worked answer after each question"
                                            + (page.timed ? ", with the clock stopped." : ".")
                                          : "Answers stay hidden until the end, and you can't go back.")
                          + " A close estimate scores half. Mistakes go to Review Mistakes."
                    color: Theme.text
                    font.pixelSize: Theme.fontBody
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    visible: text !== ""
                    text: page.precision()
                    color: Theme.text
                    font.pixelSize: Theme.fontBody
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                visible: exam.sections.length > 1
                title: "Short on time?"
                Label {
                    Layout.fillWidth: true
                    text: "Practice one section. Only the full set counts towards your scores."
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontBody
                    wrapMode: Text.WordWrap
                }
                ChoiceChips {
                    model: ["Full set"].concat(exam.sections.map(s => s.name))
                    currentIndex: page.part + 1
                    onActivated: index => page.part = index - 1
                }
            }

            SectionCard {
                visible: page.firm
                title: "How real is it?"
                Label {
                    Layout.fillWidth: true
                    text: page.game ? page.game.basis || "" : ""
                    color: Theme.text
                    font.pixelSize: Theme.fontBody
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    text: "Unofficial, with original questions. Tests change by role, office and year, so go by your own "
                          + "invitation. Your score does not predict a hiring result."
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontBodySmall
                    wrapMode: Text.WordWrap
                }
            }
        }

        // ---- Playing ----
        DrillPlay {
            id: play
            runner: exam
            showVerdicts: exam.interview
            explainAll: true
            showTopic: !page.firm
            escapeText: "leave"
            timeTotal: exam.clockTotal
            timeLeft: exam.clockLeft
            customEnd: true
            onEndRequested: exam.endSection()
            onRevealingChanged: exam.setPaused(revealing)
            heading: {
                if (revealing)
                    return "Answer"
                const place = exam.sectionPosition + "/" + (page.section.count || 0)
                return exam.sections.length > 1 && page.width >= 380 ? page.section.name + " " + place : "Q " + place
            }
        }

        // ---- Between sections ----
        ActionScaffold {
            primaryText: "Start section"
            secondaryText: "Finish here"
            onPrimaryClicked: {
                exam.beginSection()
                page.forceActiveFocus()
            }
            onSecondaryClicked: exam.stop()
            SectionCard {
                title: "Next: " + (page.section.name || "")
                Label {
                    Layout.fillWidth: true
                    text: page.section.count ? page.rules(page.section) : ""
                    font.pixelSize: Theme.fontTitle
                    wrapMode: Text.WordWrap
                }
                Label {
                    Layout.fillWidth: true
                    text: "The clock is stopped. It starts when you press Start section."
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontBody
                    wrapMode: Text.WordWrap
                }
            }
        }

        // ---- Results ----
        // Only built while it shows, so a long review costs nothing during play.
        Loader {
            active: exam.finished && !play.revealing
            sourceComponent: ActionScaffold {
                id: recap
                property bool mistakesOnly: false
                property int first: 0
                readonly property var questions: {
                    const all = exam.review.map((q, i) => Object.assign({ number: i + 1, reached: exam.wasReached(i) }, q))
                    return mistakesOnly ? all.filter(q => q.grade !== "correct") : all
                }
                readonly property int end: Math.min(first + 10, questions.length)
                readonly property int saved: MistakeDeck.collecting ? exam.wrong : 0
                primaryText: "Try again"
                secondaryText: "Back to set-up"
                onPrimaryClicked: page.begin(page.part)
                onSecondaryClicked: exam.reset()

                ResultHeader {
                    label: "Score out of " + exam.total
                    value: page.number(exam.net)
                    highlight: page.recorded && page.newBest && StatsStore.plays(page.mode) > 1
                    badge: highlight ? "★ New best" : ""
                    caption: exam.part >= 0 ? "Section practice: not scored"
                             : page.recorded ? "Saved as " + Math.max(0, 10 * exam.net / exam.total).toFixed(1) + " / 10" : ""
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8
                    StatTile { label: "Right"; value: exam.correct; valueColor: Theme.accent }
                    StatTile { label: "Close"; value: exam.close; valueColor: Theme.warning }
                    StatTile { label: "Wrong"; value: exam.wrong; valueColor: Theme.danger }
                    StatTile { label: "Blank"; value: exam.skipped }
                }
                SectionCard {
                    title: "By section"
                    Repeater {
                        model: exam.breakdown
                        ColumnLayout {
                            id: sectionResult
                            required property var modelData
                            readonly property int answered: modelData.correct + modelData.close + modelData.wrong
                            Layout.fillWidth: true
                            spacing: 2
                            RowLayout {
                                Layout.fillWidth: true
                                Label {
                                    Layout.fillWidth: true
                                    text: sectionResult.modelData.name
                                    font.bold: true
                                    elide: Text.ElideRight
                                }
                                Label {
                                    text: page.number(sectionResult.modelData.net) + " / " + sectionResult.modelData.max
                                    color: Theme.accent
                                    font.bold: true
                                }
                            }
                            Label {
                                Layout.fillWidth: true
                                text: sectionResult.answered === 0 ? "Nothing answered"
                                      : sectionResult.answered + " answered, "
                                        + Math.round(100 * sectionResult.modelData.correct / sectionResult.answered) + "% right, "
                                        + (sectionResult.modelData.seconds / sectionResult.answered).toFixed(
                                              sectionResult.modelData.seconds / sectionResult.answered < 10 ? 1 : 0) + " s each"
                                color: Theme.textMuted
                                font.pixelSize: Theme.fontBodySmall
                                wrapMode: Text.WordWrap
                            }
                        }
                    }
                }
                AccentButton {
                    visible: recap.saved > 0
                    text: recap.saved + (recap.saved === 1 ? " mistake saved" : " mistakes saved") + ": Review later"
                    variant: "tonal"
                    fill: Theme.warning
                    font.pixelSize: 15
                    onClicked: page.StackView.view.push(Qt.resolvedUrl("ReviewPage.qml"))
                }
                SegmentedChoice {
                    visible: exam.review.length > 0
                    model: ["All questions", "Missed only"]
                    currentIndex: recap.mistakesOnly ? 1 : 0
                    onActivated: index => {
                        recap.first = 0
                        recap.mistakesOnly = index === 1
                    }
                }
                RowLayout {
                    visible: recap.questions.length > 10
                    Layout.fillWidth: true
                    AccentButton {
                        variant: "text"
                        text: "Previous"
                        enabled: recap.first > 0
                        onClicked: recap.first -= 10
                    }
                    Label {
                        text: (recap.first + 1) + "–" + recap.end + " of " + recap.questions.length
                        horizontalAlignment: Text.AlignHCenter
                        Layout.fillWidth: true
                    }
                    AccentButton {
                        variant: "text"
                        text: "Next"
                        enabled: recap.end < recap.questions.length
                        onClicked: recap.first += 10
                    }
                }
                Repeater {
                    model: recap.questions.slice(recap.first, recap.end)
                    SectionCard {
                        id: card
                        required property var modelData
                        title: modelData.number + ".  " + modelData.topic
                        Label {
                            Layout.fillWidth: true
                            text: card.modelData.prompt
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            text: (!card.modelData.reached ? "Not reached" : card.modelData.grade === "skipped" ? "Skipped"
                                   : (card.modelData.grade === "close" ? "Close: " : "You: ") + card.modelData.given)
                                  + (card.modelData.grade === "correct" ? "  ✓" : "")
                            color: page.gradeColor(card.modelData.grade)
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: card.modelData.grade !== "correct"
                            text: "Answer: " + card.modelData.answer
                            color: Theme.accent
                            font.bold: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: text !== ""
                            text: card.modelData.explanation
                            color: Theme.textMuted
                            font.pixelSize: Theme.fontBodySmall
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }
        }
    }
}
