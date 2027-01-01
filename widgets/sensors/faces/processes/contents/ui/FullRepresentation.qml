/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: LGPL-2.0-or-later
*/

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kirigami as Kirigami

import org.kde.ksysguard.faces as Faces
import org.kde.ksysguard.formatter as Formatter
import org.kde.ksysguard.process as Process
import org.kde.ksysguard.table as Table

Faces.SensorFace {
    id: root

    readonly property real rowHeight: Math.ceil(metrics.height) + Kirigami.Units.smallSpacing

    Layout.minimumWidth: Kirigami.Units.gridUnit * 8
    Layout.minimumHeight: contentItem.implicitHeight + rowHeight * 3
    Layout.preferredWidth: Kirigami.Units.gridUnit * 15
    Layout.preferredHeight: contentItem.implicitHeight + rowHeight * 6

    contentItem: ColumnLayout {
        spacing: Kirigami.Units.smallSpacing

        FaceTitle {
            controller: root.controller
        }

        Item {
            id: list

            Layout.fillWidth: true
            Layout.fillHeight: true

            Column {
                anchors {
                    left: parent.left
                    right: parent.right
                }

                Repeater {
                    // Only whole rows
                    model: Math.min(Math.floor(list.height / root.rowHeight), processes.count)

                    RowLayout {
                        id: row

                        required property int index

                        function value(attribute: string): string {
                            processes.revision; // to update with the model
                            return processes.data(processes.index(index, processModel.enabledAttributes.indexOf(attribute)), Process.ProcessDataModel.FormattedValue) ?? "";
                        }

                        width: parent.width
                        height: root.rowHeight
                        spacing: Kirigami.Units.largeSpacing

                        QQC2.Label {
                            Layout.fillWidth: true
                            text: row.value("name")
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                        }
                        QQC2.Label {
                            text: row.value("memory")
                            textFormat: Text.PlainText
                            font.features: ({tnum: 1})
                            opacity: 0.75
                        }
                        QQC2.Label {
                            // As wide in all of the rows
                            Layout.preferredWidth: Math.max(implicitWidth, Formatter.Formatter.maximumLength(Formatter.Units.UnitPercent, font))
                            horizontalAlignment: Text.AlignRight
                            text: row.value("usage")
                            textFormat: Text.PlainText
                            font.weight: Font.DemiBold
                            font.features: ({tnum: 1})
                        }
                    }
                }
            }
        }
    }

    Table.ProcessSortFilterModel {
        id: processes

        property int count: 0
        property int revision: 0

        function update(): void {
            count = rowCount();
            ++revision;
        }

        sourceModel: processModel
        viewMode: Table.ProcessSortFilterModel.ViewAll
        // For the filter only
        hiddenAttributes: ["pid", "uid", "username"]

        onDataChanged: Qt.callLater(update)
        onLayoutChanged: Qt.callLater(update)
        onModelReset: Qt.callLater(update)
        onRowsInserted: Qt.callLater(update)
        onRowsRemoved: Qt.callLater(update)

        Component.onCompleted: sort(processModel.enabledAttributes.indexOf("usage"), Qt.DescendingOrder)
    }

    Process.ProcessDataModel {
        id: processModel

        enabled: root.visible
        flatList: true
        enabledAttributes: ["name", "usage", "memory", "pid", "uid", "username"]
    }

    FontMetrics {
        id: metrics
        font: Kirigami.Theme.defaultFont
    }
}
