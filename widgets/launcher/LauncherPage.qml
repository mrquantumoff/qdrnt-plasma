/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3

/*
 * A page of the launcher. It never scrolls: what doesn't fit is on another page, with dots at the bottom to get there.
 *
 * The pages that are made from this say where everything is, so that they can put grids and lists next to each other and
 * the keyboard can still go from any item to the next one.
 */
Item {
    id: root

    required property var launcher

    // Smaller icons, because there are too many applications in one of the tabs
    property bool small: false

    // [{ cells: [{ entry, x, y, width, height, iconSize, inGrid, note, padding, spacing }], sections: [{ text, x, y, width }] }]
    property var pages: []
    // What is on the current page
    readonly property var cells: pages[pageIndex]?.cells ?? []
    readonly property int pageCount: Math.max(1, pages.length)
    property int pageIndex: 0

    property int currentIndex: -1
    // Something is always lit, as Enter opens the first result of a search
    property bool alwaysLit: false
    property bool litByPointer: false

    //BEGIN Metrics
    readonly property real sideMargin: Kirigami.Units.smallSpacing * 4
    readonly property real topMargin: Kirigami.Units.smallSpacing * 3
    readonly property real dotsHeight: Kirigami.Units.smallSpacing * 5
    readonly property real availableWidth: width - sideMargin * 2
    readonly property real availableHeight: height - topMargin - dotsHeight

    component GridMetrics: QtObject {
        property int iconSize
        property real padding
        property real spacing
        property real minimumWidth
        readonly property real minimumHeight: Math.ceil(padding + iconSize + spacing + fontMetrics.height * 2)
        readonly property int columns: Math.max(1, Math.floor(root.availableWidth / minimumWidth))
        readonly property int rows: Math.max(1, Math.floor(root.availableHeight / minimumHeight))
        readonly property real cellWidth: Math.floor(root.availableWidth / columns)
        readonly property real cellHeight: Math.floor(root.availableHeight / rows)
    }

    readonly property GridMetrics largeGrid: GridMetrics {
        iconSize: Kirigami.Units.iconSizes.huge
        padding: Kirigami.Units.smallSpacing * 3
        spacing: Kirigami.Units.smallSpacing * 2
        minimumWidth: Kirigami.Units.gridUnit * 6.75
    }
    readonly property GridMetrics smallGrid: GridMetrics {
        iconSize: Kirigami.Units.iconSizes.large
        padding: Kirigami.Units.smallSpacing * 1.5
        spacing: Kirigami.Units.smallSpacing
        minimumWidth: Kirigami.Units.gridUnit * 5.625
    }
    readonly property GridMetrics grid: small ? smallGrid : largeGrid
    readonly property real sectionHeight: sectionMetrics.implicitHeight

    // Five columns and three rows of large icons, or six columns and four rows of smaller ones
    implicitWidth: Math.ceil(Math.max(largeGrid.minimumWidth * 5, smallGrid.minimumWidth * 6)) + sideMargin * 2
    implicitHeight: Math.max(largeGrid.minimumHeight * 3, (smallGrid.minimumHeight + Kirigami.Units.smallSpacing / 2) * 4) + topMargin + dotsHeight

    FontMetrics {
        id: fontMetrics
        font: Kirigami.Theme.defaultFont
    }

    SectionHeader {
        id: sectionMetrics
        visible: false
        text: "M"
    }

    function gridCell(entry: var, index: int, y: real, metrics = grid): var {
        return {
            entry,
            x: sideMargin + (index % metrics.columns) * metrics.cellWidth,
            y: y + Math.floor(index / metrics.columns) * metrics.cellHeight,
            width: metrics.cellWidth,
            height: metrics.cellHeight,
            iconSize: metrics.iconSize,
            padding: metrics.padding,
            spacing: metrics.spacing,
            inGrid: true,
            note: "",
        }
    }

    function rowCell(entry: var, x: real, y: real, width: real, height: real, iconSize: int, note: string): var {
        return { entry, x, y, width, height, iconSize, note, inGrid: false, padding: 0, spacing: 0 }
    }
    //END

    //BEGIN Pointer
    function hoverItem(item: Item, x: real, y: real): void {
        // Items that appear or move below the pointer must not take the place of what the keyboard is on
        if (launcher.fullRepresentationItem?.pointerMoved(item.mapToItem(null, x, y))) {
            currentIndex = item.index
            litByPointer = true
        }
    }

    function leaveItem(item: Item): void {
        if (litByPointer && !alwaysLit && currentIndex === item.index) {
            currentIndex = -1
        }
    }
    //END

    //BEGIN Keyboard
    // The item in this direction, or -1
    function neighbor(dx: int, dy: int): int {
        const from = cells[currentIndex]
        let result = -1
        let shortest = Infinity
        for (let i = 0; from && i < cells.length; ++i) {
            const cell = cells[i]
            const x = cell.x + cell.width / 2 - from.x - from.width / 2
            const y = cell.y + cell.height / 2 - from.y - from.height / 2
            const along = x * dx + y * dy
            const across = Math.abs(x * dy + y * dx)
            if (along < 1 || (dx !== 0 && across >= (cell.height + from.height) / 2)) {
                continue
            }
            // The next row comes first, and in that the closest item
            const distance = along * 1000 + across
            if (distance < shortest) {
                shortest = distance
                result = i
            }
        }
        return result
    }

    function move(dx: int, dy: int): bool {
        litByPointer = false
        const next = neighbor(dx, dy)
        if (next >= 0) {
            currentIndex = next
            return true
        }
        const y = cells[currentIndex]?.y ?? 0
        if (dx === 0 || !flip(dx)) {
            return false
        }
        // The same row on the other page, starting at the side that this comes from
        let best = -1
        for (let i = 0; i < cells.length; ++i) {
            const difference = Math.abs(cells[i].y - y) - (best < 0 ? Infinity : Math.abs(cells[best].y - y))
            if (difference < 0 || (difference === 0 && (cells[i].x - cells[best].x) * dx < 0)) {
                best = i
            }
        }
        currentIndex = best
        return true
    }

    function flip(delta: int): bool {
        const next = pageIndex + delta
        if (next < 0 || next >= pageCount) {
            return false
        }
        currentIndex = -1
        pageIndex = next
        if (alwaysLit) {
            currentIndex = 0
        }
        return true
    }

    function currentItem(): LauncherItem {
        return (view.currentItem as Sheet)?.itemAt(currentIndex) ?? null
    }
    //END

    function reset(): void {
        pageIndex = 0
        currentIndex = -1
    }

    onPageCountChanged: if (pageIndex >= pageCount) {
        pageIndex = Math.max(0, pageCount - 1)
    }
    onCellsChanged: if (currentIndex >= cells.length) {
        currentIndex = -1
    }

    component Sheet: Item {
        id: sheet

        required property int index
        readonly property bool current: PC3.SwipeView.isCurrentItem
        // Only made when it is needed, then it is there
        property bool visited: current
        readonly property var page: visited ? root.pages[index] : null

        function itemAt(index: int): LauncherItem {
            return repeater.itemAt(index) as LauncherItem
        }

        onCurrentChanged: visited = true
        visible: current

        Repeater {
            model: sheet.page?.sections ?? []
            delegate: SectionHeader {
                required property var modelData
                x: Application.layoutDirection === Qt.RightToLeft ? root.width - modelData.x - modelData.width : modelData.x
                y: modelData.y
                width: modelData.width
                text: modelData.text
            }
        }

        Repeater {
            id: repeater
            model: sheet.page?.cells ?? []
            delegate: LauncherItem {
                page: root
                onCurrentPage: sheet.current
            }
        }
    }

    PC3.SwipeView {
        id: view
        anchors.fill: parent
        interactive: false
        currentIndex: root.pageIndex

        Repeater {
            model: root.pageCount
            delegate: Sheet {}
        }
    }

    PC3.PageIndicator {
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        height: root.dotsHeight
        visible: root.pageCount > 1
        interactive: true
        focusPolicy: Qt.NoFocus
        count: root.pageCount
        currentIndex: root.pageIndex
        onCurrentIndexChanged: {
            root.pageIndex = currentIndex
            currentIndex = Qt.binding(() => root.pageIndex)
        }
    }
}
