/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kirigami as Kirigami

// A value that follows `to` on a critically damped spring, as kwin/gestures/Spring.qml. Sent
// elsewhere on its way it keeps its speed, which a Behavior doesn't.
FrameAnimation {
    id: root

    property real to: 0
    property real value: to
    property real speed: 0
    // while this is off, the value is where it is told to be
    property bool moves: true

    // to 99 % of the way, 240 ms at an animation speed factor of 1
    property real time: Kirigami.Units.longDuration * 1.2 / 1000

    Component.onCompleted: value = to
    onToChanged: {
        if (!moves || time < 0.01) {
            stop();
            value = to;
            speed = 0;
        } else {
            start();
        }
    }
    onTriggered: {
        const omega = 6.638 / time;
        // after a stall, go on from where it was instead of skipping ahead
        const passed = Math.min(frameTime, 0.032);
        const decay = Math.exp(-omega * passed);
        let b = speed + omega * (value - to);
        if (b * (value - to) <= 0) {
            // sent somewhere nearer than its speed would take it: slow down instead of going past
            b = 0;
        }
        const offset = (value - to + b * passed) * decay;
        speed = b * decay - omega * offset;
        value = to + offset;
        if (Math.abs(offset) < 0.05 && Math.abs(speed) < 1) {
            stop();
            value = to;
            speed = 0;
        }
    }
}
