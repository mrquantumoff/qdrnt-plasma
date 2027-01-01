/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Controls as QQC2

import org.kde.kcmutils as KCM
import org.kde.kirigami as Kirigami

KCM.SimpleKCM {
    property alias cfg_showSeconds: showSeconds.checked

    Kirigami.FormLayout {
        QQC2.CheckBox {
            id: showSeconds
            Kirigami.FormData.label: i18nc("@label", "Show:")
            text: i18nc("@option:check", "Seconds")
        }
    }
}
