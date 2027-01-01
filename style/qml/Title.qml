/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import org.kde.ksvg as KSvg

// the title in a heading is bold
Binding {
    required property Item title
    readonly property KSvg.FrameSvgItem glass: KSvg.FrameSvgItem {
        visible: false
        imagePath: "widgets/qdrnt-tasks"
        prefix: "normal"
    }

    target: title
    property: "font.weight"
    value: Font.DemiBold
    when: glass.fromCurrentImageSet
}
