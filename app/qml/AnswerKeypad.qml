import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Keypad for typed answers: digits, minus, decimal point, skip, clear and OK.
GridLayout {
    id: pad
    // Puts / where C usually is, for answers that may be typed as a fraction (⌫ still clears).
    property bool fractions: false
    signal keyTapped(string key)
    signal submitted()
    signal skipped()

    columns: 4
    rowSpacing: 8
    columnSpacing: 8

    Repeater {
        // Phone layout, with the editing keys down the right.
        model: ["1", "2", "3", "back", "4", "5", "6", "-", "7", "8", "9", ".", "skip", "0", pad.fractions ? "/" : "clear", "ok"]
        KeypadButton {
            required property string modelData
            readonly property var labels: ({ back: "⌫", "-": "−", skip: "Skip", clear: "C", ok: "OK" })
            label: labels[modelData] !== undefined ? labels[modelData] : modelData
            emphasised: !/^[0-9]$/.test(modelData) && modelData !== "ok"
            primary: modelData === "ok"
            onTapped: {
                if (modelData === "ok")
                    pad.submitted()
                else if (modelData === "skip")
                    pad.skipped()
                else
                    pad.keyTapped(modelData)
            }
        }
    }
}
