/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3

PC3.Label {
    leftPadding: Kirigami.Units.smallSpacing * 2
    rightPadding: leftPadding
    topPadding: Kirigami.Units.smallSpacing * 2
    bottomPadding: Kirigami.Units.smallSpacing
    opacity: 0.6
    elide: Text.ElideRight
    textFormat: Text.PlainText
    font.pointSize: Kirigami.Theme.smallFont.pointSize
    font.weight: Font.DemiBold
    font.capitalization: Font.AllUppercase
    font.letterSpacing: 0.8

    Accessible.role: Accessible.Heading
}
