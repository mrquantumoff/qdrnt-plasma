/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import org.kde.kirigami as Kirigami

// One per task manager: where the pointer is over it, and the stage its magnified
// icons are drawn on. A panel's window ends a few pixels above the panel and would
// cut them off, so the stage is a window inside the panel's that reaches out of it
// (a subsurface). The compositor moves both as one when the panel slides in or out.
// It is only there while the pointer is, and clicks pass through it.
QtObject {
    id: root

    // the TaskList
    required property Item list
    // set from the panel window's events: a HoverHandler loses the pointer to the cells
    // once a tooltip shows
    property bool hovered: false
    // where the pointer is in the list, or last was: it counts on the way back too
    property real at: 0
    // the same across the list, and in the panel's window
    property real across: 0
    property point spot

    // the pointer lights the icons, see DockLight.qml. Set from the style's settings
    property bool glaze: false
    // not for a finger, which leaves no pointer behind
    property bool lit: false
    signal clicked()
    property real glow: glaze && lit ? 1 : 0
    Behavior on glow {
        NumberAnimation {
            duration: Kirigami.Units.longDuration * (root.lit ? 0.8 : 1)
            easing.type: Easing.InOutQuad
        }
    }

    // the size of the icon under the pointer, 1 for no magnification. Set from the
    // style's settings
    property real zoom: 2
    // how far that icon rises above the panel; previews stay clear of it
    property real rise: 0

    // the PanelView. TaskIndicators puts the stage into it
    required property QtObject panel
    readonly property rect screen: panel.screenGeometry
    readonly property bool horizontal: panel.width > panel.height
    readonly property bool atBottom: panel.y + panel.height / 2 > screen.y + screen.height / 2
    readonly property bool magnifies: zoom > 1.01 && horizontal && atBottom

    // the stage has drawn the icons, so the panel can hide its own
    property bool live: false
    readonly property alias surface: stage.contentItem
    // the panel's place on the stage: room for icons beside and above it. Multiples of 4
    // are whole pixels at any quarter scale
    readonly property int stageX: 40
    readonly property int stageY: Math.ceil(panel.height * zoom / 4) * 4

    readonly property alias presence: approach.value
    readonly property Spring approach: Spring {
        id: approach
        to: root.magnifies && root.hovered && root.live ? 1 : 0
    }

    onHoveredChanged: if (hovered && magnifies) stage.visible = true

    readonly property Window stage: Window {
        id: stage

        x: -root.stageX
        y: -root.stageY
        width: root.panel.width + 2 * root.stageX
        height: root.panel.height + root.stageY
        color: "transparent"
        flags: Qt.FramelessWindowHint | Qt.WindowTransparentForInput | Qt.WindowDoesNotAcceptFocus

        onVisibleChanged: if (!visible) root.live = false
        onFrameSwapped: if (visible) root.live = true
    }

    // the panel shows its own icons again before the stage goes
    readonly property Timer leave: Timer {
        interval: 30
        running: stage.visible && !root.hovered && root.presence === 0
        onTriggered: stage.visible = false
    }
}
