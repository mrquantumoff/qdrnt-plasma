/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtCore
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Dialogs
import QtQuick.Layouts

import org.kde.kcmutils as KCM
import org.kde.kirigami as Kirigami

KCM.SimpleKCM {
    id: root

    property alias cfg_size: size.value
    property string cfg_picture
    property alias cfg_showNumbers: showNumbers.checked

    Kirigami.FormLayout {
        QQC2.SpinBox {
            id: size
            Kirigami.FormData.label: i18nc("@label:spinbox", "Pieces in a row:")
            from: 3
            to: 6
        }
        RowLayout {
            Kirigami.FormData.label: i18nc("@label", "Picture:")

            QQC2.Button {
                icon.name: "document-open-symbolic"
                text: root.cfg_picture ? decodeURIComponent(root.cfg_picture.split("/").pop()) : i18nc("@action:button", "Choose…")
                onClicked: dialog.open()
            }
            QQC2.Button {
                icon.name: "edit-clear-symbolic"
                text: i18nc("@action:button", "No Picture")
                display: QQC2.AbstractButton.IconOnly
                visible: root.cfg_picture !== ""
                onClicked: root.cfg_picture = ""

                QQC2.ToolTip.text: text
                QQC2.ToolTip.visible: hovered
            }
        }
        QQC2.CheckBox {
            id: showNumbers
            enabled: root.cfg_picture !== ""
            text: i18nc("@option:check", "Numbers on the picture")
        }
    }

    FileDialog {
        id: dialog
        title: i18nc("@title:window", "Choose a Picture")
        currentFolder: StandardPaths.standardLocations(StandardPaths.PicturesLocation)[0] ?? ""
        nameFilters: [i18nc("@item:inlistbox name of a file filter", "Pictures") + " (*.png *.jpg *.jpeg *.webp *.avif *.jxl *.bmp *.gif *.svg *.svgz)"]
        onAccepted: root.cfg_picture = selectedFile
    }
}
