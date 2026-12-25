import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Weak Spots: the topics answered worst lately, and ten untimed questions from them.
Page {
    id: page
    title: "Weak Spots"
    background: PageBackground {}

    readonly property var topics: TopicLog.revision >= 0 ? TopicLog.weakest(5) : []
    readonly property bool inGame: session.running
    // The topics being practiced, so "Practice again" works even once none of them is weak.
    property var practiced: []
    readonly property string quitMessage: "The answers you've given still count towards your weak spots."

    function handleBack() {
        // The last answer's working is still up: go on to the results.
        if (!session.running && play.revealing) {
            play.revealing = false
            return true
        }
        if (session.running) {
            play.revealing = false
            session.reset()
            return true
        }
        return false
    }

    function begin(topics) {
        practiced = topics
        play.revealing = false
        if (session.start(topics))
            page.forceActiveFocus()
    }

    function gradeColor(grade) {
        return grade === "correct" ? Theme.accent : grade === "close" ? Theme.warning
             : grade === "wrong" ? Theme.danger : Theme.textMuted
    }

    WeakSpots {
        id: session
    }

    focus: true
    Keys.onPressed: (event) => {
        if (play.handleKey(event))
            event.accepted = true
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: session.running || (session.finished && play.revealing) ? 1 : session.finished ? 2 : 0

        // ---- Set-up ----
        ActionScaffold {
            // A topic on its own can have fewer than ten different questions.
            primaryText: page.topics.length > 1 ? "Practice 10 questions" : page.topics.length === 1 ? "Practice" : ""
            onPrimaryClicked: page.begin(TopicLog.weakest(3))

            GameHeader {
                gameKey: "weakspots"
                description: "The topics you get wrong most, from your last 20 answers on each. "
                             + "Practice is untimed and not scored."
            }

            Label {
                Layout.fillWidth: true
                visible: page.topics.length === 0
                text: "Nothing here yet. Play a few games or the Daily Workout first. A topic shows up once you've answered "
                      + "at least 4 questions on it and got some of them wrong."
                color: Theme.text
                wrapMode: Text.WordWrap
            }

            SectionCard {
                title: "Weakest first"
                visible: page.topics.length > 0
                spacing: 4
                Repeater {
                    model: page.topics
                    ItemDelegate {
                        id: topicItem
                        required property var modelData
                        Layout.fillWidth: true
                        // The row lines up with the card's title; the press highlight reaches past it.
                        Layout.leftMargin: -8
                        Layout.rightMargin: -8
                        leftPadding: 8
                        rightPadding: 8
                        topPadding: 8
                        bottomPadding: 8
                        focusPolicy: Qt.NoFocus
                        contentItem: RowLayout {
                            spacing: 12
                            TopicRow { topic: topicItem.modelData }
                            Label {
                                text: "›"
                                color: Theme.textMuted
                                font.pixelSize: 24
                            }
                        }
                        onClicked: page.begin([modelData])
                    }
                }
                Label {
                    Layout.fillWidth: true
                    Layout.topMargin: 4
                    text: "Tap a topic to practice just that one."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }
        }

        // ---- Playing ----
        DrillPlay {
            id: play
            runner: session
            explainAll: true
            heading: "Q " + Math.min(session.index + (revealing ? 0 : 1), session.total) + " / " + session.total
                     + (shown.section ? "  ·  " + shown.section : "")
            scoreText: "✓ " + session.correct
        }

        // ---- Results ----
        ActionScaffold {
            primaryText: "Practice again"
            secondaryText: "Back to topics"
            onPrimaryClicked: page.begin(page.practiced)
            onSecondaryClicked: {
                play.revealing = false
                session.reset()
            }

            ResultHeader {
                label: "Right answers"
                value: session.correct + " / " + session.total
                highlight: session.total > 0 && session.correct === session.total
                badge: highlight ? "✓ All right" : ""
                caption: session.wrong > 0 && MistakeDeck.collecting ? "Wrong answers are saved in Review Mistakes." : ""
            }

            SectionCard {
                title: "By topic"
                Repeater {
                    model: session.breakdown
                    RowLayout {
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 12
                        Label {
                            Layout.fillWidth: true
                            text: GameCatalog.topicName(modelData)
                            color: Theme.text
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            text: modelData.right + " / " + modelData.total
                            color: modelData.right === modelData.total ? Theme.accent : Theme.text
                            font.bold: true
                        }
                    }
                }
            }

            SectionCard {
                title: "Review"
                visible: session.review.length > 0
                spacing: 12
                Repeater {
                    model: session.review
                    ColumnLayout {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        spacing: 3
                        Label {
                            Layout.fillWidth: true
                            text: modelData.section + (modelData.topic ? "  ·  " + modelData.topic : "")
                            color: Theme.warning
                            font.pixelSize: 11
                            font.bold: true
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: (index + 1) + ".  " + modelData.prompt
                            wrapMode: Text.WordWrap
                            font.pixelSize: 14
                        }
                        // One under the other: answers to choice questions can be long.
                        Label {
                            Layout.fillWidth: true
                            text: "Answer " + modelData.answer + (modelData.grade === "correct" ? "  ✓" : "")
                            color: Theme.accent
                            font.bold: true
                            wrapMode: Text.WordWrap
                        }
                        Label {
                            Layout.fillWidth: true
                            visible: modelData.grade !== "correct"
                            text: modelData.grade === "skipped" ? "Skipped"
                                  : (modelData.grade === "close" ? "Close: " : "You: ") + modelData.given
                            color: page.gradeColor(modelData.grade)
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }
        }
    }
}
