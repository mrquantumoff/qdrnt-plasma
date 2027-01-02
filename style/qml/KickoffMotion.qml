/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick

// Reordering Kickoff's favourites by hand. The thing under the pointer is a picture that the
// compositor draws, of the icon alone. Here it becomes the whole cell, lifted, and when it is
// let go the cell comes from there. The places are ListMotion's.
Item {
    id: root

    required property Flickable view
    required property var mover
    // what Kickoff drags, with the cell as its sourceItem
    required property Item dragSource
    // tells where the pointer is
    property Item dropArea

    readonly property int shadow: 12
    readonly property Component card: Component {
        LiftedCard {
            z: -1
            anchors.fill: parent
            // tiles can have space around them
            anchors.margins: parent?.topInset ?? 0
        }
    }

    // only ever seen in the picture
    parent: view
    visible: false
    width: cell ? cell.width + 2 * shadow : 0
    height: cell ? cell.height + 2 * shadow : 0

    property Item cell
    property point pressedAt
    property bool inside: false
    property Item lifted

    LiftedCard {
        anchors.fill: parent
        anchors.margins: root.shadow + (root.cell?.topInset ?? 0)
        coloursOf: root.cell ?? root.view
    }
    ShaderEffectSource {
        x: root.shadow + (sourceItem?.x ?? 0)
        y: root.shadow + (sourceItem?.y ?? 0)
        width: sourceItem?.width ?? 0
        height: sourceItem?.height ?? 0
        sourceItem: root.cell?.contentItem ?? null
        smooth: false
    }

    function take(): void {
        // a cell becomes the current one before it can be dragged
        if (dropArea && view.currentItem?.dragIconItem) {
            cell = view.currentItem;
            cell.dragIconItem = root;
        }
    }
    function lift(): void {
        if (dragSource.sourceItem) {
            if (dragSource.sourceItem === cell) {
                inside = true;
                lifted = cell;
                lifted.opacity = 0;
            }
        } else if (lifted) {
            const row = lifted;
            lifted = null;
            row.opacity = 1;
            mover.restore(row);
            if (inside) {
                const at = dropArea.mapToItem(row.parent, dropArea.drag.x, dropArea.drag.y);
                mover.travel(row, Qt.point(at.x - pressedAt.x, at.y - pressedAt.y), Qt.point(row.x, row.y), false, card);
            }
        }
    }

    Connections {
        target: root.view
        function onCurrentItemChanged(): void { root.take() }
    }
    Connections {
        target: root.cell?.mouseArea ?? null
        function onPressed(mouse: var): void {
            root.pressedAt = root.cell.mouseArea.mapToItem(root.cell, mouse.x, mouse.y);
            root.dragSource.Drag.hotSpot = Qt.point(root.pressedAt.x + root.shadow, root.pressedAt.y + root.shadow);
        }
    }
    Connections {
        target: root.dragSource
        function onSourceItemChanged(): void { root.lift() }
    }
    Connections {
        target: root.dropArea
        function onEntered(): void { root.inside = true }
        function onExited(): void { root.inside = false }
    }

    Component.onCompleted: {
        for (let place = view.parent; place && !dropArea; place = place.parent) {
            dropArea = place.children.find(child => child.targetView === view) ?? null;
        }
        take();
    }
}
