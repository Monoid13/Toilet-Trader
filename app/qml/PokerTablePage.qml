import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import QuantPrep

// The poker table: players around the felt, cards dealt from the button, bets in front of each player that slide
// into the pot. Your cards sit at the bottom with your actions under them. The coach waits in a sheet (or in a
// side panel on wide screens) and never covers the table.
Page {
    id: page
    title: "Hold'em"
    background: Rectangle {
        gradient: Gradient {
            GradientStop { position: 0; color: "#15100E" }
            GradientStop { position: 0.5; color: "#241A16" }
            GradientStop { position: 1; color: "#0C0A0B" }
        }
    }

    readonly property var st: game.state
    readonly property var seats: st.seats || []
    readonly property var hero: seats.find(s => s.hero) || ({})
    readonly property var others: seats.filter(s => !s.hero)
    readonly property int otherCount: others.length
    readonly property var legal: st.legal || ({})
    readonly property var advice: st.advice || ({})
    readonly property var grade: st.grade
    readonly property var over: st.gameOver || ({})
    readonly property bool awaiting: st.awaitingHero === true
    readonly property bool canRaise: awaiting && (legal.canBet === true || legal.canRaise === true)
    readonly property bool coached: PokerData.settings.coachMode !== "off"
    readonly property bool wide: width >= 900 && width > height
    readonly property bool flat: width > height * 1.1
    // A phone on its side: the actions move beside the table.
    readonly property bool compact: flat && height < 440
    readonly property var gradeTones: [Theme.accent, Theme.accent, Theme.warning, Theme.orange, Theme.danger]

    // A choice made before your turn: "checkfold" or "check" ("" = none). It is dropped when a bet spoils it.
    property string queued: ""
    onAwaitingChanged: {
        if (!awaiting)
            return
        const plan = queued
        queued = ""
        if (plan !== "" && legal.canCheck)
            game.checkOrCall()
        else if (plan === "checkfold")
            game.fold()
    }

    function raiseText() {
        if (game.amount >= legal.maxTo)
            return "All-in"
        return legal.canBet ? "Bet" : "Raise"
    }

    property Component headerActions: Row {
        ToolButton {
            text: page.st.paused ? "▶" : "❚❚"
            font.pixelSize: 16
            focusPolicy: Qt.NoFocus
            onClicked: game.togglePause()
            Accessible.name: page.st.paused ? "Resume" : "Pause"
        }
        ToolButton {
            text: "⋮"
            font.pixelSize: 22
            focusPolicy: Qt.NoFocus
            onClicked: menu.open()
            Accessible.name: "Menu"
            Menu {
                id: menu
                y: parent.height
                MenuItem { text: "Coach & hand log"; onTriggered: sheet.open() }
                MenuItem { text: "New game"; onTriggered: confirmNew.open() }
                MenuItem { text: "Settings"; onTriggered: page.StackView.view.push(Qt.resolvedUrl("PokerSettingsPage.qml")) }
                MenuItem { text: "Hand history"; onTriggered: page.StackView.view.push(Qt.resolvedUrl("PokerStatsPage.qml")) }
            }
        }
    }

    PokerGame {
        id: game
        active: page.StackView.status === StackView.Active
    }

    Dialog {
        id: confirmNew
        anchors.centerIn: parent
        modal: true
        Overlay.modal: Rectangle { color: Theme.dim }
        title: "Start a new game?"
        standardButtons: Dialog.Cancel | Dialog.Ok
        onAccepted: { page.queued = ""; game.newGame() }
        Label {
            width: Math.min(page.width - 96, 300)
            wrapMode: Text.WordWrap
            text: "Everyone gets a fresh stack and new opponents. Your stats are kept."
        }
    }

    Shortcut { sequence: "F"; enabled: page.awaiting && !page.legal.canCheck; onActivated: game.fold() }
    Shortcut { sequences: ["C", "K"]; enabled: page.awaiting; onActivated: game.checkOrCall() }
    Shortcut { sequences: ["R", "B"]; enabled: page.canRaise; onActivated: game.betOrRaise() }
    Shortcut { sequence: "Up"; enabled: page.canRaise; onActivated: game.amount = game.amount + (page.legal.step || 1) }
    Shortcut { sequence: "Down"; enabled: page.canRaise; onActivated: game.amount = game.amount - (page.legal.step || 1) }

    // ---------- the coach and the log ----------

    component CoachNotes: ColumnLayout {
        spacing: 12
        // Before you act: how good the spot is, and what the coach would do.
        ColumnLayout {
            Layout.fillWidth: true
            visible: page.awaiting && page.coached
            spacing: 6
            Label {
                Layout.fillWidth: true
                text: page.advice.handLine || ""
                wrapMode: Text.WordWrap
            }
            Item {
                Layout.fillWidth: true
                implicitHeight: 14
                visible: page.advice.preflop === false
                Rectangle {
                    anchors.verticalCenter: parent.verticalCenter
                    width: parent.width
                    height: 8
                    radius: 4
                    color: "#33FFFFFF"
                    Rectangle {
                        width: parent.width * Math.max(0, Math.min(1, page.advice.equity || 0))
                        height: parent.height
                        radius: 4
                        color: "#58D68D"
                    }
                }
                Rectangle {
                    visible: (page.advice.needed || 0) > 0
                    x: parent.width * (page.advice.needed || 0) - 1
                    width: 2
                    height: parent.height
                    color: "white"
                }
            }
            Label {
                Layout.fillWidth: true
                visible: page.advice.preflop === false
                text: "You win about " + Math.round((page.advice.equity || 0) * 100) + "% of the time"
                      + ((page.advice.needed || 0) > 0 ? ". Calling needs " + Math.round(page.advice.needed * 100) + "% (the white line)." : ".")
                color: Theme.textMuted
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                visible: page.advice.show === true
                text: page.advice.suggestion || ""
                color: "#FFD98A"
                font.bold: true
                wrapMode: Text.WordWrap
            }
            Repeater {
                model: page.advice.show === true ? page.advice.reasons || [] : []
                Label {
                    Layout.fillWidth: true
                    text: "• " + modelData
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }
            AccentButton {
                visible: page.advice.show !== true
                variant: "tonal"
                implicitHeight: 40
                focusPolicy: Qt.NoFocus
                text: "What should I do?"
                onClicked: game.showHint()
            }
        }
        Rectangle {
            Layout.fillWidth: true
            visible: page.awaiting && page.grade !== undefined
            implicitHeight: 1
            color: "#33FFFFFF"
        }
        // The verdict on your last decision.
        ColumnLayout {
            id: verdict
            readonly property var g: page.grade || ({})
            Layout.fillWidth: true
            visible: page.grade !== undefined
            spacing: 4
            Label {
                Layout.fillWidth: true
                text: "Your last move (" + (verdict.g.street || "") + "): " + (verdict.g.label || "")
                color: page.gradeTones[verdict.g.level || 0]
                font.bold: true
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                text: verdict.g.summary || ""
                wrapMode: Text.WordWrap
            }
            Label {
                Layout.fillWidth: true
                visible: (verdict.g.evLossBB || 0) > 0.05
                text: "You: " + (verdict.g.heroLabel || "") + " · Best: " + (verdict.g.bestLabel || "")
                      + " · cost about " + (verdict.g.evLossBB || 0).toFixed(1) + " bb"
                color: Theme.textMuted
                font.pixelSize: 12
                wrapMode: Text.WordWrap
            }
            Repeater {
                model: verdict.g.lines || []
                Label {
                    Layout.fillWidth: true
                    text: "• " + modelData
                    color: Theme.textMuted
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }
        }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: "#33FFFFFF" }
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 3
            Label { text: "THIS HAND"; font.pixelSize: 11; font.bold: true; color: Theme.textMuted }
            Repeater {
                model: (page.st.log || []).slice(-16)
                Label {
                    Layout.fillWidth: true
                    text: modelData
                    font.pixelSize: 12
                    wrapMode: Text.WordWrap
                }
            }
        }
    }

    Popup {
        id: sheet
        parent: Overlay.overlay
        width: Math.min(parent ? parent.width : 0, 560)
        height: Math.min(sheetBody.contentHeight + 56, (parent ? parent.height : 0) * 0.7)
        x: parent ? (parent.width - width) / 2 : 0
        y: parent ? parent.height - height : 0
        modal: true
        Overlay.modal: Rectangle { color: Theme.dim }
        padding: 16
        background: Rectangle {
            color: "#F21A2230"
            topLeftRadius: 20
            topRightRadius: 20
            border.color: "#40FFFFFF"
            Rectangle { anchors.horizontalCenter: parent.horizontalCenter; y: 7; width: 36; height: 4; radius: 2; color: "#60FFFFFF" }
        }
        enter: Transition { NumberAnimation { property: "opacity"; from: 0; to: 1; duration: Theme.motionMedium } }
        Flickable {
            id: sheetBody
            anchors.fill: parent
            anchors.topMargin: 8
            contentHeight: sheetNotes.implicitHeight
            clip: true
            CoachNotes { id: sheetNotes; width: sheetBody.width }
        }
    }

    // ---------- the table ----------

    Item {
        id: arena
        visible: page.st.ready === true
        anchors.left: parent.left
        anchors.right: page.compact ? dock.left : side.visible ? side.left : parent.right
        anchors.top: parent.top
        anchors.bottom: page.compact ? parent.bottom : dock.top
        clip: true

        readonly property real heroCard: Math.max(44, Math.min(74, height * 0.135))
        readonly property real heroHeight: heroCard * 1.4 + 34
        readonly property real podW: width < 420 || page.compact ? 74 : 92
        // The felt, leaving room for the seats that straddle its rail and your cards below it.
        readonly property real feltW: Math.min(width - podW * 0.72, 860)
        readonly property real feltTop: 44
        readonly property real feltH: Math.min(height - feltTop - heroHeight * 0.72, page.flat ? feltW * 0.62 : feltW * 1.45)
        readonly property real feltY: feltTop + Math.max(0, (height - feltTop - heroHeight * 0.72 - feltH) / 2)
        readonly property real cx: width / 2
        readonly property real cy: feltY + feltH / 2
        readonly property real boardY: cy - feltH * (page.flat ? 0.03 : 0.05)
        readonly property real boardCard: Math.max(30, Math.min(64, page.flat ? feltH * 0.17 : (feltW - podW * 1.24) / 5.5))
        readonly property point pot: Qt.point(cx, page.compact ? boardY + boardCard * 0.7 + 24 : boardY - boardCard * 0.7 - 20)
        readonly property point heroPoint: Qt.point(cx, height - heroHeight / 2)

        // Seat i of the others, clockwise from your left, on the rail. The squarer-than-an-ellipse curve keeps
        // seats evenly spread along the straight sides.
        function seatPoint(i) {
            if (!page.flat) {
                // On a phone: up to three down each side, clear of the board and each other, and the rest at the head.
                const n = page.otherCount
                const down = n >= 7 ? [0.85, 0.56, 0.27] : n >= 4 ? [0.8, 0.25] : n === 3 ? [0.68] : n === 2 ? [0.25] : []
                const heads = n - 2 * down.length
                const onLeft = i < down.length, onRight = i >= n - down.length
                if (onLeft || onRight) {
                    const y = feltY + feltH * down[onLeft ? i : n - 1 - i]
                    return Qt.point(onLeft ? podW / 2 + 4 : width - podW / 2 - 4, Math.min(y, height - heroHeight - 20))
                }
                return Qt.point(cx + (heads === 1 ? 0 : i === down.length ? -podW * 0.72 : podW * 0.72), feltY + 8)
            }
            const a = Math.PI / 2 + 2 * Math.PI * (i + 1) / (page.otherCount + 1)
            const curve = v => Math.sign(v) * Math.pow(Math.abs(v), 0.72)
            const px = cx + curve(Math.cos(a)) * (feltW / 2 - 12)
            let py = cy + curve(Math.sin(a)) * (feltH / 2 - 12)
            // Clear of your cards.
            py = Math.min(py, height - heroHeight - 26)
            return Qt.point(Math.max(podW / 2 + 3, Math.min(width - podW / 2 - 3, px)), py)
        }
        // `along` pixels from a seat toward the middle, `across` pixels sideways.
        function inward(p, along, across) {
            const dx = cx - p.x, dy = boardY - p.y
            const d = Math.max(1, Math.hypot(dx, dy))
            return Qt.point(p.x + dx / d * along - dy / d * across, p.y + dy / d * along + dx / d * across)
        }
        function betPoint(p) {
            const sideways = Math.abs(p.x - cx) > feltW * 0.3
            const side = p.x < cx ? 1 : -1
            // Beside the straight sides, bets go above or below the board so they never cover it.
            if (sideways && !page.flat)
                return p.y > boardY + 80 ? Qt.point(p.x + side * podW * 0.98, p.y - 26)
                     : p.y < boardY - 30 ? Qt.point(p.x + side * podW * 0.88, p.y + 16) : Qt.point(p.x + side * podW * 0.72, p.y + 54)
            return sideways ? inward(p, podW * 0.95, 0) : inward(p, 66, 26)
        }
        function buttonPoint(p) {
            const sideways = Math.abs(p.x - cx) > feltW * 0.3
            if (sideways)
                return Qt.point(p.x + (p.x < cx ? 1 : -1) * (podW / 2 + 12), !page.flat && p.y > boardY + 80 ? p.y + 6 : p.y - 24)
            return inward(p, 50, -34)
        }

        PokerFelt {
            x: arena.cx - width / 2
            y: arena.feltY
            width: arena.feltW
            height: arena.feltH
        }

        // Pot
        Column {
            x: arena.pot.x - width / 2
            y: arena.pot.y - height / 2
            spacing: 2
            opacity: (page.st.potCenter || 0) > 0 && !paidOut ? 1 : 0
            readonly property bool paidOut: page.seats.some(s => s.won > 0)
            Behavior on opacity { enabled: Theme.animate; NumberAnimation { duration: 200 } }
            PokerChips {
                anchors.horizontalCenter: parent.horizontalCenter
                amount: page.st.potCenter || 0
                bigBlind: page.st.bb || 2
                chipSize: 20
                prominent: true
            }
            Label {
                visible: (page.st.pots || []).length > 1
                anchors.horizontalCenter: parent.horizontalCenter
                text: (page.st.pots || []).map((p, i) => (i === 0 ? "Main " : "Side ") + p).join("  ·  ")
                color: "#D8F0E2"
                font.pixelSize: 11
            }
        }

        // Board: five places on the felt; each card slides in from the dealer and settles.
        Row {
            id: boardRow
            x: arena.cx - width / 2
            y: arena.boardY - height / 2 + 8
            spacing: arena.boardCard * 0.1
            Repeater {
                model: 5
                Item {
                    id: place
                    required property int index
                    readonly property string code: (page.st.board || [])[index] || ""
                    readonly property bool out: code !== ""
                    width: arena.boardCard
                    height: Math.round(arena.boardCard * 1.4)
                    Rectangle {
                        anchors.fill: parent
                        radius: 4
                        color: "transparent"
                        border.color: "#22FFFFFF"
                    }
                    PlayingCard {
                        id: boardCard
                        cardWidth: arena.boardCard
                        code: place.code
                        visible: place.out
                        highlighted: (page.st.winCards || []).indexOf(place.code) >= 0
                        dimmed: (page.st.winCards || []).length > 0 && !highlighted
                        y: highlighted ? -6 : 0
                    }
                    onOutChanged: if (out && Theme.animate) { boardCard.opacity = 0; land.restart() }
                    SequentialAnimation {
                        id: land
                        PauseAnimation { duration: place.index < 3 ? place.index * 130 : 0 }
                        PropertyAction { target: boardCard; property: "opacity"; value: 1 }
                        ParallelAnimation {
                            NumberAnimation { target: slide; property: "y"; from: -arena.boardCard * 2; to: 0; duration: 240; easing.type: Easing.OutCubic }
                            NumberAnimation { target: boardCard; property: "turn"; from: 0; to: 1; duration: 240; easing.type: Easing.OutCubic }
                        }
                    }
                    transform: Translate { id: slide }
                }
            }
        }
        Label {
            anchors.horizontalCenter: boardRow.horizontalCenter
            anchors.top: boardRow.bottom
            anchors.topMargin: 8
            visible: !page.compact
            text: (page.st.mode === "tournament" ? "Level " + page.st.level + " · " : "") + "Blinds " + (page.st.blinds || "")
            color: "#8FC7AB"
            font.pixelSize: 11
        }

        // Dealer button
        Rectangle {
            id: dealerButton
            readonly property int at: page.others.findIndex(s => s.button)
            readonly property point p: at >= 0 ? arena.buttonPoint(arena.seatPoint(at))
                                               : Qt.point(arena.cx - arena.heroCard - 40, arena.height - arena.heroHeight + 14)
            x: p.x - 10
            y: p.y - 10
            width: 20
            height: 20
            radius: 10
            color: "#F7F5EE"
            border.color: "#B9A36A"
            border.width: 2
            Behavior on x { enabled: Theme.animate; NumberAnimation { duration: 350; easing.type: Easing.InOutCubic } }
            Behavior on y { enabled: Theme.animate; NumberAnimation { duration: 350; easing.type: Easing.InOutCubic } }
            Label { anchors.centerIn: parent; text: "D"; color: "#222"; font.pixelSize: 11; font.bold: true }
        }

        // Seats
        Repeater {
            model: page.otherCount
            PokerSeat {
                id: pod
                required property int index
                readonly property point p: arena.seatPoint(index)
                readonly property int handId: page.st.handId || 0
                seat: page.others[index] || ({})
                winCards: page.st.winCards || []
                cardWidth: arena.podW * 0.42
                width: arena.podW
                x: p.x - width / 2
                y: p.y - height / 2
                z: seat.chat || facing ? 3 : 1
                bubbleLeft: p.x > arena.cx
                dealFrom: Qt.point(dealerButton.p.x - p.x, dealerButton.p.y - p.y)
                onHandIdChanged: if (Theme.animate) { dealt = 0; deal.restart() }
                SequentialAnimation {
                    id: deal
                    PauseAnimation { duration: 60 + pod.index * 90 }
                    NumberAnimation { target: pod; property: "dealt"; from: 0.01; to: 1; duration: 280; easing.type: Easing.OutCubic }
                }
            }
        }

        // Bets: out from the player, then into the pot when the street ends.
        component Bet: Item {
            id: bet
            property var seat: ({})
            property point home
            property point front
            property int amount: seat.bet || 0
            property int shown: 0
            property bool collecting: false
            readonly property point spot: collecting ? arena.pot : amount > 0 ? front : home
            x: spot.x
            y: spot.y
            opacity: amount > 0 || collecting ? 1 : 0
            Component.onCompleted: shown = amount
            onAmountChanged: {
                if (amount > 0) {
                    shown = amount
                    collecting = false
                } else if (shown > 0 && Theme.animate) {
                    collecting = true
                    gone.restart()
                }
            }
            Timer { id: gone; interval: 380; onTriggered: { bet.collecting = false; bet.shown = 0 } }
            Behavior on x { enabled: Theme.animate && bet.opacity > 0; NumberAnimation { duration: 320; easing.type: Easing.OutCubic } }
            Behavior on y { enabled: Theme.animate && bet.opacity > 0; NumberAnimation { duration: 320; easing.type: Easing.OutCubic } }
            PokerChips { anchors.centerIn: parent; amount: bet.shown; bigBlind: page.st.bb || 2 }
        }
        // The pot, or a share of it, pushed to a winner.
        component Payout: Item {
            id: payout
            property int won: 0
            property point home
            property real go: 0
            x: arena.pot.x + (home.x - arena.pot.x) * go
            y: arena.pot.y + (home.y - arena.pot.y) * go
            visible: won > 0
            // It lands in the winner's stack.
            opacity: 1 - Math.max(0, go - 0.8) * 5
            onWonChanged: if (won > 0) { if (Theme.animate) push.restart(); else go = 1 } else go = 0
            NumberAnimation { id: push; target: payout; property: "go"; from: 0; to: 1; duration: 650; easing.type: Easing.InOutCubic }
            PokerChips { anchors.centerIn: parent; amount: payout.won; bigBlind: page.st.bb || 2; chipSize: 18 }
        }
        Repeater {
            model: page.otherCount
            Item {
                id: betSlot
                required property int index
                readonly property point p: arena.seatPoint(index)
                readonly property var seat: page.others[index] || ({})
                z: 2
                Bet { seat: betSlot.seat; home: betSlot.p; front: arena.betPoint(betSlot.p) }
                Payout { won: betSlot.seat.won || 0; home: betSlot.p }
            }
        }
        Bet {
            z: 2
            seat: page.hero
            home: arena.heroPoint
            front: Qt.point(arena.cx + arena.heroCard * 0.2, arena.height - arena.heroHeight - 12)
        }
        Payout { z: 2; won: page.hero.won || 0; home: arena.heroPoint }

        // You
        Item {
            id: heroSeat
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.bottom: parent.bottom
            width: arena.heroCard * 2.1 + 4
            height: arena.heroHeight
            z: 4

            readonly property int handId: page.st.handId || 0
            property real dealt: 1
            onHandIdChanged: if (Theme.animate) { dealt = 0; heroDeal.restart() }
            SequentialAnimation {
                id: heroDeal
                PauseAnimation { duration: 60 + page.otherCount * 90 }
                NumberAnimation { target: heroSeat; property: "dealt"; from: 0.01; to: 1; duration: 320; easing.type: Easing.OutCubic }
            }

            Row {
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.horizontalCenterOffset: (dealerButton.p.x - arena.cx) * (1 - heroSeat.dealt)
                y: (dealerButton.p.y - heroSeat.y) * (1 - heroSeat.dealt)
                opacity: heroSeat.dealt <= 0 ? 0 : 1
                spacing: 3
                Repeater {
                    model: (page.hero.cards || []).length
                    PlayingCard {
                        required property int index
                        code: (page.hero.cards || [])[index] || ""
                        cardWidth: arena.heroCard
                        rotation: index === 0 ? -3 : 3
                        highlighted: (page.st.winCards || []).indexOf(code) >= 0
                        dimmed: page.hero.folded === true || ((page.st.winCards || []).length > 0 && !highlighted)
                    }
                }
            }
            Rectangle {
                id: heroPlate
                anchors.bottom: parent.bottom
                anchors.bottomMargin: 2
                anchors.horizontalCenter: parent.horizontalCenter
                width: Math.max(170, heroLine.implicitWidth + 28)
                height: 40
                radius: 11
                color: "#F20C1420"
                border.color: page.hero.toAct || page.hero.won > 0 ? "#FFC861" : "#5B6885"
                border.width: page.hero.toAct || page.hero.won > 0 ? 3 : 1
                Column {
                    anchors.centerIn: parent
                    Row {
                        id: heroLine
                        anchors.horizontalCenter: parent.horizontalCenter
                        spacing: 6
                        Label { text: page.hero.name || "You"; font.pixelSize: 12; font.bold: true }
                        Label { text: page.hero.position || ""; font.pixelSize: 12; color: Theme.textMuted }
                        Label {
                            text: page.hero.allIn ? "ALL-IN" : (page.hero.stack !== undefined ? page.hero.stack : "")
                            font.pixelSize: 12
                            font.bold: true
                            color: "#FFD98A"
                        }
                    }
                    Label {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: page.hero.won > 0 ? "You win " + page.hero.won + (page.hero.handName ? " with " + page.hero.handName : "")
                              : page.hero.folded ? "Folded"
                              : page.hero.equity >= 0 && !page.hero.handName ? Math.round(page.hero.equity * 100) + "% to win"
                              : (page.st.heroHand || "")
                        font.pixelSize: 11
                        color: page.hero.won > 0 ? "#FFD45E" : "#BFE8D2"
                        onImplicitWidthChanged: heroPlate.width = Math.max(170, Math.min(arena.width - 20, implicitWidth + 24))
                    }
                }
            }
        }
    }

    // ---------- the coach, beside the table on wide screens ----------

    Rectangle {
        id: side
        visible: page.wide
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: visible ? 300 : 0
        color: "#C0141B28"
        Rectangle { width: 1; height: parent.height; color: "#30FFFFFF" }
        Flickable {
            id: sideBody
            anchors.fill: parent
            anchors.margins: 16
            contentHeight: sideNotes.implicitHeight
            clip: true
            ScrollIndicator.vertical: ScrollIndicator {}
            CoachNotes { id: sideNotes; width: sideBody.width }
        }
    }

    // ---------- your actions ----------

    Rectangle {
        id: dock
        anchors.left: page.compact ? undefined : parent.left
        anchors.right: side.visible ? side.left : parent.right
        anchors.bottom: parent.bottom
        width: page.compact ? 290 : undefined
        // One height whatever is showing, so the table never jumps.
        height: page.compact ? parent.height : page.flat ? 118 : 196
        color: "#E60B0F17"
        Rectangle { width: parent.width; height: 1; color: "#40C79A4B" }

        ColumnLayout {
            anchors.horizontalCenter: parent.horizontalCenter
            anchors.top: parent.top
            anchors.topMargin: 8
            width: Math.min(parent.width - 20, 760)
            height: parent.height - 14
            spacing: 6

            // The coach in one line; tap for the whole story.
            AbstractButton {
                id: coachLine
                Layout.fillWidth: true
                implicitHeight: 28
                focusPolicy: Qt.NoFocus
                onClicked: {
                    if (page.awaiting && page.coached && page.advice.show !== true)
                        game.showHint()
                    if (!page.wide)
                        sheet.open()
                }
                readonly property bool judged: page.coached && !page.awaiting && page.grade !== undefined
                contentItem: RowLayout {
                    spacing: 8
                    Label {
                        Layout.fillWidth: true
                        elide: Text.ElideRight
                        font.pixelSize: 13
                        font.bold: true
                        text: !page.coached ? "Hand log"
                              : page.awaiting ? (page.advice.show === true ? "Coach: " + (page.advice.recommendedLabel || "") : "Ask the coach")
                              : coachLine.judged ? page.grade.summary : "Coach"
                        color: coachLine.judged ? page.gradeTones[page.grade.level || 0] : "#FFD98A"
                    }
                    Label {
                        visible: page.awaiting
                        text: page.legal.toCall > 0 ? page.legal.toCall + " to call · pot " + page.legal.pot : "Pot " + page.legal.pot
                        color: Theme.textMuted
                        font.pixelSize: 12
                    }
                    Label { visible: !page.wide; text: "⌃"; color: Theme.textMuted }
                }
            }

            // Your turn
            GridLayout {
                Layout.fillWidth: true
                visible: page.awaiting
                columns: page.flat && !page.compact ? 2 : 1
                rowSpacing: 8
                columnSpacing: 14
                RowLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 10
                    spacing: 8
                    PokerActionButton {
                        text: "Fold"
                        fill: "#A32638"
                        enabled: !page.legal.canCheck
                        suggested: page.advice.show === true && page.advice.recommended === "fold"
                        onClicked: game.fold()
                    }
                    PokerActionButton {
                        text: page.legal.toCall > 0 ? "Call" : "Check"
                        caption: page.legal.toCall > 0 ? page.legal.toCall + (page.legal.toCall >= page.legal.stack ? " (all-in)" : "") : ""
                        fill: "#2B65B8"
                        suggested: page.advice.show === true && page.advice.recommended === "call"
                        onClicked: game.checkOrCall()
                    }
                    PokerActionButton {
                        visible: page.canRaise
                        text: page.raiseText()
                        caption: (page.legal.canBet || game.amount >= page.legal.maxTo ? "" : "to ") + game.amount
                        fill: "#23804D"
                        suggested: page.advice.show === true && page.advice.recommended === "raise"
                        onClicked: game.betOrRaise()
                    }
                }
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 10
                    visible: page.canRaise
                    spacing: 2
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6
                        Repeater {
                            model: page.st.presets || []
                            AbstractButton {
                                id: preset
                                required property var modelData
                                readonly property bool on: game.amount === modelData.value
                                Layout.fillWidth: true
                                Layout.preferredWidth: 10
                                implicitHeight: 34
                                focusPolicy: Qt.NoFocus
                                onClicked: game.amount = modelData.value
                                background: Rectangle {
                                    radius: 9
                                    color: preset.on ? "#554A2A" : "#222B3A"
                                    border.color: preset.on ? "#FFC861" : "#3B465A"
                                }
                                contentItem: Label {
                                    text: preset.modelData.label
                                    font.pixelSize: 12
                                    font.bold: true
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                }
                            }
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 0
                        ToolButton {
                            text: "−"
                            font.pixelSize: 20
                            implicitHeight: 36
                            focusPolicy: Qt.NoFocus
                            Accessible.name: "Bet less"
                            onClicked: game.amount = game.amount - (page.legal.step || 1)
                        }
                        Slider {
                            Layout.fillWidth: true
                            implicitHeight: 36
                            focusPolicy: Qt.NoFocus
                            Material.accent: "#FFC861"
                            from: page.legal.minTo || 0
                            to: Math.max(page.legal.minTo || 0, page.legal.maxTo || 1)
                            stepSize: 1
                            value: game.amount
                            onMoved: game.amount = Math.round(value)
                        }
                        ToolButton {
                            text: "+"
                            font.pixelSize: 20
                            implicitHeight: 36
                            focusPolicy: Qt.NoFocus
                            Accessible.name: "Bet more"
                            onClicked: game.amount = game.amount + (page.legal.step || 1)
                        }
                    }
                }
            }

            // Not your turn
            ColumnLayout {
                Layout.fillWidth: true
                visible: !page.awaiting
                spacing: 8
                Label {
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    visible: !page.st.handOver || page.over.active === true
                    color: Theme.textMuted
                    text: page.over.active ? (page.over.won ? "You won the tournament!"
                                                            : "Knocked out in place " + page.over.place + " of " + page.over.of + ".")
                          : page.st.heroBusted ? "You are out of chips."
                          : page.st.paused ? "Paused"
                          : page.st.handOver ? "" : page.st.thinkingName ? page.st.thinkingName + " is thinking…" : ""
                }
                AccentButton {
                    visible: page.st.heroBusted === true
                    text: "Buy in again (" + (page.st.startingStack || 0) + ")"
                    onClicked: game.rebuy()
                }
                AccentButton {
                    visible: page.st.handOver === true && !page.st.heroBusted && !page.over.active
                    text: "Next hand"
                    onClicked: game.deal()
                }
                AccentButton {
                    visible: page.over.active === true
                    text: "Play again"
                    onClicked: game.newGame()
                }
                AccentButton {
                    visible: page.st.heroFolded === true && !page.st.handOver && !page.st.paused
                    variant: "tonal"
                    fill: "#FFC861"
                    text: "Skip to the end of the hand"
                    onClicked: game.skipToEnd()
                }
                RowLayout {
                    Layout.fillWidth: true
                    visible: page.hero.inHand === true && !page.hero.folded && !page.hero.allIn && !page.st.handOver
                             && !page.st.paused && !page.over.active
                    spacing: 8
                    Repeater {
                        model: [["checkfold", "Check / fold"], ["check", "Check"]]
                        AbstractButton {
                            id: plan
                            required property var modelData
                            readonly property bool on: page.queued === modelData[0]
                            Layout.fillWidth: true
                            Layout.preferredWidth: 10
                            implicitHeight: 44
                            focusPolicy: Qt.NoFocus
                            Accessible.checkable: true
                            Accessible.checked: on
                            onClicked: page.queued = on ? "" : modelData[0]
                            background: Rectangle {
                                radius: 10
                                color: plan.on ? "#554A2A" : "#1B2331"
                                border.color: plan.on ? "#FFC861" : "#3B465A"
                            }
                            contentItem: Label {
                                text: (plan.on ? "☑  " : "☐  ") + plan.modelData[1]
                                font.pixelSize: 13
                                horizontalAlignment: Text.AlignHCenter
                                verticalAlignment: Text.AlignVCenter
                            }
                        }
                    }
                }
            }
            Item { Layout.fillHeight: true }
        }
    }

    BusyIndicator {
        anchors.centerIn: parent
        running: page.st.ready !== true
    }
}
