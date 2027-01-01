/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3

// The first alert, which opens all of them
T.Button {
    id: root

    required property var alerts
    readonly property color tone: alerts[0]?.severe ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.neutralTextColor

    text: alerts[0]?.title ?? ""
    hoverEnabled: true
    implicitWidth: implicitContentWidth + leftPadding + rightPadding
    implicitHeight: implicitContentHeight + topPadding + bottomPadding
    leftPadding: Kirigami.Units.largeSpacing
    rightPadding: Kirigami.Units.largeSpacing
    topPadding: Kirigami.Units.smallSpacing * 1.5
    bottomPadding: topPadding

    background: Rectangle {
        radius: 10
        color: Qt.alpha(root.tone, root.hovered || root.visualFocus ? 0.28 : 0.18)
        border.width: 1
        border.color: Qt.alpha(root.tone, 0.35)
    }

    contentItem: RowLayout {
        spacing: Kirigami.Units.largeSpacing

        Kirigami.Icon {
            implicitWidth: Kirigami.Units.iconSizes.small
            implicitHeight: implicitWidth
            source: "data-warning-symbolic"
            isMask: true
            color: root.tone
        }
        PC3.Label {
            Layout.fillWidth: true
            text: root.text
            textFormat: Text.PlainText
            font.weight: Font.DemiBold
            elide: Text.ElideRight
        }
        PC3.Label {
            visible: root.alerts.length > 1
            text: i18nc("@label this many other alerts", "+%1", root.alerts.length - 1)
            textFormat: Text.PlainText
            opacity: 0.7
        }
        Kirigami.Icon {
            implicitWidth: Kirigami.Units.iconSizes.small
            implicitHeight: implicitWidth
            source: LayoutMirroring.enabled ? "go-next-rtl-symbolic" : "go-next-symbolic"
        }
    }
}
