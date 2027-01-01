/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3
import org.kde.plasma.private.volume

// The name of a device over a button to mute it, its volume, and the percentage
ColumnLayout {
    id: root

    required property var applet
    required property var device
    property bool microphone: false

    readonly property int percent: device ? applet.percent(device.volume) : 0
    readonly property string port: device?.ports[device.activePortIndex]?.description ?? ""
    readonly property string model: device?.description || device?.name || ""

    Layout.fillWidth: true
    spacing: 0

    RowLayout {
        Layout.fillWidth: true
        spacing: Kirigami.Units.largeSpacing

        PC3.Label {
            id: name
            text: root.port || (root.microphone ? i18nc("@label:slider", "Microphone") : i18nc("@label:slider", "Speakers"))
            textFormat: Text.PlainText
            font.weight: Font.DemiBold
        }
        PC3.Label {
            Layout.fillWidth: true
            text: root.model !== name.text ? root.model : ""
            textFormat: Text.PlainText
            elide: Text.ElideRight
            font: Kirigami.Theme.smallFont
            opacity: 0.66
        }
    }

    RowLayout {
        Layout.fillWidth: true
        Layout.leftMargin: -Kirigami.Units.smallSpacing
        spacing: Kirigami.Units.smallSpacing

        PC3.ToolButton {
            icon.name: AudioIcon.forVolume(root.percent, root.device?.muted ?? true, root.microphone ? "microphone-sensitivity" : "")
            text: root.device?.muted ? i18nc("@action:button", "Unmute") : i18nc("@action:button", "Mute")
            display: PC3.AbstractButton.IconOnly
            onClicked: root.device.muted = !root.device.muted

            PC3.ToolTip.text: text
            PC3.ToolTip.visible: hovered
            PC3.ToolTip.delay: Kirigami.Units.toolTipDelay
        }
        PC3.Slider {
            id: slider

            Layout.fillWidth: true
            from: 0
            to: root.applet.most
            // Plasma's slider has marks under it when there are 20 steps or fewer
            stepSize: root.applet.most / root.applet.step > 20 ? root.applet.step : root.applet.step / 2
            snapMode: PC3.Slider.NoSnap
            opacity: root.device?.muted ? 0.5 : 1
            Accessible.name: root.port || root.model
            onMoved: {
                root.device.muted = false;
                root.device.volume = value;
            }

            Binding {
                target: slider
                property: "value"
                value: root.device?.volume ?? 0
                when: !slider.pressed
                restoreMode: Binding.RestoreNone
            }
        }
        PC3.Label {
            Layout.minimumWidth: metrics.width
            horizontalAlignment: Text.AlignRight
            text: i18nc("@info volume", "%1%", root.percent)
            textFormat: Text.PlainText
            font.weight: Font.DemiBold
            font.features: ({tnum: 1})

            TextMetrics {
                id: metrics
                text: i18nc("@info volume", "%1%", 100)
                font.weight: Font.DemiBold
            }
        }
    }
}
