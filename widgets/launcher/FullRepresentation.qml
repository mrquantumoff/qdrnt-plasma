/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3
import org.kde.plasma.extras as PlasmaExtras

/*
 * The keyboard is always in the search field, so that typing starts a search and input methods work. The keys that it has
 * no use for go to the tabs and to what is lit on the page.
 */
PlasmaExtras.Representation {
    id: root

    required property var launcher

    readonly property var tabs: launcher.catalog.tabs
    readonly property bool searching: heading.searching
    readonly property LauncherPage page: ((searching ? results : pages).currentItem as Loader)?.item as LauncherPage

    // Large icons as long as every tab fits in a single page
    readonly property bool small: launcher.catalog.largestTab > metrics.largeGrid.columns * metrics.largeGrid.rows

    // The arrow keys are for the results instead of the text
    property bool browsing: false
    // Enter was pressed before there were any results
    property bool openWhenUpdated: false
    property point lastPointer: Qt.point(-1, -1)

    collapseMarginsHint: true

    // The page goes to the edges of the window, whose padding comes on top of this
    Layout.minimumWidth: metrics.implicitWidth + heading.leftInset + heading.rightInset
    Layout.minimumHeight: metrics.implicitHeight + heading.implicitHeight + heading.topInset
    Layout.preferredWidth: Layout.minimumWidth
    Layout.preferredHeight: Layout.minimumHeight

    function pointerMoved(position: point): bool {
        const moved = position !== lastPointer && lastPointer.x >= 0
        lastPointer = position
        return moved
    }

    function lightFirstResult(): void {
        browsing = false
        if (searching && page !== null) {
            page.currentIndex = page.cells.length > 0 ? 0 : -1
        }
    }

    function reset(): void {
        browsing = false
        lastPointer = Qt.point(-1, -1)
        heading.reset()
        for (let i = 0; i < pages.count; ++i) {
            ((pages.itemAt(i) as Loader)?.item as LauncherPage)?.reset()
        }
        for (let i = 0; i < results.count; ++i) {
            ((results.itemAt(i) as Loader)?.item as LauncherPage)?.reset()
        }
    }

    // Ctrl+H/J/K/L can be used in place of the arrow keys
    function navigationKey(event: KeyEvent): int {
        if (event.modifiers & Qt.ControlModifier) {
            switch (event.key) {
            case Qt.Key_H: return Qt.Key_Left
            case Qt.Key_J: return Qt.Key_Down
            case Qt.Key_K: return Qt.Key_Up
            case Qt.Key_L: return Qt.Key_Right
            }
        }
        return event.key
    }

    function handleKey(event: KeyEvent): bool {
        const lit = page !== null && page.currentIndex >= 0
        const key = navigationKey(event)
        // The arrow keys select text together with Shift, and go to the next word with Ctrl
        const editing = searching && (!browsing || event.modifiers & Qt.ShiftModifier)

        switch (key) {
        case Qt.Key_Left:
        case Qt.Key_Right: {
            if (editing) {
                return false
            }
            const step = (key === Qt.Key_Right) !== (Application.layoutDirection === Qt.RightToLeft) ? 1 : -1
            if (lit) {
                page.move(step, 0)
            } else {
                heading.changeTab(step)
            }
            return true
        }
        case Qt.Key_Down:
            if (lit) {
                page.move(0, 1)
            } else if (page?.cells.length > 0) {
                page.litByPointer = false
                page.currentIndex = 0
            }
            browsing = true
            return true
        case Qt.Key_Up:
            if (lit && !page.move(0, -1)) {
                // To the tabs
                page.currentIndex = -1
                browsing = true
            }
            return true
        case Qt.Key_PageDown:
        case Qt.Key_PageUp:
            page?.flip(key === Qt.Key_PageDown ? 1 : -1)
            return true
        case Qt.Key_Tab:
        case Qt.Key_Backtab:
            if (!(event.modifiers & Qt.ControlModifier)) {
                return false
            }
            heading.changeTab(key === Qt.Key_Backtab || event.modifiers & Qt.ShiftModifier ? -1 : 1)
            return true
        case Qt.Key_Return:
        case Qt.Key_Enter:
            if (searching && launcher.results.outdated) {
                openWhenUpdated = true
            } else {
                page?.currentItem()?.use()
            }
            return true
        case Qt.Key_Menu:
            page?.currentItem()?.openMenu()
            return true
        case Qt.Key_Escape:
            if (!searching) {
                return false // closes the launcher
            }
            heading.searchField.clear()
            return true
        }
        return false
    }

    onSearchingChanged: {
        browsing = false
        if (!searching && page !== null) {
            page.currentIndex = -1
        }
    }

    Connections {
        target: heading.searchField
        function onTextEdited(): void { root.browsing = false }
        function onTextChanged(): void {
            root.openWhenUpdated = false
            root.launcher.query = heading.searchField.text
        }
    }

    Connections {
        target: root.launcher
        function onQueryRequested(query: string): void {
            heading.searchField.text = query
        }
        function onExpandedChanged(): void {
            if (!root.launcher.expanded) {
                root.reset()
            } else if (!Kirigami.InputMethod.willShowOnActive) {
                heading.searchField.forceActiveFocus(Qt.OtherFocusReason)
            }
        }
    }

    Connections {
        target: root.launcher.results
        // Enter opens the best result, unless something else has been chosen
        function onUpdated(): void {
            if (!root.browsing) {
                root.lightFirstResult()
            }
            if (root.openWhenUpdated && !root.launcher.results.outdated) {
                root.openWhenUpdated = false
                root.page?.currentItem()?.use()
            }
        }
    }

    // Typing goes to the search field from everywhere else
    Keys.onPressed: event => {
        event.accepted = handleKey(event)
        if (!event.accepted && !heading.searchField.activeFocus && event.text.length > 0 && event.text.charCodeAt(0) >= 32) {
            heading.searchField.forceActiveFocus(Qt.ShortcutFocusReason)
            heading.searchField.insert(heading.searchField.cursorPosition, event.text)
            event.accepted = true
        }
    }

    header: Header {
        id: heading

        launcher: root.launcher
        searchTabs: [
            { id: "", title: i18nc("@title:tab all search results", "All"), count: -1 },
            ...root.launcher.results.categories.map(category => ({ id: category.title, title: category.title, count: category.entries.length })),
        ]

        searchField.Keys.priority: Keys.BeforeItem
        searchField.Keys.onPressed: event => event.accepted = root.handleKey(event)

        onSearchTabIdChanged: {
            if (root.searching && root.page !== null) {
                root.page.pageIndex = 0
            }
            Qt.callLater(root.lightFirstResult)
        }
    }

    contentItem: Item {
        clip: true

        LauncherPage {
            id: metrics
            anchors.fill: parent
            visible: false
            launcher: root.launcher
        }

        component PageLoader: Loader {
            readonly property bool current: PC3.SwipeView.isCurrentItem && PC3.SwipeView.view.visible
            // Only made when it is needed, then it is there
            property bool visited: current
            onCurrentChanged: visited = true
            visible: PC3.SwipeView.isCurrentItem
            active: visited
        }

        PC3.SwipeView {
            id: pages
            anchors.fill: parent
            interactive: false
            visible: !root.searching
            currentIndex: heading.tabIndex

            Repeater {
                model: root.tabs

                delegate: PageLoader {
                    id: pageLoader

                    required property var modelData

                    sourceComponent: modelData.id === "favorites" ? favoritesComponent : appsComponent

                    Component {
                        id: favoritesComponent
                        FavoritesPage {
                            launcher: root.launcher
                            small: root.small
                        }
                    }
                    Component {
                        id: appsComponent
                        AppsPage {
                            launcher: root.launcher
                            small: root.small
                            entries: root.launcher.catalog.apps[pageLoader.modelData.id] ?? []
                        }
                    }
                }
            }
        }

        PC3.SwipeView {
            id: results
            anchors.fill: parent
            interactive: false
            visible: root.searching
            currentIndex: heading.searchTabIndex

            Repeater {
                model: heading.searchTabs.length
                delegate: PageLoader {
                    id: resultsLoader

                    required property int index

                    sourceComponent: ResultsPage {
                        launcher: root.launcher
                        small: root.small
                        title: heading.searchTabs[resultsLoader.index]?.id ?? ""
                    }
                }
            }
        }

        // Up and down for the pages of a tab, sideways for the tabs
        WheelHandler {
            id: wheelHandler
            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
            property real sideways: 0
            property real upright: 0
            onActiveChanged: if (!active) {
                sideways = 0
                upright = 0
            }
            onWheel: event => {
                sideways += event.angleDelta.x
                upright += event.angleDelta.y
                if (Math.abs(sideways) >= 120) {
                    heading.changeTab((sideways > 0) !== (Application.layoutDirection === Qt.RightToLeft) ? -1 : 1)
                    sideways = 0
                    upright = 0
                } else if (Math.abs(upright) >= 120) {
                    root.page?.flip(upright > 0 ? -1 : 1)
                    sideways = 0
                    upright = 0
                }
            }
        }
    }
}
