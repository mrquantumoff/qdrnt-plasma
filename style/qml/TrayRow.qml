/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3

// A slider in the overview of the system tray, with a button before it and the way to its page after it
Rectangle {
    id: root

    property alias icon: button.icon
    property alias button: button
    property alias slider: slider
    property string name
    property string page
    property real value
    property real to: 1
    property bool quiet: false
    property bool toggles: true

    signal clicked()
    signal moved(value: real)
    signal opened()

    Layout.fillWidth: true
    implicitHeight: Math.round(Kirigami.Units.gridUnit * 2.4)
    radius: 12
    color: Qt.alpha(Kirigami.Theme.textColor, 0.08)
    border.width: 1
    border.color: Qt.alpha(Kirigami.Theme.textColor, 0.13)

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: Kirigami.Units.smallSpacing
        anchors.rightMargin: Kirigami.Units.smallSpacing
        spacing: Kirigami.Units.smallSpacing

        PC3.ToolButton {
            id: button
            visible: root.toggles
            display: PC3.AbstractButton.IconOnly
            onClicked: root.clicked()

            PC3.ToolTip.text: text
            PC3.ToolTip.visible: hovered && text !== ""
            PC3.ToolTip.delay: Kirigami.Units.toolTipDelay
        }
        // the same place for an icon that does nothing
        Item {
            visible: !root.toggles
            implicitWidth: button.implicitWidth
            implicitHeight: button.implicitHeight

            Kirigami.Icon {
                anchors.centerIn: parent
                width: Kirigami.Units.iconSizes.smallMedium
                height: width
                source: root.icon.name
            }
        }
        PC3.Slider {
            id: slider

            Layout.fillWidth: true
            from: 0
            to: root.to
            // Plasma's slider has marks under it when there are 20 steps or fewer
            stepSize: root.to / 40
            snapMode: PC3.Slider.NoSnap
            opacity: root.quiet ? 0.5 : 1
            Accessible.name: root.name
            onMoved: root.moved(value)

            PC3.ToolTip.text: root.name + " " + Math.round(value / root.to * 100) + "%"
            PC3.ToolTip.visible: hovered && !pressed
            PC3.ToolTip.delay: Kirigami.Units.toolTipDelay

            Binding {
                target: slider
                property: "value"
                value: root.value
                when: !slider.pressed
                restoreMode: Binding.RestoreNone
            }
        }
        PC3.ToolButton {
            text: root.page
            display: PC3.AbstractButton.IconOnly
            implicitWidth: implicitHeight
            onClicked: root.opened()

            Chevron {
                anchors.centerIn: parent
                opacity: 0.66
            }

            PC3.ToolTip.text: text
            PC3.ToolTip.visible: hovered
            PC3.ToolTip.delay: Kirigami.Units.toolTipDelay
        }
    }
}
