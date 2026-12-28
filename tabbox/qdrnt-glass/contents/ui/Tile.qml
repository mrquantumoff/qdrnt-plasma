/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.kwin as KWin

// A window, live, with the icon of its app
Item {
    id: tile

    required property Item pane
    // where the icons go, which are over the ring
    required property Item badges
    required property string key
    required property var wId
    property int index: 0
    property string caption
    property var icon
    property bool minimized: false
    property bool closeable: false

    property var place: null
    property bool placed: false
    readonly property size natural: thumbnail.implicitWidth > 0 && thumbnail.implicitHeight > 0
        ? Qt.size(thumbnail.implicitWidth, thumbnail.implicitHeight) : Qt.size(640, 400)

    readonly property bool isSelected: index === pane.current && !leaving
    readonly property bool under: pane.pointed && !leaving && (area.containsMouse || closeArea.containsMouse)
    property bool leaving: false

    onPlaceChanged: Qt.callLater(() => placed = true)
    Spring { id: left; moves: tile.placed && tile.pane.shown; to: tile.place?.x ?? 0 }
    Spring { id: top; moves: left.moves; to: tile.place?.y ?? 0 }
    Spring { id: across; moves: left.moves; to: tile.place?.width ?? 0 }
    Spring { id: down; moves: left.moves; to: tile.place?.height ?? 0 }
    x: left.value
    y: top.value
    width: across.value
    height: down.value

    function leave() {
        leaving = true;
        gone.to = 1;
    }
    Spring {
        id: gone
        time: Kirigami.Units.longDuration * 0.8 / 1000
        onValueChanged: if (value === 1) tile.destroy()
    }
    opacity: 1 - gone.value
    scale: 1 - 0.06 * gone.value

    Accessible.role: Accessible.ListItem
    Accessible.name: caption
    Accessible.selected: isSelected
    Accessible.onPressAction: pane.switcher.model.activate(index)

    // seen where there is no picture, or not all of one
    Rectangle {
        anchors.fill: parent
        radius: pane.corner
        color: Qt.alpha(Kirigami.Theme.textColor, 0.08)
    }
    // the layer cuts off the window's shadow, and the texture its corners
    Item {
        anchors.fill: parent
        opacity: tile.minimized ? 0.5 : 1
        layer.enabled: true
        // Small text in one step from the size of the window to this one has holes. As large as it is
        // going to be: on its way there it would be a new texture in every frame.
        layer.textureSize: Qt.size(Math.ceil((tile.place?.width ?? 1) * 2 * Screen.devicePixelRatio), Math.ceil((tile.place?.height ?? 1) * 2 * Screen.devicePixelRatio))
        layer.mipmap: true
        layer.smooth: true
        layer.live: !tile.leaving
        layer.effect: Kirigami.ShadowedTexture {
            color: "transparent"
            radius: tile.pane.corner
        }
        KWin.WindowThumbnail {
            id: thumbnail
            anchors.fill: parent
            wId: tile.wId
        }
    }
    Rectangle {
        anchors.fill: parent
        radius: pane.corner
        color: Qt.alpha(Kirigami.Theme.focusColor, tile.under ? 0.12 : 0)
        border.width: 1
        border.color: Qt.alpha(Kirigami.Theme.textColor, 0.11)
        Behavior on color { ColorAnimation { duration: 120 * tile.pane.unit } }
    }

    MouseArea {
        id: area
        anchors.fill: parent
        enabled: !tile.leaving
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        onClicked: mouse => {
            if (mouse.button === Qt.LeftButton) {
                tile.pane.switcher.model.activate(tile.index);
            } else if (tile.closeable) {
                tile.pane.switcher.model.close(tile.index);
            }
        }
    }

    Item {
        parent: tile.badges
        x: tile.x
        y: tile.y
        width: tile.width
        height: tile.height
        opacity: tile.opacity
        scale: tile.scale

        Kirigami.Icon {
            width: tile.pane.iconSize
            height: width
            x: Math.round((parent.width - width) / 2)
            y: Math.round(parent.height - height * 2 / 3)
            source: tile.icon
        }

        Rectangle {
            visible: tile.closeable && !tile.leaving && (tile.under || tile.isSelected && Kirigami.Settings.hasTransientTouchInput)
            width: 24
            height: width
            radius: width / 2
            x: Math.round(parent.width - width * 0.7)
            y: Math.round(-height * 0.3)
            color: closeArea.containsMouse ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.backgroundColor
            border.width: 1
            border.color: Qt.alpha(Kirigami.Theme.textColor, 0.11)

            Kirigami.Icon {
                anchors.centerIn: parent
                width: 14
                height: width
                source: "window-close-symbolic"
                isMask: true
                color: closeArea.containsMouse ? Kirigami.Theme.backgroundColor : Kirigami.Theme.textColor
            }
            MouseArea {
                id: closeArea
                anchors.fill: parent
                hoverEnabled: true
                onClicked: tile.pane.switcher.model.close(tile.index)
            }
            Accessible.role: Accessible.Button
            Accessible.name: i18nd("kwin", "Close Window")
            Accessible.onPressAction: tile.pane.switcher.model.close(tile.index)
        }
    }
}
