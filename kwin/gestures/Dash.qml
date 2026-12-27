/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.kwin as KWinComponents
import org.kde.plasma.components as PC3

// The dock of the overview: the way to all apps, the pinned ones, and the others that run
Rectangle {
    id: dash

    required property real maximumWidth
    property bool appsShown: false

    signal done()
    signal appsToggled()

    readonly property var pinned: qdrntApps?.pinned() ?? []
    // the dock's
    readonly property string launcherIcon: qdrntApps?.launcherIcon() || "view-app-grid-symbolic"
    // the windows of the apps, by the app's id; the last one is on top
    property var windows: ({})
    readonly property var others: Object.keys(windows).filter(id => !pinned.some(app => app.id === id)).map(id => qdrntApps.find(id))
    readonly property int count: pinned.length + others.length + 1
    readonly property real cell: Math.min(64, (maximumWidth - 2 * padding) / Math.max(1, count))
    readonly property real padding: 6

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
        const own = windows[app.id];
        if (own) {
            KWinComponents.Workspace.activeWindow = own[own.length - 1];
        } else {
            qdrntApps.launch(app.id);
        }
        done();
    }

    width: row.width + 2 * padding
    height: cell + 2 * padding
    radius: 22
    color: Qt.alpha(Kirigami.Theme.textColor, 0.08)
    border.color: Qt.alpha(Kirigami.Theme.textColor, 0.12)

    Component.onCompleted: update()
    Connections {
        target: KWinComponents.Workspace
        function onWindowAdded() { Qt.callLater(dash.update); }
        function onWindowRemoved() { Qt.callLater(dash.update); }
    }

    // between the apps
    MouseArea { anchors.fill: parent }

    Row {
        id: row
        x: dash.padding
        y: dash.padding

        AppTile {
            id: all
            app: ({name: i18nd("plasmashell", "All Applications"), icon: dash.launcherIcon})
            named: false
            width: dash.cell
            height: dash.cell
            iconSize: Math.round(dash.cell * (dash.launcherIcon.endsWith("-symbolic") ? 0.5 : 0.75))
            selected: dash.appsShown
            onActivated: dash.appsToggled()
            Name { shown: parent.hovered; text: parent.app.name }
        }

        Repeater {
            model: dash.pinned.concat(dash.others)

            AppTile {
                required property var modelData
                app: modelData
                named: false
                width: dash.cell
                height: dash.cell
                iconSize: Math.round(dash.cell * 0.75)
                running: app.id in dash.windows
                onActivated: dash.open(app)

                Name { shown: parent.hovered; text: parent.app.name }
            }
        }
    }

    // a tooltip would be a window, which the overview covers
    component Name: Rectangle {
        required property bool shown
        property alias text: name.text
        visible: shown
        anchors.horizontalCenter: parent.horizontalCenter
        y: -height - 2 * dash.padding
        width: name.width + 2 * Kirigami.Units.largeSpacing
        height: name.height + Kirigami.Units.largeSpacing
        radius: height / 2
        color: Kirigami.Theme.backgroundColor
        PC3.Label {
            id: name
            anchors.centerIn: parent
            textFormat: Text.PlainText
        }
    }
}
