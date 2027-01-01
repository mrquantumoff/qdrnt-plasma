/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import QtQuick.Templates as T

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.plasmoid

Item {
    id: root

    required property var applet
    readonly property bool hasProfiles: applet.profiles.isPowerProfileDaemonInstalled && applet.profiles.profiles.length > 1

    // without the profiles; those need a place of their own, and are not worth a scrollbar
    readonly property real least: title.implicitHeight + content.spacing + rows.implicitHeight + 2 * Kirigami.Units.largeSpacing

    implicitHeight: hasProfiles ? withProfiles + label.implicitHeight + profiles.spacing : least
    readonly property real withProfiles: least + content.spacing + well.implicitHeight

    PC3.ScrollView {
        anchors.fill: parent
        anchors.margins: Kirigami.Units.largeSpacing
        contentWidth: availableWidth
        PC3.ScrollBar.horizontal.policy: PC3.ScrollBar.AlwaysOff

        ColumnLayout {
            id: content

            width: parent.width
            spacing: Kirigami.Units.largeSpacing

            PC3.Label {
                id: title
                Layout.fillWidth: true
                text: Plasmoid.title
                textFormat: Text.PlainText
                elide: Text.ElideRight
                font.weight: Font.DemiBold
                Accessible.role: Accessible.Heading
            }

            ColumnLayout {
                id: rows
                Layout.fillWidth: true
                spacing: content.spacing

                Repeater {
                    model: root.applet.batteries
                    delegate: BatteryRow {
                        applet: root.applet
                    }
                }
            }

            ColumnLayout {
                id: profiles
                Layout.fillWidth: true
                visible: root.hasProfiles && (root.height >= root.withProfiles || root.height < root.least || !root.applet.batteries.hasBatteries)
                spacing: Kirigami.Units.smallSpacing

                PC3.Label {
                    id: label
                    Layout.fillWidth: true
                    visible: root.height >= root.implicitHeight || root.height < root.least
                    text: i18nc("@label of power saver, balanced and performance", "Power Profile")
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    opacity: 0.66
                }

                // a well with the current one set in it
                Rectangle {
                    id: well
                    Layout.fillWidth: true
                    implicitHeight: segments.implicitHeight + 4
                    radius: height / 2
                    color: Qt.alpha(Kirigami.Theme.textColor, 0.08)

                    RowLayout {
                        id: segments
                        anchors.fill: parent
                        anchors.margins: 2
                        spacing: 2
                        uniformCellSizes: true

                        Repeater {
                            model: root.hasProfiles ? root.applet.profiles.profiles : []

                            T.Button {
                                id: segment

                                required property string modelData

                                Layout.fillWidth: true
                                implicitHeight: Math.round(Kirigami.Units.gridUnit * 1.5)
                                hoverEnabled: true
                                checked: root.applet.profiles.activeProfile === modelData
                                text: ({
                                    "power-saver": i18nc("@option:radio power profile", "Power Saver"),
                                    "balanced": i18nc("@option:radio power profile", "Balanced"),
                                    "performance": i18nc("@option:radio power profile", "Performance"),
                                })[modelData] ?? modelData
                                Accessible.role: Accessible.RadioButton
                                onClicked: root.applet.profiles.setProfile(modelData)

                                background: Rectangle {
                                    radius: height / 2
                                    color: segment.checked ? Kirigami.Theme.highlightColor : Qt.alpha(Kirigami.Theme.textColor, segment.hovered ? 0.08 : 0)
                                    border.width: segment.visualFocus ? 2 : 0
                                    border.color: segment.checked ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.highlightColor
                                }
                                contentItem: PC3.Label {
                                    text: segment.text
                                    textFormat: Text.PlainText
                                    horizontalAlignment: Text.AlignHCenter
                                    verticalAlignment: Text.AlignVCenter
                                    elide: Text.ElideRight
                                    font.weight: segment.checked ? Font.DemiBold : Font.Normal
                                    color: segment.checked ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.textColor
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    PlasmaExtras.PlaceholderMessage {
        anchors.centerIn: parent
        width: parent.width - Kirigami.Units.gridUnit * 2
        visible: !root.applet.batteries.hasBatteries && !root.hasProfiles
        text: i18nc("@info:placeholder", "No battery")
    }
}
