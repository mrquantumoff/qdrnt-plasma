/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg

// The line under a running app: it grows out of its middle when the app opens,
// stretches when the app gets focus or the pointer, and shrinks away.
Item {
    id: root

    // a cell of the task manager: basePrefix is its state, empty for a launcher
    required property Item frame

    readonly property string status: frame.basePrefix
    readonly property bool atTop: String(frame.prefix).includes("north-")

    // from rest, so apps that are already running grow theirs too
    property bool ready: false
    readonly property real length: {
        if (!ready || status === "") {
            return 0;
        }
        const inset = status === "focus" ? 19 : frame.isHovered ? 23 : 29;
        return Math.max(line.height, width - inset);
    }

    anchors.fill: parent
    Component.onCompleted: ready = true

    // the same frame without the line, which only qdrnt Glass has. Under another
    // Plasma style the task manager keeps that style's own look
    KSvg.FrameSvgItem {
        id: bare
        visible: false
        imagePath: "widgets/qdrnt-tasks"
        prefix: "normal"
    }
    Binding {
        target: root.frame
        property: "imagePath"
        value: bare.fromCurrentImageSet ? "widgets/qdrnt-tasks" : "widgets/tasks"
    }

    Item {
        id: view
        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.View
        readonly property color focusColor: Kirigami.Theme.focusColor
    }

    Rectangle {
        id: line

        visible: bare.fromCurrentImageSet && width > 0.5
        x: (root.width - width) / 2
        y: root.atTop ? 2 : root.height - 2 - height
        width: Math.max(0, stretch)
        height: 3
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
        opacity: root.status === "focus" || root.status === "attention" ? 1 : root.status === "minimized" ? 0.30 : root.status === "" ? 0 : 0.55
        Behavior on color {
            ColorAnimation { duration: Kirigami.Units.longDuration }
        }
        Behavior on opacity {
            NumberAnimation { duration: Kirigami.Units.longDuration }
        }
    }
}
