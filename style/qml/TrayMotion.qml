/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import org.kde.kirigami as Kirigami

// The system tray's popup. Its StackView changes from one applet to another, see StackMotion.
// But the grid of icons is beside it, and the title and the back button are above both:
// Plasma only hides and shows these.
Item {
    id: root

    // the applets, in a column with the heading and the grid
    required property Item view
    required property var mover

    readonly property Item column: view.parent
    readonly property Item heading: column.children[0]
    readonly property Item grid: column.children[1]
    readonly property Item backButton: heading.children[0]
    readonly property Item title: heading.children[1]

    readonly property bool shown: Window.window?.visible ?? false
    readonly property int travel: Application.layoutDirection === Qt.RightToLeft ? -72 : 72

    parent: column.parent
    anchors.fill: parent

    // what Plasma has hidden already, on its way out
    component Ghost: ShaderEffectSource {
        id: ghost

        property Item of

        visible: false
        live: false
        sourceItem: visible ? of : null

        function leave(way: int): void {
            const place = of.mapToItem(parent, 0, 0);
            x = place.x;
            y = place.y;
            width = of.width;
            height = of.height;
            visible = true;
            root.mover.exit(ghost, Qt.point(way, 0));
            gone.restart();
        }
        readonly property Timer gone: Timer {
            // faded long ago
            interval: root.mover.leaveTime
            onTriggered: ghost.visible = false
        }
    }

    Item {
        anchors.fill: parent
        clip: true

        Ghost {
            id: oldGrid
            of: root.grid
        }
        Item {
            id: stage

            x: root.view.x
            y: root.view.y
            width: root.view.width
            height: root.view.height
        }
    }

    // going back to the grid empties the StackView at once, so the applet leaves from here
    property Item applet
    function leaveApplet(): void {
        if (applet.parent !== view) {
            const home = applet.parent;
            applet.parent = stage;
            applet.visible = true;
            mover.exit(applet, Qt.point(travel, 0));
            away.home = home;
            away.restart();
        }
    }
    readonly property Timer away: Timer {
        property Item home

        interval: root.mover.leaveTime
        onTriggered: {
            // unless it was opened again
            if (root.applet?.parent === stage) {
                root.applet.visible = false;
                root.applet.parent = home;
            }
        }
    }
    Connections {
        target: root.view
        function onCurrentItemChanged(): void {
            if (root.view.currentItem) {
                root.applet = root.view.currentItem;
            } else if (root.applet && root.shown) {
                Qt.callLater(root.leaveApplet);
            }
        }
    }

    Ghost {
        id: oldBackButton
        of: root.backButton
    }
    Kirigami.Heading {
        id: oldTitle

        // the one shown until now
        property string of

        visible: false
        text: of
        elide: Text.ElideRight

        readonly property Timer gone: Timer {
            interval: root.mover.leaveTime
            onTriggered: {
                oldTitle.visible = false;
                oldTitle.of = root.title.text;
            }
        }
    }

    Connections {
        target: root.grid
        enabled: root.shown
        function onVisibleChanged(): void {
            if (root.grid.visible) {
                root.mover.enter(root.grid, Qt.point(-root.travel, 0));
            } else {
                oldGrid.leave(-root.travel);
            }
        }
    }
    Connections {
        target: root.backButton
        enabled: root.shown
        function onVisibleChanged(): void {
            if (root.backButton.visible) {
                root.mover.enter(root.backButton, Qt.point(0, 0));
            } else {
                oldBackButton.leave(0);
            }
        }
    }
    Connections {
        target: root.title
        function onTextChanged(): void {
            if (!root.shown) {
                oldTitle.of = root.title.text;
                return;
            }
            // the row is laid out anew only later, so this is where the old one is
            const place = root.title.mapToItem(root, 0, 0);
            oldTitle.x = root.title.x > 0 ? place.x : place.x + Kirigami.Units.largeSpacing;
            oldTitle.y = place.y;
            oldTitle.width = root.title.width;
            oldTitle.height = root.title.height;
            oldTitle.visible = true;
            root.mover.exit(oldTitle, Qt.point(0, 0));
            root.mover.enter(root.title, Qt.point(0, 0));
            oldTitle.gone.restart();
        }
    }

    Component.onCompleted: {
        oldTitle.of = title.text;
        applet = view.currentItem;
    }
}
