/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick

// Rows that leave, make room and change places in one ListView or GridView.
//
// The view puts its rows where they belong at once and ItemMover shows them on their way.
// Transitions of x and y would do it too, but a row that changes its height meanwhile
// then leaves those below it in the wrong place for good (QTBUG-110366).
QtObject {
    id: root

    required property Flickable view
    required property var mover
    // transitions the view has already, which may be replaced
    required property var stock

    // what a row lies on while it travels above the others
    readonly property Component card: Component {
        LiftedCard {
            z: -1
            anchors.fill: parent
        }
    }

    // a row that is used again must not come back half faded
    readonly property var mended: new WeakSet()
    function leave(row: Item): void {
        if (view.reuseItems && !mended.has(row)) {
            mended.add(row);
            (view instanceof GridView ? row.GridView : row.ListView).reused.connect(() => root.mover.restore(row));
        }
        mover.leave(row);
    }

    readonly property Transition remove: Transition {
        id: remove

        SequentialAnimation {
            ScriptAction {
                script: if (remove.ViewTransition.targetIndexes.length <= root.mover.few) root.leave(remove.ViewTransition.item)
            }
            PauseAnimation { duration: remove.ViewTransition.targetIndexes.length <= root.mover.few ? root.mover.leaveTime : 0 }
        }
    }

    component Travel: Transition {
        id: travel

        property bool waits: false
        property bool lifted: false

        ScriptAction {
            script: {
                const row = travel.ViewTransition;
                if (row.item && row.targetIndexes.length <= root.mover.few) {
                    root.mover.travel(row.item, Qt.point(row.item.x, row.item.y), row.destination, travel.waits, travel.lifted ? root.card : null);
                }
            }
        }
    }
    readonly property Transition removeDisplaced: Travel { waits: true }
    readonly property Transition displaced: Travel {}
    readonly property Transition move: Travel { lifted: true }

    Component.onCompleted: {
        const moves = stock.includes("moveDisplaced");
        if (!view.remove) {
            view.remove = remove;
        }
        if (!view.move || stock.includes("move")) {
            view.move = move;
        }
        if (!view.displaced) {
            view.displaced = displaced;
            if (!view.removeDisplaced) {
                view.removeDisplaced = removeDisplaced;
            }
        }
        if (moves) {
            view.moveDisplaced = displaced;
        }
        mover.follow(view, card);
    }
}
