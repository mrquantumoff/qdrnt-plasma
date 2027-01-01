/*
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.ksysguard.faces as Faces

Faces.SensorFace {
    id: root

    readonly property bool wide: width > Kirigami.Units.gridUnit * 11

    Layout.minimumWidth: Kirigami.Units.gridUnit * 6
    Layout.minimumHeight: Kirigami.Units.gridUnit * 6
    Layout.preferredWidth: Kirigami.Units.gridUnit * 17
    Layout.preferredHeight: Kirigami.Units.gridUnit * 7.5

    contentItem: ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        FaceTitle {
            controller: root.controller
        }

        RowLayout {
            spacing: Kirigami.Units.gridUnit

            Ring {
                id: ring
                Layout.fillHeight: true
                Layout.fillWidth: !values.visible
                Layout.preferredWidth: values.visible ? Math.min(height, root.width * 0.42) : -1
                controller: root.controller
            }

            ColumnLayout {
                id: values

                visible: root.wide && root.controller.faceConfiguration.showLegend
                Layout.alignment: Qt.AlignVCenter
                spacing: Kirigami.Units.smallSpacing

                Repeater {
                    model: root.controller.highPrioritySensorIds
                    ValueRow {
                        required property string modelData
                        required property int index
                        controller: root.controller
                        sensorId: modelData
                        mark: root.controller.highPrioritySensorIds.length > 1 ? ring.colors.colors[index] : "transparent"
                        valueColor: ring.colors.warningFor(sensor)
                    }
                }
                Repeater {
                    model: root.controller.lowPrioritySensorIds
                    ValueRow {
                        required property string modelData
                        controller: root.controller
                        sensorId: modelData
                    }
                }
            }
        }
    }
}
