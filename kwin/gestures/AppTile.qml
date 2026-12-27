/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kirigami as Kirigami

// An app in the overview
Item {
    id: tile

    required property var app
    property real iconSize: Kirigami.Units.iconSizes.huge
    property bool running: false
    readonly property bool hovered: hover.hovered

    signal activated()

    Rectangle {
        anchors.fill: parent
        radius: Math.min(22, width / 4)
        color: Kirigami.Theme.textColor
        opacity: tap.pressed ? 0.18 : tile.hovered ? 0.1 : 0
        Behavior on opacity { NumberAnimation { duration: 120 * Kirigami.Units.longDuration / 200 } }
    }

    Kirigami.Icon {
        source: tile.app.icon
        width: tile.iconSize
        height: tile.iconSize
        anchors.centerIn: parent
    }

    Rectangle {
        visible: tile.running
        width: 5
        height: 5
        radius: 2.5
        color: Kirigami.Theme.textColor
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 1
    }

    HoverHandler { id: hover }
    // not a TapHandler, whose taps the background would get too
    MouseArea {
        id: tap
        anchors.fill: parent
        onClicked: tile.activated()
    }
    Accessible.role: Accessible.Button
    Accessible.name: tile.app.name
    Accessible.onPressAction: tile.activated()
}
