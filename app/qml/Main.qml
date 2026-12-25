import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QuantPrep

ApplicationWindow {
    id: window
    readonly property bool mobile: DeviceInsets.mobile

    // Phones and tablets always get the whole screen. On desktop (the Windows exe, Linux) DesktopWindow sizes
    // and places the window (as last time, or a phone-like portrait about 88% of the screen's height on the
    // first run) and then shows it; it can be resized or maximised, and pages then keep their content in a
    // centred column (Theme.maxContentWidth) while the backgrounds fill the window. Sizes are in
    // device-independent pixels: Qt applies the monitor's display scaling itself, and Theme.zoom on top.
    width: mobile ? Screen.width : 440
    height: mobile ? Screen.height : 860
    minimumWidth: mobile ? 0 : Math.round(360 * Theme.zoom)
    minimumHeight: mobile ? 0 : Math.round(560 * Theme.zoom)
    visible: mobile
    title: "Toilet Trader"
    color: Theme.background
    // The bundled font (see main.cpp) has every symbol the app draws; controls inherit it.
    font.family: "DejaVu Sans"

    Material.theme: Material.Dark
    Material.accent: Theme.accent
    Material.primary: Theme.surface
    Material.background: Theme.background
    Material.foreground: Theme.text

    Component.onCompleted: {
        DeviceInsets.attach(window)
        if (!mobile)
            DesktopWindow.restore(window)
    }

    // The tabs of the bottom navigation bar; each is the root page of the stack while it is selected
    // (Practice is the home page below). Learn is the Learning Zone's notes; Study is your own questions.
    readonly property var tabs: [
        { name: "Practice", glyph: "▦" },
        { name: "Learn", glyph: "∫", page: "LearnPage" },
        { name: "Study", glyph: "?", page: "QuestionBankPage" },
        { name: "Progress", glyph: "↗", page: "StatsPage" }
    ]
    property int currentTab: 0

    function openPage(name, properties) {
        stack.push(Qt.resolvedUrl(name + ".qml"), properties || {})
    }

    function selectTab(index) {
        // Tapping the tab you are on scrolls it back to the top.
        if (index === currentTab && stack.depth === 1) {
            const page = stack.currentItem
            if (page && page.scrollToTop)
                page.scrollToTop()
            return
        }
        currentTab = index
        stack.replace(null, index === 0 ? homePage : Qt.resolvedUrl(tabs[index].page + ".qml"), {}, StackView.Immediate)
    }

    // Returns false when there is nowhere to go back to: the Practice tab's own page with nothing open on it.
    function goBack() {
        // Also while it is still opening, so a second Back cannot open it twice.
        if (quitDialog.visible) {
            quitDialog.reject()
            return true
        }
        const page = stack.currentItem
        // Leaving a round that is still going asks first (Settings can turn this off).
        if (page && page.inGame === true && AppSettings.confirmQuit) {
            quitDialog.open()
            return true
        }
        if (page && page.handleBack && page.handleBack())
            return true
        if (stack.depth > 1) {
            stack.pop()
            return true
        }
        if (currentTab !== 0) {
            selectTab(0)
            return true
        }
        return false
    }

    // Android's system back button arrives as a close request: navigate back instead of exiting.
    // From Learn, Study or Progress it goes to Practice first.
    onClosing: (close) => {
        if (Qt.platform.os === "android" && goBack())
            close.accepted = false
    }

    // Asked before Back leaves a running game. The game carries on underneath while it is open.
    Dialog {
        id: quitDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        // A fixed width: sizing it from its own text loops the Material dialog's height.
        readonly property real textWidth: Math.min(chrome.width - 48, 360) - 48
        width: textWidth + leftPadding + rightPadding
        modal: true
        Overlay.modal: Rectangle { color: Theme.dim }
        // Takes the keyboard while open, so Escape is Keep playing.
        focus: true
        title: "Leave this round?"
        Label {
            width: quitDialog.textWidth
            wrapMode: Text.WordWrap
            // A page can say what leaving costs with `quitMessage` (Memory keeps the best so far).
            text: stack.currentItem && stack.currentItem.quitMessage
                  ? stack.currentItem.quitMessage
                  : "This round won't be scored, and the game doesn't pause while this is open."
        }
        footer: DialogButtonBox {
            Button {
                text: "Keep playing"
                flat: true
                DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
            }
            Button {
                text: "Leave"
                flat: true
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }
        // Leave ends the round the way the page's own Back does; the page stays open on its set-up.
        onAccepted: {
            const page = stack.currentItem
            if (page && page.handleBack)
                page.handleBack()
        }
        // The round can end underneath (the clock ran out): there is nothing left to leave.
        Connections {
            target: stack.currentItem
            ignoreUnknownSignals: true
            function onInGameChanged() {
                if (quitDialog.visible && !stack.currentItem.inGame)
                    quitDialog.close()
            }
        }
        // The page takes the keyboard again, so typed answers keep reaching the game.
        onClosed: {
            if (stack.currentItem)
                stack.currentItem.forceActiveFocus()
        }
    }

    // Everything but the dialogs, drawn at Theme.zoom: the layouts run at the logical size (the window's size
    // divided by the zoom), so a desktop window lays out exactly like a phone of that size, only bigger.
    // On phones the zoom is 1 and this is simply the whole window. Popups (dialogs, menus, sheets) live in the
    // window's overlay and stay at 100%.
    Item {
        id: chrome
        width: window.width / Theme.zoom
        height: window.height / Theme.zoom
        scale: Theme.zoom
        transformOrigin: Item.TopLeft

        ToolBar {
            id: appBar
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: parent.top
            // The page's background art (see PageBackground) continues up behind the title without a seam.
            background: PageBackground { overlays: false }
            Material.elevation: 0
            // Keep the title clear of the status bar and any notch.
            implicitHeight: 56 + DeviceInsets.top

            // In a wide window the title and actions line up with the page's centred content column.
            RowLayout {
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.topMargin: DeviceInsets.top
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.horizontalCenterOffset: (DeviceInsets.left - DeviceInsets.right) / 2
                width: Math.min(parent.width - 8 - DeviceInsets.left - DeviceInsets.right, Theme.maxContentWidth + 24)
                spacing: 0

                ToolButton {
                    visible: stack.depth > 1
                    text: "‹"
                    font.pixelSize: 32
                    focusPolicy: Qt.NoFocus
                    onClicked: window.goBack()
                }
                Label {
                    Layout.fillWidth: true
                    id: titleLabel
                    leftPadding: stack.depth > 1 ? 0 : 12
                    font.pixelSize: Theme.fontAppBar
                    font.bold: true
                    font.letterSpacing: Theme.headingSpacing
                    elide: Text.ElideRight

                    // On the top-level screens the title types itself out, waits, deletes itself and types again,
                    // like a terminal. Pages opened from them, Settings › Reduce motion and a backgrounded app show
                    // the whole title, still.
                    readonly property string fullTitle: stack.currentItem ? stack.currentItem.title : ""
                    readonly property bool typing: stack.depth === 1 && Theme.animate
                                                   && Qt.application.state === Qt.ApplicationActive
                    property int shown: fullTitle.length
                    // 0 typing, 1 holding the whole title, 2 deleting, 3 a short pause with nothing shown.
                    property int phase: 0
                    text: typing ? fullTitle.slice(0, shown) : fullTitle
                    onFullTitleChanged: {
                        shown = typing ? 0 : fullTitle.length
                        phase = 0
                    }
                    onTypingChanged: {
                        shown = fullTitle.length
                        phase = 1
                    }

                    Timer {
                        running: titleLabel.typing
                        repeat: true
                        interval: titleLabel.phase === 0 ? 110 : titleLabel.phase === 1 ? 4000
                                : titleLabel.phase === 2 ? 60 : 700
                        onTriggered: {
                            const l = titleLabel
                            if (l.phase === 0) {
                                if (l.shown < l.fullTitle.length)
                                    ++l.shown
                                else
                                    l.phase = 1
                            } else if (l.phase === 1) {
                                l.phase = 2
                            } else if (l.phase === 2) {
                                if (l.shown > 0)
                                    --l.shown
                                else
                                    l.phase = 3
                            } else {
                                l.phase = 0
                            }
                        }
                    }

                    // A terminal cursor after the title on the top-level screens: solid while it types or deletes,
                    // blinking while it waits. Still with Settings › Reduce motion.
                    Rectangle {
                        id: titleCursor
                        visible: stack.depth === 1
                        x: parent.leftPadding + Math.min(parent.contentWidth, parent.width - parent.leftPadding) + 4
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.verticalCenterOffset: 7
                        width: 10
                        height: 3
                        color: Theme.accent
                        SequentialAnimation on opacity {
                            running: Theme.animate && titleCursor.visible && Qt.application.state === Qt.ApplicationActive
                                     && (!titleLabel.typing || titleLabel.phase === 1 || titleLabel.phase === 3)
                            onRunningChanged: if (!running) titleCursor.opacity = 1
                            loops: Animation.Infinite
                            NumberAnimation { to: 1; duration: 0 }
                            PauseAnimation { duration: 600 }
                            NumberAnimation { to: 0; duration: 0 }
                            PauseAnimation { duration: 500 }
                        }
                    }
                }
                // Pages can put actions here with `property Component headerActions`.
                Loader {
                    sourceComponent: stack.currentItem && stack.currentItem.headerActions
                                     ? stack.currentItem.headerActions : null
                }
                ToolButton {
                    visible: stack.depth === 1
                    text: "⚙"
                    font.pixelSize: 22
                    focusPolicy: Qt.NoFocus
                    Accessible.name: "Settings"
                    onClicked: window.openPage("SettingsPage")
                }
            }
        }

        StackView {
            id: stack
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.top: appBar.bottom
            anchors.bottom: navBar.visible ? navBar.top : parent.bottom
            // Keep content above the navigation / gesture bar.
            anchors.bottomMargin: navBar.visible ? 0 : DeviceInsets.bottom
            anchors.leftMargin: DeviceInsets.left
            anchors.rightMargin: DeviceInsets.right
            initialItem: homePage
            Keys.onPressed: (event) => window.handleDesktopKey(event)

            // A page opening glides in from the right and fades up over the one it covers; going back reverses it.
            // Tabs switch instantly. Settings › Reduce motion makes these instant too (zero durations).
            pushEnter: Transition {
                NumberAnimation { property: "x"; from: stack.width * 0.08; to: 0; duration: Theme.motionMedium; easing.type: Easing.OutCubic }
                NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.motionMedium; easing.type: Easing.OutCubic }
            }
            pushExit: Transition {
                PauseAnimation { duration: Theme.motionMedium }
            }
            popEnter: Transition {
                PauseAnimation { duration: Theme.motionMedium }
            }
            popExit: Transition {
                NumberAnimation { property: "x"; from: 0; to: stack.width * 0.08; duration: Theme.motionMedium; easing.type: Easing.OutCubic }
                NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.motionMedium; easing.type: Easing.OutCubic }
            }
        }

        // The stack owns pages made from a component, so switching tabs frees them.
        Component {
            id: homePage
            HomePage {}
        }

        // Shown on the three top-level pages only; pages opened from them get the whole height.
        NavigationBar {
            id: navBar
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            visible: stack.depth === 1
            barHeight: chrome.height < 520 ? 64 : 80
            tabs: window.tabs
            currentIndex: window.currentTab
            onSelected: (index) => window.selectTab(index)
        }
    }

    // ---- Desktop keyboard ----
    // A page that opens takes the keyboard straight away, so typed answers reach it without a click.
    Connections {
        target: stack
        function onCurrentItemChanged() {
            if (stack.currentItem)
                stack.currentItem.forceActiveFocus()
        }
    }

    // The visible, enabled main action of a page (ActionScaffold's Start or Play again), if it has one.
    function findPrimaryAction(item) {
        if (!item || !item.visible)
            return null
        if (item.objectName === "primaryAction" && item.enabled)
            return item
        const list = item.children
        for (let i = 0; i < list.length; ++i) {
            const found = findPrimaryAction(list[i])
            if (found)
                return found
        }
        return null
    }

    // Keys a page leaves unused: Enter presses its main action (Start on set-up, Play again on results) and
    // Escape goes back. Pages take their in-game keys themselves, so these never reach here mid-round.
    function handleDesktopKey(event) {
        if (mobile || event.isAutoRepeat || quitDialog.visible)
            return
        if (event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))
            return
        if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
            const action = findPrimaryAction(stack.currentItem)
            if (action) {
                action.clicked()
                event.accepted = true
            }
        } else if (event.key === Qt.Key_Escape) {
            if (window.goBack())
                event.accepted = true
        }
    }

    readonly property bool outOfGame: !(stack.currentItem && stack.currentItem.inGame === true)

    Shortcut {
        sequences: [StandardKey.ZoomIn, "Ctrl+="]
        enabled: !window.mobile
        onActivated: DesktopWindow.zoomIn()
    }
    Shortcut {
        sequences: [StandardKey.ZoomOut]
        enabled: !window.mobile
        onActivated: DesktopWindow.zoomOut()
    }
    Shortcut {
        sequence: "Ctrl+0"
        enabled: !window.mobile
        onActivated: DesktopWindow.resetZoom()
    }
    Shortcut {
        sequence: "Ctrl+1"
        enabled: !window.mobile && window.outOfGame
        onActivated: window.selectTab(0)
    }
    Shortcut {
        sequence: "Ctrl+2"
        enabled: !window.mobile && window.outOfGame
        onActivated: window.selectTab(1)
    }
    Shortcut {
        sequence: "Ctrl+3"
        enabled: !window.mobile && window.outOfGame
        onActivated: window.selectTab(2)
    }
    Shortcut {
        sequence: "Ctrl+4"
        enabled: !window.mobile && window.outOfGame
        onActivated: window.selectTab(3)
    }
    Shortcut {
        sequence: "Ctrl+,"
        enabled: !window.mobile && window.outOfGame
        onActivated: {
            if (!stack.currentItem || stack.currentItem.title !== "Settings")
                window.openPage("SettingsPage")
        }
    }
    // Not StandardKey.Back: on Windows that includes Backspace, which games need for deleting a digit.
    Shortcut {
        sequence: "Alt+Left"
        enabled: !window.mobile
        onActivated: window.goBack()
    }
    Shortcut {
        sequence: "F11"
        enabled: !window.mobile
        onActivated: window.visibility = window.visibility === Window.FullScreen ? Window.Windowed : Window.FullScreen
    }
}
