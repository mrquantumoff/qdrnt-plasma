/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3

// Shows only the current page, which slides in. The ListView of a normal SwipeView picks another page by itself when
// it is laid out from right to left.
PC3.SwipeView {
    id: root

    interactive: false

    contentItem: Item {
        // SwipeView puts the pages side by side
        transform: Translate { x: root.slide - (root.currentItem?.x ?? 0) }

        Repeater {
            model: root.contentModel
        }
    }

    property real slide: 0
    property int last: 0
    onCurrentIndexChanged: {
        if (currentIndex !== last && width > 0) {
            animation.from = (currentIndex > last) !== (Application.layoutDirection === Qt.RightToLeft) ? width : -width
            animation.restart()
        }
        last = currentIndex
    }

    NumberAnimation {
        id: animation
        target: root
        property: "slide"
        to: 0
        duration: Kirigami.Units.longDuration
        easing.type: Easing.InOutQuad
    }
}
