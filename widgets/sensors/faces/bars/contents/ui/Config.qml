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
}
