/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kirigami as Kirigami

// All apps, on pages
Item {
    id: grid

    readonly property var apps: qdrntApps?.all ?? []
    readonly property int columns: Math.max(3, Math.min(8, Math.floor(width / 150)))
    readonly property int rows: Math.max(1, Math.min(4, Math.floor(pages.height / 150)))
    readonly property int perPage: columns * rows
    readonly property int pageCount: Math.ceil(apps.length / perPage)
    // the one the keys are at; none until a key is pressed
    property int selected: -1

    signal launched()

    function launch(app) {
        qdrntApps.launch(app.id);
        launched();
    }

    function select(index) {
        selected = Math.max(0, Math.min(apps.length - 1, index));
        pages.currentIndex = Math.floor(selected / perPage);
    }

    function turn(by) {
        pages.currentIndex = Math.max(0, Math.min(pageCount - 1, pages.currentIndex + by));
        selected = -1;
    }

    // left and right go on to the next page, in the same row
    function step(by) {
        const page = Math.floor(selected / perPage);
        const column = selected % perPage % columns;
        if (column + by >= 0 && column + by < columns) {
            select(selected + by);
        } else if (page + by >= 0 && page + by < pageCount) {
            select(selected + by * (perPage - columns + 1));
        }
    }

    Keys.onPressed: event => {
        const enter = event.key === Qt.Key_Return || event.key === Qt.Key_Enter;
        const arrow = [Qt.Key_Left, Qt.Key_Right, Qt.Key_Up, Qt.Key_Down].includes(event.key);
        event.accepted = true;
        if (event.key === Qt.Key_PageDown) {
            turn(1);
        } else if (event.key === Qt.Key_PageUp) {
            turn(-1);
        } else if (arrow && selected < 0) {
            select(pages.currentIndex * perPage);
        } else if (event.key === Qt.Key_Left) {
            step(-1);
        } else if (event.key === Qt.Key_Right) {
            step(1);
        } else if (event.key === Qt.Key_Up && selected % perPage >= columns) {
            select(selected - columns);
        } else if (event.key === Qt.Key_Down && selected % perPage < perPage - columns) {
            select(selected + columns);
        } else if (enter && selected >= 0) {
            launch(apps[selected]);
        } else {
            event.accepted = arrow || enter;
        }
    }

    WheelHandler {
        property real turned: 0
        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
        orientation: Qt.Vertical
        onWheel: event => {
            turned += event.angleDelta.y || event.angleDelta.x;
            if (Math.abs(turned) >= 120) {
                grid.turn(turned < 0 ? 1 : -1);
                turned = 0;
            }
        }
    }

    ListView {
        id: pages
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: dots.top
        orientation: ListView.Horizontal
        snapMode: ListView.SnapOneItem
        highlightRangeMode: ListView.StrictlyEnforceRange
        highlightMoveDuration: Kirigami.Units.longDuration * 1.5
        boundsBehavior: Flickable.StopAtBounds
        clip: true
        model: grid.pageCount

        delegate: Item {
            id: page
            required property int index
            width: pages.width
            height: pages.height

            Repeater {
                model: grid.apps.slice(page.index * grid.perPage, (page.index + 1) * grid.perPage)

                AppTile {
                    required property var modelData
                    required property int index
                    readonly property real cellWidth: page.width / grid.columns
                    readonly property real cellHeight: page.height / grid.rows
                    app: modelData
                    width: Math.min(cellWidth, 150) - Kirigami.Units.largeSpacing
                    height: Math.min(cellHeight, 150) - Kirigami.Units.largeSpacing
                    iconSize: Math.min(80, height - Kirigami.Units.gridUnit * 2.5)
                    x: (index % grid.columns + 0.5) * cellWidth - width / 2
                    y: (Math.floor(index / grid.columns) + 0.5) * cellHeight - height / 2
                    selected: grid.selected === page.index * grid.perPage + index
                    onActivated: grid.launch(app)
                }
            }
        }
    }

    Row {
        id: dots
        anchors.bottom: parent.bottom
        anchors.horizontalCenter: parent.horizontalCenter
        height: Kirigami.Units.gridUnit * 1.5
        visible: grid.pageCount > 1

        Repeater {
            model: grid.pageCount

            Item {
                required property int index
                width: Kirigami.Units.gridUnit
                height: dots.height
                Rectangle {
                    anchors.centerIn: parent
                    width: 8
                    height: 8
                    radius: 4
                    color: Kirigami.Theme.textColor
                    opacity: pages.currentIndex === parent.index ? 1 : 0.35
                }
                MouseArea {
                    anchors.fill: parent
                    onClicked: grid.turn(parent.index - pages.currentIndex)
                }
            }
        }
    }
}
