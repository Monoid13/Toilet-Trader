import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QuantPrep

// Position Tracker: fills flash past one at a time; keep the net position and the cash in your head, then
// mark the position to market.
Page {
    id: page
    title: "Position Tracker"
    background: PageBackground {}

    property bool newBest: false
    readonly property string statsKey: "position"
    readonly property bool inGame: game.running
    readonly property var paces: [3000, 2000, 1400]

    function handleBack() {
        if (game.running) {
            game.reset()
            return true
        }
        return false
    }

    function begin() {
        newBest = false
        game.start()
        page.forceActiveFocus()
    }

    // Skip on the keypad: hand in the round with both answers blank.
    function skipRound() {
        game.setEditing("position")
        game.pressKey("clear")
        game.setEditing("pnl")
        game.pressKey("clear")
        game.submit()
    }

    function sideColor(side) {
        return side > 0 ? Theme.accent : side < 0 ? Theme.danger : Theme.text
    }

    PositionGame {
        id: game
        onGameOver: page.newBest = StatsStore.record(page.statsKey, score, {
            positionRight: positionRight, pnlExact: pnlExact, pnlClose: pnlClose, pace: paceMs, rounds: review.length
        })
    }

    focus: true
    Keys.onPressed: (event) => {
        if (!game.running)
            return
        const key = event.key
        if (key === Qt.Key_Escape) {
            game.stop()
            event.accepted = true
            return
        }
        // Tab must never move the focus to the app bar mid-game.
        if (key === Qt.Key_Tab || key === Qt.Key_Backtab)
            event.accepted = true
        if (game.phase === "reveal") {
            if (key === Qt.Key_Return || key === Qt.Key_Enter || key === Qt.Key_Space) {
                if (!event.isAutoRepeat)
                    game.next()
                event.accepted = true
            }
            return
        }
        if (game.phase !== "answer")
            return
        const t = event.text
        if (key >= Qt.Key_0 && key <= Qt.Key_9)
            game.pressKey(String(key - Qt.Key_0))
        else if (t === "-" || t === "−")
            game.pressKey("-")
        else if (key === Qt.Key_Delete || (key === Qt.Key_Backspace && (event.modifiers & Qt.ControlModifier)))
            game.pressKey("clear")
        else if (key === Qt.Key_Backspace)
            game.pressKey("back")
        else if (key === Qt.Key_Tab || key === Qt.Key_Backtab || key === Qt.Key_Up || key === Qt.Key_Down)
            game.setEditing(key === Qt.Key_Up ? "position" : key === Qt.Key_Down ? "pnl"
                            : game.editing === "position" ? "pnl" : "position")
        else if (key === Qt.Key_Return || key === Qt.Key_Enter) {
            if (!event.isAutoRepeat)
                game.enter()
        } else
            return
        event.accepted = true
    }

    // A tappable answer box: its label, then what has been typed.
    component AnswerField: Rectangle {
        id: field
        property string label: ""
        property string text: ""
        property string prefix: ""
        property bool active: false
        signal tapped()

        Layout.fillWidth: true
        Layout.preferredWidth: 1
        implicitHeight: 60
        radius: 12
        color: Theme.surface
        border.color: active ? Theme.accent : Theme.border
        border.width: active ? 2 : 1

        Label {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.leftMargin: 10
            anchors.topMargin: 6
            text: field.label
            color: field.active ? Theme.accent : Theme.textMuted
            font.pixelSize: 10
            font.bold: true
            font.letterSpacing: 1
        }
        Row {
            anchors.right: parent.right
            anchors.rightMargin: 12
            anchors.verticalCenter: parent.verticalCenter
            anchors.verticalCenterOffset: 7
            spacing: 3
            Label {
                id: fieldText
                text: field.text === "" ? "—" : field.text.startsWith("−") && field.prefix !== ""
                                                ? "−" + field.prefix + field.text.slice(1) : field.prefix + field.text
                color: field.text === "" ? Theme.textMuted : Theme.text
                font.pixelSize: 24
                font.bold: true
            }
            TypingCaret {
                anchors.verticalCenter: parent.verticalCenter
                active: field.active
                fontSize: fieldText.font.pixelSize
            }
        }
        MouseArea {
            anchors.fill: parent
            onPressed: field.tapped()
        }
    }

    StackLayout {
        anchors.fill: parent
        currentIndex: game.running ? 1 : game.finished ? 2 : 0

        // ---- Set-up ----
        ActionScaffold {
            primaryText: "Start"
            onPrimaryClicked: page.begin()

            GameHeader {
                gameKey: "position"
                statsKey: page.statsKey
                format: v => v.toFixed(0) + " / 24"
                description: "Eight rounds of fills flash past, one at a time. Keep your net position and cash "
                             + "in your head, then mark to market: type the position and the P&L."
            }

            SectionCard {
                title: "Pace"
                ChoiceChips {
                    model: ["Slow (3 s)", "Normal (2 s)", "Fast (1.4 s)"]
                    currentIndex: Math.max(0, page.paces.indexOf(game.paceMs))
                    onActivated: (index) => game.paceMs = page.paces[index]
                }
            }

            SectionCard {
                title: "Trading lingo"
                Repeater {
                    model: [
                        ["You buy", "You lift the offer   ·   Your bid is hit   ·   You're given on"],
                        ["You sell", "You hit the bid   ·   Your offer is lifted   ·   You're taken on"]
                    ]
                    ColumnLayout {
                        required property var modelData
                        required property int index
                        Layout.fillWidth: true
                        spacing: 2
                        Label {
                            text: modelData[0]
                            color: index === 0 ? Theme.accent : Theme.danger
                            font.pixelSize: Theme.fontBody
                            font.bold: true
                        }
                        Label {
                            Layout.fillWidth: true
                            text: modelData[1]
                            color: Theme.textMuted
                            font.pixelSize: 13
                            wrapMode: Text.WordWrap
                        }
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: "Rounds 1–3 say buy or sell plainly (5 fills). Rounds 4–6 mix in hits and lifts (7 fills). "
                          + "Rounds 7–8 are all dealer lingo, up to 20 lots (9 fills)."
                    color: Theme.textMuted
                    font.pixelSize: 13
                    wrapMode: Text.WordWrap
                }
            }

            SectionCard {
                title: "Scoring"
                Repeater {
                    model: [
                        "Position exactly right: 1 point.",
                        "P&L at the mark: 2 points exact, 1 point within $2 or 5%. One lot moving one point is $1.",
                        "P&L = position × mark + cash, where buying costs cash and selling brings it in.",
                        "24 points in all. Only the current fill is on screen, so keep a running total."
                    ]
                    Label {
                        required property string modelData
                        Layout.fillWidth: true
                        text: "•  " + modelData
                        color: Theme.textMuted
                        font.pixelSize: 13
                        wrapMode: Text.WordWrap
                    }
                }
            }
        }

        // ---- Playing ----
        Item {
            id: play
            readonly property bool wide: width > height * 1.2
            readonly property bool compact: height < 500

            ColumnLayout {
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                anchors.topMargin: 4
                anchors.bottomMargin: Theme.gutter
                width: Math.min(parent.width - Theme.gutter * 2, play.wide && Theme.usesOnScreenKeypad ? 1000 : Theme.maxContentWidth)
                spacing: play.compact ? 6 : 10

                PlayHeader {
                    progressText: "Round " + Math.min(game.round + 1, game.rounds) + " / " + game.rounds
                    progress: game.rounds > 0 ? (game.round + (game.phase === "reveal" ? 1 : 0)) / game.rounds : 0
                    scoreLabel: "Points"
                    scoreText: game.score
                    scoreColor: Theme.orange
                    onEndClicked: game.stop()
                }

                // The tape: one fill at a time.
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: game.phase === "tape"
                    radius: Theme.radius
                    color: Theme.surface
                    border.color: Theme.border

                    ColumnLayout {
                        anchors.centerIn: parent
                        width: parent.width - 32
                        spacing: play.compact ? 8 : 14

                        Label {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignHCenter
                            text: game.fillIndex < 0 ? "Round " + (game.round + 1) + ": watch the tape"
                                                     : "Fill " + Math.min(game.fillIndex + 1, game.fillCount) + " of " + game.fillCount
                            color: Theme.textMuted
                            font.pixelSize: Theme.fontBody
                        }
                        // Plain buy / sell words in the first rounds only; later the lingo has to be read.
                        Rectangle {
                            Layout.alignment: Qt.AlignHCenter
                            visible: game.tier === 1
                            opacity: game.fillSide !== 0 ? 1 : 0
                            implicitWidth: sideLabel.implicitWidth + 20
                            implicitHeight: 26
                            radius: 13
                            color: Theme.tint(page.sideColor(game.fillSide), 0.15)
                            Label {
                                id: sideLabel
                                anchors.centerIn: parent
                                text: game.fillSide > 0 ? "BUY" : "SELL"
                                color: page.sideColor(game.fillSide)
                                font.pixelSize: Theme.fontLabel
                                font.bold: true
                                font.letterSpacing: Theme.labelSpacing
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            Layout.preferredHeight: Math.max(60, Math.min(120, play.height * 0.2))
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignVCenter
                            text: game.fillText
                            wrapMode: Text.WordWrap
                            color: game.tier === 1 ? page.sideColor(game.fillSide) : Theme.text
                            font.pixelSize: Math.max(22, Math.min(34, play.width * 0.07))
                            font.bold: true
                            fontSizeMode: Text.Fit
                            minimumPixelSize: 16
                        }
                        Row {
                            Layout.alignment: Qt.AlignHCenter
                            spacing: 6
                            Repeater {
                                model: game.fillCount
                                Rectangle {
                                    required property int index
                                    width: 10
                                    height: 10
                                    radius: 5
                                    color: index <= game.fillIndex ? Theme.orange : Theme.surfaceHigh
                                    border.color: Theme.border
                                }
                            }
                        }
                    }
                }

                // The answer: the mark, then the position and the P&L.
                GridLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: game.phase === "answer"
                    columns: play.wide && Theme.usesOnScreenKeypad ? 2 : 1
                    columnSpacing: 20
                    rowSpacing: play.compact ? 6 : 10

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        Layout.preferredWidth: 1
                        spacing: play.compact ? 6 : 10

                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            Layout.minimumHeight: markColumn.implicitHeight
                            ColumnLayout {
                                id: markColumn
                                anchors.centerIn: parent
                                width: parent.width
                                spacing: 4
                                Label {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    text: "MARK"
                                    color: Theme.textMuted
                                    font.pixelSize: Theme.fontLabel
                                    font.bold: true
                                    font.letterSpacing: Theme.labelSpacing
                                }
                                Label {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    text: game.mark
                                    color: Theme.orange
                                    font.pixelSize: play.compact ? 34 : 48
                                    font.bold: true
                                }
                                Label {
                                    Layout.fillWidth: true
                                    horizontalAlignment: Text.AlignHCenter
                                    text: "Your net position, and your P&L marked at " + game.mark + "?"
                                    color: Theme.textMuted
                                    font.pixelSize: 13
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10
                            AnswerField {
                                label: "POSITION (LOTS)"
                                text: game.positionInput
                                active: game.editing === "position"
                                onTapped: { game.setEditing("position"); page.forceActiveFocus() }
                            }
                            AnswerField {
                                label: "P&L ($)"
                                prefix: "$"
                                text: game.pnlInput
                                active: game.editing === "pnl"
                                onTapped: { game.setEditing("pnl"); page.forceActiveFocus() }
                            }
                        }

                        KeyHints {
                            keys: [["Tab", "switch box"], ["−", "sign"], ["Enter", "next / submit"], ["Del", "clear"], ["Esc", "end"]]
                        }
                    }

                    AnswerKeypad {
                        visible: Theme.usesOnScreenKeypad
                        Layout.fillWidth: true
                        Layout.fillHeight: play.wide
                        Layout.preferredWidth: 1
                        Layout.maximumWidth: play.wide ? play.width * 0.45 : 480
                        Layout.preferredHeight: play.wide ? -1 : Math.max(200, Math.min(300, play.height * 0.4))
                        Layout.alignment: Qt.AlignHCenter
                        rowSpacing: play.height < 420 ? 6 : 8
                        columnSpacing: rowSpacing
                        onKeyTapped: (key) => game.pressKey(key)
                        onSubmitted: game.enter()
                        onSkipped: page.skipRound()
                    }
                }

                // The reveal: the tape with running totals, the working, and the answers against the truth.
                Rectangle {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: game.phase === "reveal"
                    radius: Theme.radius
                    color: Theme.surface
                    border.color: game.last.points === 3 ? Theme.accent : game.last.points > 0 ? Theme.warning : Theme.danger
                    border.width: 2

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: 12
                        spacing: 8

                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: game.last.points === 3 ? "✓ Both right" : game.last.points > 0 ? "Partly right" : "✕ Not this time"
                                color: game.last.points === 3 ? Theme.accent : game.last.points > 0 ? Theme.warning : Theme.danger
                                font.pixelSize: 16
                                font.bold: true
                            }
                            Label {
                                text: "+" + (game.last.points || 0) + " / 3"
                                color: Theme.orange
                                font.pixelSize: 16
                                font.bold: true
                            }
                        }

                        GridLayout {
                            Layout.fillWidth: true
                            columns: 3
                            rowSpacing: 2
                            columnSpacing: 10
                            Label { text: ""; font.pixelSize: 12 }
                            Label { text: "Truth"; color: Theme.textMuted; font.pixelSize: 12 }
                            Label { text: "You"; color: Theme.textMuted; font.pixelSize: 12 }
                            Label { text: "Position"; font.pixelSize: Theme.fontBody }
                            Label { text: game.last.position || ""; color: Theme.accent; font.bold: true; font.pixelSize: Theme.fontBody }
                            Label {
                                Layout.fillWidth: true
                                text: (game.last.givenPosition || "—") + (game.last.positionRight ? "  ✓" : "  ✕")
                                color: game.last.positionRight ? Theme.accent : Theme.danger
                                font.bold: true
                                font.pixelSize: Theme.fontBody
                            }
                            Label { text: "P&L at " + (game.last.mark || ""); font.pixelSize: Theme.fontBody }
                            Label { text: game.last.pnl || ""; color: Theme.accent; font.bold: true; font.pixelSize: Theme.fontBody }
                            Label {
                                Layout.fillWidth: true
                                text: (game.last.givenPnl || "—") + (game.last.pnlPoints === 2 ? "  ✓" : game.last.pnlPoints === 1 ? "  ≈" : "  ✕")
                                color: game.last.pnlPoints === 2 ? Theme.accent : game.last.pnlPoints === 1 ? Theme.warning : Theme.danger
                                font.bold: true
                                font.pixelSize: Theme.fontBody
                            }
                        }

                        Flickable {
                            id: revealText
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            contentWidth: width
                            contentHeight: revealColumn.implicitHeight
                            clip: true
                            boundsBehavior: Flickable.StopAtBounds
                            ScrollIndicator.vertical: ScrollIndicator {}
                            ColumnLayout {
                                id: revealColumn
                                width: revealText.width
                                spacing: 3
                                RowLayout {
                                    Layout.fillWidth: true
                                    Label { Layout.fillWidth: true; text: "Fill"; color: Theme.textMuted; font.pixelSize: 11 }
                                    Label { Layout.preferredWidth: 44; horizontalAlignment: Text.AlignRight; text: "Pos"; color: Theme.textMuted; font.pixelSize: 11 }
                                    Label { Layout.preferredWidth: 76; horizontalAlignment: Text.AlignRight; text: "Cash"; color: Theme.textMuted; font.pixelSize: 11 }
                                }
                                Repeater {
                                    model: game.phase === "reveal" ? game.last.tape : []
                                    RowLayout {
                                        required property var modelData
                                        Layout.fillWidth: true
                                        Label {
                                            Layout.fillWidth: true
                                            text: modelData.text
                                            color: page.sideColor(modelData.side)
                                            font.pixelSize: 13
                                            elide: Text.ElideRight
                                        }
                                        Label { Layout.preferredWidth: 44; horizontalAlignment: Text.AlignRight; text: modelData.position; font.pixelSize: 13 }
                                        Label { Layout.preferredWidth: 76; horizontalAlignment: Text.AlignRight; text: modelData.cash; color: Theme.textMuted; font.pixelSize: 13 }
                                    }
                                }
                                Label {
                                    Layout.fillWidth: true
                                    Layout.topMargin: 4
                                    text: game.last.explanation || ""
                                    color: Theme.textMuted
                                    font.pixelSize: 13
                                    wrapMode: Text.WordWrap
                                }
                            }
                        }

                        AccentButton {
                            Layout.fillWidth: true
                            implicitHeight: 44
                            focusPolicy: Qt.NoFocus
                            text: game.round + 1 >= game.rounds ? "See results" : "Next round"
                            onClicked: game.next()
                        }
                    }
                }
            }
        }

        // ---- Results ----
        ActionScaffold {
            primaryText: "Play again"
            secondaryText: "Back to set-up"
            onPrimaryClicked: page.begin()
            onSecondaryClicked: game.reset()

            ResultHeader {
                label: "Points out of 24"
                value: game.score
                valueColor: Theme.orange
                highlight: page.newBest
                caption: StatsStore.revision >= 0 ? "Best " + StatsStore.best(page.statsKey).toFixed(0) : ""
            }

            RowLayout {
                spacing: 10
                StatTile { label: "Position ✓"; value: game.positionRight + " / " + game.review.length; valueColor: Theme.accent }
                StatTile { label: "P&L exact"; value: game.pnlExact; valueColor: Theme.accent }
                StatTile { label: "P&L close"; value: game.pnlClose; valueColor: Theme.warning }
            }

            SectionCard {
                title: "Review"
                visible: game.review.length > 0
                spacing: 14
                Repeater {
                    model: game.review
                    ColumnLayout {
                        id: roundItem
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 3
                        RowLayout {
                            Layout.fillWidth: true
                            Label {
                                Layout.fillWidth: true
                                text: "Round " + roundItem.modelData.round + "  ·  mark " + roundItem.modelData.mark
                                font.pixelSize: Theme.fontBody
                                font.bold: true
                            }
                            Label {
                                text: roundItem.modelData.points + " / 3"
                                color: roundItem.modelData.points === 3 ? Theme.accent : roundItem.modelData.points > 0 ? Theme.warning : Theme.danger
                                font.bold: true
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: "Position " + roundItem.modelData.position + " (you " + (roundItem.modelData.givenPosition || "—")
                                  + ")   ·   P&L " + roundItem.modelData.pnl + " (you " + (roundItem.modelData.givenPnl || "—") + ")"
                            color: Theme.text
                            font.pixelSize: 13
                            wrapMode: Text.WordWrap
                        }
                        // The tape again for the rounds that went wrong.
                        Repeater {
                            model: roundItem.modelData.points < 3 ? roundItem.modelData.tape : []
                            Label {
                                required property var modelData
                                Layout.fillWidth: true
                                text: "    " + modelData.text + "   →  " + modelData.position + ",  " + modelData.cash
                                color: Theme.textMuted
                                font.pixelSize: 12
                                elide: Text.ElideRight
                            }
                        }
                        Label {
                            Layout.fillWidth: true
                            text: roundItem.modelData.explanation
                            color: Theme.textMuted
                            font.pixelSize: 12
                            wrapMode: Text.WordWrap
                        }
                    }
                }
            }

            SectionCard {
                title: "Recent scores"
                LineChart {
                    Layout.fillWidth: true
                    series: StatsStore.revision >= 0 ? [{ values: StatsStore.recentScores(page.statsKey, 30), color: Theme.orange }] : []
                }
            }
        }
    }
}
