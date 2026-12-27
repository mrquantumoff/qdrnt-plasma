/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import Qt5Compat.GraphicalEffects
import org.kde.kirigami as Kirigami
import org.kde.kwin as KWinComponents

// The desktops in the bar of the overview, small, and a button for one more. A window
// can be dropped on each.
Item {
    id: switcher

    required property Item overview
    required property var desktops // the VirtualDesktopModel
    required property var windows // the WindowModel
    // of the desktop that is shown, with the way the fingers are to the next one
    required property real position
    property real maximumWidth: Infinity
    // a window is on its way
    property bool dragging: false

    readonly property int count: tiles.count
    readonly property bool full: count >= desktops.maximum
    readonly property real spacing: 8
    readonly property real radius: 12
    readonly property real aspect: overview.width / Math.max(1, overview.height)
    readonly property real tileHeight: Math.min(height, ((maximumWidth - add.width) / Math.max(1, count) - spacing) / aspect)
    readonly property real tileWidth: Math.round(tileHeight * aspect)
    readonly property real unit: Kirigami.Units.longDuration / 200

    // desktops from now on are new ones, which grow out of the plus
    property bool ready: false
    Component.onCompleted: ready = true

    // the row makes room, and closes the gap of a desktop that is gone
    readonly property Spring extent: Spring { to: switcher.implicitWidth }
    width: extent.value

    signal chosen(var desktop)
    // an app from the dock is dropped
    signal appDropped(var app, var desktop)

    function create(): var {
        add.turns++;
        return desktops.create(count);
    }

    implicitHeight: 56
    implicitWidth: count * (tileWidth + spacing) + (full ? -spacing : add.width)

    Repeater {
        id: tiles
        model: switcher.desktops

        Item {
            id: tile
            required property KWinComponents.VirtualDesktop desktop
            required property int index
            readonly property bool under: hover.hovered || drop.containsDrag

            property bool isNew: false
            Component.onCompleted: isNew = switcher.ready
            readonly property Spring slot: Spring { to: tile.index }
            readonly property Spring growth: Spring {
                from: switcher.ready ? 0 : 1
                to: 1
            }

            x: slot.value * (switcher.tileWidth + switcher.spacing)
            y: (switcher.height - height) / 2
            scale: 0.4 + 0.6 * growth.value
            opacity: Math.min(1, 2 * growth.value)
            transformOrigin: Item.Left
            z: hover.hovered ? 1 : 0
            width: switcher.tileWidth
            height: switcher.tileHeight

            Item {
                id: picture
                anchors.fill: parent
                layer.enabled: true
                layer.smooth: true
                layer.effect: OpacityMask {
                    maskSource: Rectangle {
                        width: picture.width
                        height: picture.height
                        radius: switcher.radius
                    }
                }

                KWinComponents.DesktopBackground {
                    anchors.fill: parent
                    activity: KWinComponents.Workspace.currentActivity
                    desktop: tile.desktop
                    outputName: switcher.overview.targetScreen.name
                }

                Repeater {
                    model: KWinComponents.WindowFilterModel {
                        activity: KWinComponents.Workspace.currentActivity
                        desktop: tile.desktop
                        screenName: switcher.overview.targetScreen.name
                        windowModel: switcher.windows
                        minimizedWindows: false
                        windowType: ~KWinComponents.WindowFilterModel.Dock &
                                    ~KWinComponents.WindowFilterModel.Desktop &
                                    ~KWinComponents.WindowFilterModel.Notification &
                                    ~KWinComponents.WindowFilterModel.CriticalNotification
                    }

                    KWinComponents.WindowThumbnail {
                        required property KWinComponents.Window window
                        readonly property real ratio: tile.width / switcher.overview.targetScreen.geometry.width
                        visible: !window.hidden
                        wId: window.internalId
                        x: (window.x - switcher.overview.targetScreen.geometry.x) * ratio
                        y: (window.y - switcher.overview.targetScreen.geometry.y) * ratio
                        z: window.stackingOrder
                        width: window.width * ratio
                        height: window.height * ratio
                    }
                }
            }

            Rectangle {
                anchors.fill: parent
                radius: switcher.radius
                color: Qt.alpha(Kirigami.Theme.focusColor, drop.containsDrag ? 0.35 : hover.hovered ? 0.12 : 0)
                border.width: 1
                border.color: switcher.overview.rim
                Behavior on color { ColorAnimation { duration: 120 * switcher.unit } }
            }

            // a new one is as green as the plus at first, and a ring goes out from it
            Rectangle {
                id: fresh
                anchors.fill: parent
                radius: switcher.radius
                color: "#059669"
                opacity: 0
                visible: opacity > 0
            }
            Rectangle {
                id: ripple
                property real reach: 0
                anchors.fill: parent
                anchors.margins: -reach
                radius: switcher.radius + reach
                color: "transparent"
                border.width: 2
                border.color: "#10b981"
                opacity: 0
                visible: opacity > 0
            }
            ParallelAnimation {
                id: arriving
                running: tile.isNew
                NumberAnimation { target: fresh; property: "opacity"; from: 1; to: 0; duration: 320 * switcher.unit; easing.type: Easing.InOutQuad }
                SequentialAnimation {
                    PauseAnimation { duration: 90 * switcher.unit }
                    ParallelAnimation {
                        NumberAnimation { target: ripple; property: "reach"; from: 0; to: 12; duration: 420 * switcher.unit; easing.type: Easing.OutCubic }
                        NumberAnimation { target: ripple; property: "opacity"; from: 0.9; to: 0; duration: 420 * switcher.unit }
                    }
                }
            }

            HoverHandler { id: hover }
            MouseArea {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton | Qt.MiddleButton
                onClicked: mouse => {
                    // the second click of a double one on the plus, which was here
                    if (arriving.running) {
                        return;
                    }
                    if (mouse.button === Qt.LeftButton) {
                        switcher.chosen(tile.desktop);
                    } else if (switcher.count > 1) {
                        switcher.desktops.remove(tile.index);
                    }
                }
            }
            Accessible.role: Accessible.Button
            Accessible.name: desktop.name
            Accessible.onPressAction: switcher.chosen(desktop)

            DropArea {
                id: drop
                anchors.fill: parent
                keys: ["kwin-window", "qdrnt-app"]
                onDropped: drop => {
                    if (drop.keys.includes("qdrnt-app")) {
                        drop.accepted = true;
                        switcher.appDropped(drop.source.app, tile.desktop);
                        return;
                    }
                    const window = drop.source;
                    if (window.desktops.length === 0 || window.desktops.indexOf(tile.desktop) !== -1) {
                        drop.action = Qt.IgnoreAction;
                    } else {
                        drop.accepted = true;
                        window.desktops = [tile.desktop];
                    }
                }
            }

            // takes the desktop away
            Rectangle {
                visible: hover.hovered && !switcher.dragging && switcher.count > 1
                width: 20
                height: 20
                radius: 10
                x: parent.width - width * 0.7
                y: -height * 0.3
                color: closeArea.containsMouse ? "#dc2626" : Kirigami.Theme.backgroundColor
                border.width: 1
                border.color: switcher.overview.rim
                Kirigami.Icon {
                    anchors.centerIn: parent
                    width: 12
                    height: 12
                    source: "window-close-symbolic"
                    isMask: true
                    color: closeArea.containsMouse ? "white" : Kirigami.Theme.textColor
                }
                MouseArea {
                    id: closeArea
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: switcher.desktops.remove(tile.index)
                }
                Accessible.role: Accessible.Button
                Accessible.name: i18ndc("kwin", "@info:tooltip", "Delete Virtual Desktop")
            }

            NameTag {
                overview: switcher.overview
                shown: hover.hovered && !switcher.dragging && !closeArea.containsMouse
                text: tile.desktop.name
                anchors.horizontalCenter: parent.horizontalCenter
                y: parent.height + 16
            }
        }
    }

    // one ring for all, which goes with the fingers
    Rectangle {
        visible: switcher.count > 1
        x: switcher.position * (switcher.tileWidth + switcher.spacing) - 3
        y: (switcher.height - height) / 2
        width: switcher.tileWidth + 6
        height: switcher.tileHeight + 6
        radius: switcher.radius + 3
        color: "transparent"
        border.width: 2
        border.color: Kirigami.Theme.focusColor
    }

    Rectangle {
        id: add
        readonly property bool under: addArea.containsMouse || addDrop.containsDrag
        property int turns: 0
        readonly property Spring turn: Spring { to: 90 * add.turns }
        readonly property Spring press: Spring { to: addArea.pressed ? 0.86 : 1 }
        z: 2 // new desktops come out from under it
        scale: press.value
        visible: !switcher.full
        anchors.right: parent.right
        width: 44
        height: parent.height
        radius: switcher.radius
        color: under ? "#059669" : Qt.alpha(Kirigami.Theme.textColor, 0.08)
        Behavior on color { ColorAnimation { duration: 120 * switcher.unit } }
        border.width: 1
        border.color: switcher.overview.rim

        Kirigami.Icon {
            anchors.centerIn: parent
            width: 16
            height: 16
            source: "list-add-symbolic"
            rotation: add.turn.value
            isMask: true
            color: add.under ? "white" : Kirigami.Theme.textColor
        }
        MouseArea {
            id: addArea
            anchors.fill: parent
            hoverEnabled: true
            onClicked: switcher.create()
        }
        DropArea {
            id: addDrop
            anchors.fill: parent
            keys: ["kwin-window", "qdrnt-app"]
            onDropped: drop => {
                drop.accepted = true;
                const desktop = switcher.create();
                if (drop.keys.includes("qdrnt-app")) {
                    switcher.appDropped(drop.source.app, desktop);
                } else {
                    drop.source.desktops = [desktop];
                }
            }
        }
        Accessible.role: Accessible.Button
        Accessible.name: i18ndc("kwin", "@action:button", "Add Virtual Desktop")
        Accessible.onPressAction: switcher.create()
    }
}
