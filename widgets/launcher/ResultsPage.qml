/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.plasma.extras as PlasmaExtras

/*
 * The results of a search: all of them, or those of one category.
 */
LauncherPage {
    id: root

    // The title of a category, or empty for all of them
    required property string title

    readonly property var categories: launcher.results.categories
    readonly property var category: categories.length === 1 ? categories[0] : categories.find(category => category.title === title) ?? null

    readonly property real rowHeight: Kirigami.Units.smallSpacing * 9
    readonly property real tallRowHeight: Math.round(Kirigami.Units.smallSpacing * 11.5)
    readonly property int maximumColumns: 3

    // Puts the categories next to and below each other in their order, in as many columns as needed
    function inColumns(categories: var, available: real): var {
        const heights = categories.map(category => sectionHeight + category.entries.length * rowHeight)
        const tallest = Math.max(0, ...heights)
        if (tallest <= available && categories.length <= maximumColumns) {
            return categories.map(category => [category])
        }
        // All columns should be about as high
        for (let limit = Math.min(tallest, available); ; limit = Math.min(limit + rowHeight, available)) {
            const columns = []
            let used = Infinity
            categories.forEach((category, index) => {
                if (used + heights[index] > limit) {
                    columns.push([])
                    used = 0
                }
                columns[columns.length - 1].push(category)
                used += heights[index]
            })
            if (columns.length <= maximumColumns || limit >= available) {
                return columns
            }
        }
    }

    function columnsPage(columns: var, top: real): var {
        const cells = []
        const sections = []
        const gap = Kirigami.Units.smallSpacing * 4
        const width = Math.floor((availableWidth - gap * (columns.length - 1)) / Math.max(1, columns.length))
        columns.forEach((column, index) => {
            const x = sideMargin + index * (width + gap)
            let y = top
            for (const category of column) {
                sections.push({ text: category.title, x, y, width })
                y += sectionHeight
                for (const entry of category.entries) {
                    cells.push(rowCell(entry, x, y, width, rowHeight, Kirigami.Units.iconSizes.smallMedium, ""))
                    y += rowHeight
                }
            }
        })
        return { cells, sections }
    }

    function overview(): var {
        const bottom = height - Kirigami.Units.smallSpacing * 2
        // Applications have large icons if they are the best results and there is enough space for them
        for (const metrics of categories[0]?.areApplications ? [grid, smallGrid] : []) {
            const applications = categories[0].entries
            const y = topMargin + Math.ceil(applications.length / metrics.columns) * metrics.cellHeight
            const others = categories.slice(1)
            const columns = inColumns(others, bottom - y)
            if (columns.length <= maximumColumns && others.every(category => sectionHeight + category.entries.length * rowHeight <= bottom - y)) {
                const page = columnsPage(columns, y)
                return [{
                    cells: applications.map((entry, index) => gridCell(entry, index, topMargin, metrics)).concat(page.cells),
                    sections: page.sections,
                }]
            }
        }

        const columns = inColumns(categories, bottom - topMargin)
        const pages = []
        for (let i = 0; i < columns.length; i += maximumColumns) {
            pages.push(columnsPage(columns.slice(i, i + maximumColumns), topMargin))
        }
        return pages
    }

    function categoryPages(): var {
        const capacity = category.areApplications ? grid.columns * grid.rows : Math.max(1, Math.floor(availableHeight / tallRowHeight))
        const pages = []
        for (let i = 0; i < category.entries.length; i += capacity) {
            const cells = category.entries.slice(i, i + capacity).map((entry, index) => category.areApplications
                ? gridCell(entry, index, topMargin)
                : rowCell(entry, sideMargin, topMargin + index * tallRowHeight, availableWidth, tallRowHeight, Kirigami.Units.iconSizes.medium, entry.description))
            pages.push({ cells, sections: [] })
        }
        return pages
    }

    pages: category ? categoryPages() : overview()

    alwaysLit: true

    PlasmaExtras.PlaceholderMessage {
        anchors.centerIn: parent
        width: parent.width - Kirigami.Units.gridUnit * 4
        visible: root.launcher.results.empty
        iconName: "edit-none"
        text: i18nc("@info:status", "Nothing found")
    }
}
