/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kirigami as Kirigami

// A pane of the theme's frost: the blurred wallpaper, the tint and the thin bright rim
Item {
    id: pane

    // the root of Overview.qml
    required property Item overview
    // the wallpaper behind it, on the screen
    property rect wallpaper: Qt.rect(0, 0, overview.width, overview.height)
    property real radius: 20
    // a layer over the tint, for its states
    property color wash: "transparent"

    Frost {
        anchors.fill: parent
        source: overview.blurredWallpaper
        wallpaper: pane.wallpaper
        screen: Qt.size(overview.width, overview.height)
        look: overview.look
        radius: Math.min(pane.radius, width / 2, height / 2)
    }
    Rectangle {
        anchors.fill: parent
        radius: pane.radius
        color: Qt.tint(Qt.alpha(Kirigami.Theme.backgroundColor, overview.look.tint), pane.wash)
    }
    // on the tint: a Rectangle leaves its own colour out under its border
    Rectangle {
        anchors.fill: parent
        radius: pane.radius
        color: "transparent"
        border.width: 1
        border.color: overview.rim
    }
}
