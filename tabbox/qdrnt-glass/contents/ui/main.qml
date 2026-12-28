/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kwin as KWin
import org.kde.plasma.core as PlasmaCore

// The task switcher: one pane of the theme's frost in the middle of the screen, with every window
// on it. The dialog is what the Plasma style makes of it: the blur, the tint, the rim and the shadow.
KWin.TabBoxSwitcher {
    id: tabBox

    Instantiator {
        active: tabBox.visible
        delegate: PlasmaCore.Dialog {
            id: dialog

            location: PlasmaCore.Types.Floating
            // as KWin's own: above everything, without a place of its own
            flags: Qt.ToolTip | Qt.BypassWindowManagerHint
            x: tabBox.screenGeometry.x + Math.round((tabBox.screenGeometry.width - mainItem.width - margins.left - margins.right) / 2)
            y: tabBox.screenGeometry.y + Math.round((tabBox.screenGeometry.height - mainItem.height - margins.top - margins.bottom) / 2)

            mainItem: Pane {
                id: pane
                switcher: tabBox
                bleed: dialog.margins.top - 1
            }

            // not before everything has its place: the first frame is to be the right one
            visible: false
            Component.onCompleted: {
                pane.begin();
                visible = true;
            }

            onSceneGraphError: () => {
                // Qt Quick ends the program after a graphics reset if nobody takes this
            }
        }
    }
}
