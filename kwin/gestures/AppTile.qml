/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3

// An app in the overview: its icon, and its name if there is room for it
Item {
    id: tile

    required property var app
    property real iconSize: Kirigami.Units.iconSizes.huge
    property bool named: true
    property bool selected: false
    property bool running: false
    readonly property bool hovered: hover.hovered

    signal activated()

    Rectangle {
        anchors.fill: parent
        radius: Math.min(22, width / 4)
        color: Kirigami.Theme.textColor
        opacity: tap.pressed ? 0.18 : tile.hovered || tile.selected ? 0.1 : 0
        Behavior on opacity { NumberAnimation { duration: 120 * Kirigami.Units.longDuration / 200 } }
    }

    Kirigami.Icon {
        id: icon
        source: tile.app.icon
        width: tile.iconSize
        height: tile.iconSize
        anchors.horizontalCenter: parent.horizontalCenter
        y: tile.named ? (parent.height - height - label.height - Kirigami.Units.smallSpacing) / 2 : (parent.height - height) / 2
    }

    PC3.Label {
        id: label
        visible: tile.named
        anchors.top: icon.bottom
        anchors.topMargin: Kirigami.Units.smallSpacing
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: Kirigami.Units.smallSpacing
        horizontalAlignment: Text.AlignHCenter
        elide: Text.ElideRight
        maximumLineCount: 1
        textFormat: Text.PlainText
        text: tile.app.name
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
