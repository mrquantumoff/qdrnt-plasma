/*
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.ksysguard.faces as Faces

Faces.SensorFace {
    id: root

    Layout.minimumWidth: Kirigami.Units.gridUnit * 8
    Layout.minimumHeight: Kirigami.Units.gridUnit * 6
    Layout.preferredWidth: Kirigami.Units.gridUnit * 22
    Layout.preferredHeight: Kirigami.Units.gridUnit * 10

    contentItem: ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        FaceTitle {
            controller: root.controller
        }

        Lines {
            id: lines
            Layout.fillWidth: true
            Layout.fillHeight: true
            controller: root.controller
            showScale: root.width > Kirigami.Units.gridUnit * 14
        }

        GridLayout {
            Layout.fillWidth: true
            visible: root.controller.faceConfiguration.showLegend
            columns: root.width > Kirigami.Units.gridUnit * 16 ? 2 : 1
            uniformCellWidths: true
            columnSpacing: Kirigami.Units.gridUnit
            rowSpacing: Kirigami.Units.smallSpacing

            Repeater {
                model: root.controller.highPrioritySensorIds
                ValueRow {
                    required property string modelData
                    required property int index
                    controller: root.controller
                    sensorId: modelData
                    mark: lines.colors.colors[index] ?? "transparent"
                    valueColor: lines.colors.warningFor(sensor)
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
