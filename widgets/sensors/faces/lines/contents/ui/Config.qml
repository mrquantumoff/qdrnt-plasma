/*
    SPDX-FileCopyrightText: 2019 Marco Martin <mart@kde.org>
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.ksysguard.faces as Faces

Kirigami.FormLayout {
    id: root

    property alias cfg_showLegend: legend.checked
    property alias cfg_ownColors: ownColors.checked
    property alias cfg_warningThreshold: warning.value
    property alias cfg_criticalThreshold: critical.value
    property alias cfg_showYAxisLabels: scale.checked
    property alias cfg_lineChartSmooth: smooth.checked
    property alias cfg_lineChartFillOpacity: fill.value
    property alias cfg_historyAmount: history.value
    property alias cfg_rangeAutoY: rangeAuto.checked
    property alias cfg_rangeFromY: rangeFrom.value
    property alias cfg_rangeFromYUnit: rangeFrom.unit
    property alias cfg_rangeFromYMultiplier: rangeFrom.multiplier
    property alias cfg_rangeToY: rangeTo.value
    property alias cfg_rangeToYUnit: rangeTo.unit
    property alias cfg_rangeToYMultiplier: rangeTo.multiplier

    component Limit: Faces.SuffixSpinBox {
        Layout.preferredWidth: Kirigami.Units.gridUnit * 10
        to: 100
        stepSize: 5
        spacing: 0
        suffix: value > 0 ? i18nc("percent suffix", "%") : ""
        textFromValue: (value, locale) => value > 0 ? value.toString() : i18nc("@item no limit", "Never")
        valueFromText: (text, locale) => parseInt(text) || 0
    }

    Limit {
        id: warning
        Kirigami.FormData.label: i18nc("@label:spinbox", "Warning colour above:")
    }
    Limit {
        id: critical
        Kirigami.FormData.label: i18nc("@label:spinbox", "Red above:")
    }
    QQC2.CheckBox {
        id: legend
        text: i18nc("@option:check", "Show the values")
    }
    QQC2.CheckBox {
        id: ownColors
        text: i18nc("@option:check", "Use the colours chosen for the sensors instead of the accent colour")
    }
    QQC2.CheckBox {
        id: scale
        text: i18nc("@option:check", "Show the scale")
    }
    QQC2.CheckBox {
        id: smooth
        text: i18nc("@option:check", "Smooth lines")
    }
    Faces.SuffixSpinBox {
        id: fill
        Kirigami.FormData.label: i18nc("@label:spinbox", "Fill opacity:")
        Layout.preferredWidth: Kirigami.Units.gridUnit * 10
        to: 100
        spacing: 0
        suffix: i18nc("percent suffix", "%")
    }
    QQC2.SpinBox {
        id: history
        Kirigami.FormData.label: i18nc("@label:spinbox", "Seconds to show:")
        Layout.preferredWidth: Kirigami.Units.gridUnit * 10
        from: 10
        to: 3600
        stepSize: 10
    }

    QQC2.CheckBox {
        id: rangeAuto
        text: i18nc("@option:check", "Automatic data range")
    }
    Faces.SensorRangeSpinBox {
        id: rangeFrom
        Kirigami.FormData.label: i18nc("@label:spinbox data range", "From:")
        Layout.preferredWidth: Kirigami.Units.gridUnit * 10
        enabled: !rangeAuto.checked
        sensors: controller.highPrioritySensorIds
    }
    Faces.SensorRangeSpinBox {
        id: rangeTo
        Kirigami.FormData.label: i18nc("@label:spinbox data range", "To:")
        Layout.preferredWidth: Kirigami.Units.gridUnit * 10
        enabled: !rangeAuto.checked
        sensors: controller.highPrioritySensorIds
    }
}
