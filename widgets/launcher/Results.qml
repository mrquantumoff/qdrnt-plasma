/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

import org.kde.plasma.private.kicker as Kicker

/*
 * The results of a search. They are the ones of KRunner, in the same categories and the same order.
 */
QtObject {
    id: root

    required property Kicker.RunnerModel runnerModel

    // [{ title, areApplications, entries }]
    property var categories: []

    // Nothing was found, and nothing else is going to be
    readonly property bool empty: categories.length === 0 && !runnerModel.querying
    // These are still the results of the previous search
    property bool outdated: false

    readonly property var matches: runnerModel.count > 0 ? runnerModel.modelForRow(0) : null

    // The search plugin for settings doesn't say what it finds in any other way than these
    readonly property list<string> settingsCategories: [
        i18nd("systemsettings", "System Settings"),
        i18nd("systemsettings", "System Information"),
    ]

    signal updated()

    function update(): void {
        const result = []
        for (const entry of matches ? Entries.readAll(matches) : []) {
            if (result[result.length - 1]?.title !== entry.group) {
                result.push({
                    title: entry.group,
                    areApplications: entry.favoriteId.startsWith("applications:") && !settingsCategories.includes(entry.group),
                    entries: [],
                })
            }
            result[result.length - 1].entries.push(entry)
        }
        categories = result
        updated()
    }

    function scheduleUpdate(): void {
        outdated = false
        Qt.callLater(update)
    }

    onMatchesChanged: {
        if (matches) {
            matches.limit = 15 // like Milou.ResultsView
        }
        scheduleUpdate()
    }

    readonly property Connections matchesConnections: Connections {
        target: root.matches
        function onRowsInserted(): void { root.scheduleUpdate() }
        function onRowsRemoved(): void { root.scheduleUpdate() }
        function onRowsMoved(): void { root.scheduleUpdate() }
        function onLayoutChanged(): void { root.scheduleUpdate() }
        function onModelReset(): void { root.scheduleUpdate() }
        function onDataChanged(): void { root.scheduleUpdate() }
    }

    readonly property Connections queryConnections: Connections {
        target: root.runnerModel
        function onQueryChanged(): void { root.outdated = true }
        // The same results as before don't cause any of the above
        function onQueryFinished(): void { root.scheduleUpdate() }
    }
}
