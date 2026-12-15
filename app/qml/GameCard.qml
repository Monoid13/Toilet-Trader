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
    implicitHeight: row.implicitHeight + 28
    radius: Theme.radius
    color: area.pressed ? Theme.surfaceHigh : Theme.surface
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
            radius: 12
            color: Theme.tint(card.tint, 0.15)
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
                    radius: height / 2
                    color: Theme.tint(card.tint, 0.15)
                    Label {
                        id: tagLabel
                        anchors.centerIn: parent
                        text: card.tag
                        color: card.tint
                        font.pixelSize: 10
                        font.bold: true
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

    MouseArea {
        id: area
        anchors.fill: parent
        onClicked: card.clicked()
    }
}
