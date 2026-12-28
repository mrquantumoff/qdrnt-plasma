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
    // whether it can be taken to a desktop
    property bool movable: true
    property bool running: false
    property bool focused: false
    readonly property bool hovered: area.containsMouse
    readonly property alias icon: icon

    // where the icon goes when it is taken along
    required property Item stage
    readonly property bool dragged: area.drag.active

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
        opacity: tile.dragged || ghost.back.running ? 0.25 : area.pressed ? 0.7 : 1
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
        // a drag ends with a click too if it comes back here
        property bool moved: false
        drag.target: tile.movable ? ghost : null
        drag.threshold: 8
        drag.smoothed: false
        drag.onActiveChanged: if (drag.active) moved = true
        onPressed: mouse => {
            moved = false;
            ghost.lift(mouse.x, mouse.y);
        }
        onReleased: if (drag.active) ghost.release()
        onCanceled: if (moved) ghost.goBack()
        onClicked: if (!moved) tile.activated()
    }

    // the icon on its way to a desktop
    Item {
        id: ghost
        readonly property var app: tile.app
        property point origin
        parent: tile.stage
        z: 1000
        width: tile.iconSize * tile.zoom
        height: width
        visible: area.drag.active || back.running || gone.running

        function lift(x, y) {
            back.stop();
            gone.stop();
            opacity = 1;
            const grown = tile.iconSize * tile.magnification;
            const middle = icon.mapToItem(parent, icon.width / 2, icon.height - icon.height / 2);
            origin = Qt.point(middle.x - width / 2, middle.y - height / 2);
            ghost.x = origin.x;
            ghost.y = origin.y;
            const pointer = tile.mapToItem(ghost, x, y);
            Drag.hotSpot = pointer;
            scale = grown / width;
        }
        function release() {
            if (Drag.drop() === Qt.IgnoreAction) {
                goBack();
            } else {
                gone.start();
            }
        }
        function goBack() {
            back.start();
        }

        Drag.active: area.drag.active
        Drag.keys: ["qdrnt-app"]
        Drag.source: ghost

        readonly property alias back: back
        ParallelAnimation {
            id: back
            NumberAnimation { target: ghost; property: "x"; to: ghost.origin.x; duration: 240 * Kirigami.Units.longDuration / 200; easing.type: Easing.OutCubic }
            NumberAnimation { target: ghost; property: "y"; to: ghost.origin.y; duration: 240 * Kirigami.Units.longDuration / 200; easing.type: Easing.OutCubic }
        }
        ParallelAnimation {
            id: gone
            NumberAnimation { target: ghost; property: "scale"; to: 0.4; duration: 160 * Kirigami.Units.longDuration / 200; easing.type: Easing.OutCubic }
            NumberAnimation { target: ghost; property: "opacity"; to: 0; duration: 160 * Kirigami.Units.longDuration / 200 }
        }

        Kirigami.Icon {
            anchors.fill: parent
            source: tile.app.icon
            roundToIconSize: false
        }
    }
    Accessible.role: Accessible.Button
    Accessible.name: tile.app.name
    Accessible.onPressAction: tile.activated()
}
