import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// The Practice tab: today's workout, review and weak spots at the top, then every game as an app icon in a launcher grid.
// Touch and hold an icon for its description and best score.
Page {
    id: page
    title: "Toilet Trader"
    background: PageBackground {}

    readonly property real columnWidth: Math.min(width - Theme.gutter * 2, Theme.maxContentWidth)
    // Four icons across a phone (cells of 72 px or more), more on wider screens.
    readonly property int columns: Math.max(4, Math.floor(columnWidth / 96))
    readonly property real cellWidth: Math.floor(columnWidth / columns)
    readonly property bool wide: columnWidth >= 560
    // Short screens (phones in landscape): the Today cards shrink to one row, so the first row of icons still
    // shows without scrolling.
    readonly property bool compact: height > 0 && height < 420

    readonly property var daily: StatsStore.revision >= 0 ? StatsStore.dailySummary(StatsStore.today) : ({})
    readonly property int dueCount: MistakeDeck.revision >= 0 ? MistakeDeck.dueCount(StatsStore.today) : 0
    readonly property var deck: MistakeDeck.revision >= 0 ? MistakeDeck.summary(StatsStore.today) : ({})

    // Today's workout, left half done: how many questions are answered.
    readonly property int dailyDone: DailyProgress.revision >= 0 && daily.doneToday !== true ? DailyProgress.done(StatsStore.today) : 0
    readonly property var weakest: TopicLog.revision >= 0 ? TopicLog.weakest(1)[0] : undefined

    readonly property var sectionNames: ["MENTAL MATHS", "PROBABILITY & RISK", "TRADING",
                                         "REASONING", "MOCK ASSESSMENTS", "GAMES"]

    // Every destination on this tab (see GameCatalog).
    readonly property var games: GameCatalog.games

    // Glides back to the top when the Practice tab is tapped again.
    function scrollToTop() {
        body.scrollToTop()
    }

    function findGame(key) {
        return GameCatalog.find(key)
    }

    // [{ title, items }] in launcher order.
    function groups() {
        return sectionNames.map(s => ({ title: s, items: games.filter(g => g.section === s) }))
    }

    // Back (Android's button) closes the sheet before the app goes anywhere else.
    function handleBack() {
        if (sheet.opened) {
            sheet.close()
            return true
        }
        return false
    }

    function open(game) {
        if (sheet.opened)
            sheet.close()
        page.StackView.view.push(Qt.resolvedUrl(game.page + ".qml"), game.props || {})
    }

    function scoreText(v) {
        return Number.isInteger(v) ? v.toFixed(0) : v.toFixed(1)
    }

    // The stat line shown in a game's sheet. Callers read the stores' revisions so the text follows new scores.
    function statFor(key) {
        const game = findGame(key)
        if (game && (game.page === "ChallengePage" || game.page === "MockPage"))
            return StatsStore.hasScores(key) ? "Best: " + scoreText(StatsStore.best(key)) + " / 10" : ""
        switch (key) {
        case "daily": {
            const d = StatsStore.dailySummary(StatsStore.today)
            if (d.days === 0)
                return ""
            const days = d.streak + (d.streak === 1 ? " day" : " days")
            if (d.doneToday)
                return "Streak " + days + "  ·  Today " + scoreText(d.todayScore) + " / 30"
            return d.streak > 0 ? "Streak " + days + ": do today's to keep it" : "Last streak over: start a new one"
        }
        case "review": {
            const s = MistakeDeck.summary(StatsStore.today)
            return s.total > 0 ? s.due + " due  ·  " + s.active + " in deck  ·  " + s.retired + " mastered" : ""
        }
        case "zetamac": {
            const played = game.modes.filter(m => StatsStore.hasScores(m.statsKey))
            return played.length === 0 ? ""
                   : "Best: " + played.map(m => m.name + " " + StatsStore.best(m.statsKey).toFixed(0)).join("  ·  ")
        }
        case "eighty":
            return StatsStore.hasScores("eighty")
                   ? "Best: " + StatsStore.best("eighty").toFixed(0) + " / 80  ·  Avg (last 10): "
                     + StatsStore.average("eighty", 10).toFixed(1)
                   : ""
        case "sequences":
            return StatsStore.hasScores("sequences") ? "Best: " + StatsStore.best("sequences").toFixed(0) + " / 20" : ""
        case "estimates":
            return StatsStore.hasScores("estimates")
                   ? "Best: " + scoreText(StatsStore.best("estimates")) + "  ·  Avg (last 10): "
                     + StatsStore.average("estimates", 10).toFixed(1)
                   : ""
        case "chain":
            return StatsStore.hasScores("chain") ? "Best: " + StatsStore.best("chain").toFixed(0) + " / 12" : ""
        case "probability":
            return StatsStore.hasScores("probability") ? "Best: " + StatsStore.best("probability").toFixed(0) + " / 24" : ""
        case "stats":
            return StatsStore.hasScores("stats") ? "Best: " + StatsStore.best("stats").toFixed(0) + " / 20" : ""
        case "counting":
            return StatsStore.hasScores("counting") ? "Best: " + StatsStore.best("counting").toFixed(0) + " / 15" : ""
        case "balloons":
            return StatsStore.hasScores("balloons-hidden") ? "Best: " + StatsStore.best("balloons-hidden").toFixed(0) : ""
        case "betting": {
            if (!StatsStore.hasScores("betting"))
                return ""
            const b = Math.round(StatsStore.best("betting"))
            return "Best: " + (b < 0 ? "−" : "") + Math.abs(b) + "% Kelly"
        }
        case "market": {
            if (!StatsStore.hasScores("market"))
                return ""
            const b = StatsStore.best("market"), a = StatsStore.average("market", 10)
            return "Best P&L: " + (b >= 0 ? "+" : "") + b.toFixed(1) + "  ·  Avg: " + (a >= 0 ? "+" : "") + a.toFixed(1)
        }
        case "position":
            return StatsStore.hasScores("position") ? "Best: " + StatsStore.best("position").toFixed(0) + " / 24" : ""
        case "fermi":
            return StatsStore.hasScores("fermi")
                   ? "Best: " + StatsStore.best("fermi").toFixed(0) + " / 1000  ·  Avg (last 10): "
                     + StatsStore.average("fermi", 10).toFixed(0)
                   : ""
        case "orderbook":
            return StatsStore.hasScores("orderbook") ? "Best: " + StatsStore.best("orderbook").toFixed(0) + " / 20" : ""
        case "etf":
            return StatsStore.hasScores("etf") ? "Best P&L: $" + StatsStore.best("etf").toFixed(0) : ""
        case "options":
            return StatsStore.hasScores("options") ? "Best: " + StatsStore.best("options").toFixed(0) + " / 20" : ""
        case "poker": {
            const s = PokerData.summary()
            return s.hands > 0 ? s.hands + " hands played · " + (s.bb100 >= 0 ? "+" : "") + s.bb100.toFixed(1) + " bb/100" : ""
        }
        case "memory": {
            const parts = []
            if (StatsStore.hasScores("memory-grid"))
                parts.push("Grid best: " + StatsStore.best("memory-grid").toFixed(0))
            if (StatsStore.hasScores("memory-digits"))
                parts.push("Digits best: " + StatsStore.best("memory-digits").toFixed(0))
            return parts.join("  ·  ")
        }
        case "sequences-hard":
            return StatsStore.hasScores("sequences-hard") ? "Best: " + StatsStore.best("sequences-hard").toFixed(0) + " / 15" : ""
        case "likelihood":
            return StatsStore.hasScores("likelihood") ? "Best: " + StatsStore.best("likelihood").toFixed(0) + " / 80" : ""
        case "intervals":
            return StatsStore.hasScores("intervals") ? "Best: " + StatsStore.best("intervals").toFixed(0) + " / 1800" : ""
        case "tower":
            return StatsStore.hasScores("tower") ? "Best: " + StatsStore.best("tower").toFixed(0) + " / 1500" : ""
        case "battery":
            return StatsStore.hasScores("battery") ? "Best: " + StatsStore.best("battery").toFixed(0) + " / 500" : ""
        case "arrows":
            return StatsStore.hasScores("arrows") ? "Best: " + StatsStore.best("arrows").toFixed(0) : ""
        case "reaction":
            return StatsStore.hasScores("reaction") ? "Best: " + StatsStore.best("reaction").toFixed(0) + " / 100" : ""
        case "matrix":
            return StatsStore.hasScores("matrix") ? "Best: " + StatsStore.best("matrix").toFixed(0) + " / 15" : ""
        case "sizeup": {
            if (!StatsStore.hasScores("sizeup"))
                return ""
            const b = Math.round(StatsStore.best("sizeup"))
            return "Best: " + (b < 0 ? "−" : "") + Math.abs(b) + " / 40"
        }
        case "wholenumbers":
            return StatsStore.hasScores("wholenumbers") ? "Best: " + StatsStore.best("wholenumbers").toFixed(0) + " / 15" : ""
        case "fairprice": {
            const parts = []
            if (StatsStore.hasScores("fairprice")) {
                const b = Math.round(StatsStore.best("fairprice"))
                parts.push("Best: " + (b < 0 ? "−" : "") + Math.abs(b) + " / 20")
            }
            if (StatsStore.hasScores("fairprice-nopenalty"))
                parts.push("No penalty: " + StatsStore.best("fairprice-nopenalty").toFixed(0) + " / 20")
            return parts.join("  ·  ")
        }
        case "tworules": {
            if (!StatsStore.hasScores("tworules"))
                return ""
            const b = Math.round(StatsStore.best("tworules"))
            return "Best: " + (b < 0 ? "−" : "") + Math.abs(b)
        }
        case "lookback":
            return StatsStore.hasScores("lookback") ? "Best: " + StatsStore.best("lookback").toFixed(0) + " / 100" : ""
        case "multitask": {
            if (!StatsStore.hasScores("multitask"))
                return ""
            const b = Math.round(StatsStore.best("multitask"))
            return "Best: " + (b < 0 ? "−" : "") + Math.abs(b)
        }
        }
        return ""
    }

    // Small badges on the icons: today's workout done, review cards due.
    function badgeFor(key) {
        if (key === "daily")
            return daily.doneToday ? "✓" : ""
        if (key === "review")
            return dueCount > 0 ? String(dueCount) : ""
        return ""
    }

    // A launcher section's heading: an accent "//", then the name in small capitals.
    component SectionLabel: Row {
        property alias text: sectionText.text
        spacing: 8
        Label {
            text: "//"
            color: Theme.accent
            style: Text.Outline
            styleColor: Theme.textHalo
            font.family: Theme.fontMono
            font.pixelSize: Theme.fontLabel
            font.bold: true
        }
        Label {
            id: sectionText
            color: Theme.text
            style: Text.Outline
            styleColor: Theme.textHalo
            font.family: Theme.fontMono
            font.pixelSize: Theme.fontLabel
            font.bold: true
            font.letterSpacing: Theme.labelSpacing
        }
    }

    // One of the two compact cards that go with the Daily Workout.
    component TodayCard: Rectangle {
        id: today
        required property string gameKey
        property string note: ""
        property color noteColor: Theme.textMuted
        property string pill: ""
        readonly property var game: page.findGame(gameKey)
        Layout.fillWidth: true
        Layout.fillHeight: page.wide
        implicitHeight: page.wide ? 48 : 64
        radius: Theme.radiusLarge
        gradient: Gradient {
            GradientStop { position: 0; color: todayArea.pressed ? Theme.surfaceHigh : Theme.surfaceTop }
            GradientStop { position: 1; color: todayArea.pressed ? Theme.surfaceHigh : Theme.surface }
        }
        border.color: Theme.border

        MouseArea {
            id: todayArea
            anchors.fill: parent
            onClicked: page.open(today.game)
            onPressAndHold: sheet.show(today.game)
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 14
            anchors.rightMargin: 10
            spacing: 12
            AppIcon {
                size: page.compact ? 32 : 36
                glyph: today.game.glyph
                tint: today.game.tint
                badge: page.wide ? page.badgeFor(today.gameKey) : ""
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Label {
                    Layout.fillWidth: true
                    text: today.game.name
                    color: Theme.text
                    font.pixelSize: 15
                    font.bold: true
                    font.letterSpacing: Theme.headingSpacing
                    elide: Text.ElideRight
                }
                Label {
                    Layout.fillWidth: true
                    text: today.note
                    color: today.noteColor
                    font.pixelSize: 13
                    elide: Text.ElideRight
                }
            }
            Rectangle {
                visible: today.pill !== ""
                implicitHeight: 24
                implicitWidth: Math.max(24, pillLabel.implicitWidth + 16)
                radius: 12
                color: Theme.danger
                Label {
                    id: pillLabel
                    anchors.centerIn: parent
                    text: today.pill
                    color: Theme.highlightInk
                    font.pixelSize: 12
                    font.bold: true
                }
            }
            Label {
                text: "›"
                color: Theme.textMuted
                font.pixelSize: 24
            }
        }
    }

    // One icon in the launcher grid: tap to open, touch and hold for details.
    component LauncherCell: Item {
        id: cell
        required property var modelData
        width: page.cellWidth
        implicitHeight: cellColumn.implicitHeight + 16

        Rectangle {
            anchors.fill: parent
            anchors.margins: 2
            radius: 16
            color: Theme.surfaceHigh
            opacity: cellArea.pressed ? 0.8 : 0
            Behavior on opacity { NumberAnimation { duration: Theme.motionFast; easing.type: Easing.OutCubic } }
        }

        Column {
            id: cellColumn
            anchors.horizontalCenter: parent.horizontalCenter
            y: 8
            width: parent.width - 8
            spacing: 6

            AppIcon {
                anchors.horizontalCenter: parent.horizontalCenter
                size: page.cellWidth >= 84 ? 60 : 56
                glyph: cell.modelData.glyph
                tint: cell.modelData.tint
                badge: page.badgeFor(cell.modelData.key)
                badgeColor: cell.modelData.key === "daily" ? Theme.accent : Theme.danger
                badgeTextColor: cell.modelData.key === "daily" ? Theme.accentText : Theme.highlightInk
                scale: cellArea.pressed ? 0.96 : 1
                Behavior on scale { NumberAnimation { duration: Theme.motionFast; easing.type: Easing.OutCubic } }
            }
            Label {
                width: parent.width
                text: cell.modelData.shortName || cell.modelData.name
                color: Theme.text
                // A thin dark outline keeps the label clear over the bright parts of the background scene.
                style: Text.Outline
                styleColor: Theme.textHalo
                font.pixelSize: 12
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                maximumLineCount: 2
                elide: Text.ElideRight
                lineHeight: 1.05
            }
        }

        MouseArea {
            id: cellArea
            anchors.fill: parent
            onClicked: page.open(cell.modelData)
            onPressAndHold: sheet.show(cell.modelData)
        }
    }

    PageColumn {
        id: body
        anchors.fill: parent
        spacing: 14

        // ---- Today ----
        GridLayout {
            Layout.fillWidth: true
            columns: page.wide ? 2 : 1
            columnSpacing: 12
            rowSpacing: 10

            // Daily Workout: streak, the last seven days and today's score (or Start).
            Rectangle {
                id: dailyCard
                Layout.fillWidth: true
                implicitHeight: dailyColumn.implicitHeight + 28
                radius: Theme.radiusLarge
                // Today's card carries a soft accent glow from its left edge.
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: Qt.tint(dailyArea.pressed ? Theme.surfaceHigh : Theme.surface, Theme.tint(Theme.accent, 0.10)) }
                    GradientStop { position: 0.7; color: dailyArea.pressed ? Theme.surfaceHigh : Theme.surface }
                }
                border.color: Theme.tint(Theme.accent, 0.28)

                MouseArea {
                    id: dailyArea
                    anchors.fill: parent
                    onClicked: page.open(page.findGame("daily"))
                    onPressAndHold: sheet.show(page.findGame("daily"))
                }

                ColumnLayout {
                    id: dailyColumn
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.margins: 14
                    spacing: 12

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        AppIcon {
                            size: 44
                            glyph: "☀"
                            tint: Theme.accent
                            badge: page.badgeFor("daily")
                            badgeColor: Theme.accent
                            badgeTextColor: Theme.accentText
                        }
                        ColumnLayout {
                            Layout.fillWidth: true
                            spacing: 2
                            Label {
                                Layout.fillWidth: true
                                text: "Daily Workout"
                                color: Theme.text
                                font.pixelSize: Theme.fontTitle
                                font.bold: true
                                font.letterSpacing: Theme.headingSpacing
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                text: page.dailyDone > 0 ? page.dailyDone + " of 30 done"
                                      : page.daily.days === 0 ? "30 questions a day"
                                      : page.daily.streak > 0
                                        ? "Streak " + page.daily.streak + (page.daily.streak === 1 ? " day" : " days")
                                        : "Start a new streak"
                                color: page.dailyDone > 0 || page.daily.streak > 0 ? Theme.accent : Theme.textMuted
                                font.pixelSize: 13
                                elide: Text.ElideRight
                            }
                        }
                        ColumnLayout {
                            visible: page.daily.doneToday === true
                            spacing: 0
                            Label {
                                Layout.alignment: Qt.AlignRight
                                text: page.daily.doneToday ? page.scoreText(page.daily.todayScore) + " / 30" : ""
                                color: Theme.text
                                font.pixelSize: 18
                                font.bold: true
                            }
                            Label {
                                Layout.alignment: Qt.AlignRight
                                text: "today"
                                color: Theme.textMuted
                                font.pixelSize: 12
                            }
                        }
                        AccentButton {
                            visible: page.daily.doneToday !== true
                            Layout.fillWidth: false
                            implicitHeight: 40
                            implicitWidth: 84
                            horizontalPadding: 8
                            font.pixelSize: 14
                            text: page.dailyDone > 0 ? "Resume" : "Start"
                            onClicked: page.open(page.findGame("daily"))
                        }
                    }

                    // The last seven days, today on the right.
                    RowLayout {
                        Layout.fillWidth: true
                        visible: !page.compact
                        spacing: 0
                        Repeater {
                            model: page.daily.week
                            ColumnLayout {
                                id: dayCell
                                required property var modelData
                                Layout.fillWidth: true
                                spacing: 3
                                Rectangle {
                                    Layout.alignment: Qt.AlignHCenter
                                    implicitWidth: 18
                                    implicitHeight: 18
                                    radius: 9
                                    color: modelData.done ? Theme.accent : "transparent"
                                    border.width: modelData.today ? 2 : 1
                                    border.color: modelData.today || modelData.done ? Theme.accent : Theme.border
                                    Label {
                                        anchors.centerIn: parent
                                        visible: dayCell.modelData.done
                                        text: "✓"
                                        color: Theme.accentText
                                        font.pixelSize: 11
                                        font.bold: true
                                    }
                                }
                                Label {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    text: modelData.label
                                    color: modelData.today ? Theme.text : Theme.textMuted
                                    font.pixelSize: 11
                                    font.bold: modelData.today
                                }
                            }
                        }
                    }
                }
            }

            // Below the workout on phones, one above the other beside it on wide screens.
            ColumnLayout {
                Layout.fillWidth: !page.wide
                Layout.fillHeight: page.wide
                Layout.preferredWidth: page.wide ? Math.round((page.columnWidth - 12) * 0.44) : -1
                spacing: page.wide ? 8 : 10

                TodayCard {
                    gameKey: "review"
                    note: page.dueCount > 0
                          ? (page.wide ? (page.dueCount === 1 ? "1 card due today" : page.dueCount + " cards due today")
                                       : page.deck.active + " in deck  ·  " + page.deck.retired + " mastered")
                          : page.deck.active > 0 ? "Nothing due today" : "No mistakes saved yet"
                    noteColor: page.wide && page.dueCount > 0 ? Theme.warning : Theme.textMuted
                    pill: !page.wide && page.dueCount > 0 ? page.dueCount + " due" : ""
                }
                TodayCard {
                    gameKey: "weakspots"
                    note: page.weakest ? GameCatalog.topicName(page.weakest, true) : "Play a few games first"
                }
            }
        }

        // ---- Launcher grid ----
        Repeater {
            model: page.groups()

            ColumnLayout {
                id: section
                required property var modelData
                Layout.fillWidth: true
                visible: modelData.items.length > 0
                spacing: 2

                SectionLabel {
                    Layout.leftMargin: 4
                    text: section.modelData.title
                }
                Grid {
                    columns: page.columns
                    Repeater {
                        model: section.modelData.items
                        LauncherCell {}
                    }
                }
            }
        }

        Label {
            Layout.fillWidth: true
            Layout.topMargin: 4
            text: "Touch and hold a game for details"
            color: Theme.textMuted
            opacity: 0.7
            font.pixelSize: 12
            horizontalAlignment: Text.AlignHCenter
        }
    }

    // A bottom sheet with a game's description and best score.
    Popup {
        id: sheet
        property var game: null

        function show(g) {
            game = g
            open()
        }

        parent: Overlay.overlay
        modal: true
        // Takes the keyboard focus so Escape (and Android's back button) closes it.
        focus: true
        dim: true
        Overlay.modal: Rectangle { color: Theme.dim }
        width: parent ? Math.min(parent.width, 560) : 0
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? parent.height - height : 0
        padding: 0

        enter: Transition {
            NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.motionMedium; easing.type: Easing.OutCubic }
        }
        exit: Transition {
            NumberAnimation { property: "opacity"; from: 1; to: 0; duration: Theme.motionFast; easing.type: Easing.OutCubic }
        }

        background: Rectangle {
            color: Theme.surfaceHigh
            topLeftRadius: Theme.radiusSheet
            topRightRadius: Theme.radiusSheet
        }

        contentItem: ColumnLayout {
            spacing: 12

            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 12
                implicitWidth: 32
                implicitHeight: 4
                radius: 2
                color: Theme.textMuted
                opacity: 0.5
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.rightMargin: 20
                spacing: 14
                AppIcon {
                    size: 52
                    glyph: sheet.game ? sheet.game.glyph : ""
                    tint: sheet.game ? sheet.game.tint : Theme.accent
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Label {
                        Layout.fillWidth: true
                        text: sheet.game ? sheet.game.name : ""
                        color: Theme.text
                        font.pixelSize: 19
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    Rectangle {
                        implicitHeight: tagLabel.implicitHeight + 6
                        implicitWidth: tagLabel.implicitWidth + 14
                        radius: height / 2
                        color: Theme.tint(sheet.game ? sheet.game.tint : Theme.accent, 0.15)
                        Label {
                            id: tagLabel
                            anchors.centerIn: parent
                            text: sheet.game ? sheet.game.tag : ""
                            color: sheet.game ? sheet.game.tint : Theme.accent
                            font.pixelSize: 10
                            font.bold: true
                        }
                    }
                }
            }

            Label {
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.rightMargin: 20
                text: sheet.game ? sheet.game.subtitle : ""
                color: Theme.textMuted
                font.pixelSize: 14
                wrapMode: Text.WordWrap
            }

            Label {
                id: statLabel
                Layout.fillWidth: true
                Layout.leftMargin: 20
                Layout.rightMargin: 20
                // Compiled bindings drop a bare `X.revision` statement, so the revisions are read in a condition.
                readonly property string stat: sheet.game && StatsStore.revision >= 0 && MistakeDeck.revision >= 0
                                               && PokerData.revision >= 0 ? page.statFor(sheet.game.key) : ""
                text: stat !== "" ? stat : "No scores yet"
                color: stat !== "" && sheet.game ? sheet.game.tint : Theme.textMuted
                font.pixelSize: 13
                font.bold: stat !== ""
                wrapMode: Text.WordWrap
            }

            AccentButton {
                Layout.leftMargin: 20
                Layout.rightMargin: 20
                Layout.topMargin: 4
                Layout.bottomMargin: 20 + DeviceInsets.bottom
                fill: sheet.game ? sheet.game.tint : Theme.accent
                textColor: Theme.highlightInk
                text: "Open"
                onClicked: page.open(sheet.game)
            }
        }
    }
}
