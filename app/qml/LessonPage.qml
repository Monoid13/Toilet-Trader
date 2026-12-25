pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// One lesson of the Learning Zone: key ideas and formulas, worked examples with their solutions folded away,
// common traps and links to the games that practice it. Previous and next walk the whole course in order.
// Keys on desktop: ← and → for the previous and next lesson, S shows or hides every solution, Enter presses
// the main button and Esc goes back.
Page {
    id: page
    property string lessonId: ""
    readonly property var lesson: LearnZone.lesson(lessonId)
    readonly property bool read: StatsStore.revision >= 0 && lessonId !== ""
                                 && StatsStore.hasScores("learn-read:" + lessonId)
    // Ids of the examples whose solutions are open.
    property var openIds: []
    readonly property bool allOpen: (lesson.examples || []).length > 0
                                    && (lesson.examples || []).every(e => openIds.indexOf(e.id) >= 0)

    title: lesson.moduleTitle || "Learn"
    background: PageBackground {}

    function setRead(on) {
        const key = "learn-read:" + lessonId
        if (lessonId === "")
            return
        if (on && !StatsStore.hasScores(key))
            StatsStore.record(key, 1)
        else if (!on && StatsStore.hasScores(key))
            StatsStore.clear(key)
    }

    function go(id) {
        if (!id)
            return
        openIds = []
        lessonId = id
        scaffold.flickable.cancelFlick()
        scaffold.flickable.contentY = scaffold.flickable.originY
    }

    function toggle(id) {
        const i = openIds.indexOf(id)
        const next = openIds.slice()
        if (i >= 0)
            next.splice(i, 1)
        else
            next.push(id)
        openIds = next
    }

    function toggleAll() {
        openIds = allOpen ? [] : (lesson.examples || []).map(e => e.id)
    }

    function scrollToTop() {
        scaffold.scrollToTop()
    }

    Keys.onPressed: (event) => {
        if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))
            return
        if (event.key === Qt.Key_Left && page.lesson.prevId) {
            page.go(page.lesson.prevId)
            event.accepted = true
        } else if (event.key === Qt.Key_Right && page.lesson.nextId) {
            page.go(page.lesson.nextId)
            event.accepted = true
        } else if (event.key === Qt.Key_S) {
            page.toggleAll()
            event.accepted = true
        }
    }

    ActionScaffold {
        id: scaffold
        anchors.fill: parent
        spacing: 14

        secondaryText: page.lesson.prevId ? "‹ Previous" : ""
        primaryText: page.lesson.nextId ? (page.read ? "Next lesson ›" : "Mark read · next ›")
                                        : (page.read ? "Back to Learn" : "Mark as read")
        onSecondaryClicked: page.go(page.lesson.prevId)
        onPrimaryClicked: {
            const wasRead = page.read
            page.setRead(true)
            if (page.lesson.nextId)
                page.go(page.lesson.nextId)
            else if (wasRead)
                page.StackView.view.pop(null)
        }

        // ---- Heading ----
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 6

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Label {
                    Layout.fillWidth: true
                    text: "Lesson " + page.lesson.number + " of " + page.lesson.count + "  ·  "
                          + page.lesson.minutes + " min read"
                    color: Theme.textMuted
                    font.pixelSize: Theme.fontLabel
                    font.bold: true
                    font.letterSpacing: Theme.labelSpacing
                    font.capitalization: Font.AllUppercase
                    elide: Text.ElideRight
                }
                // Tap to mark read, or to take the tick off again.
                AbstractButton {
                    id: readToggle
                    Layout.fillWidth: false
                    focusPolicy: Qt.NoFocus
                    implicitHeight: 32
                    implicitWidth: readLabel.implicitWidth + 24
                    onClicked: page.setRead(!page.read)
                    Accessible.name: page.read ? "Read. Tap to mark unread" : "Mark as read"
                    background: Rectangle {
                        radius: height / 2
                        color: page.read ? Theme.tint(Theme.accent, 0.18) : "transparent"
                        border.color: page.read ? Theme.tint(Theme.accent, 0.4) : Theme.border
                        opacity: readToggle.down ? 0.7 : 1
                    }
                    contentItem: Label {
                        id: readLabel
                        text: page.read ? "✓ Read" : "Mark as read"
                        color: page.read ? Theme.accent : Theme.textMuted
                        font.pixelSize: Theme.fontLabel
                        font.bold: true
                        horizontalAlignment: Text.AlignHCenter
                        verticalAlignment: Text.AlignVCenter
                    }
                }
            }
            Label {
                Layout.fillWidth: true
                text: page.lesson.title || ""
                font.pixelSize: Theme.fontHeadline
                font.bold: true
                font.letterSpacing: Theme.headingSpacing
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                text: page.lesson.summary || ""
                color: Theme.textMuted
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
            }
        }

        // ---- Key ideas ----
        SectionCard {
            title: "Key ideas"
            spacing: 12
            Repeater {
                model: page.lesson.body || []
                // One block of the key ideas: a heading, paragraph, bullet list, formula box or tip.
                delegate: ColumnLayout {
                    id: block
                    required property var modelData
                    readonly property string kind: modelData.type
                    Layout.fillWidth: true
                    spacing: 6

                    Label {
                        visible: block.kind === "heading"
                        Layout.fillWidth: true
                        Layout.topMargin: 4
                        text: block.modelData.text
                        font.pixelSize: Theme.fontTitle
                        font.bold: true
                        wrapMode: Text.WordWrap
                        textFormat: Text.PlainText
                    }
                    Label {
                        visible: block.kind === "para"
                        Layout.fillWidth: true
                        text: block.modelData.text
                        wrapMode: Text.WordWrap
                        lineHeight: 1.15
                        textFormat: Text.PlainText
                    }
                    Repeater {
                        model: block.kind === "bullets" ? block.modelData.text.split("\n") : []
                        delegate: RowLayout {
                            id: bullet
                            required property string modelData
                            Layout.fillWidth: true
                            spacing: 10
                            Label {
                                Layout.alignment: Qt.AlignTop
                                text: "•"
                                color: Theme.accent
                            }
                            Label {
                                Layout.fillWidth: true
                                text: bullet.modelData
                                wrapMode: Text.WordWrap
                                lineHeight: 1.15
                                textFormat: Text.PlainText
                            }
                        }
                    }
                    Rectangle {
                        visible: block.kind === "formula"
                        Layout.fillWidth: true
                        implicitHeight: formulaLabel.implicitHeight + 24
                        radius: Theme.radiusSmall
                        color: Theme.background
                        border.color: Theme.border
                        Label {
                            id: formulaLabel
                            anchors.centerIn: parent
                            width: parent.width - 24
                            text: block.modelData.text
                            horizontalAlignment: Text.AlignHCenter
                            font.pixelSize: 16
                            font.bold: true
                            wrapMode: Text.WordWrap
                            textFormat: Text.PlainText
                        }
                    }
                    Rectangle {
                        visible: block.kind === "tip"
                        Layout.fillWidth: true
                        implicitHeight: tipLabel.implicitHeight + 24
                        radius: Theme.radiusSmall
                        color: Theme.tint(Theme.blue, 0.08)
                        border.color: Theme.tint(Theme.blue, 0.5)
                        Label {
                            id: tipLabel
                            anchors.centerIn: parent
                            width: parent.width - 24
                            text: "Tip: " + block.modelData.text
                            wrapMode: Text.WordWrap
                            lineHeight: 1.15
                            textFormat: Text.PlainText
                        }
                    }
                }
            }
        }

        // ---- Worked examples ----
        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: 4
            spacing: 8
            Label {
                Layout.fillWidth: true
                text: "Worked examples"
                color: Theme.textMuted
                font.pixelSize: Theme.fontLabel
                font.bold: true
                font.letterSpacing: Theme.labelSpacing
                font.capitalization: Font.AllUppercase
                elide: Text.ElideRight
            }
            AccentButton {
                Layout.fillWidth: false
                variant: "text"
                fill: Theme.blue
                focusPolicy: Qt.NoFocus
                implicitHeight: 36
                font.pixelSize: Theme.fontBodySmall
                text: (page.allOpen ? "Hide all" : "Show all") + (Theme.desktop ? "  (S)" : "")
                Accessible.name: (page.allOpen ? "Hide" : "Show") + " all solutions"
                onClicked: page.toggleAll()
            }
        }

        Repeater {
            model: page.lesson.examples || []
            delegate: Rectangle {
                id: exampleCard
                required property var modelData
                required property int index
                readonly property bool open: page.openIds.indexOf(modelData.id) >= 0
                Layout.fillWidth: true
                implicitHeight: exampleColumn.implicitHeight + 28
                radius: Theme.radius
                color: Theme.surface
                border.color: open ? Theme.tint(Theme.blue, 0.45) : Theme.border

                ColumnLayout {
                    id: exampleColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 14
                    spacing: 8

                    Label {
                        Layout.fillWidth: true
                        text: "Example " + (exampleCard.index + 1) + "  ·  " + exampleCard.modelData.title
                        color: Theme.blue
                        font.bold: true
                        wrapMode: Text.WordWrap
                        textFormat: Text.PlainText
                    }
                    Label {
                        Layout.fillWidth: true
                        text: exampleCard.modelData.problem
                        wrapMode: Text.WordWrap
                        lineHeight: 1.15
                        textFormat: Text.PlainText
                    }
                    // The fold: tap to show or hide the working.
                    AbstractButton {
                        id: fold
                        Layout.fillWidth: true
                        implicitHeight: 40
                        focusPolicy: Qt.NoFocus
                        onClicked: page.toggle(exampleCard.modelData.id)
                        Accessible.name: exampleCard.open ? "Hide solution" : "Show solution"
                        background: Rectangle {
                            radius: Theme.radiusSmall
                            color: fold.down ? Theme.surfaceHigh : Theme.tint(Theme.blue, 0.08)
                        }
                        contentItem: Label {
                            leftPadding: 12
                            text: (exampleCard.open ? "▾  Hide solution" : "▸  Show solution")
                            color: Theme.blue
                            font.pixelSize: Theme.fontBodySmall
                            font.bold: true
                            verticalAlignment: Text.AlignVCenter
                        }
                    }
                    Label {
                        visible: exampleCard.open
                        Layout.fillWidth: true
                        text: exampleCard.modelData.solution
                        wrapMode: Text.WordWrap
                        lineHeight: 1.2
                        textFormat: Text.PlainText
                    }
                    Label {
                        visible: exampleCard.open
                        Layout.fillWidth: true
                        text: "Answer: " + exampleCard.modelData.answer
                        color: Theme.accent
                        font.bold: true
                        wrapMode: Text.WordWrap
                        textFormat: Text.PlainText
                    }
                }
            }
        }

        // ---- Common traps ----
        SectionCard {
            title: "Common traps"
            border.color: Theme.tint(Theme.warning, 0.45)
            Repeater {
                model: page.lesson.traps || []
                delegate: RowLayout {
                    id: trap
                    required property string modelData
                    Layout.fillWidth: true
                    spacing: 10
                    Label {
                        Layout.alignment: Qt.AlignTop
                        text: "!"
                        color: Theme.warning
                        font.bold: true
                    }
                    Label {
                        Layout.fillWidth: true
                        text: trap.modelData
                        wrapMode: Text.WordWrap
                        lineHeight: 1.15
                        textFormat: Text.PlainText
                    }
                }
            }
        }

        // ---- Practice this ----
        SectionCard {
            id: practiceCard
            title: "Practice this"
            readonly property var games: (page.lesson.practice || []).map(k => GameCatalog.find(k)).filter(g => !!g)
            visible: games.length > 0
            Flow {
                Layout.fillWidth: true
                spacing: 8
                Repeater {
                    model: practiceCard.games
                    delegate: AccentButton {
                        required property var modelData
                        variant: "outlined"
                        outlineTextColor: modelData.tint
                        focusPolicy: Qt.NoFocus
                        implicitHeight: 44
                        font.pixelSize: Theme.fontBodySmall
                        text: modelData.glyph + "  " + modelData.name
                        onClicked: page.StackView.view.push(Qt.resolvedUrl(modelData.page + ".qml"),
                                                            modelData.props || {})
                    }
                }
            }
        }

        // ---- Where next ----
        Label {
            Layout.fillWidth: true
            visible: !!page.lesson.nextId
            text: "Next: " + (page.lesson.nextTitle || "")
            color: Theme.textMuted
            font.pixelSize: Theme.fontBodySmall
            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
        }
        Label {
            Layout.fillWidth: true
            visible: Theme.desktop
            text: "← → previous and next lesson  ·  S solutions  ·  Esc back"
            color: Theme.textMuted
            font.pixelSize: Theme.fontCaption
            wrapMode: Text.WordWrap
        }
    }
}
