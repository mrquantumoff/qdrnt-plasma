/*
    SPDX-License-Identifier: LGPL-2.0-or-later
*/

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

QQC2.Label {
    required property var controller

    Layout.fillWidth: true
    visible: controller.showTitle && text.length > 0
    text: controller.title
    textFormat: Text.PlainText
    elide: Text.ElideRight
    font.weight: Font.DemiBold
    Accessible.role: Accessible.Heading
}
