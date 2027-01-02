/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import org.kde.kirigami as Kirigami

// The light of the pointer on an icon of the dock: on its own outline, and on the rest of it.
// A click sends a wave across it.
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

    // as GlazePulse has it
    property point pulseAt
    readonly property real reach: Math.hypot(Math.max(pulseAt.x, width - pulseAt.x), Math.max(pulseAt.y, height - pulseAt.y))
    readonly property real band: Math.max(26 * grain, Math.min(0.55 * reach, 90 * grain))
    property real pulse: 1
    NumberAnimation {
        id: pulsing
        target: root
        property: "pulse"
        from: 0
        to: 1
        duration: Kirigami.Units.longDuration * 2.4
    }
    Connections {
        target: root.dock
        function onClicked(): void {
            if (root.on && root.dock.glow > 0) {
                root.pulseAt = Qt.point(Math.max(0, Math.min(root.at.x, root.width)), Math.max(0, Math.min(root.at.y, root.height)));
                pulsing.restart();
            }
        }
    }

    readonly property bool shown: (dock.glow > 0 && (near > 0.01 || hover > 0)) || pulse < 1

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
        readonly property real rim: Math.max(0.5 * root.near, root.hover)
        readonly property real fill: Math.max(0.2 * root.near, root.hover)
        readonly property point pulseAt: root.pulseAt
        readonly property real pulse: root.pulse < 1 ? 1 - Math.pow(root.pulse, 3) : 0
        readonly property real front: (root.reach + root.band) * (1 - Math.pow(1 - root.pulse, 1.7))
        readonly property real band: root.band
        readonly property real soft: Math.max(10 * root.grain, Math.min(0.2 * root.reach, 30 * root.grain))
        fragmentShader: "qrc:/qdrnt/shaders/docklight.frag.qsb"
    }
}
