/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import org.kde.plasma.workspace.dbus as DBus

// KWin's overview. It has no D-Bus call of its own, but its shortcut can be triggered
PlasmoidItem {
    id: root

    Plasmoid.icon: "virtual-desktops-symbolic"
    Plasmoid.title: i18nc("@title", "Overview")
    toolTipSubText: i18nc("@info:tooltip", "Shows all windows and virtual desktops")
    preferredRepresentation: fullRepresentation
    Plasmoid.onActivated: show("Overview")

    function show(shortcut: string): void {
        DBus.SessionBus.asyncCall({service: "org.kde.kglobalaccel", path: "/component/kwin", iface: "org.kde.kglobalaccel.Component", member: "invokeShortcut", arguments: [shortcut], signature: "(s)"});
    }

    // the button, which opens nothing
    fullRepresentation: MouseArea {
        hoverEnabled: true
        activeFocusOnTab: true
        Accessible.name: Plasmoid.title
        Accessible.description: root.toolTipSubText
        Accessible.role: Accessible.Button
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
        }
    }

    Plasmoid.contextualActions: [
        PlasmaCore.Action {
            text: i18nc("@action:inmenu", "Show Windows of This Desktop")
            icon.name: "window"
            onTriggered: root.show("Expose")
        },
        PlasmaCore.Action {
            text: i18nc("@action:inmenu", "Show Grid of Desktops")
            icon.name: "view-grid"
            onTriggered: root.show("Grid View")
        }
    ]

    Component.onCompleted: Plasmoid.removeInternalAction("configure")
}
