/*
    SPDX-FileCopyrightText: 2018 Aleix Pol Gonzalez <aleixpol@kde.org>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import org.kde.plasma.private.keyboardindicator as KeyboardIndicator

PlasmoidItem {
    id: root

    readonly property bool on: numLock.locked

    KeyboardIndicator.KeyState {
        id: numLock
        key: Qt.Key_NumLock
    }

    Plasmoid.icon: "input-num-on-symbolic"
    Plasmoid.title: i18nc("@title", "Num Lock")
    Plasmoid.status: on ? PlasmaCore.Types.ActiveStatus : PlasmaCore.Types.PassiveStatus
    Plasmoid.onActivated: numLock.lock(!on)
    toolTipSubText: on ? i18nc("@info:tooltip", "On") : i18nc("@info:tooltip", "Off")
    preferredRepresentation: fullRepresentation

    // the button, which opens nothing
    fullRepresentation: MouseArea {
        hoverEnabled: true
        activeFocusOnTab: true
        Accessible.name: Plasmoid.title
        Accessible.description: root.toolTipSubText
        Accessible.role: Accessible.CheckBox
        Accessible.checked: root.on
        Keys.onPressed: event => {
            if ([Qt.Key_Space, Qt.Key_Enter, Qt.Key_Return, Qt.Key_Select].includes(event.key)) {
                Plasmoid.activated();
                event.accepted = true;
            }
        }
        onClicked: Plasmoid.activated()

        Kirigami.Icon {
            anchors.fill: parent
            source: Plasmoid.icon
            active: parent.containsMouse
            opacity: root.on ? 1 : 0.4
            Behavior on opacity {
                NumberAnimation { duration: Kirigami.Units.shortDuration }
            }
        }
    }

    Component.onCompleted: Plasmoid.removeInternalAction("configure")
}
