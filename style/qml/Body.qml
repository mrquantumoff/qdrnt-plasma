/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Window
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg

// What is read in a popup or widget: solid, in the colour of lists and editors, between the
// frosted heading and footer. The line that goes around it continues around the current tab,
// which the Plasma style draws (widgets/tabbar).
Item {
    id: root

    required property Item surface
    // set by Folders, in the surface's pixels
    property int from: 0
    property int to: 0
    property bool shown: false
    // the system tray's ends above its icons, and goes further down for the page of an applet
    property bool eased: false
    Behavior on to {
        enabled: root.eased && root.shown
        NumberAnimation { duration: Kirigami.Units.longDuration; easing.type: Easing.OutCubic }
    }

    // the corners of dialogs/background and widgets/background
    readonly property int corner: 20
    // a popup at the edge of the screen has no border there
    readonly property int borders: Window.window?.borders ?? 15
    function radius(edges: int): int {
        return (borders & edges) === edges ? corner - 1 : 0;
    }

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.View

    // only qdrnt Glass has tabs that belong to a body
    readonly property bool ours: glass.fromCurrentImageSet
    KSvg.FrameSvgItem {
        id: glass
        visible: false
        imagePath: "widgets/qdrnt-tasks"
        prefix: "normal"
    }

    anchors.fill: parent
    visible: ours && opacity > 0
    opacity: shown ? 1 : 0
    Behavior on opacity {
        NumberAnimation { duration: Kirigami.Units.shortDuration }
    }

    readonly property color line: Qt.alpha(Kirigami.Theme.textColor, 0.13)

    Rectangle {
        id: body

        // the rim of the glass stays around it
        x: root.borders & Qt.LeftEdge ? 1 : 0
        y: Math.max(root.from, root.borders & Qt.TopEdge ? 1 : 0)
        width: root.width - x - (root.borders & Qt.RightEdge ? 1 : 0)
        height: Math.min(root.to, root.height - (root.borders & Qt.BottomEdge ? 1 : 0)) - y

        color: Kirigami.Theme.backgroundColor
        topLeftRadius: root.from > 0 ? 0 : root.radius(Qt.TopEdge | Qt.LeftEdge)
        topRightRadius: root.from > 0 ? 0 : root.radius(Qt.TopEdge | Qt.RightEdge)
        bottomLeftRadius: root.to < root.height ? 0 : root.radius(Qt.BottomEdge | Qt.LeftEdge)
        bottomRightRadius: root.to < root.height ? 0 : root.radius(Qt.BottomEdge | Qt.RightEdge)

        Rectangle {
            width: parent.width
            height: 1
            color: root.line
            visible: root.from > 0
        }
        Rectangle {
            y: parent.height - 1
            width: parent.width
            height: 1
            color: root.line
            visible: root.to < root.height
        }
    }
}
