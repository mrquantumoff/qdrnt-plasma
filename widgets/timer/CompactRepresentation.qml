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
    readonly property bool showTime: applet.config.showTime && (applet.active || applet.timerPaused || applet.elapsed > 0)

    Layout.minimumWidth: vertical ? 0 : row.implicitWidth
    Layout.maximumWidth: vertical ? Infinity : Layout.minimumWidth
    Layout.minimumHeight: vertical ? row.implicitHeight : 0

    hoverEnabled: true
    acceptedButtons: Qt.LeftButton | Qt.MiddleButton
    activeFocusOnTab: true

    Accessible.role: Accessible.Button
    Accessible.name: applet.toolTipMainText
    Accessible.description: applet.toolTipSubText

    Keys.onSpacePressed: applet.toggle()
    Keys.onReturnPressed: applet.expanded = !applet.expanded
    onClicked: mouse => mouse.button === Qt.MiddleButton ? applet.toggle() : applet.expanded = !applet.expanded

    GridLayout {
        id: row

        anchors.centerIn: parent
        flow: root.vertical ? GridLayout.TopToBottom : GridLayout.LeftToRight
        columnSpacing: Kirigami.Units.smallSpacing
        rowSpacing: 0

        Kirigami.Icon {
            readonly property int size: Kirigami.Units.iconSizes.roundedIconSize(Math.min(root.width, root.height))

            Layout.alignment: Qt.AlignCenter
            implicitWidth: root.vertical ? size : Kirigami.Units.iconSizes.roundedIconSize(root.height)
            implicitHeight: implicitWidth
            source: root.applet.active || !root.showTime ? Plasmoid.icon : "chronometer-pause-symbolic"
            active: root.containsMouse
        }

        PC3.Label {
            id: label

            // as wide as the widest digits, so the panel doesn't move every second
            Layout.minimumWidth: root.vertical ? 0 : implicitWidth
            Layout.maximumWidth: root.vertical ? root.width : Infinity
            Layout.alignment: Qt.AlignCenter
            visible: root.showTime
            text: root.applet.text(root.applet.seconds)
            textFormat: Text.PlainText
            font.features: ({"tnum": 1})
            fontSizeMode: root.vertical ? Text.HorizontalFit : Text.FixedSize
            minimumPointSize: 6
        }
    }
}
