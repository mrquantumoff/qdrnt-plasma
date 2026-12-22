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
    // DockPointer of the whole task manager
    required property HoverHandler pointer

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
        x: (root.width - width) / 2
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

    // --- the magnified icon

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
            if (child instanceof Kirigami.Icon && child !== large) {
                return child;
            }
        }
        return null;
    }
    readonly property real iconSize: icon?.paintedHeight ?? 0

    // it grows from its foot and out of the dock, as far as the panel's window goes:
    // a floating panel has a few pixels above it
    property real headroom: 0
    readonly property real foot: iconBox ? iconBox.height / 2 + iconSize / 2 : 0
    readonly property real most: iconSize > 0 ? Math.max(1, Math.min(1.6, (headroom + iconBox.y + foot - 1) / iconSize)) : 1

    readonly property real nearness: {
        const at = pointer.point.position;
        const distance = vertical
            ? Math.abs(at.y - cell.y - cell.height / 2) / Math.max(1, cell.height)
            : Math.abs(at.x - cell.x - cell.width / 2) / Math.max(1, cell.width);
        return distance < 2 ? Math.pow(Math.cos(distance * Math.PI / 4), 2) : 0;
    }
    property real presence: ours && !vertical && !atTop && pointer.hovered ? 1 : 0
    Behavior on presence {
        NumberAnimation {
            duration: Kirigami.Units.longDuration * 1.5
            easing.type: Easing.OutBack
            easing.overshoot: 1.2
        }
    }
    // the last place counts while the pointer leaves
    property real reach: 0
    onNearnessChanged: if (pointer.hovered) reach = nearness
    onPresenceChanged: if (pointer.hovered) reach = nearness
    Connections {
        target: root.pointer
        function onHoveredChanged(): void {
            if (root.pointer.hovered) {
                root.headroom = root.mapToItem(null, 0, 0).y;
            }
        }
    }
    readonly property real magnification: 1 + (most - 1) * reach * presence

    Scale {
        id: grow
        origin.x: root.iconBox ? root.iconBox.width / 2 : 0
        origin.y: root.foot
        xScale: root.magnification
        yScale: root.magnification
    }
    onIconBoxChanged: if (iconBox) iconBox.transform = [grow]

    // the same icon drawn at its largest, so that it isn't an enlarged small one
    Kirigami.Icon {
        id: large
        parent: root.iconBox
        anchors.centerIn: parent
        width: root.iconSize * root.most
        height: width
        scale: 1 / Math.max(1, root.most)
        roundToIconSize: false
        source: root.icon?.source
        active: root.icon?.active ?? false
        visible: root.magnification > 1.02
    }
}
