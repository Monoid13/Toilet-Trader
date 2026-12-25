import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtCore
import QuantPrep

// App settings: how games behave, resetting one game's scores, backups and what the app is.
Page {
    id: page
    title: "Settings"
    background: PageBackground {}

    // Games that record scores, in launcher order. Zetamac's modes are listed, and reset, one by one.
    readonly property var scoredGames: {
        const rows = []
        for (const g of GameCatalog.games) {
            if (g.modes)
                rows.push(...g.modes.map(m => ({ name: "Zetamac " + m.name, glyph: g.glyph, tint: g.tint,
                                                 statsKeys: [m.statsKey] })))
            else if (g.statsKeys.length > 0)
                rows.push(g)
        }
        return rows
    }

    function playsOf(game) {
        return game.statsKeys.reduce((sum, key) => sum + StatsStore.plays(key), 0)
    }

    // ---- Back up & restore ----
    property string backupMessage: ""
    property bool backupFailed: false
    property var pendingImport: null   // { url, created, app, summary }

    function showBackupResult(result, doneText) {
        backupFailed = !result.ok
        backupMessage = result.ok ? doneText : result.error
    }

    function exportBackup() {
        if (Backup.saveDialogSupported) {
            exportDialog.open()
            return
        }
        const result = Backup.exportToDocuments()
        showBackupResult(result, "Saved to Files › On My iPhone › Toilet Trader: " + result.summary + ".")
    }

    FileDialog {
        id: exportDialog
        title: "Save backup"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "json"
        nameFilters: ["Toilet Trader backup (*.json)"]
        currentFolder: StandardPaths.standardLocations(StandardPaths.DocumentsLocation)[0]
        selectedFile: currentFolder + "/" + Backup.suggestedFileName()
        onAccepted: {
            const result = Backup.exportTo(selectedFile)
            page.showBackupResult(result, "Backup saved: " + result.summary + ".")
        }
    }

    FileDialog {
        id: importDialog
        title: "Choose a backup"
        fileMode: FileDialog.OpenFile
        nameFilters: ["Toilet Trader backup (*.json)", "All files (*)"]
        currentFolder: StandardPaths.standardLocations(StandardPaths.DocumentsLocation)[0]
        onAccepted: {
            const info = Backup.inspect(selectedFile)
            if (!info.ok) {
                page.showBackupResult(info, "")
                return
            }
            page.pendingImport = { url: selectedFile, created: info.created, app: info.app, summary: info.summary }
            confirmImport.open()
        }
    }

    Dialog {
        id: confirmImport
        anchors.centerIn: parent
        modal: true
        Overlay.modal: Rectangle { color: Theme.dim }
        title: "Restore this backup?"
        standardButtons: Dialog.Cancel | Dialog.Ok
        onAccepted: {
            const result = Backup.importFrom(page.pendingImport.url)
            page.showBackupResult(result, "Restored: " + result.summary + ".")
            page.pendingImport = null
        }
        onRejected: page.pendingImport = null
        Label {
            width: Math.min(page.width - 96, 320)
            wrapMode: Text.WordWrap
            text: !page.pendingImport ? ""
                  : "Backup from " + (page.pendingImport.created || "an unknown date")
                    + (page.pendingImport.app ? " (Toilet Trader " + page.pendingImport.app + ")" : "") + ":\n"
                    + page.pendingImport.summary + ".\n\n"
                    + "This replaces everything on this device: questions, notes, photos, scores and settings. "
                    + "A safety copy of your current data is kept, so you can undo it."
        }
    }

    Dialog {
        id: confirmUndo
        anchors.centerIn: parent
        modal: true
        Overlay.modal: Rectangle { color: Theme.dim }
        title: "Undo the last import?"
        standardButtons: Dialog.Cancel | Dialog.Ok
        onAccepted: page.showBackupResult(Backup.undoImport(), "Your data from before the import is back.")
        Label {
            width: Math.min(page.width - 96, 320)
            wrapMode: Text.WordWrap
            text: "This puts back exactly what you had before the last import, replacing what is there now."
        }
    }

    Dialog {
        id: confirmReset
        anchors.centerIn: parent
        width: Math.min(page.width - 24, 348)
        modal: true
        Overlay.modal: Rectangle { color: Theme.dim }
        title: "Reset statistics?"
        standardButtons: Dialog.Cancel | Dialog.Reset
        onReset: {
            StatsStore.clear()
            QuestionBank.resetProgress()
            TopicLog.clear()
            DailyProgress.clear()
            close()
        }
        Label {
            width: confirmReset.availableWidth
            wrapMode: Text.WordWrap
            text: "All game scores, the daily streak, today's unfinished workout, Weak Spots and solved / review marks "
                  + "will be erased. Stars, notes, highlights, the mistake deck and the lessons you've read are kept."
        }
    }

    // Resets one game's scores.
    Dialog {
        id: confirmGameReset
        property var game: null
        anchors.centerIn: parent
        modal: true
        Overlay.modal: Rectangle { color: Theme.dim }
        title: game ? "Reset " + game.name + "?" : ""
        standardButtons: Dialog.Cancel | Dialog.Reset
        onReset: {
            if (game)
                game.statsKeys.forEach(k => StatsStore.clear(k))
            close()
        }
        Label {
            width: Math.min(page.width - 96, 300)
            wrapMode: Text.WordWrap
            text: "Its best, average and score history are erased. Other games are kept."
                  + (confirmGameReset.game && confirmGameReset.game.key === "daily" ? " This also resets your streak." : "")
        }
    }

    PageColumn {
        id: body
        anchors.fill: parent

        SectionCard {
            title: "Games"
            Switch {
                Layout.fillWidth: true
                text: "Ask before leaving a round"
                checked: AppSettings.confirmQuit
                onToggled: AppSettings.confirmQuit = checked
            }
            Label {
                Layout.fillWidth: true
                text: "Back in the middle of a game asks first, so a stray swipe doesn't throw the round away."
                color: Theme.textMuted
                font.pixelSize: Theme.fontBodySmall
                wrapMode: Text.WordWrap
            }
            Switch {
                Layout.fillWidth: true
                text: "Save wrong answers"
                checked: MistakeDeck.collecting
                onToggled: MistakeDeck.collecting = checked
            }
            Label {
                Layout.fillWidth: true
                text: "They come back in Review Mistakes after 1, 3 and 7 days."
                color: Theme.textMuted
                font.pixelSize: Theme.fontBodySmall
                wrapMode: Text.WordWrap
            }
        }

        SectionCard {
            title: "Display"
            Switch {
                Layout.fillWidth: true
                text: "Reduce motion"
                checked: AppSettings.reduceMotion
                onToggled: AppSettings.reduceMotion = checked
            }
            Label {
                Layout.fillWidth: true
                text: "Pages switch instantly and scores show straight away, without transitions or count-ups."
                color: Theme.textMuted
                font.pixelSize: Theme.fontBodySmall
                wrapMode: Text.WordWrap
            }

            // Desktop only: how big everything is drawn, and the keypads for touchscreens.
            RowLayout {
                Layout.fillWidth: true
                Layout.topMargin: 6
                visible: Theme.desktop
                spacing: 10
                Label {
                    text: "Size"
                    font.pixelSize: Theme.fontBody
                }
                Slider {
                    id: zoomSlider
                    Layout.fillWidth: true
                    from: 80
                    to: 150
                    stepSize: 10
                    snapMode: Slider.SnapAlways
                    focusPolicy: Qt.NoFocus
                    value: Math.round(Theme.zoom * 100)
                    onMoved: DesktopWindow.zoomSetting = value / 100
                    Accessible.name: "Size"
                }
                Label {
                    Layout.minimumWidth: 96
                    horizontalAlignment: Text.AlignRight
                    text: DesktopWindow.zoomSetting > 0 ? Math.round(Theme.zoom * 100) + "%"
                                                        : "Auto (" + Math.round(Theme.zoom * 100) + "%)"
                    color: Theme.accent
                    font.pixelSize: Theme.fontBody
                    font.bold: true
                }
                AccentButton {
                    Layout.fillWidth: false
                    implicitHeight: 40
                    variant: "tonal"
                    font.pixelSize: Theme.fontBodySmall
                    focusPolicy: Qt.NoFocus
                    enabled: DesktopWindow.zoomSetting > 0
                    text: "Auto"
                    onClicked: DesktopWindow.resetZoom()
                }
            }
            Label {
                Layout.fillWidth: true
                visible: Theme.desktop
                text: "Ctrl + and Ctrl − also change the size; Ctrl 0 goes back to Auto. "
                      + "Window size and position are remembered."
                color: Theme.textMuted
                font.pixelSize: Theme.fontBodySmall
                wrapMode: Text.WordWrap
            }
            Switch {
                Layout.fillWidth: true
                visible: Theme.desktop
                text: "On-screen keypad"
                checked: DesktopWindow.keypad
                onToggled: DesktopWindow.keypad = checked
            }
            Label {
                Layout.fillWidth: true
                visible: Theme.desktop
                text: "For touchscreens. Off, answers are typed on the keyboard."
                color: Theme.textMuted
                font.pixelSize: Theme.fontBodySmall
                wrapMode: Text.WordWrap
            }
        }

        SectionCard {
            title: "Keyboard"
            visible: Theme.desktop
            spacing: 6
            Repeater {
                model: [
                    ["Enter", "Start, or play again"],
                    ["Esc", "Back (in a game: end it)"],
                    ["Ctrl 1–4", "Practice, Learn, Study, Progress"],
                    ["Ctrl ,", "Settings"],
                    ["Ctrl + / − / 0", "Bigger, smaller, Auto size"],
                    ["Alt ←", "Back"],
                    ["F11", "Full screen"],
                    ["In games", "Type answers; Enter submits, Tab skips, Del clears, Esc ends"],
                    ["Market Making", "↑ ↓ move the quote by 1 (Shift 5, Ctrl 0.5), ← → tighter or wider, Enter quotes"],
                    ["ETF Arbitrage", "↑ ↓ or 1–4 pick a row, B buys, S sells"],
                    ["Position Tracker", "Tab or ↑ ↓ switch between position and P&L, − flips the sign"],
                    ["Size Up", "← → or A D pick the left or right side"],
                    ["Two Rules", "← → or A D answer left or right"],
                    ["Fair Price", "1–5 or A–E pick a price, Tab or Space skips"],
                    ["Look Back", "Space or M for a match, Enter starts each block"]
                ]
                RowLayout {
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 12
                    Item {
                        Layout.preferredWidth: 118
                        Layout.alignment: Qt.AlignTop
                        implicitHeight: 24
                        Rectangle {
                            implicitWidth: Math.min(118, chipLabel.implicitWidth + 14)
                            implicitHeight: 24
                            radius: 6
                            color: Theme.surfaceHigh
                            border.color: Theme.border
                            Label {
                                id: chipLabel
                                anchors.centerIn: parent
                                text: modelData[0]
                                color: Theme.text
                                font.pixelSize: Theme.fontLabel
                                font.bold: true
                            }
                        }
                    }
                    Label {
                        Layout.fillWidth: true
                        text: modelData[1]
                        color: Theme.textMuted
                        font.pixelSize: Theme.fontBodySmall
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        SectionCard {
            title: "Scores"
            spacing: 4
            Repeater {
                model: page.scoredGames
                RowLayout {
                    id: gameRow
                    required property var modelData
                    readonly property int played: StatsStore.revision >= 0 ? page.playsOf(modelData) : 0
                    Layout.fillWidth: true
                    Layout.minimumHeight: Theme.tapTarget
                    spacing: 12
                    AppIcon {
                        size: 32
                        glyph: gameRow.modelData.glyph
                        tint: gameRow.modelData.tint
                    }
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        Label {
                            Layout.fillWidth: true
                            text: gameRow.modelData.name
                            font.pixelSize: Theme.fontBody
                            elide: Text.ElideRight
                        }
                        Label {
                            Layout.fillWidth: true
                            text: gameRow.played === 0 ? "Not played yet"
                                  : gameRow.played + (gameRow.played === 1 ? " game played" : " games played")
                            color: Theme.textMuted
                            font.pixelSize: Theme.fontLabel
                            elide: Text.ElideRight
                        }
                    }
                    AccentButton {
                        Layout.fillWidth: false
                        variant: "text"
                        fill: Theme.danger
                        font.pixelSize: Theme.fontBody
                        enabled: gameRow.played > 0
                        text: "Reset"
                        Accessible.name: "Reset " + gameRow.modelData.name
                        onClicked: {
                            confirmGameReset.game = gameRow.modelData
                            confirmGameReset.open()
                        }
                    }
                }
            }
        }

        SectionCard {
            title: "Data"
            Label {
                Layout.fillWidth: true
                text: "Save everything in one file: your questions, notes, highlights, solved and review marks, "
                      + "photos, game scores, the daily streak, the mistake deck, poker history and settings. "
                      + "Restore it after reinstalling, or on a new phone."
                color: Theme.textMuted
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 8
                AccentButton {
                    implicitHeight: Theme.tapTarget
                    font.pixelSize: 15
                    text: "Export backup"
                    onClicked: page.exportBackup()
                }
                AccentButton {
                    implicitHeight: Theme.tapTarget
                    font.pixelSize: 15
                    variant: "tonal"
                    text: "Import backup"
                    onClicked: importDialog.open()
                }
            }
            AccentButton {
                visible: Backup.canUndoImport
                implicitHeight: Theme.tapTarget
                font.pixelSize: 14
                outlined: true
                outlineTextColor: Theme.orange
                text: "Undo last import"
                onClicked: confirmUndo.open()
            }
            Label {
                Layout.fillWidth: true
                visible: page.backupMessage !== ""
                text: page.backupMessage
                color: page.backupFailed ? Theme.danger : Theme.accent
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                text: "Storage: " + StorageStatus.dataFolder
                      + (StorageStatus.lastSaved !== "" ? " · last saved " + StorageStatus.lastSaved : "")
                color: Theme.textMuted
                font.pixelSize: Theme.fontLabel
                wrapMode: Text.WrapAnywhere
            }
            Label {
                Layout.fillWidth: true
                visible: StorageStatus.lastSaveError !== ""
                text: "⚠ " + StorageStatus.lastSaveError
                      + " The last good copy is kept. Export a backup to be safe."
                color: Theme.danger
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                visible: StorageStatus.readProblem !== ""
                text: "⚠ " + StorageStatus.readProblem
                color: Theme.danger
                font.pixelSize: 13
                wrapMode: Text.WordWrap
            }
            AccentButton {
                implicitHeight: Theme.tapTarget
                font.pixelSize: 15
                outlined: true
                outlineTextColor: Theme.danger
                text: "Reset all statistics"
                onClicked: confirmReset.open()
            }
        }

        SectionCard {
            title: "About"
            RowLayout {
                Layout.fillWidth: true
                spacing: 14
                Image {
                    Layout.preferredWidth: 48
                    Layout.preferredHeight: 48
                    source: "qrc:/qt/qml/QuantPrep/icons/icon.png"
                    sourceSize.width: 96
                    sourceSize.height: 96
                    fillMode: Image.PreserveAspectFit
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    Label {
                        text: "Toilet Trader " + AppSettings.version
                        font.pixelSize: Theme.fontTitle
                        font.bold: true
                    }
                    Label {
                        Layout.fillWidth: true
                        text: "Your questions, scores and photos are stored only on this device. "
                              + "Back up in Data to move them."
                        color: Theme.textMuted
                        font.pixelSize: Theme.fontBodySmall
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }
    }
}
