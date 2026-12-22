/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg

// What a cell of the task manager does under qdrnt Glass: a dot under a running
// app, which stretches into a pill when the app has focus, and an icon that grows
// as the pointer comes near, with its neighbours.
Item {
    id: root

    // the cell's frame: basePrefix is its state, empty for a launcher
    required property Item frame
    // the Dock of the whole task manager
    required property QtObject dock

    readonly property Item cell: frame.parent
    readonly property bool vertical: cell.tasksRoot.vertical
    readonly property string status: frame.basePrefix
    readonly property bool atTop: String(frame.prefix).includes("north-")

    // only qdrnt Glass has this frame without line and tile. Under another Plasma
    // style the task manager keeps that style's own look
    readonly property bool ours: bare.fromCurrentImageSet

    anchors.fill: parent
    Component.onCompleted: ready = true

    KSvg.FrameSvgItem {
        id: bare
        visible: false
        imagePath: "widgets/qdrnt-tasks"
        prefix: "normal"
    }
    Binding {
        target: root.frame
        property: "imagePath"
        value: root.ours ? "widgets/qdrnt-tasks" : "widgets/tasks"
    }

    // --- the indicator

    // from rest, so apps that are already running grow theirs too
    property bool ready: false
    readonly property real length: {
        if (!ready || status === "") {
            return 0;
        }
        return status === "focus" || status === "attention" ? 18 : line.height;
    }

    Item {
        id: view
        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.View
        readonly property color focusColor: Kirigami.Theme.focusColor
    }

    Rectangle {
        id: line

        readonly property int edge: 3

        visible: root.ours && width > 0.5
        // under its icon, wherever that has moved
        x: (root.width - width) / 2 + root.push
        y: root.atTop ? edge : root.height - edge - height
        width: Math.max(0, stretch)
        height: 4
        radius: height / 2
        antialiasing: true

        property real stretch: root.length
        Behavior on stretch {
            NumberAnimation {
                duration: Kirigami.Units.longDuration * 2
                easing.type: Easing.OutBack
                easing.overshoot: 2.2
            }
        }

        color: root.status === "focus" ? view.focusColor
            : root.status === "attention" ? Kirigami.Theme.negativeTextColor
            : Kirigami.Theme.textColor
        opacity: root.status === "focus" || root.status === "attention" ? 1 : root.status === "minimized" ? 0.35 : root.status === "" ? 0 : 0.7
        Behavior on color {
            ColorAnimation { duration: Kirigami.Units.longDuration }
        }
        Behavior on opacity {
            NumberAnimation { duration: Kirigami.Units.longDuration }
        }
    }

    // --- the icon

    readonly property Item iconBox: {
        for (const child of cell.children) {
            if (typeof child.adjustMargin === "function") {
                return child;
            }
        }
        return null;
    }
    readonly property Item icon: {
        for (const child of iconBox?.children ?? []) {
            if (child instanceof Kirigami.Icon) {
                return child;
            }
        }
        return null;
    }
    readonly property real iconSize: icon?.paintedHeight ?? 0

    // Plasma's own badge cuts a hole into the icon and runs into the panel's edge
    Binding {
        target: root.iconBox
        property: "active"
        value: false
        when: root.ours && root.iconBox !== null
    }
    Item {
        parent: root.iconBox
        anchors.centerIn: parent
        width: root.iconSize
        height: width
        visible: root.ours
        z: 1

        DockBadge {
            cell: root.cell
            iconSize: root.iconSize
        }
    }

    // --- the magnified icon, on the dock's stage

    // an app that is starting keeps its spinner, which is the panel's
    readonly property bool magnifies: ours && dock.magnifies && iconSize > 0 && !cell.model.IsStartup
    readonly property bool onStage: magnifies && dock.live

    Binding {
        target: root.iconBox
        property: "opacity"
        value: 0
        when: root.onStage
    }

    // the icon's foot in the panel. Followed while the panel moves its cells
    property point foot
    function findFoot(): void {
        if (iconBox) {
            foot = iconBox.mapToItem(null, iconBox.width / 2, iconBox.height / 2 + iconSize / 2);
        }
    }
    Connections {
        target: root.dock.panel
        enabled: root.dock.stage.visible
        function onAfterAnimating(): void {
            root.findFoot();
        }
    }
    Connections {
        target: root.dock.stage
        function onVisibleChanged(): void {
            root.findFoot();
        }
    }
    readonly property real rise: magnifies && iconBox ? iconSize * dock.zoom - iconBox.y - iconBox.height / 2 - iconSize / 2 : 0
    onRiseChanged: if (rise > 0) dock.rise = rise

    // in cells, from the pointer to this one
    readonly property real distance: (cell.x + cell.width / 2 - dock.at) / Math.max(1, cell.width)
    readonly property real magnification: {
        const d = Math.abs(distance);
        return 1 + (dock.zoom - 1) * dock.presence * (d < 2 ? Math.pow(Math.cos(d * Math.PI / 4), 2) : 0);
    }
    // the largest icon and its neighbour, half as magnified, need this much more than a
    // cell. The icons beside the pointer step aside, and the space between those further
    // out takes it up, so that the ends of the dock stay where they are
    readonly property real push: {
        const needed = iconSize * (0.25 + 0.75 * dock.zoom) / Math.max(1, cell.width) - 1;
        const d = Math.abs(distance);
        const share = d < 1 ? Math.sin(d * Math.PI / 2) : d < 4.5 ? Math.pow(Math.cos((d - 1) * Math.PI / 7), 2) : 0;
        return Math.sign(distance) * Math.max(0, needed) * share * cell.width * dock.presence;
    }

    // drawn at its largest and scaled down, so that it isn't an enlarged small one
    Item {
        parent: root.dock.surface
        visible: root.magnifies
        width: root.iconSize * root.dock.zoom
        height: width
        x: root.dock.stageX + root.foot.x + root.push - width / 2
        y: root.dock.stageY + root.foot.y - height
        z: root.magnification
        transformOrigin: Item.Bottom
        scale: root.magnification / root.dock.zoom

        Kirigami.Icon {
            anchors.fill: parent
            roundToIconSize: false
            source: root.icon?.source
            active: root.icon?.active ?? false
        }
        DockBadge {
            cell: root.cell
            iconSize: parent.width
        }
    }
}
