import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: card
    property string title: ""
    property string subtitle: ""
    property string tag: ""
    property string glyph: ""
    property string stat: ""
    property color tint: Theme.accent
    // Long titles wrap onto a second line instead of being cut off (lesson titles in Learn).
    property bool wrapTitle: false
    signal clicked()

    Layout.fillWidth: true

    // Appears with a short fade and rise (instant with Settings › Reduce motion).
    transform: Translate { id: rise; y: 0 }
    Component.onCompleted: if (Theme.animate) enter.start()
    ParallelAnimation {
        id: enter
        NumberAnimation { target: card; property: "opacity"; from: 0; to: 1; duration: Theme.motionEnter; easing.type: Easing.OutCubic }
        NumberAnimation { target: rise; property: "y"; from: Theme.enterRise; to: 0; duration: Theme.motionEnter; easing.type: Easing.OutCubic }
    }
    implicitHeight: row.implicitHeight + 28
    radius: Theme.radius
    color: area.pressed ? Theme.surfaceHigh : Theme.card
    border.color: Theme.border

    RowLayout {
        id: row
        anchors.fill: parent
        anchors.margins: 14
        spacing: 14

        Rectangle {
            Layout.alignment: Qt.AlignTop
            implicitWidth: 48
            implicitHeight: 48
            radius: Theme.radiusSmall
            color: Theme.tint(card.tint, 0.15)
            border.color: Theme.tint(card.tint, 0.4)
            Label {
                anchors.centerIn: parent
                text: card.glyph
                color: card.tint
                font.pixelSize: card.glyph.length > 2 ? 15 : 22
                font.bold: true
            }
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                Label {
                    text: card.title
                    color: Theme.text
                    font.pixelSize: 17
                    font.bold: true
                    elide: card.wrapTitle ? Text.ElideNone : Text.ElideRight
                    wrapMode: card.wrapTitle ? Text.WordWrap : Text.NoWrap
                    Layout.fillWidth: card.tag === ""
                }
                Rectangle {
                    visible: card.tag !== ""
                    implicitHeight: tagLabel.implicitHeight + 6
                    implicitWidth: tagLabel.implicitWidth + 14
                    radius: 3
                    color: Theme.tint(card.tint, 0.12)
                    border.color: Theme.tint(card.tint, 0.45)
                    Label {
                        id: tagLabel
                        anchors.centerIn: parent
                        text: card.tag
                        color: card.tint
                        font.family: Theme.fontMono
                        font.pixelSize: 10
                        font.bold: true
                        font.letterSpacing: 0.8
                    }
                }
                Item { Layout.fillWidth: card.tag !== "" }
            }

            Label {
                Layout.fillWidth: true
                text: card.subtitle
                color: Theme.textMuted
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }

            Label {
                visible: card.stat !== ""
                text: card.stat
                color: card.tint
                font.family: Theme.fontMono
                font.pixelSize: 12
                font.bold: true
            }
        }

        Label {
            text: "›"
            color: Theme.textMuted
            font.pixelSize: 26
        }
    }

    HudCorners { color: Theme.tint(card.tint, 0.4); arm: 8 }

    MouseArea {
        id: area
        anchors.fill: parent
        onClicked: card.clicked()
    }
}
