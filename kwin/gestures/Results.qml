/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.milou as Milou

// What KRunner finds. The bar with the search field grows by `extent` to hold it.
Item {
    id: results

    required property var manager
    required property string query
    property bool shown: false
    readonly property bool gone: !shown && surface.opacity === 0
    readonly property alias extent: extent.value
    signal activated()

    // the times of docs/motion.md, for an animation speed factor of 1
    readonly property real unit: Kirigami.Units.longDuration / 200
    // a critically damped spring
    readonly property var curve: [0.15, 0.1, 0.25, 1, 1, 1]
    readonly property real margin: Kirigami.Units.largeSpacing

    Keys.forwardTo: view

    // a pointer that only happens to be there does not choose a row
    property bool pointed: false
    HoverHandler {
        property var from: null
        onPointChanged: {
            if (!hovered) {
                return;
            }
            const at = point.scenePosition;
            from = from ?? at;
            results.pointed = results.pointed || Math.hypot(at.x - from.x, at.y - from.y) > 2;
        }
    }

    // The model starts over with every set of results, so the view's own transitions never
    // run. This remembers where each row was, by what it says.
    property var rows: new Map()
    // rows that are no longer there
    property var ghosts: []
    // of the way from there
    property real progress: 1
    readonly property real fade: Math.min(1, 2 * progress)

    // the view may make its rows before settle() has seen them
    property bool pending: false

    function nameOf(row) {
        return [row.model.category, row.displayText, row.model.subtext].join("\n");
    }

    function settle() {
        pending = false;
        view.forceLayout();
        const next = new Map();
        const old = rows;
        let moves = false;
        for (let i = 0; i < view.count; ++i) {
            const item = view.itemAtIndex(i);
            if (!item) {
                continue; // out of view
            }
            const name = nameOf(item);
            let key = name;
            for (let n = 2; next.has(key); ++n) {
                key = name + "\n" + n;
            }
            const row = {
                y: item.y, from: item.y + 12, alpha: 0,
                section: item.typeText, model: {
                    display: item.model.display, decoration: item.model.decoration, multiLine: item.model.multiLine
                }
            };
            const before = old.get(key);
            old.delete(key);
            const alpha = before ? before.alpha + (1 - before.alpha) * fade : 0;
            if (alpha > 0.01) {
                row.from = before.y + (before.from - before.y) * (1 - progress);
                row.alpha = alpha;
            }
            moves = moves || row.from !== row.y || row.alpha < 1;
            item.from = row.from - row.y;
            item.alpha = row.alpha;
            item.waiting = false;
            next.set(key, row);
        }
        const left = [];
        // those still on their way out
        for (const ghost of ghosts) {
            const alpha = ghost.alpha * (1 - fade);
            if (alpha > 0.01 && !next.has(ghost.key)) {
                left.push(Object.assign({}, ghost, {alpha: alpha}));
            }
        }
        old.forEach((row, key) => left.push({
            key: key, y: row.y + (row.from - row.y) * (1 - progress), alpha: row.alpha + (1 - row.alpha) * fade,
            section: row.section, model: row.model
        }));
        rows = next;
        if (moves || left.length > 0) {
            ghosts = left;
            progress = 0; // the animation would only say so in the next frame
            way.restart();
        }
    }

    NumberAnimation {
        id: way
        target: results
        property: "progress"
        from: 0
        to: 1
        duration: 240 * results.unit
        easing.type: Easing.Bezier
        easing.bezierCurve: results.curve
        onFinished: results.ghosts = []
    }

    Connections {
        target: view.model
        function change() {
            results.pending = true;
            Qt.callLater(results.settle);
        }
        function onModelReset() { change(); }
        function onRowsInserted() { change(); }
        function onRowsRemoved() { change(); }
        function onRowsMoved() { change(); }
        // the last of a set of results: at once, as a frame may come before the later call
        function onLayoutChanged() {
            results.settle();
            change();
        }
        function onDataChanged() { change(); }
    }

    Spring {
        id: extent
        to: results.shown && view.count > 0 ? Math.min(results.height, view.contentHeight + 2 * results.margin) : 0
    }

    Item {
        id: surface
        readonly property bool wanted: results.shown && view.count > 0
        width: parent.width
        height: extent.value
        opacity: wanted ? 1 : 0
        Behavior on opacity {
            NumberAnimation { duration: (surface.wanted ? 120 : 80) * results.unit }
        }

        Item {
            anchors.fill: parent
            anchors.margins: Math.min(results.margin, parent.height / 2)
            clip: true

            Milou.ResultsView {
                id: view
                width: parent.width
                // not the surface's, which is on its way
                height: results.height - 2 * results.margin

                runnerManager: results.manager
                // Only bind queryString after init is done. Otherwise, the model initializes its own RunnerManager instance
                property bool initialized: false
                queryString: initialized ? results.query : ""
                Component.onCompleted: initialized = true
                onActivated: results.activated()

                highlightMoveVelocity: -1
                highlightMoveDuration: 120 * results.unit

                delegate: Milou.ResultDelegate {
                    id: row
                    // set by settle()
                    property real from: 0
                    property real alpha: 1
                    width: view.width
                    hoverEnabled: results.pointed
                    property bool waiting: false
                    opacity: waiting ? 0 : alpha + (1 - alpha) * results.fade
                    Component.onCompleted: {
                        const known = results.rows.get(results.nameOf(row));
                        if (known) {
                            from = known.from - known.y;
                            alpha = known.alpha;
                        } else {
                            waiting = results.pending;
                        }
                    }
                    transform: Translate { y: row.from * (1 - results.progress) }
                }

                // the delegate looks for this by name
                Item {
                    id: dragHelper
                    Drag.dragType: Drag.Automatic
                    Drag.supportedActions: Qt.CopyAction | Qt.LinkAction
                    Drag.onDragFinished: {
                        Drag.mimeData = {};
                        Drag.imageSource = "";
                    }
                }
            }

            Repeater {
                model: results.ghosts

                Milou.ResultDelegate {
                    required property var modelData
                    index: -1
                    model: modelData.model
                    actions: []
                    typeText: modelData.section
                    hoverEnabled: false
                    width: view.width
                    y: modelData.y - view.contentY
                    opacity: modelData.alpha * (1 - results.fade)
                    visible: opacity > 0

                    MouseArea { anchors.fill: parent }
                }
            }
        }
    }
}
