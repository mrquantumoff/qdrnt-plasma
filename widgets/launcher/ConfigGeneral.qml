/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Controls as QQC2

import org.kde.config as KConfig
import org.kde.iconthemes as KIconThemes
import org.kde.kcmutils as KCM
import org.kde.kirigami as Kirigami

import "code/tools.js" as Tools

KCM.SimpleKCM {
    id: root

    property alias cfg_menuLabel: label.text
    property string cfg_icon
    property alias cfg_highlightNewlyInstalledApps: highlight.checked

    // There is always an icon if there is no text
    onCfg_menuLabelChanged: if (!cfg_menuLabel && !cfg_icon) {
        cfg_icon = Tools.defaultIconName
    }

    KIconThemes.IconDialog {
        id: iconDialog
        onAccepted: root.cfg_icon = iconName || Tools.defaultIconName
    }

    Kirigami.FormLayout {
        QQC2.Button {
            Kirigami.FormData.label: i18nc("@label prefix for icon-only button", "Icon:")
            icon.name: root.cfg_icon
            icon.width: Kirigami.Units.iconSizes.large
            icon.height: Kirigami.Units.iconSizes.large
            display: QQC2.AbstractButton.IconOnly
            text: i18nc("@action:button", "Choose the icon of the launcher")
            onClicked: iconDialog.open()
        }
        QQC2.Button {
            icon.name: "edit-clear"
            text: i18nc("@action:button", "Reset to default icon")
            enabled: root.cfg_icon !== Tools.defaultIconName
            onClicked: root.cfg_icon = Tools.defaultIconName
        }
        QQC2.TextField {
            id: label
            Kirigami.FormData.label: i18nc("@label:textbox", "Text label:")
            placeholderText: i18nc("@info:placeholder", "Type here to add a text label")
        }
        QQC2.CheckBox {
            id: highlight
            text: i18nc("@option:check", "Highlight newly-installed applications")
        }
        QQC2.Button {
            enabled: KConfig.KAuthorized.authorizeControlModule("kcm_plasmasearch")
            icon.name: "settings-configure"
            text: i18nc("@action:button opens plasmasearch kcm", "Configure Search Plugins…")
            onClicked: KCM.KCMLauncher.openSystemSettings("kcm_plasmasearch")
        }
    }
}
