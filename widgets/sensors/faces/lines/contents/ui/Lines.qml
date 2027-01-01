/*
    SPDX-FileCopyrightText: 2019 Marco Martin <mart@kde.org>
    SPDX-FileCopyrightText: 2019 Arjen Hiemstra <ahiemstra@heimr.nl>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

import QtQuick
import QtQuick.Controls as QQC2
import QtQml

import org.kde.kirigami as Kirigami
import org.kde.ksysguard.formatter as Formatter
import org.kde.ksysguard.sensors as Sensors
import org.kde.quickcharts as Charts
import org.kde.quickcharts.controls as ChartControls

Item {
    id: root

    required property var controller
    property alias colors: colors
    property bool showScale: true

    readonly property var config: controller.faceConfiguration
    readonly property int history: config.historyAmount

    Colors {
        id: colors
        controller: root.controller
    }

    Sensors.SensorDataModel {
        id: sensors
        sensors: root.controller.highPrioritySensorIds
        updateRateLimit: root.controller.updateRateLimit
        readonly property int unit: ready ? headerData(0, Qt.Horizontal, Sensors.SensorDataModel.Unit) ?? 0 : 0
    }

    // one line, at a round number in the upper half
    property real highest: 1
    readonly property real step: {
        const unit = sensors.unit;
        const base = [Formatter.Units.UnitByte, Formatter.Units.UnitByteRate].includes(unit) ? 1024 : 1000;
        const order = Math.pow(base, Math.max(0, Math.floor(Math.log(highest * 0.75) / Math.log(base))));
        const steps = [1, 2, 5, 10, 20, 50, 100, 200, 500, 1000];
        return (steps.filter(step => step * order <= highest * 0.8).pop() ?? 0) * order;
    }

    Rectangle {
        y: Math.round(root.height * (1 - root.step / root.highest))
        width: chart.width
        height: 1
        color: Qt.alpha(Kirigami.Theme.textColor, 0.16)
        // of an item that isn't visible no child is, so the label can't be asked
        visible: root.showScale && root.config.showYAxisLabels && root.step > 0

        QQC2.Label {
            id: scale
            x: parent.width + Kirigami.Units.smallSpacing * 2
            anchors.verticalCenter: parent.verticalCenter
            text: Formatter.Formatter.formatValueShowNull(root.step, sensors.unit).replace(/[.,]0+(?=\D|$)/, "")
            textFormat: Text.PlainText
            font: Kirigami.Theme.smallFont
            opacity: 0.66
        }
    }

    // the range of the chart is not readable in another way
    ChartControls.AxisLabels {
        opacity: 0
        height: parent.height
        direction: ChartControls.AxisLabels.VerticalBottomTop
        source: Charts.ChartAxisSource {
            chart: chart
            axis: Charts.ChartAxisSource.YAxis
            itemCount: 2
        }
        delegate: Item {
            readonly property real end: Number(ChartControls.AxisLabels.label)
            readonly property bool last: ChartControls.AxisLabels.index === 1
            onEndChanged: if (last) root.highest = Math.max(1, end)
            onLastChanged: if (last) root.highest = Math.max(1, end)
        }
    }

    Charts.LineChart {
        id: chart

        anchors.fill: parent
        anchors.rightMargin: root.showScale && root.config.showYAxisLabels ? Kirigami.Units.gridUnit * 4 : 0

        direction: Charts.XYChart.ZeroAtEnd
        lineWidth: 1.5
        fillOpacity: root.config.lineChartFillOpacity / 100
        interpolate: root.config.lineChartSmooth
        yRange {
            from: root.config.rangeFromY * root.config.rangeFromYMultiplier
            to: root.config.rangeToY * root.config.rangeToYMultiplier
            automatic: root.config.rangeAutoY
        }
        colorSource: colors.source

        Instantiator {
            model: sensors.sensors
            delegate: Charts.HistoryProxySource {
                id: source

                required property int index
                readonly property int sensorInterval: root.controller.updateRateLimit > 0 ? root.controller.updateRateLimit
                    : sensors.ready ? sensors.headerData(index, Qt.Horizontal, Sensors.SensorDataModel.UpdateInterval) ?? 0 : 0

                source: Charts.ModelSource {
                    model: sensors
                    column: source.index
                    roleName: "Value"
                }
                interval: sensorInterval > 0 ? Math.max(sensorInterval, Math.ceil(root.history * 1000 / 2000)) : 0
                maximumHistory: interval > 0 ? root.history * 1000 / interval : 0
                fillMode: Charts.HistoryProxySource.FillFromEnd
            }
            onObjectAdded: (index, object) => chart.insertValueSource(index, object)
            onObjectRemoved: (index, object) => chart.removeValueSource(object)
        }
    }
}
