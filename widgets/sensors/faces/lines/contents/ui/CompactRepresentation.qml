/*
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

import QtQuick

import org.kde.ksysguard.faces as Faces

Faces.CompactSensorFace {
    id: root

    contentItem: Lines {
        controller: root.controller
        showScale: false
    }
}
