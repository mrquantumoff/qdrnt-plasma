/*
    SPDX-FileCopyrightText: 2011 Martin Gräßlin <mgraesslin@kde.org>
    SPDX-FileCopyrightText: 2021 Noah Davis <noahadvs@gmail.com>
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import org.kde.plasma.private.kicker as Kicker

PlasmoidItem {
    id: launcher

    // on the desktop it is never only a button
    readonly property bool onDesktop: Plasmoid.formFactor === PlasmaCore.Types.Planar
    switchWidth: onDesktop ? -1 : fullRepresentationItem ? fullRepresentationItem.Layout.minimumWidth : Kirigami.Units.gridUnit * 30
    switchHeight: onDesktop ? -1 : fullRepresentationItem ? fullRepresentationItem.Layout.minimumHeight : Kirigami.Units.gridUnit * 25

    //BEGIN Models
    readonly property Kicker.RootModel rootModel: Kicker.RootModel {
        autoPopulate: false
        appletInterface: launcher

        appNameFormat: 0 // only the name
        flat: true // categories, but no subcategories
        sorted: true
        showSeparators: false
        showRootSeparator: false
        showTopLevelItems: true

        showAllApps: false
        showRecentApps: false
        showRecentDocs: false
        showPowerSession: false
        showFavoritesPlaceholder: true // has the translated name of the tab
        highlightNewlyInstalledApps: Plasmoid.configuration.highlightNewlyInstalledApps

        Component.onCompleted: {
            favoritesModel.initForClient("org.qdrnt.launcher.favorites.instance-" + Plasmoid.id)

            if (!Plasmoid.configuration.favoritesPortedToKAstats) {
                if (favoritesModel.count < 1) {
                    favoritesModel.portOldFavorites(Plasmoid.configuration.favorites);
                }
                Plasmoid.configuration.favoritesPortedToKAstats = true;
            }
        }
    }

    readonly property Kicker.RecentUsageModel recentFilesModel: Kicker.RecentUsageModel {
        favoritesModel: launcher.rootModel.favoritesModel
        shownItems: Kicker.RecentUsageModel.OnlyDocs
    }

    property string query
    readonly property Kicker.RunnerModel runnerModel: Kicker.RunnerModel {
        query: launcher.query
        onRequestUpdateQuery: query => launcher.queryRequested(query)
        appletInterface: launcher
        mergeResults: true
        favoritesModel: launcher.rootModel.favoritesModel
    }
    // For example the calculator puts its result in the search field when it is run
    signal queryRequested(string query)
    //END

    readonly property Catalog catalog: Catalog {
        rootModel: launcher.rootModel
        recentFilesModel: launcher.recentFilesModel
    }

    readonly property Results results: Results {
        runnerModel: launcher.runnerModel
    }

    readonly property Item dragSource: Item {
        id: dragSource // BUG 449426
        property Item sourceItem
        Drag.onDragFinished: dragSource.sourceItem = null
        Drag.dragType: Drag.Automatic
        Drag.supportedActions: Qt.CopyAction | Qt.LinkAction | Qt.MoveAction
    }

    function closeAfterUse(): void {
        if (hideOnWindowDeactivate) {
            expanded = false
        }
    }

    hideOnWindowDeactivate: true

    Plasmoid.icon: Plasmoid.configuration.icon

    preferredRepresentation: onDesktop ? fullRepresentation : compactRepresentation

    fullRepresentation: FullRepresentation {
        launcher: launcher
        focus: true
    }

    compactRepresentation: CompactButton {
        launcher: launcher
    }

    Kicker.ProcessRunner {
        id: processRunner
    }

    Plasmoid.contextualActions: [
        PlasmaCore.Action {
            text: i18nc("@action:inmenu launches kmenuedit", "Edit Applications in Menu Editor…")
            icon.name: "kmenuedit"
            visible: Plasmoid.immutability !== PlasmaCore.Types.SystemImmutable
            onTriggered: processRunner.runMenuEditor()
        }
    ]

    // The model only drops files that no longer exist when it loads
    onExpandedChanged: expanded => {
        if (expanded) {
            recentFilesModel.refresh()
        }
    }

    Component.onCompleted: {
        // Kirigami fetches this over D-Bus: ask now so it is known when the launcher first opens
        Kirigami.InputMethod.willShowOnActive
        rootModel.refresh()
    }
}
