/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.plasmoid

/*
 * The favorites, which can be put in order here, and below them the files used last.
 */
LauncherPage {
    id: root

    readonly property var favorites: launcher.catalog.favorites
    readonly property var recentFiles: launcher.catalog.recentFiles
    readonly property var favoritesModel: launcher.rootModel.favoritesModel

    readonly property real fileHeight: Kirigami.Units.smallSpacing * 12
    readonly property int fileColumns: Math.max(1, Math.floor(availableWidth / (Kirigami.Units.gridUnit * 11)))
    readonly property int favoriteRows: recentFiles.length > 0 ? Math.max(1, Math.min(2, grid.rows - 1)) : grid.rows
    readonly property int capacity: grid.columns * favoriteRows
    readonly property int usedRows: Math.min(favoriteRows, Math.ceil(favorites.length / grid.columns))
    // As much space above the label as the last line of the names leaves free
    readonly property real filesY: topMargin + usedRows * grid.cellHeight + (usedRows > 0 ? Kirigami.Units.smallSpacing : 0)
    readonly property int fileRows: Math.max(1, Math.floor((height - filesY - sectionHeight - Kirigami.Units.smallSpacing * 2) / fileHeight))

    pages: {
        const width = Math.floor(availableWidth / fileColumns)
        const files = recentFiles.slice(0, fileColumns * fileRows).map((entry, index) =>
            rowCell(entry, sideMargin + (index % fileColumns) * width, filesY + sectionHeight + Math.floor(index / fileColumns) * fileHeight,
                    width, fileHeight, Kirigami.Units.iconSizes.medium, entry.note))
        const sections = recentFiles.length > 0
            ? [{ text: i18nc("@title:group", "Recent Files"), x: sideMargin, y: filesY, width: availableWidth }]
            : []
        return Array.from({ length: Math.max(1, Math.ceil(favorites.length / capacity)) }, (_, page) => ({
            cells: favorites.slice(page * capacity, (page + 1) * capacity).map((entry, index) => gridCell(entry, index, topMargin)).concat(files),
            sections,
        }))
    }

    PlasmaExtras.PlaceholderMessage {
        anchors.centerIn: parent
        width: parent.width - Kirigami.Units.gridUnit * 4
        visible: root.favorites.length === 0 && root.recentFiles.length === 0
        iconName: "bookmarks"
        text: i18nc("@info:status", "No favorites")
        explanation: i18nc("@info", "Right-click an application to add it here")
    }

    // The row of the model that something dropped here gets, or -1
    function rowAt(x: real, y: real): int {
        const logicalX = Application.layoutDirection === Qt.RightToLeft ? width - x : x
        const cell = cells.find(cell => cell.inGrid && logicalX >= cell.x && logicalX < cell.x + cell.width && y >= cell.y && y < cell.y + cell.height)
        return cell?.entry.row ?? -1
    }

    DropArea {
        anchors.fill: parent
        enabled: Plasmoid.immutability !== PlasmaCore.Types.SystemImmutable

        readonly property var draggedEntry: root.launcher.dragSource.sourceItem?.entry ?? null

        onPositionChanged: drag => {
            // Lights up where it would go
            const row = root.rowAt(drag.x, drag.y)
            root.currentIndex = root.cells.findIndex(cell => cell.inGrid && cell.entry.row === row)
            drag.accept(Qt.MoveAction)
        }
        onExited: root.currentIndex = -1
        onDropped: drop => {
            const model = root.favoritesModel
            const row = root.rowAt(drop.x, drop.y)
            // Later, as this makes the items anew and one of them is being dragged
            if (drop.source === root.launcher.dragSource && draggedEntry?.model === model) {
                const from = draggedEntry.row
                if (row >= 0 && row !== from) {
                    Qt.callLater(() => model.moveRow(from, row))
                }
            } else if (drop.hasUrls) {
                const urls = drop.urls.map(url => url.toString())
                Qt.callLater(() => urls.forEach((url, index) => model.addFavoriteTo(url, ":current", row >= 0 ? row + index : -1)))
            }
            drop.accept(Qt.MoveAction)
        }
    }
}
