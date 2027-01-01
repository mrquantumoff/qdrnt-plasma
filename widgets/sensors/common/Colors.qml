/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.ksysguard.sensors as Sensors
import org.kde.quickcharts as Charts

// The colours of a face: the accent for the first sensor and greys for the others, unless the user
// has chosen them, and a warning colour for a sensor that is above its limit
Item {
    id: root

    required property var controller

    readonly property var config: controller.faceConfiguration
    readonly property var ids: controller.highPrioritySensorIds
    readonly property Charts.ArraySource source: Charts.ArraySource {
        array: root.colors
    }

    readonly property color accent: Kirigami.Theme.highlightColor
    readonly property color grey: Kirigami.ColorUtils.linearInterpolation(Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.6)
    readonly property color warning: Kirigami.Theme.neutralTextColor
    readonly property color critical: Kirigami.Theme.negativeTextColor

    readonly property var colors: {
        const result = [];
        for (let i = 0; i < ids.length; ++i) {
            const limit = sensors.count > i ? sensors.objectAt(i)?.warning : undefined;
            result.push(limit ?? ownColor(i));
        }
        return result;
    }

    function ownColor(i: int): color {
        if (config.ownColors && controller.sensorColors[ids[i]]) {
            return controller.sensorColors[ids[i]];
        }
        return [accent, grey][i] ?? Kirigami.ColorUtils.linearInterpolation(accent, grey, ((i - 1) * 0.618) % 1);
    }

    // the colour for a value of this sensor, or undefined while it is below its limits
    function warningFor(sensor: var): var {
        const range = sensor.maximum - sensor.minimum;
        const percent = range > 0 ? (sensor.value - sensor.minimum) / range * 100 : NaN;
        if (config.criticalThreshold > 0 && percent >= config.criticalThreshold) {
            return root.critical;
        }
        if (config.warningThreshold > 0 && percent >= config.warningThreshold) {
            return root.warning;
        }
        return undefined;
    }

    Instantiator {
        id: sensors
        model: root.config.criticalThreshold > 0 || root.config.warningThreshold > 0 ? root.ids : []
        delegate: Sensors.Sensor {
            required property string modelData
            sensorId: modelData
            updateRateLimit: root.controller.updateRateLimit
            readonly property var warning: root.warningFor(this)
        }
    }
}
