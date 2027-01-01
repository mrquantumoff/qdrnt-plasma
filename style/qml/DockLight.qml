/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import org.kde.kirigami as Kirigami

// The light of the pointer on an icon of the dock: on its own outline, and on the rest of it.
// See qdrntglaze.h for what it is like on everything else.
Item {
    id: root

    required property Item icon
    // the Dock
    required property QtObject dock
    // where the pointer is in here, and how large one pixel of the screen is
    required property point at
    required property real grain
    // the pointer is on this one
    required property bool on

    readonly property real far: Math.hypot(Math.max(-at.x, at.x - width, 0), Math.max(-at.y, at.y - height, 0)) / grain
    readonly property real near: dock.glow * Math.pow(Math.max(0, 1 - Math.pow(far / 60, 2)), 2)
    property real hover: on ? 1 : 0
    Behavior on hover {
        NumberAnimation {
            duration: Kirigami.Units.longDuration * (root.on ? 0.75 : 1)
            easing.type: Easing.InOutQuad
        }
    }

    readonly property bool shown: dock.glow > 0 && (near > 0.01 || hover > 0)

    ShaderEffect {
        anchors.fill: parent
        readonly property ShaderEffectSource source: ShaderEffectSource {
            sourceItem: root.visible ? root.icon : null
            // the panel's item is larger than the icon in it
            sourceRect: root.icon ? Qt.rect((root.icon.width - root.width) / 2, (root.icon.height - root.height) / 2, root.width, root.height) : Qt.rect(0, 0, 0, 0)
            smooth: true
        }
        readonly property size size: Qt.size(width, height)
        readonly property point at: root.at
        readonly property real grain: root.grain
        readonly property real rim: Math.max(0.8 * root.near, root.hover)
        readonly property real fill: Math.max(0.3 * root.near, root.hover)
        fragmentShader: "qrc:/qdrnt/shaders/docklight.frag.qsb"
    }
}
