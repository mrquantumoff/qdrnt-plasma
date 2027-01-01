/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.draganddrop as DragDrop
import org.kde.kirigami as Kirigami
import org.kde.kitemmodels as KItemModels
import org.kde.plasma.components as PC3
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.plasmoid
import org.kde.private.desktopcontainment.folder as Folder

// The files in the trash, with the model and the menus of Plasma's folder view
PlasmoidItem {
    id: root

    property int count: 0
    readonly property bool inPanel: Plasmoid.formFactor !== PlasmaCore.Types.Planar

    Plasmoid.title: i18nc("@title the name of the widget", "Trash")
    Plasmoid.icon: (count > 0 ? "user-trash-full" : "user-trash") + (inPanel ? "-symbolic" : "")
    toolTipSubText: count > 0 ? i18ncp("@info:status the trash contains this many items", "One item", "%1 items", count) : i18nc("@info:status the trash is empty", "Empty")

    switchWidth: Kirigami.Units.gridUnit * 9
    switchHeight: Kirigami.Units.gridUnit * 9

    Plasmoid.contextualActions: [
        PlasmaCore.Action {
            text: i18nc("@action:inmenu Open the trash", "Open")
            icon.name: "document-open-symbolic"
            onTriggered: Qt.openUrlExternally("trash:/")
        },
        PlasmaCore.Action {
            text: i18nc("@action:inmenu Empty the trash", "Empty")
            icon.name: "trash-empty-symbolic"
            enabled: root.count > 0
            onTriggered: folder.action("emptyTrash").trigger()
        }
    ]

    Folder.FolderModel {
        id: folder

        url: "trash:/"
        usedByContainment: false
        applet: Plasmoid
        sortMode: 0 // the name
        filterMode: 0
        previews: false
        viewAdapter: adapter

        function counted(): void {
            root.count = rowCount();
        }

        // KIO gives every file twice when another widget lists the trash at the same time, as after logging in
        property int attempts: 0
        function doubled(): bool {
            const role = KItemModels.KRoleNames.role("url");
            const seen = new Set();
            for (let row = 0; row < rowCount(); ++row) {
                seen.add(String(data(index(row, 0), role)));
            }
            return role >= 0 && seen.size < rowCount();
        }
        onListingCompleted: {
            if (attempts < 5 && doubled()) {
                ++attempts;
                again.start();
            } else {
                attempts = 0;
            }
        }
        onRowsInserted: counted()
        onRowsRemoved: counted()
        onModelReset: counted()
        onLayoutChanged: counted()
    }

    Timer {
        id: again
        interval: 200 + Math.random() * 800
        onTriggered: {
            folder.url = "";
            folder.url = "trash:/";
        }
    }

    Folder.ItemViewAdapter {
        id: adapter
        adapterModel: folder
        adapterIconSize: Kirigami.Units.iconSizes.large
        adapterVisibleArea: Qt.rect(0, 0, 1000, 1000)
    }

    // The one of the folder view only has Delete when Dolphin shows it next to Move to Trash
    PlasmaExtras.Menu {
        id: menu

        function show(item: Item, x: real, y: real): void {
            folder.updateActions();
            visualParent = item;
            open(x, y);
        }

        PlasmaExtras.MenuItem {
            action: folder.action("restoreFromTrash")
        }
        PlasmaExtras.MenuItem {
            separator: true
        }
        PlasmaExtras.MenuItem {
            action: folder.action("cut")
        }
        PlasmaExtras.MenuItem {
            action: folder.action("copy")
        }
        PlasmaExtras.MenuItem {
            separator: true
        }
        PlasmaExtras.MenuItem {
            action: folder.action("del")
        }
        PlasmaExtras.MenuItem {
            separator: true
        }
        PlasmaExtras.MenuItem {
            text: i18nc("@action:inmenu", "Properties")
            icon: "document-properties"
            onClicked: folder.openPropertiesDialog()
        }
    }

    Component.onCompleted: Plasmoid.removeInternalAction("configure")

    fullRepresentation: PlasmaExtras.Representation {
        id: full

        Layout.minimumWidth: Kirigami.Units.gridUnit * 10
        Layout.minimumHeight: Kirigami.Units.gridUnit * 10
        Layout.preferredWidth: Kirigami.Units.gridUnit * 20
        Layout.preferredHeight: Kirigami.Units.gridUnit * 18

        collapseMarginsHint: true

        header: PlasmaExtras.PlasmoidHeading {
            contentItem: RowLayout {
                spacing: Kirigami.Units.smallSpacing

                Kirigami.Heading {
                    Layout.leftMargin: Kirigami.Units.smallSpacing
                    level: 3
                    text: Plasmoid.title
                    textFormat: Text.PlainText
                }
                PC3.Label {
                    Layout.fillWidth: true
                    Layout.leftMargin: Kirigami.Units.smallSpacing
                    text: root.toolTipSubText
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    opacity: 0.66
                }
                PC3.ToolButton {
                    icon.name: "trash-empty-symbolic"
                    display: PC3.AbstractButton.IconOnly
                    enabled: root.count > 0
                    text: i18nc("@action:button", "Empty the trash")
                    onClicked: folder.action("emptyTrash").trigger()
                    PC3.ToolTip.text: text
                    PC3.ToolTip.visible: hovered
                    PC3.ToolTip.delay: Kirigami.Units.toolTipDelay
                }
            }
        }

        contentItem: PC3.ScrollView {
            id: scroll

            PC3.ScrollBar.horizontal.policy: PC3.ScrollBar.AlwaysOff

            DragDrop.DropArea {
                parent: scroll
                anchors.fill: parent
                z: -1
                onDrop: event => folder.dropCwd(event)
            }

            contentItem: GridView {
                id: grid

                readonly property real space: width - leftMargin - rightMargin
                readonly property int columns: Math.max(1, Math.floor(space / (Kirigami.Units.gridUnit * 5)))

                leftMargin: Kirigami.Units.smallSpacing * 2
                rightMargin: leftMargin
                topMargin: leftMargin
                bottomMargin: leftMargin
                cellWidth: Math.floor(space / columns)
                cellHeight: Kirigami.Units.iconSizes.large + Kirigami.Units.gridUnit * 3
                clip: true
                model: folder
                currentIndex: -1
                activeFocusOnTab: true
                keyNavigationEnabled: true
                boundsBehavior: Flickable.StopAtBounds

                function chosen(): void {
                    if (currentIndex >= 0) {
                        folder.clearSelection();
                        folder.setSelected(currentIndex);
                    }
                }
                onCurrentIndexChanged: chosen()
                Keys.onReturnPressed: folder.runSelected()
                Keys.onDeletePressed: folder.deleteSelected()
                Keys.onMenuPressed: if (currentItem) {
                    menu.show(currentItem, 0, currentItem.height);
                }

                delegate: MouseArea {
                    id: item

                    required property int index
                    required property var model

                    width: grid.cellWidth
                    height: grid.cellHeight
                    hoverEnabled: true
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    Accessible.name: model.display ?? ""
                    Accessible.role: Accessible.ListItem

                    onPressed: mouse => {
                        grid.forceActiveFocus(Qt.MouseFocusReason);
                        grid.currentIndex = index;
                        grid.chosen();
                        if (mouse.button === Qt.RightButton) {
                            menu.show(item, mouse.x, mouse.y);
                        }
                    }
                    onDoubleClicked: mouse => {
                        if (mouse.button === Qt.LeftButton) {
                            folder.runSelected();
                        }
                    }

                    PlasmaExtras.Highlight {
                        anchors.fill: parent
                        hovered: true
                        pressed: item.GridView.isCurrentItem
                        visible: item.containsMouse || item.GridView.isCurrentItem
                    }

                    ColumnLayout {
                        anchors.fill: parent
                        anchors.margins: Kirigami.Units.smallSpacing
                        anchors.topMargin: Kirigami.Units.smallSpacing * 2
                        spacing: Kirigami.Units.smallSpacing

                        Kirigami.Icon {
                            Layout.alignment: Qt.AlignHCenter
                            implicitWidth: Kirigami.Units.iconSizes.large
                            implicitHeight: implicitWidth
                            animated: false
                            source: item.model.decoration
                        }
                        PC3.Label {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            text: item.model.display ?? ""
                            textFormat: Text.PlainText
                            horizontalAlignment: Text.AlignHCenter
                            verticalAlignment: Text.AlignTop
                            wrapMode: Text.Wrap
                            maximumLineCount: 2
                            elide: Text.ElideMiddle
                        }
                    }
                }

                PlasmaExtras.PlaceholderMessage {
                    parent: scroll
                    anchors.centerIn: parent
                    width: parent.width - Kirigami.Units.gridUnit * 2
                    visible: root.count === 0
                    iconName: "user-trash-symbolic"
                    text: i18nc("@info:status", "The trash is empty")
                }
            }
        }
    }
}
