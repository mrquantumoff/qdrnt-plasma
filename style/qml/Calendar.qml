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
    readonly property list<Item> names: Array.from(grid.children).filter(cell => cell.today === undefined && cell.level !== undefined)

    z: -1
    visible: ours && day?.visible === true
    opacity: day?.isCurrent ? 1 : 0.5
    // the highlight that it covers, with the corners of widgets/viewitem
    x: grid.x + (day?.x ?? 0)
    y: grid.y + (day?.y ?? 0)
    width: day?.width ?? 0
    height: day?.height ?? 0
    radius: 12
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

    // All seven for good: a Binding that is destroyed leaves its value behind when the Plasma style changes
    Instantiator {
        model: 7

        delegate: QtObject {
            id: name

            required property int index
            readonly property Item heading: root.names[index] ?? null
            readonly property list<Binding> bindings: [
                Binding { target: name.heading; property: "font.capitalization"; value: Font.AllUppercase; when: root.ours },
                Binding { target: name.heading; property: "font.pointSize"; value: Kirigami.Theme.smallFont.pointSize; when: root.ours },
                Binding { target: name.heading; property: "font.weight"; value: Font.DemiBold; when: root.ours },
                // Qt doesn't restore this one
                Binding { target: name.heading; property: "font.letterSpacing"; value: root.ours ? 0.6 : 0 },
                Binding { target: name.heading; property: "opacity"; value: 0.6; when: root.ours }
            ]
        }
    }
}
