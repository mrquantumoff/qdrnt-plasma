/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg

// A page of Plasma's calendar: today is a box in the accent colour, and the names of the days are
// small capitals. The calendar draws today with the highlight it has under the pointer too, so the
// Plasma style can't tell them apart.
Rectangle {
    id: root

    required property Item grid

    readonly property bool ours: glass.fromCurrentImageSet
    KSvg.FrameSvgItem {
        id: glass
        visible: false
        imagePath: "widgets/qdrnt-tasks"
        prefix: "normal"
    }

    readonly property Item day: {
        for (const cell of grid.children) {
            if (cell.today) {
                return cell;
            }
        }
        return null;
    }
    readonly property list<Item> names: ours ? Array.from(grid.children).filter(cell => cell.today === undefined && cell.level !== undefined) : []

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.View

    z: -1
    visible: ours && day?.visible === true
    opacity: day?.isCurrent ? 1 : 0.5
    x: Math.round(grid.x + (day?.x ?? 0) + ((day?.width ?? 0) - width) / 2)
    y: Math.round(grid.y + (day?.y ?? 0) + ((day?.height ?? 0) - height) / 2)
    width: Math.min((day?.width ?? 0) - 4, 96)
    height: Math.min((day?.height ?? 0) - 4, 64)
    radius: Math.min(10, height / 3)
    color: Kirigami.Theme.highlightColor

    Binding {
        target: root.day?.contentItem?.children[0] ?? null
        property: "color"
        value: root.Kirigami.Theme.highlightedTextColor
        when: root.ours
    }
    Binding {
        target: root.day?.contentItem?.children[0] ?? null
        property: "font.weight"
        value: Font.DemiBold
        when: root.ours
    }

    Instantiator {
        model: root.names

        delegate: QtObject {
            required property Item modelData
            readonly property list<Binding> bindings: [
                Binding { target: modelData; property: "font.capitalization"; value: Font.AllUppercase },
                Binding { target: modelData; property: "font.pointSize"; value: Kirigami.Theme.smallFont.pointSize },
                Binding { target: modelData; property: "font.weight"; value: Font.DemiBold },
                Binding { target: modelData; property: "font.letterSpacing"; value: 0.6 },
                Binding { target: modelData; property: "opacity"; value: 0.6 }
            ]
        }
    }
}
