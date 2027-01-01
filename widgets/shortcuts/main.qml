/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.plasma.plasmoid
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.components as PlasmaComponents3
import org.kde.plasma.extras as PlasmaExtras
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM

import plasma.applet.org.qdrnt.shortcuts as Private

PlasmoidItem {
    id: root

    readonly property bool inPanel: (Plasmoid.location === PlasmaCore.Types.TopEdge
        || Plasmoid.location === PlasmaCore.Types.RightEdge
        || Plasmoid.location === PlasmaCore.Types.BottomEdge
        || Plasmoid.location === PlasmaCore.Types.LeftEdge)

    switchWidth: Kirigami.Units.gridUnit * 12
    switchHeight: Kirigami.Units.gridUnit * 12

    Plasmoid.icon: inPanel ? "preferences-desktop-keyboard-shortcut-symbolic" : "preferences-desktop-keyboard-shortcut"
    toolTipSubText: i18nc("@info:tooltip", "Find a keyboard shortcut by its name or its keys")

    Plasmoid.contextualActions: [
        PlasmaCore.Action {
            text: i18nc("@action:inmenu opens System Settings", "Shortcuts Settings…")
            icon.name: "configure-shortcuts"
            onTriggered: KCM.KCMLauncher.openSystemSettings("kcm_keys")
        }
    ]

    Private.ShortcutsModel {
        id: shortcutsModel
    }

    onExpandedChanged: expanded => {
        if (expanded) {
            shortcutsModel.reload();
        }
    }

    fullRepresentation: PlasmaExtras.Representation {
        Layout.minimumWidth: Kirigami.Units.gridUnit * 14
        Layout.minimumHeight: Kirigami.Units.gridUnit * 14
        Layout.preferredWidth: Kirigami.Units.gridUnit * 24
        Layout.preferredHeight: Kirigami.Units.gridUnit * 26

        collapseMarginsHint: true

        header: PlasmaExtras.PlasmoidHeading {
            // The field is as far from this side as from the others
            leftPadding: rightPadding

            contentItem: RowLayout {
                spacing: Kirigami.Units.smallSpacing

                PlasmaExtras.SearchField {
                    id: searchField
                    Layout.fillWidth: true

                    onTextChanged: {
                        shortcutsModel.filter = text;
                        listView.currentIndex = 0;
                    }

                    KeyNavigation.down: listView
                    Keys.onReturnPressed: (listView.currentItem as PlasmaComponents3.ItemDelegate)?.clicked()
                    Keys.onEnterPressed: Keys.returnPressed()
                    Keys.onEscapePressed: event => {
                        if (text !== "") {
                            text = "";
                        } else {
                            root.expanded = false;
                        }
                    }
                }

                PlasmaComponents3.ToolButton {
                    icon.name: "configure-symbolic"
                    display: PlasmaComponents3.AbstractButton.IconOnly
                    text: i18nc("@action:button", "Configure Keyboard Shortcuts…")
                    onClicked: KCM.KCMLauncher.openSystemSettings("kcm_keys")

                    PlasmaComponents3.ToolTip.text: text
                    PlasmaComponents3.ToolTip.visible: hovered
                    PlasmaComponents3.ToolTip.delay: Kirigami.Units.toolTipDelay
                }
            }
        }

        contentItem: PlasmaComponents3.ScrollView {
            implicitWidth: 0 // The items are as wide as the view
            contentWidth: availableWidth - listView.leftMargin - listView.rightMargin
            PlasmaComponents3.ScrollBar.horizontal.policy: PlasmaComponents3.ScrollBar.AlwaysOff

            contentItem: ListView {
                id: listView

                topMargin: Kirigami.Units.smallSpacing * 2
                bottomMargin: Kirigami.Units.smallSpacing * 2
                leftMargin: Kirigami.Units.smallSpacing * 2
                rightMargin: Kirigami.Units.smallSpacing * 2
                // contentX isn't always updated when the margins change (QTBUG-131478)
                onLeftMarginChanged: contentX = -leftMargin

                model: shortcutsModel
                clip: true
                keyNavigationWraps: true
                highlight: PlasmaExtras.Highlight {
                    // On the desktop, nobody may be about to choose one
                    visible: Plasmoid.formFactor !== PlasmaCore.Types.Planar || listView.activeFocus || searchField.text !== ""
                        || ((listView.currentItem as PlasmaComponents3.ItemDelegate)?.hovered ?? false)
                }
                highlightMoveDuration: 0
                highlightResizeDuration: 0

                Keys.onReturnPressed: (currentItem as PlasmaComponents3.ItemDelegate)?.clicked()
                Keys.onEnterPressed: Keys.returnPressed()
                Keys.onUpPressed: event => {
                    if (currentIndex === 0) {
                        searchField.forceActiveFocus(Qt.BacktabFocusReason);
                    } else {
                        event.accepted = false;
                    }
                }

                section.property: "componentName"
                section.delegate: SectionHeader {
                    required property string section

                    width: ListView.view.width - ListView.view.leftMargin - ListView.view.rightMargin
                    text: section
                }

                delegate: PlasmaComponents3.ItemDelegate {
                    id: delegate

                    required property int index
                    required property var model

                    width: ListView.view.width - ListView.view.leftMargin - ListView.view.rightMargin
                    leftPadding: Kirigami.Units.smallSpacing * 2
                    rightPadding: Kirigami.Units.smallSpacing * 2
                    text: model.display
                    Accessible.description: model.shortcutsText

                    contentItem: RowLayout {
                        spacing: Kirigami.Units.largeSpacing

                        PlasmaComponents3.Label {
                            id: name
                            Layout.fillWidth: true
                            text: delegate.model.display
                            elide: Text.ElideRight
                            textFormat: Text.PlainText
                        }

                        PlasmaComponents3.Label {
                            font.weight: Font.DemiBold
                            Layout.maximumWidth: Math.max(delegate.availableWidth / 2, delegate.availableWidth - name.implicitWidth - parent.spacing)
                            text: delegate.model.shortcutsText
                            elide: Text.ElideRight
                            textFormat: Text.PlainText
                        }
                    }

                    onHoveredChanged: {
                        if (hovered) {
                            ListView.view.currentIndex = index;
                        }
                    }
                    onClicked: {
                        root.expanded = false;
                        shortcutsModel.invoke(index);
                    }
                }

                // The list is loaded again when a shortcut changes, and stays where it is
                property int lastIndex: 0
                property int middleRow: -1
                property real middleY: 0
                Connections {
                    target: shortcutsModel
                    function onModelAboutToBeReset(): void {
                        listView.lastIndex = listView.currentIndex;
                        listView.middleRow = listView.atYBeginning ? -1 : listView.indexAt(0, listView.contentY + listView.height / 2);
                        listView.middleY = (listView.itemAtIndex(listView.middleRow)?.y ?? 0) - listView.contentY;
                    }
                    function onModelReset(): void {
                        Qt.callLater(() => {
                            listView.currentIndex = Math.min(listView.lastIndex, listView.count - 1);
                            const row = Math.min(listView.middleRow, listView.count - 1);
                            if (row < 0) {
                                listView.contentY = listView.originY - listView.topMargin;
                                return;
                            }
                            listView.positionViewAtIndex(row, ListView.Center);
                            listView.contentY = listView.itemAtIndex(row).y - listView.middleY;
                            listView.returnToBounds();
                        });
                    }
                }

                PlasmaExtras.PlaceholderMessage {
                    anchors.centerIn: parent
                    width: parent.width - Kirigami.Units.gridUnit * 4
                    visible: listView.count === 0 && !shortcutsModel.loading
                    iconName: searchField.text !== "" ? "edit-none" : "preferences-desktop-keyboard-shortcut"
                    text: searchField.text !== "" ? i18nc("@info:placeholder", "No matching shortcuts") : i18nc("@info:placeholder", "No shortcuts")
                }
            }
        }

        Connections {
            target: root
            function onExpandedChanged() {
                if (root.expanded) {
                    searchField.text = "";
                    listView.currentIndex = 0;
                    searchField.forceActiveFocus(Qt.PopupFocusReason);
                }
            }
        }
    }
}
