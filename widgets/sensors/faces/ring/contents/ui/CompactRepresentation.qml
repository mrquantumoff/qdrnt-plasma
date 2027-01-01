/*
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.ksysguard.faces as Faces

Faces.CompactSensorFace {
    id: root

    Layout.preferredWidth: horizontalFormFactor ? Math.min(Math.max(height, Layout.minimumWidth), Layout.maximumWidth) : -1

    contentItem: Ring {
        controller: root.controller
        thickness: Math.max(2, Math.min(width, height) * 0.12)
    }
}
