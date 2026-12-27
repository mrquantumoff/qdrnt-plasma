/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kwin as KWinComponents

// What the blur effect shows behind a window, which it does not do for thumbnails.
// Goes into the thumbnail, below the window.
ShaderEffect {
    required property KWinComponents.Window client
    // the blurred wallpaper, and where it is on the screen
    required property Item source
    required property rect wallpaper
    required property size screen
    required property var look

    // where the window has glass, in its own coordinates; null if nowhere
    property var glass: null
    // a thumbnail keeps the proportions of the window, in the middle of its item
    readonly property real zoom: Math.min(parent.width / Math.max(1, client.width), parent.height / Math.max(1, client.height))

    function update() {
        glass = qdrntOverview?.glass(client) ?? null;
    }

    readonly property real radius: glass ? Math.min(glass.radius * zoom, width / 2, height / 2) : 0
    readonly property real saturation: look.saturation
    readonly property real contrast: look.contrast
    readonly property real brightness: look.brightness
    readonly property size size: Qt.size(width, height)
    readonly property rect card: Qt.rect(wallpaper.x / screen.width, wallpaper.y / screen.height,
                                         wallpaper.width / screen.width, wallpaper.height / screen.height)

    z: -1
    visible: glass !== null
    x: glass ? (parent.width - client.width * zoom) / 2 + glass.rect.x * zoom : 0
    y: glass ? (parent.height - client.height * zoom) / 2 + glass.rect.y * zoom : 0
    width: glass ? glass.rect.width * zoom : 0
    height: glass ? glass.rect.height * zoom : 0
    vertexShader: "qrc:/qdrnt/gestures/glass.vert.qsb"
    fragmentShader: "qrc:/qdrnt/gestures/glass.frag.qsb"

    Component.onCompleted: update()
    // later, when the blur effect has seen it too
    readonly property Connections changes: Connections {
        target: client
        function onFrameGeometryChanged() { Qt.callLater(update); }
        function onFullScreenChanged() { Qt.callLater(update); }
        function onMaximizedChanged() { Qt.callLater(update); }
    }
}
