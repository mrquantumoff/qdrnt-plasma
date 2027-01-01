/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.ksysguard.faces as Faces

Faces.CompactSensorFace {
    Layout.minimumWidth: horizontalFormFactor ? height : defaultMinimumSize
    Layout.minimumHeight: verticalFormFactor ? width : defaultMinimumSize
    Layout.preferredWidth: Layout.minimumWidth
    Layout.preferredHeight: Layout.minimumHeight

    contentItem: Kirigami.Icon {
        source: "view-process-system-symbolic"
    }
}
