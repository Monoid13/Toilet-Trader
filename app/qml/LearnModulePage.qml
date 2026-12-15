pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// One module of the Learning Zone: its lessons in order, ticked once read.
Page {
    id: page
    property string moduleId: ""
    readonly property var module: LearnZone.module(moduleId)
    readonly property var lessons: module.lessons || []
    title: module.title || "Learn"
    background: PageBackground {}

    readonly property var readIds: {
        const ids = {}
        if (StatsStore.revision >= 0)
            for (const l of lessons)
                if (StatsStore.hasScores("learn-read:" + l.id))
                    ids[l.id] = true
        return ids
    }
    readonly property int readCount: Object.keys(readIds).length

    PageColumn {
        anchors.fill: parent

        Label {
            Layout.fillWidth: true
            text: page.module.summary || ""
            color: Theme.textMuted
            wrapMode: Text.WordWrap
        }
        Label {
            Layout.fillWidth: true
            text: page.readCount + " of " + page.lessons.length + " lessons read"
            color: page.readCount === page.lessons.length ? Theme.accent : Theme.textMuted
            font.pixelSize: Theme.fontLabel
            font.bold: true
            font.letterSpacing: Theme.labelSpacing
            font.capitalization: Font.AllUppercase
        }

        Repeater {
            model: page.lessons
            GameCard {
                required property var modelData
                readonly property bool read: page.readIds[modelData.id] === true
                title: modelData.title
                wrapTitle: true
                subtitle: modelData.summary
                glyph: read ? "✓" : String(modelData.number)
                tint: read ? Theme.accent : Theme.blue
                stat: modelData.minutes + " min read" + (read ? "  ·  Read" : "")
                onClicked: page.StackView.view.push(Qt.resolvedUrl("LessonPage.qml"), { lessonId: modelData.id })
            }
        }
    }
}
