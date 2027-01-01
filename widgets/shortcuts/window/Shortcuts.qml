/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import QtQml.Models

import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCMUtils

Kirigami.ApplicationWindow {
    id: window

    required property QtObject shortcutsModel

    title: i18nc("@title:window", "Keyboard Shortcuts")
    width: Kirigami.Units.gridUnit * 50
    height: Kirigami.Units.gridUnit * 36
    minimumWidth: Kirigami.Units.gridUnit * 20
    minimumHeight: Kirigami.Units.gridUnit * 15

    Shortcut {
        sequences: [StandardKey.Cancel]
        onActivated: window.close()
    }

    DelegateModel {
        id: components
        model: window.shortcutsModel
        delegate: QtObject {}
    }

    pageStack.initialPage: Kirigami.ScrollablePage {
        titleDelegate: Kirigami.SearchField {
            Layout.fillWidth: true
            Component.onCompleted: Qt.callLater(forceActiveFocus)
            onTextChanged: window.shortcutsModel.filter = text
        }

        actions: Kirigami.Action {
            text: i18nc("@action:button", "Configure…")
            icon.name: "configure"
            onTriggered: {
                KCMUtils.KCMLauncher.openSystemSettings("kcm_keys");
                window.close();
            }
        }

        ColumnLayout {
            Kirigami.PlaceholderMessage {
                Layout.fillWidth: true
                Layout.topMargin: Kirigami.Units.gridUnit * 4
                visible: components.count === 0 && window.shortcutsModel.filter.length > 0
                icon.name: "edit-none"
                text: i18nc("@info:placeholder", "No shortcuts found")
            }

            RowLayout {
                id: columnsLayout

                readonly property int columns: Math.max(1, Math.floor(width / (Kirigami.Units.gridUnit * 22)))
                // Each component goes to the shortest column
                readonly property list<int> componentColumns: {
                    window.shortcutsModel.filter;
                    const heights = new Array(columns).fill(0);
                    const result = [];
                    for (let i = 0; i < components.count; ++i) {
                        const column = heights.indexOf(Math.min(...heights));
                        result.push(column);
                        heights[column] += window.shortcutsModel.rowCount(window.shortcutsModel.index(i, 0)) + 2;
                    }
                    return result;
                }

                Layout.fillWidth: true
                spacing: Kirigami.Units.largeSpacing * 2

                Repeater {
                    model: columnsLayout.columns

                    ColumnLayout {
                        id: column

                        required property int index

                        Layout.alignment: Qt.AlignTop
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        spacing: Kirigami.Units.largeSpacing

                        Repeater {
                            model: window.shortcutsModel

                            ColumnLayout {
                                id: component

                                required property int index
                                required property string display
                                required property string decoration

                                Layout.fillWidth: true
                                visible: columnsLayout.componentColumns[index] === column.index
                                spacing: Kirigami.Units.smallSpacing

                                Kirigami.ListSectionHeader {
                                    Layout.fillWidth: true
                                    text: component.display
                                    icon.name: component.decoration
                                }

                                Repeater {
                                    model: DelegateModel {
                                        model: window.shortcutsModel
                                        rootIndex: window.shortcutsModel.index(component.index, 0)

                                        RowLayout {
                                            id: action

                                            required property string display
                                            required property string keys

                                            Layout.fillWidth: true
                                            Layout.leftMargin: Kirigami.Units.largeSpacing
                                            Layout.rightMargin: Kirigami.Units.largeSpacing
                                            spacing: Kirigami.Units.largeSpacing

                                            QQC2.Label {
                                                Layout.fillWidth: true
                                                text: action.display
                                                textFormat: Text.PlainText
                                                wrapMode: Text.Wrap
                                            }

                                            QQC2.Label {
                                                Layout.maximumWidth: Kirigami.Units.gridUnit * 10
                                                horizontalAlignment: Text.AlignRight
                                                text: action.keys
                                                textFormat: Text.PlainText
                                                wrapMode: Text.Wrap
                                                font.weight: Font.DemiBold
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
