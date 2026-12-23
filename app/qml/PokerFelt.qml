import QtQuick

// The poker table seen from above: a padded rail around green felt with a betting line. Painted once per size.
Canvas {
    id: felt
    property real rail: 16
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()

    onPaint: {
        const c = getContext("2d")
        c.reset()
        const w = width, h = height
        if (w < 40 || h < 40)
            return
        function pill(inset) {
            const x = inset, y = inset, pw = w - 2 * inset, ph = h - 2 * inset
            const r = Math.min(pw, ph) / 2
            c.beginPath()
            c.moveTo(x + r, y)
            c.arcTo(x + pw, y, x + pw, y + ph, r)
            c.arcTo(x + pw, y + ph, x, y + ph, r)
            c.arcTo(x, y + ph, x, y, r)
            c.arcTo(x, y, x + pw, y, r)
            c.closePath()
        }
        // Rail: dark leather with a soft highlight along the top edge.
        let g = c.createLinearGradient(0, 0, 0, h)
        g.addColorStop(0, "#5A3B28")
        g.addColorStop(0.5, "#38231A")
        g.addColorStop(1, "#1F130E")
        pill(1)
        c.fillStyle = g
        c.fill()
        c.lineWidth = 1.5
        c.strokeStyle = "#8A6242"
        pill(2)
        c.stroke()
        // Gold trim, then the felt, brightest under the lamp in the middle.
        pill(rail - 2)
        c.fillStyle = "#C79A4B"
        c.fill()
        g = c.createRadialGradient(w / 2, h * 0.45, 10, w / 2, h * 0.45, Math.max(w, h) * 0.6)
        g.addColorStop(0, "#23905F")
        g.addColorStop(0.55, "#146744")
        g.addColorStop(1, "#0A3D29")
        pill(rail)
        c.fillStyle = g
        c.fill()
        // The betting line.
        c.lineWidth = 1.5
        c.strokeStyle = "rgba(255,255,255,0.16)"
        pill(rail + Math.min(w, h) * 0.13)
        c.stroke()
    }
}
