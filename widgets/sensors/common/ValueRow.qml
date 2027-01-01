/*
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.ksysguard.sensors as Sensors

// The name of a sensor, and its value at the other end of the row
RowLayout {
    id: root

    required property var controller
    required property string sensorId
    property color mark: "transparent" // the colour of its line in the chart
    property var valueColor: undefined
    readonly property alias sensor: sensor

    Layout.fillWidth: true
    spacing: Kirigami.Units.smallSpacing * 2

    Sensors.Sensor {
        id: sensor
        sensorId: root.sensorId
        updateRateLimit: root.controller.updateRateLimit
    }

    Rectangle {
        Layout.preferredWidth: Kirigami.Units.smallSpacing * 2
        Layout.preferredHeight: 2
        radius: 1
        color: root.mark
        visible: root.mark.a > 0
    }
    QQC2.Label {
        Layout.fillWidth: true
        Layout.minimumWidth: 0
        text: root.controller.sensorLabels[root.sensorId] || sensor.shortName || sensor.name || ""
        textFormat: Text.PlainText
        elide: Text.ElideRight
        opacity: 0.66
    }
    QQC2.Label {
        text: sensor.formattedValue ?? ""
        textFormat: Text.PlainText
        color: root.valueColor ?? Kirigami.Theme.textColor
        font.weight: Font.DemiBold
        font.features: ({tnum: 1})
    }
}
