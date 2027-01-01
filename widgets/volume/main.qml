/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

import org.kde.config
import org.kde.kcmutils
import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import org.kde.plasma.private.volume

PlasmoidItem {
    id: root

    // PipeWire has this one when there is no other
    readonly property var sink: PreferredDevice.sink?.name === "auto_null" ? null : PreferredDevice.sink
    readonly property var source: PreferredDevice.source

    function percent(volume: real): int {
        return Math.round(volume / PulseAudio.NormalVolume * 100);
    }

    // Plasma's own settings for the volume: the step, and whether it may be more than 100 %
    GlobalConfig {
        id: globalConfig
    }
    readonly property real step: PulseAudio.NormalVolume * Math.max(1, globalConfig.volumeStep) / 100
    readonly property real most: globalConfig.raiseMaximumVolume ? PulseAudio.NormalVolume * 1.5 : PulseAudio.NormalVolume

    function turn(device: var, steps: real): void {
        if (device) {
            device.muted = false;
            device.volume = Math.max(0, Math.min(most, device.volume + steps * step));
        }
    }

    Plasmoid.icon: AudioIcon.forVolume(sink ? percent(sink.volume) : 0, sink?.muted ?? true, "")
    Plasmoid.backgroundHints: PlasmaCore.Types.DefaultBackground | PlasmaCore.Types.ConfigurableBackground
    switchWidth: Kirigami.Units.gridUnit * 9
    switchHeight: Kirigami.Units.gridUnit * 3
    toolTipMainText: sink ? i18nc("@info:tooltip", "Volume at %1%", percent(sink.volume)) : Plasmoid.title
    toolTipSubText: sink ? i18nc("@info:tooltip", "Scroll to change it, middle-click to mute") : i18nc("@info:tooltip", "No device for sound")

    Plasmoid.contextualActions: [
        PlasmaCore.Action {
            text: i18nc("@action:inmenu", "Configure Sound…")
            icon.name: "configure"
            visible: KAuthorized.authorizeControlModule("kcm_pulseaudio")
            onTriggered: KCMLauncher.openSystemSettings("kcm_pulseaudio")
        }
    ]

    compactRepresentation: MouseArea {
        property bool wasExpanded: false
        property real wheelRest: 0

        activeFocusOnTab: true
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        onPressed: wasExpanded = root.expanded
        onClicked: mouse => {
            if (mouse.button === Qt.LeftButton) {
                root.expanded = !wasExpanded;
            } else if (root.sink) {
                root.sink.muted = !root.sink.muted;
            }
        }
        onWheel: wheel => {
            wheelRest += (wheel.inverted ? -1 : 1) * (wheel.angleDelta.y || -wheel.angleDelta.x) / 120;
            const steps = Math.trunc(wheelRest);
            if (steps !== 0) {
                wheelRest -= steps;
                root.turn(root.sink, steps);
            }
        }
        Keys.onReturnPressed: root.expanded = !root.expanded
        Keys.onSpacePressed: root.expanded = !root.expanded

        Accessible.role: Accessible.Button
        Accessible.name: root.toolTipMainText

        Kirigami.Icon {
            anchors.fill: parent
            source: Plasmoid.icon
            active: parent.containsMouse
        }
    }

    fullRepresentation: Controls {
        applet: root
        Layout.minimumWidth: Kirigami.Units.gridUnit * 10
        Layout.minimumHeight: Kirigami.Units.gridUnit * 3
        Layout.preferredWidth: Kirigami.Units.gridUnit * 25
        Layout.preferredHeight: implicitHeight
    }
}
