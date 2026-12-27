/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Effects
import org.kde.kirigami as Kirigami

// What an item lies on while it travels above the others: opaque, a pixel larger than its cell
Item {
    id: root

    // Kirigami finds no colours for an item that is not visible
    property Item coloursOf: root

    RectangularShadow {
        anchors.fill: surface
        radius: surface.radius
        offset: Qt.vector2d(0, 2)
        blur: 8
        color: Qt.rgba(10 / 255, 16 / 255, 28 / 255, 0.14)
    }
    Rectangle {
        id: surface

        anchors.fill: parent
        anchors.margins: -1
        // around the 12 px of a cell's highlight
        radius: Math.min(13, height / 2)
        color: Qt.alpha(root.coloursOf.Kirigami.Theme.backgroundColor, 1)
        border.width: 1
        border.color: Qt.alpha(root.coloursOf.Kirigami.Theme.textColor, 0.2)
    }
}
