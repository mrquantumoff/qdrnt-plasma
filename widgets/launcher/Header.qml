/*
    SPDX-FileCopyrightText: 2014 Sebastian Kügler <sebas@kde.org>
    SPDX-FileCopyrightText: 2020 Carl Schwan <carl@carlschwan.eu>
    SPDX-FileCopyrightText: 2021 Noah Davis <noahadvs@gmail.com>
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T

import org.kde.config as KConfig
import org.kde.coreaddons as KCoreAddons
import org.kde.kcmutils as KCM
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg
import org.kde.plasma.components as PC3
import org.kde.plasma.extras as PlasmaExtras

/*
 * The search field with the user and the session next to it, and the tabs, which stand on the page below.
 */
PlasmaExtras.PlasmoidHeading {
    id: root

    required property var launcher

    readonly property alias searchField: searchField
    readonly property bool searching: searchField.text.length > 0

    // [{ id, title, count }], while searching with the numbers of results
    property var searchTabs: []

    readonly property PC3.TabBar tabBar: searching ? searchBar : tabsBar
    readonly property int tabIndex: tabsBar.currentIndex
    readonly property int searchTabIndex: Math.max(0, searchTabs.findIndex(tab => tab.id === searchTabId))
    // The place of a tab changes with the results, which are not all found at the same time
    property string searchTabId: ""

    function changeTab(step: int): void {
        const index = Math.max(0, Math.min(tabBar.count - 1, tabBar.currentIndex + step))
        if (searching) {
            searchTabId = searchTabs[index].id
        } else {
            tabsBar.setCurrentIndex(index)
        }
    }

    function updateSearchTab(): void {
        searchBar.setCurrentIndex(searchTabIndex)
    }

    onSearchTabIndexChanged: updateSearchTab()
    onSearchTabsChanged: Qt.callLater(updateSearchTab)

    function reset(): void {
        searchField.clear()
        tabsBar.setCurrentIndex(0)
        searchTabId = ""
    }

    // The tabs go from edge to edge and down to the page
    leftPadding: leftInset
    rightPadding: rightInset
    bottomPadding: bottomInset
    topPadding: topInset + Kirigami.Units.smallSpacing * 2

    KCoreAddons.KUser {
        id: user
    }

    contentItem: ColumnLayout {
        spacing: Kirigami.Units.smallSpacing * 2

        RowLayout {
            Layout.leftMargin: Kirigami.Units.smallSpacing * 2
            Layout.rightMargin: Kirigami.Units.smallSpacing * 2
            spacing: Kirigami.Units.smallSpacing * 2

            T.ToolButton {
                id: avatarButton

                Layout.preferredHeight: searchField.implicitHeight
                Layout.preferredWidth: searchField.implicitHeight

                display: PC3.AbstractButton.IconOnly
                text: i18nc("@action:button icon-only, for tooltip/Accessible", "Open user settings")
                enabled: KConfig.KAuthorized.authorizeControlModule("kcm_users")
                hoverEnabled: enabled

                PC3.ToolTip.text: text
                PC3.ToolTip.delay: Kirigami.Units.toolTipDelay
                PC3.ToolTip.visible: hovered

                HoverHandler {
                    cursorShape: Qt.PointingHandCursor
                }

                contentItem: Kirigami.Avatar {
                    name: user.fullName
                    // The icon property emits two signals in a row during which it changes to an empty URL and probably back
                    // to the same static file path, so the image must not be cached.
                    cache: false
                    source: user.faceIconUrl
                }
                leftInset: down ? -2 : -1
                topInset: leftInset
                rightInset: leftInset
                bottomInset: leftInset
                background: Rectangle {
                    radius: width
                    color: avatarButton.hovered || avatarButton.visualFocus ? Kirigami.Theme.highlightColor : Qt.alpha(Kirigami.Theme.textColor, 0.2)
                }

                onClicked: {
                    KCM.KCMLauncher.openSystemSettings("kcm_users")
                    root.launcher.closeAfterUse()
                }
            }

            PlasmaExtras.SearchField {
                id: searchField
                Layout.fillWidth: true
                focus: true
                // It always has the keyboard, so there is no need to say so
                background: KSvg.FrameSvgItem {
                    imagePath: "widgets/lineedit"
                    prefix: "base"
                }
            }

            SessionButton {
                id: sessionButton
                Layout.preferredHeight: searchField.implicitHeight
                Layout.preferredWidth: searchField.implicitHeight
                onUsed: root.launcher.closeAfterUse()
            }
        }

        Item {
            Layout.fillWidth: true
            implicitHeight: tabsBar.implicitHeight

            component Bar: PC3.TabBar {
                anchors.fill: parent
                implicitWidth: 0 // as wide as the page
                position: PC3.TabBar.Header
                focusPolicy: Qt.NoFocus
            }

            Bar {
                id: tabsBar
                visible: !root.searching

                // Every tab gets the same space around its title. As that is bold in the current one, all are as wide as
                // if they were.
                readonly property real titlesWidth: root.launcher.catalog.tabs.reduce((sum, tab) => sum + titleWidth(tab.title), 0)
                readonly property real space: Math.floor((availableWidth - titlesWidth - spacing * (count - 1)) / Math.max(1, count))

                function titleWidth(title: string): real {
                    return Math.ceil(boldMetrics.advanceWidth(title))
                }

                FontMetrics {
                    id: boldMetrics
                    font.family: tabsBar.font.family
                    font.pointSize: tabsBar.font.pointSize
                    font.weight: Font.DemiBold
                }

                Repeater {
                    model: root.launcher.catalog.tabs
                    delegate: PC3.TabButton {
                        required property var modelData
                        text: modelData.title
                        width: tabsBar.titleWidth(text) + tabsBar.space
                        focusPolicy: Qt.NoFocus
                    }
                }
            }

            // not in the bar, which would count it
            PC3.TabButton {
                id: tabMetrics
                visible: false
                text: "M"
            }

            Bar {
                id: searchBar
                visible: root.searching

                // The results of the kinds that there is no space for are still among all of them
                readonly property real tabPadding: tabMetrics.implicitWidth - tabMetrics.implicitContentWidth
                readonly property int fittingTabs: {
                    let used = 0
                    const next = root.searchTabs.findIndex((tab, index) => {
                        used += tabsBar.titleWidth(tabText(tab)) + tabPadding + (index > 0 ? spacing : 0)
                        return used > availableWidth
                    })
                    return next < 0 ? root.searchTabs.length : Math.max(1, next)
                }

                onCountChanged: Qt.callLater(root.updateSearchTab)

                function tabText(tab: var): string {
                    return tab.count >= 0
                        ? i18nc("@title:tab kind of search result, %2 is how many there are", "%1\u2002%2", tab.title, tab.count)
                        : tab.title
                }

                Repeater {
                    // The titles change with every result, the tabs only with their number
                    model: searchBar.fittingTabs
                    delegate: PC3.TabButton {
                        required property int index
                        readonly property var tab: root.searchTabs[index]
                        width: implicitWidth // the numbers need more space in some of them
                        text: tab ? searchBar.tabText(tab) : ""
                        onClicked: root.searchTabId = tab.id
                        focusPolicy: Qt.NoFocus
                    }
                }
            }

            WheelHandler {
                acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                // The total amount, which works better with touchpads
                onWheel: {
                    if (Math.abs(rotation) >= 15) {
                        root.changeTab(rotation > 0 ? -1 : 1)
                        rotation = 0
                    }
                }
            }
        }
    }
}
