/*
    SPDX-FileCopyrightText: 2014 Sebastian Kügler <sebas@kde.org>
    SPDX-FileCopyrightText: 2021 Noah Davis <noahadvs@gmail.com>
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.plasmoid

import "code/tools.js" as Tools

/*
 * Something that can be opened: an icon with its name below it, or a row.
 */
T.ItemDelegate {
    id: root

    required property var modelData // a cell of the page
    required property int index
    required property LauncherPage page
    required property bool onCurrentPage

    readonly property var entry: modelData.entry
    readonly property bool inGrid: modelData.inGrid
    readonly property bool current: onCurrentPage && page.currentIndex === index
    readonly property bool isDragged: page.launcher.dragSource.sourceItem === root
    readonly property bool menuOpen: ActionMenu.menu.status === PlasmaExtras.Menu.Open && ActionMenu.menu.visualParent === root

    function use(): void {
        if (entry.model.trigger(entry.row, "", null)) {
            page.launcher.closeAfterUse()
        }
    }

    function openMenu(x = undefined, y = undefined): void {
        let actions = entry.hasActionList ? Entries.actionList(entry) : []
        const favoriteActions = Tools.createFavoriteActions(i18n, page.launcher.rootModel.favoritesModel, entry.favoriteId)
        if (favoriteActions) {
            // Next to the actions that add it to other places, or at the end
            const addToIndex = actions.findIndex(action => ["addToDesktop", "addToTaskManager", "addToPanel"].includes(action?.actionId))
            if (addToIndex >= 0) {
                actions.splice(addToIndex, 0, ...favoriteActions)
            } else {
                actions = actions.concat(actions.length > 0 ? [{ type: "separator" }] : [], favoriteActions)
            }
        }
        if (actions.length === 0) {
            return
        }
        ActionMenu.menu.visualParent = root
        ActionMenu.entry = entry
        ActionMenu.actionList = actions
        if (x !== undefined && y !== undefined) {
            ActionMenu.menu.open(x, y)
        } else {
            ActionMenu.menu.openRelative()
        }
    }

    Connections {
        target: ActionMenu
        enabled: root.menuOpen || ActionMenu.menu.visualParent === root
        function onTriggered(visualParent: Item): void {
            root.page.launcher.closeAfterUse()
        }
    }

    // Layouts that go from right to left are the mirror image
    x: Application.layoutDirection === Qt.RightToLeft ? page.width - modelData.x - modelData.width : modelData.x
    y: modelData.y
    width: modelData.width
    height: modelData.height
    z: isDragged ? 1 : 0

    leftPadding: inGrid ? Kirigami.Units.smallSpacing : Kirigami.Units.smallSpacing * 2
    rightPadding: leftPadding
    topPadding: inGrid ? modelData.padding : 0
    bottomPadding: 0
    spacing: inGrid ? modelData.spacing : Kirigami.Units.smallSpacing * 2

    hoverEnabled: false
    focusPolicy: Qt.NoFocus
    down: (mouseArea.pressed && (mouseArea.pressedButtons & Qt.LeftButton)) || isDragged || menuOpen

    text: entry.name
    Accessible.role: Accessible.ListItem
    Accessible.description: entry.description
    Accessible.onPressAction: use()

    contentItem: Loader {
        sourceComponent: root.inGrid ? gridContent : rowContent
    }

    component EntryIcon: Kirigami.Icon {
        implicitWidth: root.modelData.iconSize
        implicitHeight: implicitWidth
        animated: false
        source: root.entry.icon
    }

    Component {
        id: gridContent

        ColumnLayout {
            readonly property bool truncated: label.truncated
            readonly property alias icon: icon

            spacing: root.spacing

            EntryIcon {
                id: icon
                Layout.alignment: Qt.AlignHCenter | Qt.AlignTop

                Loader {
                    anchors.top: parent.top
                    anchors.right: parent.right
                    // At the side of the cell, to cover as little of the icon as possible
                    anchors.rightMargin: Math.ceil((parent.width - root.width) / 2) + Kirigami.Units.smallSpacing
                    active: root.entry.isNew
                    sourceComponent: Kirigami.Badge {
                        text: i18nc("@label Newly-installed app, badge, keep short", "New!")
                        type: Kirigami.Badge.Type.Positive
                        Accessible.name: i18nc("@label Accessible name for badge", "Newly-installed application")
                    }
                }
            }

            PC3.Label {
                id: label
                Layout.fillWidth: true
                Layout.fillHeight: true
                // Names in camel case are also made of words
                text: root.entry.name.replace(/([a-z])([A-Z])/g, "$1\u200b$2")
                textFormat: Text.PlainText
                horizontalAlignment: Text.AlignHCenter
                verticalAlignment: Text.AlignTop
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
            }
        }
    }

    Component {
        id: rowContent

        RowLayout {
            readonly property bool truncated: name.truncated || note.truncated
            readonly property alias icon: icon

            spacing: root.spacing

            EntryIcon {
                id: icon
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                PC3.Label {
                    id: name
                    Layout.fillWidth: true
                    text: root.entry.name
                    textFormat: Text.PlainText
                    // The end of the name of a file says what it is
                    elide: root.entry.favoriteId === "" && root.entry.url.toString().startsWith("file:") ? Text.ElideMiddle : Text.ElideRight
                    maximumLineCount: 1
                }

                PC3.Label {
                    id: note
                    Layout.fillWidth: true
                    visible: text.length > 0
                    text: root.modelData.note
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    maximumLineCount: 1
                    font: Kirigami.Theme.smallFont
                    opacity: 0.7
                }
            }
        }
    }

    PC3.ToolTip.text: {
        const content = (contentItem as Loader)?.item
        return content?.truncated ? [entry.name, inGrid ? "" : modelData.note].filter(text => text).join("\n") : ""
    }
    PC3.ToolTip.visible: mouseArea.containsMouse && PC3.ToolTip.text.length > 0 && !menuOpen
    PC3.ToolTip.delay: Kirigami.Units.toolTipDelay

    // in an item, because it sets a width of its own
    background: Item {
        PlasmaExtras.Highlight {
            anchors.fill: parent
            visible: root.current || root.menuOpen
            hovered: true
            pressed: root.down
        }
    }

    function drag(handler: DragHandler): void {
        const source = page.launcher.dragSource
        if (!handler.active) {
            source.Drag.active = false
            source.Drag.imageSource = ""
            source.sourceItem = null
            return
        }
        source.sourceItem = root
        const icon = (contentItem as Loader).item.icon
        icon.grabToImage(result => {
            if (!handler.active) {
                return
            }
            source.Drag.imageSource = result.url
            source.Drag.mimeData = { "text/uri-list": [root.entry.url] }
            source.Drag.active = true
        })
    }

    DragHandler {
        id: dragHandler
        enabled: root.entry.url.toString() !== "" && Plasmoid.immutability !== PlasmaCore.Types.SystemImmutable
        target: null // the item stays where it is
        onActiveChanged: root.drag(this)
    }

    MouseArea {
        id: mouseArea
        parent: root
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton

        onEntered: root.page.hoverItem(root, mouseX, mouseY)
        onPositionChanged: mouse => root.page.hoverItem(root, mouse.x, mouse.y)
        onExited: root.page.leaveItem(root)
        onPressed: mouse => {
            root.page.currentIndex = root.index
            // Menus open on press, like those of Qt Widgets
            if (mouse.button === Qt.RightButton) {
                root.openMenu(mouse.x, mouse.y)
            }
        }
        onClicked: mouse => {
            if (mouse.button === Qt.LeftButton) {
                root.use()
            }
        }

        TapHandler {
            acceptedDevices: PointerDevice.TouchScreen
            onLongPressed: root.openMenu(point.position.x, point.position.y)
        }
    }
}
