import QtQuick

// A trophy drawn with lines, so it needs no image file.
Rectangle {
    width: 120
    height: 120
    radius: 60
    color: Theme.cellRelated

    Canvas {
        anchors.fill: parent

        onPaint: {
            const ctx = getContext("2d")

            ctx.strokeStyle = Theme.accent
            ctx.fillStyle = Theme.accent
            ctx.lineWidth = 5
            ctx.lineCap = "round"
            ctx.lineJoin = "round"

            // Handles
            ctx.beginPath()
            ctx.arc(43, 48, 10, Math.PI * 0.5, Math.PI * 1.5)
            ctx.moveTo(77, 38)
            ctx.arc(77, 48, 10, Math.PI * 1.5, Math.PI * 0.5)
            ctx.stroke()

            // Cup
            ctx.beginPath()
            ctx.moveTo(43, 32)
            ctx.lineTo(77, 32)
            ctx.lineTo(77, 50)
            ctx.arc(60, 50, 17, 0, Math.PI)
            ctx.closePath()
            ctx.fill()
            ctx.stroke()

            // Stem and base
            ctx.beginPath()
            ctx.moveTo(60, 67)
            ctx.lineTo(60, 84)
            ctx.moveTo(45, 87)
            ctx.lineTo(75, 87)
            ctx.stroke()
        }
    }
}