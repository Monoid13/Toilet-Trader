import QtQuick

// Corner brackets, like a heads-up display: short lines hugging two opposite corners of the parent.
Item {
    id: corners
    property color color: Theme.tint(Theme.neon, 0.55)
    property int arm: 12
    property int thickness: 2
    // How far inside the parent's edge the brackets sit (clears rounded corners).
    property int inset: 4
    anchors.fill: parent

    // Top left.
    Rectangle { x: corners.inset; y: corners.inset; width: corners.arm; height: corners.thickness; color: corners.color }
    Rectangle { x: corners.inset; y: corners.inset; width: corners.thickness; height: corners.arm; color: corners.color }
    // Bottom right.
    Rectangle {
        x: corners.width - corners.inset - corners.arm; y: corners.height - corners.inset - corners.thickness
        width: corners.arm; height: corners.thickness; color: corners.color
    }
    Rectangle {
        x: corners.width - corners.inset - corners.thickness; y: corners.height - corners.inset - corners.arm
        width: corners.thickness; height: corners.arm; color: corners.color
    }
}
