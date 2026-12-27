/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kirigami as Kirigami

// An app in the dock of the overview; what it does is TaskIndicator.qml's of the style
Item {
    id: tile

    required property var app
    required property real iconSize
    // the largest size of the icon, 1 for no magnification
    required property real zoom
    property real magnification: 1
    // how far the icon steps aside for its neighbours
    property real push: 0
    property bool running: false
    property bool focused: false
    readonly property bool hovered: area.containsMouse
    readonly property alias icon: icon

    signal activated()

    // where nothing grows, the ring of the theme's menus
    Rectangle {
        anchors.fill: parent
        anchors.margins: 1
        radius: 14
        visible: tile.zoom <= 1.01 && tile.hovered
        color: Qt.alpha(Kirigami.Theme.focusColor, 0.12)
        border.width: 1.5
        border.color: Kirigami.Theme.focusColor
    }

    // drawn at its largest and scaled down, so that it isn't an enlarged small one
    Kirigami.Icon {
        id: icon
        source: tile.app.icon
        roundToIconSize: false
        width: tile.iconSize * tile.zoom
        height: width
        x: (tile.width - width) / 2 + tile.push
        y: (tile.height + tile.iconSize) / 2 - height
        transformOrigin: Item.Bottom
        scale: tile.magnification / tile.zoom
        opacity: area.pressed ? 0.7 : 1
        Behavior on opacity { NumberAnimation { duration: 50 * Kirigami.Units.longDuration / 200 } }
    }

    Rectangle {
        visible: width > 0.5
        width: length.value
        height: 4
        radius: 2
        x: (tile.width - width) / 2 + tile.push
        y: tile.height - height - 3
        color: tile.focused ? Kirigami.Theme.focusColor : Kirigami.Theme.textColor
        opacity: tile.focused ? 1 : 0.7
        Spring {
            id: length
            to: tile.focused ? 18 : tile.running ? 4 : 0
        }
    }

    // not a TapHandler, whose taps the background would get too
    MouseArea {
        id: area
        anchors.fill: parent
        hoverEnabled: true
        onClicked: tile.activated()
    }
    Accessible.role: Accessible.Button
    Accessible.name: tile.app.name
    Accessible.onPressAction: tile.activated()
}
