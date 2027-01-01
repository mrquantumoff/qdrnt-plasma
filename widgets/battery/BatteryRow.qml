/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3
import org.kde.plasma.private.battery
import org.kde.plasma.workspace.components as Workspace

// A battery of this computer, or of a mouse or headset
RowLayout {
    id: root

    required property var applet
    required property var model

    readonly property bool known: model.PluggedIn && model.Percent >= 0

    Layout.fillWidth: true
    spacing: Kirigami.Units.largeSpacing

    component Fact: RowLayout {
        id: fact
        property string name
        property string value

        Layout.fillWidth: true
        visible: value !== ""

        PC3.Label {
            Layout.fillWidth: true
            text: fact.name
            textFormat: Text.PlainText
            elide: Text.ElideRight
            opacity: 0.66
        }
        PC3.Label {
            text: fact.value
            textFormat: Text.PlainText
            font.weight: Font.DemiBold
            font.features: ({tnum: 1})
        }
    }

    Workspace.BatteryIcon {
        Layout.alignment: Qt.AlignTop
        Layout.topMargin: Kirigami.Units.smallSpacing
        implicitWidth: Kirigami.Units.iconSizes.smallMedium
        implicitHeight: implicitWidth
        batteryType: root.model.Type
        percent: Math.max(0, root.model.Percent)
        hasBattery: root.known
        pluggedIn: root.applet.batteries.pluggedIn && root.model.IsPowerSupply
    }

    ColumnLayout {
        Layout.fillWidth: true
        spacing: 0

        RowLayout {
            Layout.fillWidth: true

            PC3.Label {
                Layout.fillWidth: true
                text: root.model.PrettyName
                textFormat: Text.PlainText
                elide: Text.ElideRight
            }
            PC3.Label {
                text: !root.model.PluggedIn ? i18nc("@info:status of a battery", "Not present") : root.known ? i18nc("@info charge of a battery", "%1%", root.model.Percent) : i18nc("@info:status charge of a battery", "Unknown")
                textFormat: Text.PlainText
                font.weight: Font.DemiBold
                font.features: ({tnum: 1})
            }
        }

        // the accent, and not the gradient of the theme's progress bars: nothing is being done here
        Rectangle {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.smallSpacing
            Layout.bottomMargin: Kirigami.Units.smallSpacing
            visible: root.known
            implicitHeight: 6
            radius: 3
            color: Qt.alpha(Kirigami.Theme.textColor, 0.18)

            Rectangle {
                width: Math.max(height, parent.width * Math.min(100, root.model.Percent) / 100)
                height: parent.height
                anchors.left: parent.left
                radius: 3
                visible: root.model.Percent > 0
                color: root.model.Percent <= 10 && root.model.ChargeState === BatteryControlModel.Discharging ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.highlightColor
            }
        }

        PC3.Label {
            Layout.fillWidth: true
            visible: root.known && (root.model.IsPowerSupply || root.model.ChargeState === BatteryControlModel.Charging)
            text: root.applet.stateText(root.model.ChargeState)
            textFormat: Text.PlainText
            elide: Text.ElideRight
            font: Kirigami.Theme.smallFont
            opacity: 0.66
        }

        Fact {
            Layout.topMargin: Kirigami.Units.smallSpacing
            name: root.model.ChargeState === BatteryControlModel.Charging ? i18nc("@label", "Time to Full") : i18nc("@label", "Remaining Time")
            value: root.model.IsPowerSupply ? root.applet.remaining : ""
        }
        Fact {
            name: i18nc("@label", "Battery Health")
            value: root.model.IsPowerSupply && root.model.Capacity > 0 ? i18nc("@info charge of a battery", "%1%", root.model.Capacity) : ""
        }
    }
}
