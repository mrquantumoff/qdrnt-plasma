/*
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.ksysguard.faces as Faces
import org.kde.ksysguard.sensors as Sensors

Faces.CompactSensorFace {
    id: root

    contentItem: RowLayout {
        spacing: 2

        Colors {
            id: colors
            controller: root.controller
        }

        Repeater {
            model: root.controller.highPrioritySensorIds

            Rectangle {
                id: bar

                required property string modelData

                Layout.fillHeight: true
                Layout.fillWidth: true
                Layout.maximumWidth: 6
                Layout.alignment: Qt.AlignHCenter
                radius: width / 2
                color: Qt.alpha(Kirigami.Theme.textColor, 0.16)

                Sensors.Sensor {
                    id: sensor
                    sensorId: bar.modelData
                    updateRateLimit: root.controller.updateRateLimit
                }
                Rectangle {
                    anchors.bottom: parent.bottom
                    width: parent.width
                    height: Math.max(width, parent.height * Math.min(1, (sensor.value - sensor.minimum) / (sensor.maximum - sensor.minimum) || 0))
                    radius: parent.radius
                    color: colors.warningFor(sensor) ?? Kirigami.Theme.highlightColor
                }
            }
        }
    }
}
