/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kirigami as Kirigami

// One for all windows: it goes from the last one to the next
Rectangle {
    id: ring

    required property var place
    required property int corner
    property bool moves: true
    readonly property int offset: 5

    Spring { id: left; moves: ring.moves; to: ring.place.x }
    Spring { id: top; moves: ring.moves; to: ring.place.y }
    Spring { id: across; moves: ring.moves; to: ring.place.width }
    Spring { id: down; moves: ring.moves; to: ring.place.height }

    x: left.value - offset
    y: top.value - offset
    width: across.value + 2 * offset
    height: down.value + 2 * offset
    radius: corner + offset
    color: "transparent"
    border.width: 2
    border.color: Kirigami.Theme.focusColor
}
