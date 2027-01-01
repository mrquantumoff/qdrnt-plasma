/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

import org.kde.coreaddons as KCoreAddons
import org.kde.kitemmodels as KItemModels
import org.kde.plasma.private.kicker as Kicker

/*
 * What is in the tabs of the launcher: the favorites, and the categories of the application menu put together in a few
 * groups, so that all of them fit in one row.
 */
QtObject {
    id: root

    required property Kicker.RootModel rootModel
    required property Kicker.RecentUsageModel recentFilesModel

    readonly property var favoritesModel: rootModel.favoritesModel

    // [{ id, title }], only changes when the tabs do
    property var tabs: [{ id: "favorites", title: "" }]
    // { id: [entry] }
    property var apps: ({})
    property var favorites: []
    property var recentFiles: []

    // the categories whose changes are followed
    property var watched: []

    readonly property int largestTab: {
        let result = 0
        for (const id in apps) {
            result = Math.max(result, apps[id].length)
        }
        return result
    }

    // The categories have no other id than their icon. A tab with a single category has its name, which is translated
    // like the rest of the menu.
    readonly property var groups: [
        { id: "internet", icons: ["internet", "network"] },
        { id: "office", icons: ["office"] },
        { id: "media", icons: ["graphics", "multimedia"], title: i18nc("@title:tab applications for graphics, audio and video", "Media") },
        { id: "tools", icons: ["development", "utilities", "education", "science"], title: i18nc("@title:tab applications for development, utilities and education", "Tools") },
        { id: "system", icons: ["system"] },
        { id: "games", icons: ["games", "toys"] },
    ]

    function groupForIcon(icon: string): string {
        const match = icon.match(/^applications-([a-z]+)/)
        const group = match ? groups.find(group => group.icons.includes(match[1])) : undefined
        // Settings, help and what no category wants
        return group?.id ?? "system"
    }

    function updateApps(): void {
        const names = {}
        const lists = {}
        const loose = []
        const categories = []
        let favoritesTitle = ""

        for (let row = 0; row < rootModel.count; ++row) {
            const category = rootModel.modelForRow(row)
            if (category === null) {
                const entry = Entries.read(rootModel, row)
                if (entry?.favoriteId) {
                    loose.push(entry)
                }
                continue
            }
            const index = rootModel.index(row, 0)
            const name = rootModel.data(index, rootModel.KItemModels.KRoleNames.role("display"))
            if (category.description === "KICKER_FAVORITES_MODEL") {
                favoritesTitle = name
                continue
            }
            const icon = rootModel.data(index, rootModel.KItemModels.KRoleNames.role("decoration"))
            const id = groupForIcon(String(icon))
            const list = Entries.readAll(category)
            if (list.length > 0) {
                lists[id] = [...(lists[id] ?? []), list]
                if (String(icon).startsWith("applications-" + id)) {
                    names[id] = name
                }
            }
            // The categories are made anew when the menu changes, this is for changes of the applications in them
            if (!watched.includes(category)) {
                category.dataChanged.connect(root.scheduleUpdateApps)
            }
            categories.push(category)
        }
        if (loose.length > 0) {
            lists.system = [...(lists.system ?? []), loose]
        }

        watched = categories

        const newApps = {}
        const newTabs = [{ id: "favorites", title: favoritesTitle }]
        for (const group of groups) {
            if (lists[group.id]) {
                newApps[group.id] = Entries.merged(lists[group.id])
                newTabs.push({ id: group.id, title: group.title ?? names[group.id] ?? i18nc("@title:tab", "System") })
            }
        }
        apps = newApps
        if (JSON.stringify(newTabs) !== JSON.stringify(tabs)) {
            tabs = newTabs
        }
    }

    function updateFavorites(): void {
        favorites = favoritesModel ? Entries.readAll(favoritesModel) : []
    }

    function updateRecentFiles(): void {
        const now = new Date()
        const source = recentFilesModel.sourceModel
        const modifiedRole = source ? source.KItemModels.KRoleNames.role("modified") : -1
        recentFiles = Entries.readAll(recentFilesModel, 6).map(entry => {
            const time = source.data(source.index(entry.row, 0), modifiedRole)
            entry.note = time > 0 ? KCoreAddons.Format.formatRelativeDateTime(new Date(time * 1000), Locale.ShortFormat) : entry.description
            return entry
        })
    }

    function scheduleUpdateApps(): void { Qt.callLater(updateApps) }
    function scheduleUpdateFavorites(): void { Qt.callLater(updateFavorites) }
    function scheduleUpdateRecentFiles(): void { Qt.callLater(updateRecentFiles) }

    readonly property list<QtObject> connections: [
        Connections {
            target: root.rootModel
            function onRefreshed(): void { root.updateApps() }
        },
        Connections {
            target: root.favoritesModel
            function onRowsInserted(): void { root.scheduleUpdateFavorites() }
            function onRowsRemoved(): void { root.scheduleUpdateFavorites() }
            function onRowsMoved(): void { root.scheduleUpdateFavorites() }
            function onModelReset(): void { root.scheduleUpdateFavorites() }
            function onDataChanged(): void { root.scheduleUpdateFavorites() }
        },
        Connections {
            target: root.recentFilesModel
            function onRowsInserted(): void { root.scheduleUpdateRecentFiles() }
            function onRowsRemoved(): void { root.scheduleUpdateRecentFiles() }
            function onRowsMoved(): void { root.scheduleUpdateRecentFiles() }
            function onModelReset(): void { root.scheduleUpdateRecentFiles() }
            function onDataChanged(): void { root.scheduleUpdateRecentFiles() }
        }
    ]

    onFavoritesModelChanged: scheduleUpdateFavorites()
    Component.onCompleted: {
        scheduleUpdateApps()
        scheduleUpdateFavorites()
        scheduleUpdateRecentFiles()
    }
}
