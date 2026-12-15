import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: card
    default property alias content: column.data
    property string title: ""
    property int spacing: 10
    // Lets children with Layout.fillHeight take the card's extra height.
    property bool fillContent: false

    Layout.fillWidth: true

    // Appears with a short fade and rise (instant with Settings › Reduce motion).
    transform: Translate { id: rise; y: 0 }
    Component.onCompleted: if (Theme.animate) enter.start()
    ParallelAnimation {
        id: enter
        NumberAnimation { target: card; property: "opacity"; from: 0; to: 1; duration: Theme.motionEnter; easing.type: Easing.OutCubic }
        NumberAnimation { target: rise; property: "y"; from: Theme.enterRise; to: 0; duration: Theme.motionEnter; easing.type: Easing.OutCubic }
    }
    implicitHeight: column.implicitHeight + 32
    radius: Theme.radius
    // A gentle tonal fade from the top gives the card a little lift without a shadow.
    gradient: Gradient {
        GradientStop { position: 0; color: Theme.cardTop }
        GradientStop { position: Math.min(1, 120 / Math.max(1, card.height)); color: Theme.card }
    }
    border.color: Theme.border

    HudCorners { color: Theme.tint(Theme.neon, 0.35); arm: 10 }

    ColumnLayout {
        id: column
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: card.fillContent ? parent.bottom : undefined
        anchors.margins: 16
        spacing: card.spacing

        Label {
            visible: card.title !== ""
            text: "<font color='" + Theme.accent + "'>›</font> " + card.title
            textFormat: Text.StyledText
            color: Theme.textMuted
            font.family: Theme.fontMono
            font.pixelSize: Theme.fontLabel
            font.bold: true
            font.letterSpacing: Theme.labelSpacing
            font.capitalization: Font.AllUppercase
        }
    }
}
