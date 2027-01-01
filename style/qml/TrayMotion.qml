/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg
import org.kde.plasma.extras as PlasmaExtras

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
    readonly property Item grid: Array.from(column.children).find(item => item.layout?.itemCount !== undefined) ?? null
    // see TrayOverview
    readonly property Item overview: Array.from(column.children).find(item => item.objectName === "qdrntTrayOverview") ?? null
    readonly property Item backButton: heading.children[0]
    readonly property Item title: heading.children[1]

    readonly property bool shown: Window.window?.visible ?? false
    readonly property int travel: Application.layoutDirection === Qt.RightToLeft ? -72 : 72

    parent: column.parent
    anchors.fill: parent

    // What the popup looked like before a change. By the time a change is known Plasma has undone
    // some of it: the grid has no selection, the back button is not hovered, and the buttons of an
    // applet are gone. So this is kept as plain values, and never as the items.
    property var buttons: []
    property var selection: null
    property bool backHovered: false
    // whether the popup was open when its buttons were last looked at
    property bool compared: false
    onShownChanged: Qt.callLater(compareButtons)

    // the buttons at the end of the heading, by their place from that end
    function look(): var {
        const found = [];
        for (const button of heading.children) {
            if (button === backButton || button === title || !button.visible || !button.icon) {
                continue;
            }
            let icon = button.icon.name;
            if (button.qAction) {
                icon = button.qAction.icon.name;
            } else if (button.singleAction && !button.showAsMenu) {
                icon = button.singleAction.icon.name;
            }
            found.push({
                key: icon + " " + Math.round(mirrored ? button.x : heading.width - button.x),
                icon: icon,
                x: button.x + button.width / 2 - (mirrored ? 0 : heading.width),
                y: button.y + button.height / 2,
                button: button
            });
        }
        return found;
    }
    readonly property bool mirrored: Application.layoutDirection === Qt.RightToLeft

    function compareButtons(): void {
        // they have their places only after this
        heading.ensurePolished();
        const now = look();
        if (shown && compared) {
            for (const old of buttons) {
                if (!now.some(it => it.key === old.key)) {
                    const place = heading.mapToItem(root, old.x + (mirrored ? 0 : heading.width), old.y);
                    const icon = oldIcon.createObject(root, {source: old.icon});
                    icon.x = Math.round(place.x - icon.width / 2);
                    icon.y = Math.round(place.y - icon.height / 2);
                    mover.exit(icon, Qt.point(0, 0));
                }
            }
            for (const it of now) {
                if (!buttons.some(old => old.key === it.key)) {
                    mover.enter(it.button, Qt.point(0, 0));
                }
            }
        }
        buttons = now.map(it => ({key: it.key, icon: it.icon, x: it.x, y: it.y}));
        compared = shown;
    }
    Component {
        id: oldIcon

        Kirigami.Icon {
            id: icon

            width: Kirigami.Units.iconSizes.smallMedium
            height: width

            readonly property Timer gone: Timer {
                interval: root.mover.leaveTime
                running: true
                onTriggered: icon.destroy()
            }
        }
    }
    Connections {
        target: root.heading
        function onVisibleChildrenChanged(): void {
            Qt.callLater(root.compareButtons);
        }
        function onWidthChanged(): void {
            Qt.callLater(root.compareButtons);
        }
    }

    readonly property GridView icons: grid?.layout ?? null
    function lookAtSelection(): void {
        const it = icons?.currentItem;
        selection = it ? Qt.rect(it.x, it.y, it.width, it.height) : null;
    }
    Connections {
        target: root.icons
        function onCurrentItemChanged(): void {
            Qt.callLater(root.lookAtSelection);
        }
    }
    Connections {
        target: root.backButton
        function onHoveredChanged(): void {
            Qt.callLater(() => root.backHovered = root.backButton.hovered);
        }
    }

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

        PlasmaExtras.Highlight {
            id: oldSelection

            visible: false
            hovered: true

            function leave(way: int): void {
                if (root.selection) {
                    const place = root.icons.contentItem.mapToItem(parent, root.selection.x, root.selection.y);
                    x = place.x;
                    y = place.y;
                    width = root.selection.width;
                    height = root.selection.height;
                    visible = true;
                    root.mover.exit(oldSelection, Qt.point(way, 0));
                    gone.restart();
                }
            }
            readonly property Timer gone: Timer {
                interval: root.mover.leaveTime
                onTriggered: oldSelection.visible = false
            }
        }
        Ghost {
            id: oldGrid
            of: root.grid
        }
        Ghost {
            id: oldOverview
            of: root.overview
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
        // it may have been opened again since, or another one
        if (applet && !view.currentItem && applet.parent !== view && applet.parent !== stage) {
            const home = applet.parent;
            applet.parent = stage;
            applet.visible = true;
            mover.exit(applet, Qt.point(travel, 0));
            away.createObject(root, {applet: applet, home: home});
        }
    }
    // One for each that leaves: the next may be opened and closed before this one is gone.
    Component {
        id: away

        Timer {
            id: timer

            property Item applet
            property Item home
            // no more once it was opened again, or deleted
            readonly property bool here: applet?.parent === stage

            interval: root.mover.leaveTime
            running: true
            onHereChanged: {
                if (!here) {
                    timer.destroy();
                }
            }
            onTriggered: {
                applet.visible = false;
                applet.parent = home;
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

    KSvg.FrameSvgItem {
        id: oldBackHover

        visible: false
        imagePath: "widgets/button"
        prefix: ["toolbutton-hover", "normal"]
        x: oldBackButton.x
        y: oldBackButton.y
        width: oldBackButton.width
        height: oldBackButton.height

        readonly property Timer gone: Timer {
            interval: root.mover.leaveTime
            onTriggered: oldBackHover.visible = false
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
                oldSelection.leave(-root.travel);
                oldGrid.leave(-root.travel);
            }
        }
    }
    Connections {
        target: root.overview
        enabled: root.shown
        function onVisibleChanged(): void {
            if (root.overview.visible) {
                root.mover.enter(root.overview, Qt.point(-root.travel, 0));
            } else {
                oldOverview.leave(-root.travel);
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
                oldBackHover.visible = root.backHovered;
                if (oldBackHover.visible) {
                    root.mover.exit(oldBackHover, Qt.point(0, 0));
                    oldBackHover.gone.restart();
                }
            }
        }
    }
    Connections {
        target: root.title
        function onTextChanged(): void {
            Qt.callLater(root.compareButtons);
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
        compareButtons();
        lookAtSelection();
    }
}
