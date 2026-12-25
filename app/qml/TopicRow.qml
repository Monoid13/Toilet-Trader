import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// One of TopicLog's topics: its name, and how the last answers on it went.
ColumnLayout {
    id: row
    property var topic
    Layout.fillWidth: true
    spacing: 2
    Label {
        Layout.fillWidth: true
        text: GameCatalog.topicName(row.topic)
        color: Theme.text
        wrapMode: Text.WordWrap
    }
    Label {
        Layout.fillWidth: true
        text: GameCatalog.topicRecord(row.topic)
        color: Theme.textMuted
        font.pixelSize: 13
    }
}
