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
    Layout.minimumHeight: contentItem.implicitHeight
    Layout.preferredWidth: Kirigami.Units.gridUnit * 17
    Layout.preferredHeight: contentItem.implicitHeight

    contentItem: ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        FaceTitle {
            controller: root.controller
        }

        Colors {
            id: colors
            controller: root.controller
        }

        Repeater {
            model: root.controller.highPrioritySensorIds

            ColumnLayout {
                id: bar

                required property string modelData
                required property int index

                spacing: Kirigami.Units.smallSpacing

                ValueRow {
                    id: row
                    controller: root.controller
                    sensorId: bar.modelData
                    valueColor: colors.warningFor(sensor)
                }
                Rectangle {
                    readonly property real range: row.sensor.maximum - row.sensor.minimum

                    Layout.fillWidth: true
                    implicitHeight: 4
                    radius: 2
                    color: Qt.alpha(Kirigami.Theme.textColor, 0.16)

                    Rectangle {
                        width: Math.max(parent.height, parent.width * Math.min(1, Math.max(0, (row.sensor.value - row.sensor.minimum) / parent.range || 0)))
                        height: parent.height
                        radius: parent.radius
                        color: row.valueColor ?? (root.controller.faceConfiguration.ownColors ? colors.colors[bar.index] : Kirigami.Theme.highlightColor)
                        Behavior on width {
                            NumberAnimation { duration: Kirigami.Units.longDuration; easing.type: Easing.InOutQuad }
                        }
                    }
                }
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

        Item {
            Layout.fillHeight: true
        }
    }
}
