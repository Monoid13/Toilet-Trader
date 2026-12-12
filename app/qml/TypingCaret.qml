import QtQuick

// A thin accent bar after typed text, so it is clear the keyboard types there. It blinks on desktop (solid
// with Reduce motion) and is hidden on phones, where the keypad already says where the digits go.
Rectangle {
    id: caret
    property bool active: true
    property real fontSize: 24

    visible: active && !Theme.usesOnScreenKeypad
    width: 2
    height: Math.round(fontSize * 1.1)
    radius: 1
    color: Theme.accent

    Timer {
        interval: 530
        repeat: true
        running: caret.visible && !Theme.reduceMotion
        onTriggered: caret.opacity = caret.opacity > 0.5 ? 0 : 1
        onRunningChanged: caret.opacity = 1
    }
}
