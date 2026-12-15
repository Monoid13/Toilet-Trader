pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// The Learn tab: the Learning Zone's notes, as modules of short lessons, with search over every lesson's text.
// A lesson counts as read once it is marked read (StatsStore "learn-read:<id>"). Keys on desktop: / or Ctrl+F jumps to
// the search box, Enter opens the top result (or Continue reading), Esc clears the search, then leaves it.
Page {
    id: page
    title: "Learn"
    background: PageBackground {}

    readonly property var modules: LearnZone.modules()
    property string query: ""
    readonly property bool searching: query.trim() !== ""
    readonly property var hits: searching ? LearnZone.search(query) : []

    // Read state follows StatsStore, so marking a lesson read updates this page underneath.
    readonly property var readIds: {
        const ids = {}
        if (StatsStore.revision >= 0) {
            for (const m of modules)
                for (const l of m.lessons)
                    if (StatsStore.hasScores("learn-read:" + l.id))
                        ids[l.id] = true
        }
        return ids
    }
    readonly property int readTotal: Object.keys(readIds).length
    // The first lesson in course order not yet read, or null.
    readonly property var nextLesson: {
        for (const m of modules)
            for (const l of m.lessons)
                if (!readIds[l.id])
                    return { id: l.id, title: l.title, module: m.title }
        return null
    }

    function readIn(module) {
        return module.lessons.filter(l => page.readIds[l.id]).length
    }

    function openLesson(id) {
        page.StackView.view.push(Qt.resolvedUrl("LessonPage.qml"), { lessonId: id })
    }

    function scrollToTop() {
        body.scrollToTop()
    }

    // Leaves the search field, so the page's own keys (Escape for Back) work again. The field must lose its focus
    // first: the page is a focus scope and would hand the focus straight back to it.
    function leaveSearch() {
        search.focus = false
        page.forceActiveFocus()
    }

    // Back (and Escape) clears a search before leaving the tab.
    function handleBack() {
        if (search.text !== "") {
            search.clear()
            page.query = ""
            page.leaveSearch()
            return true
        }
        return false
    }

    Shortcut {
        sequences: [StandardKey.Find, "/"]
        enabled: !Theme.usesOnScreenKeypad && page.StackView.status === StackView.Active
        onActivated: search.forceActiveFocus()
    }

    PageColumn {
        id: body
        anchors.fill: parent

        TextField {
            id: search
            Layout.fillWidth: true
            placeholderText: "Search the notes"
            inputMethodHints: Qt.ImhNoPredictiveText
            onTextEdited: page.query = text
            // Enter opens the top result (and goes no further, so the lesson's own Enter isn't pressed too).
            function openTopHit(event) {
                if (page.hits.length > 0)
                    page.openLesson(page.hits[0].id)
                event.accepted = true
            }
            Keys.onReturnPressed: (event) => search.openTopHit(event)
            Keys.onEnterPressed: (event) => search.openTopHit(event)
            // Escape clears the search, then leaves the field; one more goes back.
            Keys.onEscapePressed: (event) => {
                if (search.text !== "") {
                    search.clear()
                    page.query = ""
                } else {
                    page.leaveSearch()
                }
                event.accepted = true
            }
        }

        // ---- Search results ----
        Label {
            visible: page.searching
            Layout.fillWidth: true
            text: page.hits.length === 0 ? "No lessons match \"" + page.query.trim() + "\"."
                                         : page.hits.length + (page.hits.length === 1 ? " lesson" : " lessons")
            color: Theme.textMuted
            wrapMode: Text.WordWrap
        }
        Repeater {
            model: page.searching ? page.hits : []
            GameCard {
                required property var modelData
                title: modelData.title
                wrapTitle: true
                subtitle: modelData.snippet
                glyph: page.readIds[modelData.id] ? "✓" : "∫"
                tint: page.readIds[modelData.id] ? Theme.accent : Theme.blue
                stat: modelData.moduleTitle
                onClicked: page.openLesson(modelData.id)
            }
        }

        // ---- The course ----
        SectionCard {
            visible: !page.searching
            title: "Your notes"
            Label {
                Layout.fillWidth: true
                text: page.readTotal + " of " + LearnZone.lessonCount + " lessons read"
                font.pixelSize: Theme.fontTitle
                font.bold: true
            }
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: 6
                radius: 3
                color: Theme.surfaceHigh
                Rectangle {
                    width: parent.width * page.readTotal / Math.max(1, LearnZone.lessonCount)
                    height: parent.height
                    radius: 3
                    color: Theme.accent
                }
            }
            Label {
                Layout.fillWidth: true
                text: "Short notes for trading interviews and online assessments: key ideas, formulas, worked "
                      + "examples and common traps, with links to the games that practise each one."
                color: Theme.textMuted
                font.pixelSize: Theme.fontBodySmall
                wrapMode: Text.WordWrap
            }
            // The next lesson to read, named in full above a short button (long titles don't fit in one).
            Label {
                Layout.fillWidth: true
                Layout.topMargin: 4
                text: page.nextLesson ? (page.readTotal === 0 ? "First: " : "Up next: ") + page.nextLesson.title
                                        + "  ·  " + page.nextLesson.module
                                      : "You have read every lesson."
                font.bold: true
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
            }
            AccentButton {
                // Enter presses it on desktop.
                objectName: "primaryAction"
                text: page.nextLesson ? (page.readTotal === 0 ? "Start reading" : "Continue reading")
                                      : "Start again"
                onClicked: page.openLesson(page.nextLesson ? page.nextLesson.id : LearnZone.lessonIds()[0])
            }
        }

        Repeater {
            model: page.searching ? [] : page.modules
            GameCard {
                required property var modelData
                readonly property int done: page.readIn(modelData)
                readonly property int count: modelData.lessons.length
                title: modelData.title
                wrapTitle: true
                subtitle: modelData.summary
                glyph: modelData.glyph
                tint: done === count ? Theme.accent : done > 0 ? Theme.blue : Theme.orange
                stat: done + " / " + count + " read"
                onClicked: page.StackView.view.push(Qt.resolvedUrl("LearnModulePage.qml"), { moduleId: modelData.id })
            }
        }

        Label {
            visible: !page.searching
            Layout.fillWidth: true
            Layout.topMargin: 4
            horizontalAlignment: Text.AlignHCenter
            text: "Your own questions and notes live in Study."
            color: Theme.textMuted
            font.pixelSize: Theme.fontBodySmall
            wrapMode: Text.WordWrap
        }
    }
}
