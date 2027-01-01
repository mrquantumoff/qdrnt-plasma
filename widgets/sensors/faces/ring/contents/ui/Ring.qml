/*
    SPDX-FileCopyrightText: 2019 Marco Martin <mart@kde.org>
    SPDX-FileCopyrightText: 2019 Arjen Hiemstra <ahiemstra@heimr.nl>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

import QtQuick
import QtQuick.Controls as QQC2

import org.kde.kirigami as Kirigami
import org.kde.ksysguard.sensors as Sensors
import org.kde.quickcharts as Charts

Item {
    id: root

    required property var controller
    property alias colors: colors
    property real thickness: Math.max(3, Math.min(width, height) * 0.075)

    readonly property var config: controller.faceConfiguration

    Colors {
        id: colors
        controller: root.controller
    }

    Charts.PieChart {
        anchors.centerIn: parent
        width: Math.min(parent.width, parent.height)
        height: width

        fromAngle: root.config.fromAngle
        toAngle: root.config.toAngle
        smoothEnds: root.config.smoothEnds
        thickness: root.thickness
        filled: false
        backgroundColor: Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.3)
        range {
            from: root.config.rangeFrom * root.config.rangeFromMultiplier
            to: root.config.rangeTo * root.config.rangeToMultiplier
            automatic: root.config.rangeAuto
        }
        valueSources: Charts.ModelSource {
            model: Sensors.SensorDataModel {
                sensors: root.controller.highPrioritySensorIds
                updateRateLimit: root.controller.updateRateLimit
            }
            roleName: "Value"
            indexColumns: true
        }
        colorSource: colors.source

        QQC2.Label {
            anchors.centerIn: parent
            width: parent.width - root.thickness * 3
            horizontalAlignment: Text.AlignHCenter
            visible: parent.width > Kirigami.Units.gridUnit * 1.5
            text: total.formattedValue?.replace(/([0-9]+)[.,][0-9]+(\s*%)/, "$1$2") ?? ""
            textFormat: Text.PlainText
            font.pixelSize: Math.max(7, Math.min(Kirigami.Units.gridUnit * 2, parent.width * 0.21))
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 6
            font.weight: Font.DemiBold
            font.features: ({tnum: 1})
        }
    }

    Sensors.Sensor {
        id: total
        sensorId: root.controller.totalSensors[0] ?? root.controller.highPrioritySensorIds[0] ?? ""
        updateRateLimit: root.controller.updateRateLimit
    }
}
