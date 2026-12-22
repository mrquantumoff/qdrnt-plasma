/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.layershell as LayerShell

// One per task manager: where the pointer is over it, and the stage its magnified
// icons are drawn on. A panel's window ends a few pixels above the panel and would
// cut them off, so the stage is a window of its own over the panel. It is only
// there while the pointer is, and clicks pass through it.
QtObject {
    id: root

    // the TaskList
    required property Item list
    // set from the panel window's events: a HoverHandler loses the pointer to the cells
    // once a tooltip shows
    property bool hovered: false
    // where the pointer is in the list, or last was: it counts on the way back too
    property real at: 0

    // the size of the icon under the pointer, 1 for no magnification. Set from the
    // style's settings
    property real zoom: 2
    // how far that icon rises above the panel; previews stay clear of it
    property real rise: 0

    // the PanelView, whose screen and scale come with it from TaskIndicators
    required property QtObject panel
    property real pixelRatio: 1
    readonly property rect screen: panel.screenGeometry
    readonly property bool horizontal: panel.width > panel.height
    readonly property bool atBottom: panel.y + panel.height / 2 > screen.y + screen.height / 2
    readonly property bool magnifies: zoom > 1.01 && horizontal && atBottom

    // the stage has drawn the icons, so the panel can hide its own
    property bool live: false
    readonly property alias surface: stage.contentItem
    // the panel's place on the stage, on whole device pixels like the panel itself
    readonly property real stageX: Math.round((panel.x - screen.x) * pixelRatio) / pixelRatio
    readonly property real stageY: stage.height - (screen.y + screen.height - panel.y)

    // whether the panel slides away when nobody uses it. For a panel that only makes way
    // for windows, its own view (Panel.qml) knows if there is one
    readonly property bool hides: panel.visibilityMode === 1 || (panel.visibilityMode === 2 && (view?.touchingWindow ?? true))
    readonly property Item view: {
        for (let item = list; item; item = item.parent) {
            if (item.touchingWindow !== undefined) {
                return item;
            }
        }
        return null;
    }
    // when the pointer left, in ms
    property real left: 0

    property real presence: magnifies && hovered && live ? 1 : 0
    Behavior on presence {
        NumberAnimation {
            // a panel that hides waits a moment first. The icons are back in it by then
            duration: Kirigami.Units.longDuration * (root.hides && !root.hovered ? 0.75 : 1.5)
            easing.type: root.hides && !root.hovered ? Easing.OutCubic : Easing.OutBack
            easing.overshoot: 1.2
        }
    }

    onHoveredChanged: {
        if (!hovered) {
            left = Date.now();
        } else if (magnifies && !(hides && Date.now() - left > 250)) {
            stage.visible = true;
        }
    }
    // the compositor slides a hidden panel in, but not the stage: it has to wait until
    // the panel has arrived
    readonly property Timer arrive: Timer {
        interval: Kirigami.Units.longDuration
        running: root.hovered && root.magnifies && !stage.visible
        onTriggered: stage.visible = true
    }

    readonly property Window stage: Window {
        id: stage

        width: root.screen.width
        // room for the largest icon; a multiple of 4 keeps the stage on whole pixels
        // at any quarter scale
        height: Math.ceil((root.panel.height * (root.zoom + 1)) / 4) * 4
        color: "transparent"
        flags: Qt.FramelessWindowHint | Qt.WindowTransparentForInput | Qt.WindowDoesNotAcceptFocus

        LayerShell.Window.scope: "qdrnt-dock"
        LayerShell.Window.layer: LayerShell.Window.LayerOverlay
        LayerShell.Window.anchors: LayerShell.Window.AnchorBottom | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight
        LayerShell.Window.exclusionZone: -1
        LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone
        LayerShell.Window.activateOnShow: false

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
