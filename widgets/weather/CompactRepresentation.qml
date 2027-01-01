/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid

MouseArea {
    id: root

    required property var applet

    readonly property bool vertical: Plasmoid.formFactor === PlasmaCore.Types.Vertical
    readonly property bool inTray: Plasmoid.containmentDisplayHints & PlasmaCore.Types.ContainmentDrawsPlasmoidHeading
    readonly property bool showTemperature: applet.config.showTemperature && applet.weather.temperature !== "" && !inTray

    Layout.minimumWidth: vertical || inTray ? 0 : row.implicitWidth
    Layout.maximumWidth: vertical || inTray ? Infinity : Layout.minimumWidth
    Layout.minimumHeight: vertical && !inTray ? row.implicitHeight : 0

    hoverEnabled: true
    activeFocusOnTab: true
    onClicked: applet.expanded = !applet.expanded
    Keys.onReturnPressed: applet.expanded = !applet.expanded
    Keys.onSpacePressed: applet.expanded = !applet.expanded

    Accessible.role: Accessible.Button
    Accessible.name: applet.toolTipMainText
    Accessible.description: applet.toolTipSubText

    GridLayout {
        id: row

        anchors.centerIn: parent
        flow: root.vertical ? GridLayout.TopToBottom : GridLayout.LeftToRight
        columnSpacing: Kirigami.Units.smallSpacing
        rowSpacing: 0

        Kirigami.Icon {
            Layout.alignment: Qt.AlignCenter
            implicitWidth: Kirigami.Units.iconSizes.roundedIconSize(root.vertical ? root.width : root.inTray ? Math.min(root.width, root.height) : root.height)
            implicitHeight: implicitWidth
            source: Plasmoid.icon
            active: root.containsMouse

            Rectangle {
                anchors.right: parent.right
                anchors.top: parent.top
                width: Math.round(parent.width / 3)
                height: width
                radius: width / 2
                visible: root.applet.weather.alerts.length > 0
                color: root.applet.weather.alerts[0]?.severe ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.neutralTextColor
            }
        }

        PC3.Label {
            Layout.alignment: Qt.AlignCenter
            visible: root.showTemperature
            text: root.applet.weather.temperature
            textFormat: Text.PlainText
            font.features: ({"tnum": 1})
        }
    }
}
