/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.kwin as KWin
import org.kde.plasma.components as PC3
import "rows.js" as Rows

// The windows in rows, one ring that goes to the selected one, and its name
FocusScope {
    id: pane

    required property KWin.TabBoxSwitcher switcher
    // what scrolls is cut off this far out of the pane, at the rim
    property int bleed: 0

    readonly property real unit: Kirigami.Units.longDuration / 200
    readonly property size screen: Qt.size(switcher.screenGeometry.width, switcher.screenGeometry.height)
    readonly property int padding: 12
    readonly property size gap: Qt.size(20, 16)
    readonly property int corner: 12
    readonly property int iconSize: Kirigami.Units.iconSizes.medium
    // from a window to its name, past the icon
    readonly property int drop: Math.round(iconSize / 3) + 6
    readonly property size room: Qt.size(Math.floor(screen.width * 0.9) - 2 * padding, Math.floor(screen.height * 0.85) - 2 * padding)

    // in the order of the model
    property var tiles: []
    readonly property var wanted: Rows.arrange(tiles.map(tile => tile.natural), room, screen.height * 0.22, gap, drop + name.implicitHeight)
    // what is shown: as wanted, once a window that was closed has made room
    property var plan: wanted
    property bool shown: false

    readonly property int current: switcher.currentIndex
    readonly property Tile selected: tiles[current] ?? null
    property string selectedKey

    width: Math.round(extentX.value)
    height: Math.round(extentY.value)
    focus: true
    Accessible.role: Accessible.List

    Spring { id: extentX; moves: pane.shown; to: Math.max(320, pane.plan.width) + 2 * pane.padding }
    Spring { id: extentY; moves: pane.shown; to: Math.min(pane.room.height, Math.max(80, pane.plan.height)) + 2 * pane.padding }

    function begin() {
        sync();
        shown = true;
    }

    // KWin's model begins anew with every window that comes or goes. The tiles do not: those of
    // windows that stay keep their picture and their place.
    function sync() {
        const old = new Map(tiles.map(tile => [tile.key, tile]));
        const now = [];
        for (let i = 0; i < entries.count; ++i) {
            const entry = entries.objectAt(i);
            const key = String(entry.windowId);
            const tile = old.get(key) ?? tileComponent.createObject(field, {pane, badges, key, wId: entry.windowId});
            old.delete(key);
            tile.index = i;
            tile.caption = entry.caption;
            tile.icon = entry.icon;
            tile.minimized = entry.minimized;
            tile.closeable = entry.closeable;
            now.push(tile);
        }
        entries.stale = false;
        old.forEach(tile => tile.leave());
        if (old.size > 0 && unit > 0) {
            closing.restart();
        }
        tiles = now;
        settle();
        // what was selected still is, wherever it is now
        const index = now.findIndex(tile => tile.key === selectedKey);
        if (index >= 0) {
            switcher.currentIndex = index;
        }
        remember();
    }

    function settle() {
        if (closing.running) {
            return;
        }
        plan = wanted;
        tiles.forEach((tile, index) => tile.place = plan.places[index]);
    }
    onWantedChanged: settle()

    function remember() {
        if (!entries.stale) {
            selectedKey = tiles[current]?.key ?? "";
        }
    }
    onCurrentChanged: remember()
    // a screen reader reads what has the focus
    onSelectedChanged: if (selected) selected.focus = true

    Timer {
        id: closing
        interval: 90 * pane.unit
        onTriggered: pane.settle()
    }

    Instantiator {
        id: entries
        // the model has changed, and the tiles haven't yet
        property bool stale: false
        model: pane.switcher.model
        delegate: QtObject {
            required property var windowId
            required property string caption
            required property var icon
            required property bool minimized
            required property bool closeable
        }
        onObjectAdded: change()
        onObjectRemoved: change()
        function change() {
            if (pane.shown) {
                stale = true;
                Qt.callLater(pane.sync);
            }
        }
    }

    Component {
        id: tileComponent
        Tile {}
    }

    Item {
        anchors.fill: parent
        anchors.topMargin: -pane.bleed
        anchors.bottomMargin: -pane.bleed
        clip: scroll.reach > 0

        // around the middle of the pane, where 0, 0 is
        Item {
            id: middle
            x: Math.round(parent.width / 2)
            y: Math.round(parent.height / 2 + scroll.value)

            Spring {
                id: scroll
                readonly property real reach: Math.max(0, pane.plan.height + 2 * pane.padding - extentY.to) / 2
                readonly property var place: pane.selected?.place ?? null
                moves: pane.shown
                to: place ? Math.max(-reach, Math.min(reach, -place.y - place.height / 2)) : 0
            }

            Item { id: field }

            Ring {
                visible: pane.selected !== null
                place: pane.selected?.place ?? Qt.rect(0, 0, 0, 0)
                corner: pane.corner
                moves: pane.shown
            }

            // the icons, over the ring
            Item { id: badges }

            // It doesn't travel: it would have to cross the windows of the next row
            PC3.Label {
                id: name
                readonly property var place: pane.selected?.place ?? Qt.rect(0, 0, 0, 0)
                readonly property real space: pane.width - 2 * pane.padding
                width: Math.min(implicitWidth, space)
                x: Math.round(Math.max(-space / 2, Math.min(space / 2 - width, place.x + (place.width - width) / 2)))
                y: Math.round(place.y + place.height + pane.drop)
                text: pane.selected?.caption ?? ""
                textFormat: Text.PlainText
                maximumLineCount: 1
                elide: Text.ElideMiddle
                Accessible.ignored: true
            }
        }
    }

    PC3.Label {
        anchors.centerIn: parent
        visible: pane.tiles.length === 0
        text: i18ndc("kwin", "@info:placeholder no entries in the task switcher", "No open windows")
    }

    function choose(index) {
        if (tiles.length > 0) {
            switcher.currentIndex = (index + tiles.length) % tiles.length;
        }
    }
    Keys.onLeftPressed: choose(current - 1)
    Keys.onRightPressed: choose(current + 1)
    Keys.onUpPressed: if (selected) choose(Rows.vertical(wanted.places, current, -1))
    Keys.onDownPressed: if (selected) choose(Rows.vertical(wanted.places, current, 1))

    // The switcher may open under the pointer. That is no choice until the pointer moves.
    readonly property bool pointed: pointer.moved
    HoverHandler {
        id: pointer
        property bool moved: false
        property var first: null
        onPointChanged: {
            if (!hovered || moved) {
                return;
            }
            const at = point.scenePosition;
            if (!first) {
                first = Qt.point(at.x, at.y);
            }
            moved = Math.abs(at.x - first.x) > 2 || Math.abs(at.y - first.y) > 2;
        }
    }
}
