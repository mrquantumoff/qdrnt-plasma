/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

import org.kde.config
import org.kde.coreaddons as KCoreAddons
import org.kde.kcmutils
import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import org.kde.plasma.private.battery
import org.kde.plasma.private.batterymonitor
import org.kde.plasma.workspace.components as Workspace

PlasmoidItem {
    id: root

    readonly property alias batteries: batteries
    readonly property alias profiles: profiles
    readonly property string remaining: {
        const moving = batteries.state === BatteryControlModel.Charging || batteries.state === BatteryControlModel.Discharging;
        return moving && batteries.smoothedRemainingMsec > 0 ? KCoreAddons.Format.formatDuration(batteries.smoothedRemainingMsec, KCoreAddons.FormatTypes.HideSeconds) : "";
    }

    function stateText(state: int): string {
        switch (state) {
        case BatteryControlModel.Charging:
            return i18nc("@info:status of a battery", "Charging");
        case BatteryControlModel.Discharging:
            return i18nc("@info:status of a battery", "Discharging");
        case BatteryControlModel.FullyCharged:
            return i18nc("@info:status of a battery", "Fully charged");
        }
        return i18nc("@info:status of a battery", "Not charging");
    }

    BatteryControlModel {
        id: batteries
    }
    PowerProfilesControl {
        id: profiles
        isSilent: true
    }

    Plasmoid.title: batteries.hasBatteries ? i18nc("@title", "Power & Battery") : i18nc("@title", "Power")
    Plasmoid.icon: batteries.hasBatteries ? "battery-full-symbolic" : "speedometer-symbolic"
    Plasmoid.backgroundHints: PlasmaCore.Types.DefaultBackground | PlasmaCore.Types.ConfigurableBackground
    switchWidth: Kirigami.Units.gridUnit * 9
    switchHeight: Kirigami.Units.gridUnit * 4
    toolTipMainText: batteries.hasCumulative ? i18nc("@info:tooltip", "Battery at %1%", batteries.percent) : Plasmoid.title
    toolTipSubText: !batteries.hasCumulative ? "" : remaining ? i18nc("@info:tooltip %1 is charging or discharging, %2 a time", "%1, %2 left", stateText(batteries.state), remaining) : stateText(batteries.state)

    Plasmoid.contextualActions: [
        PlasmaCore.Action {
            text: i18nc("@action:inmenu", "Configure Power Management…")
            icon.name: "configure"
            visible: KAuthorized.authorizeControlModule("kcm_powerdevilprofilesconfig")
            onTriggered: KCMLauncher.openSystemSettings("kcm_powerdevilprofilesconfig")
        }
    ]

    compactRepresentation: MouseArea {
        property bool wasExpanded: false

        activeFocusOnTab: true
        hoverEnabled: true
        onPressed: wasExpanded = root.expanded
        onClicked: root.expanded = !wasExpanded
        Keys.onReturnPressed: root.expanded = !root.expanded
        Keys.onSpacePressed: root.expanded = !root.expanded

        Accessible.role: Accessible.Button
        Accessible.name: root.toolTipMainText
        Accessible.description: root.toolTipSubText

        Workspace.BatteryIcon {
            anchors.fill: parent
            visible: root.batteries.hasCumulative
            active: parent.containsMouse
            hasBattery: true
            percent: root.batteries.percent
            pluggedIn: root.batteries.pluggedIn
        }
        Kirigami.Icon {
            anchors.fill: parent
            visible: !root.batteries.hasCumulative
            active: parent.containsMouse
            source: Plasmoid.icon
        }
    }

    fullRepresentation: Overview {
        applet: root
        Layout.minimumWidth: Kirigami.Units.gridUnit * 10
        Layout.minimumHeight: Kirigami.Units.gridUnit * 4
        Layout.preferredWidth: Kirigami.Units.gridUnit * 25
        Layout.preferredHeight: Math.max(Kirigami.Units.gridUnit * 4, implicitHeight)
    }
}
