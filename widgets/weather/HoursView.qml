/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3

// As many of the next hours as there is room for
Item {
    id: root

    property var hours: []
    property int step: 3

    readonly property int count: Math.max(3, Math.min(8, Math.floor(width / (Kirigami.Units.gridUnit * 3))))

    implicitHeight: row.implicitHeight

    Row {
        id: row
        anchors.verticalCenter: parent.verticalCenter

        Repeater {
            model: root.hours.filter((hour, i) => i % root.step === 0).slice(0, root.count)

            ColumnLayout {
                id: hour

                required property var modelData

                width: root.width / root.count
                spacing: Kirigami.Units.smallSpacing
                Accessible.role: Accessible.StaticText
                Accessible.name: i18nc("@info:whatsthis the weather at a time", "%1: %2, %3", modelData.time, modelData.temperature, modelData.condition)

                PC3.Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: hour.modelData.time
                    textFormat: Text.PlainText
                    font: Kirigami.Theme.smallFont
                    opacity: 0.7
                }
                Kirigami.Icon {
                    Layout.alignment: Qt.AlignHCenter
                    implicitWidth: Kirigami.Units.iconSizes.smallMedium
                    implicitHeight: implicitWidth
                    source: hour.modelData.icon
                }
                PC3.Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: hour.modelData.temperature
                    textFormat: Text.PlainText
                    font.weight: Font.DemiBold
                    font.features: ({"tnum": 1})
                }
            }
        }
    }
}
