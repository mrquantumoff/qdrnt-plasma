/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.private.kicker as Kicker

/*
 * Everything that ends or interrupts the session is in the menu of this button.
 */
PC3.ToolButton {
    id: root

    // Something was chosen that doesn't ask first
    signal used()

    // What can be done, in groups with separators in between
    readonly property var groups: [
        ["lock-screen", "suspend", "hibernate"],
        ["logout", "save-session", "switch-user"],
        ["reboot", "shutdown"],
    ]
    property var actions: []

    function openMenu(): void {
        menu.openRelative()
    }

    function update(): void {
        const known = {}
        for (const entry of Entries.readAll(systemModel)) {
            known[entry.favoriteId] = entry
        }
        const result = []
        for (const group of groups) {
            const entries = group.map(id => known[id]).filter(entry => entry !== undefined)
            if (entries.length > 0) {
                if (result.length > 0) {
                    result.push({ separator: true })
                }
                result.push(...entries)
            }
        }
        actions = result
    }

    Accessible.role: Accessible.ButtonMenu
    display: PC3.AbstractButton.IconOnly
    icon.name: "system-shutdown"
    text: i18nc("@title:menu menubutton", "Session and Power")
    // Make it look pressed while the menu is open
    down: menu.status === PlasmaExtras.Menu.Open || pressed

    PC3.ToolTip.text: text
    PC3.ToolTip.delay: Kirigami.Units.toolTipDelay
    PC3.ToolTip.visible: (hovered || visualFocus) && menu.status !== PlasmaExtras.Menu.Open

    onPressed: openMenu()
    Keys.onSpacePressed: openMenu()
    Keys.onEnterPressed: openMenu()
    Keys.onReturnPressed: openMenu()

    Component.onCompleted: update()

    Kicker.SystemModel {
        id: systemModel
        onModelReset: root.update()
    }

    PlasmaExtras.Menu {
        id: menu
        visualParent: root
        placement: PlasmaExtras.Menu.BottomPosedRightAlignedPopup
    }

    Instantiator {
        model: root.actions
        delegate: PlasmaExtras.MenuItem {
            required property var modelData

            separator: modelData.separator ?? false
            text: modelData.name ?? ""
            icon: modelData.icon ?? null
            onClicked: {
                systemModel.trigger(modelData.row, "", null)
                // The logout prompt takes focus when it shows up, which hides the launcher, so keep it open until then to
                // show that the click did something
                if (!["logout", "reboot", "shutdown"].includes(modelData.favoriteId)) {
                    root.used()
                }
            }
        }
        onObjectAdded: (index, object) => menu.addMenuItem(object)
        onObjectRemoved: (index, object) => menu.removeMenuItem(object)
    }
}
