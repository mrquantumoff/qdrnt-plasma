/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.private.brightnesscontrolplugin

ColumnLayout {
    id: root

    required property Item applet
    readonly property bool ready: control.isBrightnessAvailable && screens.count > 0

    spacing: Kirigami.Units.smallSpacing + 2

    ScreenBrightnessControl {
        id: control
        // the slider shows it already
        isSilent: root.visible
    }

    Repeater {
        id: screens
        model: control.displays

        TrayRow {
            required property string displayName
            required property string label
            required property int brightness
            required property int maxBrightness

            name: label
            page: root.applet.plasmoid.title
            icon.name: "brightness-high-symbolic"
            // a screen that is off has no way back
            toggles: false
            to: Math.max(1, maxBrightness)
            value: brightness
            onMoved: value => control.setBrightness(displayName, Math.round(value))
            onOpened: root.applet.expanded = true
        }
    }
}
