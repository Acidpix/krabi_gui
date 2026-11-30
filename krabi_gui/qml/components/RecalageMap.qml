import QtQuick

// Table seen from above (same view as the Carte page), showing where to put the robot before
// the recalage. Field: X+ to the left, Y+ to the bottom.
Item {
    id: root

    readonly property real fieldW: 3.0
    readonly property real fieldH: 2.0
    readonly property real markerRadius: 0.13  // m

    // Crates at the start of the match (same as the Carte page)
    readonly property var groupDefs: [
        { x:  1.325, y: -0.20, o: "H" }, { x:  1.325, y: 0.60, o: "H" },
        { x:  0.40,  y: 0.825, o: "V" }, { x:  0.35,  y: 0.2,  o: "V" },
        { x: -1.325, y: -0.20, o: "H" }, { x: -1.325, y: 0.60, o: "H" },
        { x: -0.40,  y: 0.825, o: "V" }, { x: -0.35,  y: 0.2,  o: "V" }
    ]

    function geometry() {
        var scale = Math.min(width / fieldW, height / fieldH)
        return { scale: scale, ox: (width - fieldW * scale) / 2, oy: (height - fieldH * scale) / 2 }
    }
    function toScreen(g, x, y) {
        return { x: g.ox + (fieldW / 2 - x) * g.scale, y: g.oy + (fieldH / 2 + y) * g.scale }
    }

    // ── Table and crates ───────────────────────────────────────────────────
    Canvas {
        id: tableCanvas
        anchors.fill: parent
        readonly property url tableUrl: Qt.resolvedUrl("../../res/table.png")

        Component.onCompleted: loadImage(tableUrl)
        onImageLoaded:   requestPaint()
        onWidthChanged:  requestPaint()
        onHeightChanged: requestPaint()

        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)
            var g = root.geometry()
            var fw = root.fieldW * g.scale, fh = root.fieldH * g.scale

            if (isImageLoaded(tableUrl)) {
                ctx.drawImage(tableUrl, g.ox, g.oy, fw, fh)
            } else {
                ctx.fillStyle = "#1a3a2a"
                ctx.fillRect(g.ox, g.oy, fw, fh)
            }
            ctx.strokeStyle = "rgba(255,255,255,0.5)"
            ctx.lineWidth = 2
            ctx.strokeRect(g.ox, g.oy, fw, fh)

            for (var gi = 0; gi < root.groupDefs.length; gi++) {
                var d = root.groupDefs[gi]
                var hw = d.o === "H" ? 0.075 : 0.10, hh = d.o === "H" ? 0.10 : 0.075
                var p = root.toScreen(g, d.x + hw, d.y - hh)
                ctx.fillStyle = "rgba(15,17,23,0.55)"
                ctx.strokeStyle = "rgba(255,255,255,0.7)"
                ctx.lineWidth = 1
                ctx.fillRect(p.x, p.y, 2 * hw * g.scale, 2 * hh * g.scale)
                ctx.strokeRect(p.x, p.y, 2 * hw * g.scale, 2 * hh * g.scale)
            }
        }
    }

    // ── Recalage pose and robot ────────────────────────────────────────────────────
    Canvas {
        id: poseCanvas
        anchors.fill: parent
        onWidthChanged:  requestPaint()
        onHeightChanged: requestPaint()

        Connections {
            target: preMatch
            function onPoseChanged() { poseCanvas.requestPaint() }
            function onBannerChanged() { poseCanvas.requestPaint() }  // restart hides the pose
        }
        Connections {
            target: robotStatus
            function onPoseChanged() { poseCanvas.requestPaint() }
        }

        // Front of the robot at -x, as on the Carte page
        function arrow(ctx, r, theta) {
            ctx.save()
            ctx.rotate(-theta)
            ctx.beginPath()
            ctx.moveTo(-r * 1.45, 0)
            ctx.lineTo(-r * 0.95, -r * 0.4)
            ctx.lineTo(-r * 0.95,  r * 0.4)
            ctx.closePath()
            ctx.fill()
            ctx.restore()
        }

        onPaint: {
            var ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)
            var g = root.geometry()
            var r = root.markerRadius * g.scale

            if (preMatch.hasPose) {
                var p = root.toScreen(g, preMatch.poseX, preMatch.poseY)
                var label = "Poser le robot ici"

                ctx.save()
                ctx.translate(p.x, p.y)
                ctx.fillStyle   = "rgba(34,197,94,0.35)"
                ctx.strokeStyle = "#22c55e"
                ctx.lineWidth   = 3
                ctx.beginPath()
                ctx.arc(0, 0, r, 0, Math.PI * 2)
                ctx.fill()
                ctx.stroke()
                ctx.fillStyle = "#22c55e"
                arrow(ctx, r, preMatch.poseTheta)

                ctx.font         = "bold 12px sans-serif"
                ctx.textAlign    = "center"
                ctx.textBaseline = "middle"
                var tw = ctx.measureText(label).width + 10
                var ty = preMatch.poseY > 0 ? -r - 16 : r + 16  // towards the centre
                // Never cut by the side of the table
                var tx = Math.max(tw / 2 - p.x, Math.min(0, width - tw / 2 - p.x))
                ctx.fillStyle = "rgba(15,17,23,0.85)"
                ctx.fillRect(tx - tw / 2, ty - 9, tw, 18)
                ctx.fillStyle = "#86efac"
                ctx.fillText(label, tx, ty)
                ctx.restore()
            }

            // Where the robot thinks it is
            var rp = root.toScreen(g, robotStatus.robotX, robotStatus.robotY)
            ctx.save()
            ctx.translate(rp.x, rp.y)
            ctx.fillStyle = match.teamColor === "blue" ? "#3b82f6" : "#f59e0b"
            ctx.strokeStyle = "#ffffff"
            ctx.lineWidth = 1.5
            ctx.beginPath()
            ctx.arc(0, 0, r * 0.55, 0, Math.PI * 2)
            ctx.fill()
            ctx.stroke()
            arrow(ctx, r * 0.55, robotStatus.robotAngle)
            ctx.restore()
        }
    }
}
