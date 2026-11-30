// Color calculation adapted from JetBrains/intellij-community (Apache-2.0).
// Copyright 2000-2024 JetBrains s.r.o. and contributors.
import QtQuick

Canvas {
    id: root
    required property int row
    required property var elements
    required property var highlight
    required property color defaultColor
    required property bool dark
    readonly property alias hovered: hover.hovered
    readonly property var hit: hovered && elements ? elementAt(hover.point.position) : null
    readonly property int pointerSegment: hit && hit.targetRow === undefined ? hit.segment : -1

    onRowChanged: requestPaint()
    onElementsChanged: requestPaint()
    onHighlightChanged: requestPaint()
    onDefaultColorChanged: requestPaint()
    onDarkChanged: requestPaint()
    onHitChanged: requestPaint()

    HoverHandler {
        id: hover
        cursorShape: (root.hit && root.hit.targetRow !== undefined) || root.highlight[root.pointerSegment]
                     ? Qt.PointingHandCursor : Qt.ArrowCursor
    }

    // JetBrains DefaultColorGenerator. Keep Java's signed 32-bit arithmetic.
    function graphColor(id: int): color {
        if (id === 0) return defaultColor
        const r = Math.abs(((Math.imul(id, 200) + 30) | 0) % 100) + 70
        const g = Math.abs(((Math.imul(id, 130) + 50) | 0) % 100) + 70
        const b = Math.abs(((Math.imul(id, 90) + 100) | 0) % 100) + 70
        return Qt.hsva(Math.max(0, Qt.rgba(r / 255, g / 255, b / 255, 1).hsvHue), 0.6, dark ? 0.6 : 0.7, 1)
    }

    function position(endpoint): point {
        const center = height / 2
        return Qt.point(endpoint.x * height + center, (endpoint.y - row) * height + center)
    }

    function edgePoints(edge) {
        const start = position(edge.child)
        if (edge.targetRow === undefined) return [start, position(edge.parent)]
        const direction = edge.targetRow > row ? 1 : -1
        const tip = Qt.point(start.x, start.y + direction * (height / 2 - 3))
        const wing = height * 0.3
        const y = tip.y - direction * wing * Math.sqrt(0.7)
        return [start, tip, Qt.point(tip.x - wing * Math.sqrt(0.3), y), Qt.point(tip.x + wing * Math.sqrt(0.3), y)]
    }

    function elementAt(point) {
        const center = height / 2
        if (Math.hypot(point.x - (elements.lane * height + center), point.y - center) <= (elements.head ? 8 : 5))
            return elements

        let nearest = 4
        let hitElement = null
        for (const edge of elements.edges) {
            const points = edgePoints(edge)
            for (let i = 1; i < points.length; ++i) {
                const a = points[i === 1 ? 0 : 1], b = points[i]
                const dx = b.x - a.x, dy = b.y - a.y
                const t = Math.max(0, Math.min(1, ((point.x - a.x) * dx + (point.y - a.y) * dy) / (dx * dx + dy * dy)))
                const distance = Math.hypot(point.x - a.x - t * dx, point.y - a.y - t * dy)
                if (distance < nearest || (distance === nearest && edge.targetRow !== undefined)) {
                    nearest = distance
                    hitElement = edge
                }
            }
        }
        return hitElement
    }

    onPaint: {
        const ctx = getContext("2d")
        ctx.reset()
        if (!elements) return

        const unit = height
        const center = unit / 2
        const nodeHighlighted = highlight[elements.segment]
        ctx.lineCap = "round"
        ctx.lineJoin = "round"
        for (const edge of elements.edges) {
            const points = edgePoints(edge)
            ctx.setLineDash(edge.dotted ? [2, 2] : [])
            ctx.beginPath()
            for (let i = 1; i < points.length; ++i) {
                const start = points[i === 1 ? 0 : 1]
                ctx.moveTo(start.x, start.y)
                ctx.lineTo(points[i].x, points[i].y)
            }
            if (highlight[edge.segment] || (edge.targetRow !== undefined && hit?.targetRow === edge.targetRow && hit.segment === edge.segment)) {
                ctx.lineWidth = 3
                ctx.strokeStyle = "white"
                ctx.stroke()
            }
            ctx.lineWidth = 1
            ctx.strokeStyle = graphColor(edge.color)
            ctx.stroke()
        }

        ctx.setLineDash([])
        const x = elements.lane * unit + center
        ctx.fillStyle = graphColor(elements.color)
        ctx.lineWidth = 2
        if (elements.head) {
            ctx.beginPath()
            ctx.arc(x, center, 7, 0, Math.PI * 2)
            ctx.globalCompositeOperation = "destination-out"
            ctx.fill()
            ctx.globalCompositeOperation = "source-over"
            if (nodeHighlighted) {
                ctx.lineWidth = 4
                ctx.strokeStyle = "white"
                ctx.stroke()
                ctx.lineWidth = 2
            }
            ctx.strokeStyle = ctx.fillStyle
            ctx.stroke()
        }
        ctx.beginPath()
        ctx.arc(x, center, 4, 0, Math.PI * 2)
        if (nodeHighlighted && !elements.head) {
            ctx.strokeStyle = "white"
            ctx.stroke()
        }
        ctx.fill()
    }
}
