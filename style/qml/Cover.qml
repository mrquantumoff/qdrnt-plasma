/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg

// Plasma's media player lies on a dark blur of the cover, a box with square corners in the round
// glass. Here the cover stands on the glass itself, with round corners, and the text in its colour.
Item {
    id: root

    required property Item wash

    readonly property bool ours: glass.fromCurrentImageSet
    KSvg.FrameSvgItem {
        id: glass
        visible: false
        imagePath: "widgets/qdrnt-tasks"
        prefix: "normal"
    }

    // AlbumArtStackView, and the column of the title, the artist and the album
    readonly property Item art: {
        for (const item of wash.parent.children) {
            for (const child of item.children) {
                if (child.albumArt?.currentItem !== undefined) {
                    return child;
                }
            }
        }
        return null;
    }
    readonly property list<Item> lines: {
        const column = Array.from(art?.parent.children ?? []).find(item => item !== art && item.children.length > 2);
        return Array.from(column?.children ?? []).filter(item => item.level !== undefined);
    }
    readonly property Image picture: art?.albumArt.currentItem as Image
    readonly property bool there: ours && picture?.status === Image.Ready && picture.paintedWidth > 0

    Binding {
        target: root.wash
        property: "opacity"
        value: 0
        when: root.ours && root.art !== null
    }
    Binding {
        target: root.art?.albumArt ?? null
        property: "opacity"
        value: 0
        when: cover.visible
    }
    // The three for good: a Binding that is destroyed leaves its value behind when the Plasma style changes
    Instantiator {
        model: 3
        delegate: Binding {
            required property int index
            target: root.lines[index] ?? null
            property: "color"
            value: root.Kirigami.Theme.textColor
            when: root.ours
        }
    }

    Kirigami.ShadowedImage {
        id: cover

        parent: root.art ?? root
        anchors.centerIn: parent
        width: Math.round(root.picture?.paintedWidth ?? 0)
        height: Math.round(root.picture?.paintedHeight ?? 0)
        visible: root.there && status === Image.Ready
        source: root.ours ? root.picture?.source ?? "" : ""
        sourceSize: root.picture?.sourceSize
        color: "transparent"
        radius: 12
    }
}
