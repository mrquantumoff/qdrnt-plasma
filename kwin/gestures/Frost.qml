/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick

// The blurred wallpaper, as the blur effect would show it behind this item
ShaderEffect {
    // the blurred wallpaper, and where it is on the screen
    required property Item source
    required property rect wallpaper
    required property size screen
    required property var look

    property real radius: 0
    readonly property real saturation: look.saturation
    readonly property real contrast: look.contrast
    readonly property real brightness: look.brightness
    readonly property size size: Qt.size(width, height)
    readonly property rect card: Qt.rect(wallpaper.x / screen.width, wallpaper.y / screen.height,
                                         wallpaper.width / screen.width, wallpaper.height / screen.height)

    vertexShader: "qrc:/qdrnt/gestures/glass.vert.qsb"
    fragmentShader: "qrc:/qdrnt/gestures/glass.frag.qsb"
}
