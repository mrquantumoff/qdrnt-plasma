/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Templates as T

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3

// The main button: a disc in the accent colour
T.Button {
    id: root

    implicitWidth: Kirigami.Units.iconSizes.large
    implicitHeight: implicitWidth
    hoverEnabled: true
    opacity: enabled ? 1 : 0.4

    background: Rectangle {
        radius: width / 2
        color: root.down ? Qt.darker(Kirigami.Theme.highlightColor, 1.15) : root.hovered ? Qt.lighter(Kirigami.Theme.highlightColor, 1.1) : Kirigami.Theme.highlightColor

        Rectangle {
            anchors.fill: parent
            anchors.margins: -3
            radius: width / 2
            color: "transparent"
            border.width: 2
            border.color: Kirigami.Theme.highlightColor
            visible: root.visualFocus
        }
    }
    contentItem: Item {
        Kirigami.Icon {
            anchors.centerIn: parent
            width: Kirigami.Units.iconSizes.smallMedium
            height: width
            source: root.icon.name
            isMask: true
            color: Kirigami.Theme.highlightedTextColor
        }
    }

    // a tooltip that is waiting to appear keeps the text from before the click
    property bool used: false
    onClicked: used = true
    onHoveredChanged: used = false
    PC3.ToolTip.text: text
    PC3.ToolTip.visible: hovered && !used
    PC3.ToolTip.delay: Kirigami.Units.toolTipDelay
}
