import QtQuick

// A page's backdrop: the theme background with a soft tonal glow at the top, which the app bar shares, and a
// faint terminal grid that fades out down the page.
Rectangle {
    id: backdrop
    color: Theme.background

    Rectangle {
        width: parent.width
        height: Math.min(Theme.glowHeight, parent.height * 0.5)
        gradient: Gradient {
            GradientStop { position: 0; color: Theme.backgroundTop }
            GradientStop { position: 1; color: Theme.background }
        }
    }

    // Depth: two large, very soft colour glows behind the grid.
    Canvas {
        anchors.fill: parent
        renderStrategy: Canvas.Cooperative
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            const glow = (cx, cy, r, c, a) => {
                const g = ctx.createRadialGradient(cx, cy, 0, cx, cy, r)
                g.addColorStop(0, Qt.rgba(c.r, c.g, c.b, a))
                g.addColorStop(1, Qt.rgba(c.r, c.g, c.b, 0))
                ctx.fillStyle = g
                ctx.fillRect(0, 0, width, height)
            }
            const r = Math.max(width, height) * 0.75
            glow(width * 0.95, height * 0.02, r, Theme.glowCool, 0.16)
            glow(width * 0.02, height * 0.85, r * 0.9, Theme.glowWarm, 0.12)
        }
    }

    Canvas {
        id: grid
        anchors.fill: parent
        // Drawn once per size; the grid never moves.
        renderStrategy: Canvas.Cooperative
        onWidthChanged: requestPaint()
        onHeightChanged: requestPaint()
        onPaint: {
            const ctx = getContext("2d")
            ctx.reset()
            const step = Theme.gridStep
            const fade = Math.max(1, Math.min(height, 720))
            const c = Theme.gridLine
            ctx.lineWidth = 1
            // Horizontal lines, each fainter than the one above.
            for (let y = step; y < fade; y += step) {
                ctx.strokeStyle = Qt.rgba(c.r, c.g, c.b, Theme.gridAlpha * (1 - y / fade))
                ctx.beginPath()
                ctx.moveTo(0, y + 0.5)
                ctx.lineTo(width, y + 0.5)
                ctx.stroke()
            }
            // Vertical lines, as a gradient that fades with the rows.
            const g = ctx.createLinearGradient(0, 0, 0, fade)
            g.addColorStop(0, Qt.rgba(c.r, c.g, c.b, Theme.gridAlpha))
            g.addColorStop(1, Qt.rgba(c.r, c.g, c.b, 0))
            ctx.strokeStyle = g
            const offset = Math.round((width % step) / 2)
            for (let x = offset; x < width; x += step) {
                ctx.beginPath()
                ctx.moveTo(x + 0.5, 0)
                ctx.lineTo(x + 0.5, fade)
                ctx.stroke()
            }
        }
    }
}
