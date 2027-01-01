/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Templates as T
import org.kde.ksvg as KSvg

// The titles of tabs: the current one is bold, the others are quiet.
QtObject {
    id: root

    required property T.TabBar bar

    readonly property bool ours: glass.fromCurrentImageSet
    readonly property KSvg.FrameSvgItem glass: KSvg.FrameSvgItem {
        visible: false
        imagePath: "widgets/qdrnt-tasks"
        prefix: "normal"
    }

    // the frame under the current tab
    readonly property Binding folder: Binding {
        target: root.bar.contentItem?.highlightItem ?? null
        property: "prefix"
        value: root.bar.position === T.TabBar.Footer ? "folder-south" : "folder-north"
        when: root.ours
    }

    readonly property Instantiator titles: Instantiator {
        model: root.ours ? root.bar.count : 0

        delegate: QtObject {
            id: title

            required property int index
            readonly property T.AbstractButton button: root.bar.itemAt(index)

            readonly property Binding weight: Binding {
                target: title.button
                property: "font.weight"
                value: title.button?.checked ? Font.DemiBold : Font.Normal
            }
            readonly property Binding quiet: Binding {
                target: title.button?.contentItem ?? null
                property: "opacity"
                value: title.button?.checked ? 1 : title.button?.hovered ? 0.9 : 0.66
            }
        }
    }
}
