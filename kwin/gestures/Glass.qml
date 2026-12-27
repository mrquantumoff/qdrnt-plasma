/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kwin as KWinComponents

// What the blur effect shows behind a window, which it does not do for thumbnails.
// Goes into the thumbnail, below the window.
Frost {
    required property KWinComponents.Window client

    // where the window has glass, in its own coordinates; null if nowhere
    property var glass: null
    // the radius of the window's corners, and in the thumbnail
    property real ownCorner: 0
    readonly property real corner: ownCorner * zoom
    // a thumbnail keeps the proportions of the window, in the middle of its item
    readonly property real zoom: Math.min(parent.width / Math.max(1, client.width), parent.height / Math.max(1, client.height))

    function update() {
        glass = qdrntOverview?.glass(client) ?? null;
        ownCorner = qdrntOverview?.corner(client) ?? 0;
    }

    radius: glass ? Math.min(glass.radius * zoom, width / 2, height / 2) : 0
    z: -1
    visible: glass !== null
    x: glass ? (parent.width - client.width * zoom) / 2 + glass.rect.x * zoom : 0
    y: glass ? (parent.height - client.height * zoom) / 2 + glass.rect.y * zoom : 0
    width: glass ? glass.rect.width * zoom : 0
    height: glass ? glass.rect.height * zoom : 0

    Component.onCompleted: update()
    // later, when the blur effect has seen it too
    readonly property Connections changes: Connections {
        target: client
        function onFrameGeometryChanged() { Qt.callLater(update); }
        function onFullScreenChanged() { Qt.callLater(update); }
        function onMaximizedChanged() { Qt.callLater(update); }
    }
}
