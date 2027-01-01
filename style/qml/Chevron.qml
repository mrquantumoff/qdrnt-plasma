/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Shapes
import org.kde.kirigami as Kirigami

// As in the style's menus: icon themes have a filled triangle for this, or an arrow
Shape {
    id: root

    property color color: Kirigami.Theme.textColor

    implicitWidth: 6
    implicitHeight: 10
    preferredRendererType: Shape.CurveRenderer
    transform: Scale {
        origin.x: root.width / 2
        xScale: Application.layoutDirection === Qt.RightToLeft ? -1 : 1
    }

    ShapePath {
        strokeColor: root.color
        strokeWidth: 1.5
        fillColor: "transparent"
        capStyle: ShapePath.RoundCap
        joinStyle: ShapePath.RoundJoin
        startX: 1
        startY: 1
        PathLine { x: 5; y: 5 }
        PathLine { x: 1; y: 9 }
    }
}
