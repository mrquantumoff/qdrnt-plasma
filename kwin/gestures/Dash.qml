/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.kwin as KWinComponents

// The dock of the overview: its launcher, the pinned apps, and the others that run. It takes the place
// of the panel at the bottom and does what that does.
Pane {
    id: dash

    required property real maximumWidth
    // the panel's glass on the screen, with its radius; null if there is none
    property var dock: null

    signal done()

    // the app that is taken to a desktop
    property Item carried: null

    // a window of the app on that desktop: a new one, or the one it has if it takes no other
    function openOn(app, desktop) {
        const own = windows[app.id];
        if (own && !qdrntApps.opensAnother(app.id)) {
            own[own.length - 1].desktops = [desktop];
        } else {
            qdrntApps.launchOn(app.id, desktop);
        }
    }

    readonly property string launcherIcon: qdrntApps?.launcherIcon() ?? ""
    readonly property var launcher: launcherIcon ? [{id: "", name: i18nd("kcmkwinscreenedges", "Application Launcher"), icon: launcherIcon}] : []
    readonly property var pinned: qdrntApps?.pinned() ?? []
    // the windows of the apps, by the app's id; the last one is on top
    property var windows: ({})
    readonly property var others: Object.keys(windows).filter(id => !pinned.some(app => app.id === id)).map(id => qdrntApps.find(id))
    readonly property int count: launcher.length + pinned.length + others.length
    readonly property real padding: 8
    readonly property real cell: Math.min(height * 1.2, (maximumWidth - 2 * padding) / Math.max(1, count))
    readonly property real iconSize: Math.round(Math.min(height * 0.72, cell * 0.72))
    readonly property real zoom: overview.look.magnification

    function update() {
        const found = {};
        for (const window of KWinComponents.Workspace.stackingOrder) {
            const app = window.normalWindow && !window.skipTaskbar ? qdrntApps?.find(window.desktopFileName) : null;
            if (app) {
                found[app.id] = (found[app.id] ?? []).concat(window);
            }
        }
        windows = found;
    }

    function open(app) {
        if (!app.id) {
            qdrntApps.openLauncher();
            done();
            return;
        }
        const own = windows[app.id];
        if (own) {
            KWinComponents.Workspace.activeWindow = own[own.length - 1];
        } else {
            qdrntApps.launch(app.id);
        }
        done();
    }

    visible: count > 0
    width: count * cell + 2 * padding
    height: dock ? dock.height : 64
    radius: dock ? dock.radius : 22

    Component.onCompleted: update()
    Connections {
        target: KWinComponents.Workspace
        function onWindowAdded() { Qt.callLater(dash.update); }
        function onWindowRemoved() { Qt.callLater(dash.update); }
    }

    // between the apps
    MouseArea { anchors.fill: parent }

    HoverHandler {
        id: pointer
        // where it last was counts on the way back too
        property real at: 0
        onPointChanged: if (hovered) at = point.position.x - dash.padding
    }
    Spring {
        id: presence
        to: pointer.hovered && dash.zoom > 1.01 ? 1 : 0
    }

    Repeater {
        model: dash.launcher.concat(dash.pinned, dash.others)

        AppTile {
            required property var modelData
            required property int index
            // in cells, from the pointer to this one; see TaskIndicator.qml of the style
            readonly property real distance: index + 0.5 - pointer.at / dash.cell
            app: modelData
            x: dash.padding + index * dash.cell
            z: magnification
            width: dash.cell
            height: dash.height
            iconSize: dash.iconSize
            zoom: dash.zoom
            magnification: {
                const d = Math.abs(distance);
                return 1 + (zoom - 1) * presence.value * (d < 2 ? Math.pow(Math.cos(d * Math.PI / 4), 2) : 0);
            }
            push: {
                const needed = iconSize * (0.25 + 0.75 * zoom) / dash.cell - 1;
                const d = Math.abs(distance);
                const share = d < 1 ? Math.sin(d * Math.PI / 2) : d < 4.5 ? Math.pow(Math.cos((d - 1) * Math.PI / 7), 2) : 0;
                return Math.sign(distance) * Math.max(0, needed) * share * dash.cell * presence.value;
            }
            movable: app.id !== ""
            running: app.id in dash.windows
            focused: running && dash.windows[app.id].includes(KWinComponents.Workspace.activeWindow)
            stage: dash.overview
            onDraggedChanged: dash.carried = dragged ? this : dash.carried === this ? null : dash.carried
            onActivated: dash.open(app)

            NameTag {
                overview: dash.overview
                shown: parent.hovered && !dash.carried
                text: parent.app.name
                x: (parent.width - width) / 2 + parent.push
                y: (parent.height + parent.iconSize) / 2 - parent.iconSize * parent.magnification - height - 10
            }
        }
    }
}
