/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.plasmoid

// On the desktop one card to glance at; in a popup the place is in the heading, over a body to read
PlasmaExtras.Representation {
    id: root

    required property var applet

    readonly property var weather: applet.weather
    readonly property bool popup: Plasmoid.formFactor !== PlasmaCore.Types.Planar
    readonly property bool inTray: Plasmoid.containmentDisplayHints & PlasmaCore.Types.ContainmentDrawsPlasmoidHeading
    readonly property int space: popup ? Kirigami.Units.largeSpacing * 2 : Kirigami.Units.largeSpacing
    property bool showAlerts: false

    collapseMarginsHint: popup

    Layout.minimumWidth: Kirigami.Units.gridUnit * 11
    Layout.minimumHeight: Kirigami.Units.gridUnit * 8
    Layout.preferredWidth: Kirigami.Units.gridUnit * 19
    Layout.preferredHeight: popup ? Kirigami.Units.gridUnit * 24 : Kirigami.Units.gridUnit * 10

    header: popup && !inTray ? heading : null

    PlasmaExtras.PlasmoidHeading {
        id: heading

        visible: root.popup && !root.inTray
        contentItem: RowLayout {
            Kirigami.Heading {
                Layout.fillWidth: true
                Layout.leftMargin: Kirigami.Units.largeSpacing
                level: 4
                font.weight: Font.DemiBold
                text: root.applet.place || Plasmoid.title
                textFormat: Text.PlainText
                elide: Text.ElideRight
            }
            PC3.ToolButton {
                icon.name: "configure-symbolic"
                text: i18nc("@action:button", "Configure…")
                display: PC3.AbstractButton.IconOnly
                onClicked: Plasmoid.internalAction("configure").trigger()

                PC3.ToolTip.text: text
                PC3.ToolTip.visible: hovered
                PC3.ToolTip.delay: Kirigami.Units.toolTipDelay
            }
        }
    }

    contentItem: Item {
        PlasmaExtras.PlaceholderMessage {
            anchors.centerIn: parent
            width: parent.width - Kirigami.Units.gridUnit * 2
            visible: !root.weather.current && !busy.visible
            iconName: root.height < Kirigami.Units.gridUnit * 13 ? "" : root.applet.locationUnavailable ? "mark-location-symbolic" : root.applet.configured ? "network-disconnect-symbolic" : "weather-few-clouds-symbolic"
            text: root.applet.locationUnavailable ? i18nc("@info:placeholder", "Your location isn't known")
                : root.applet.configured ? i18nc("@info:placeholder", "No answer from the weather service")
                : i18nc("@info:placeholder", "Choose a place")
            explanation: root.height < Kirigami.Units.gridUnit * 12 ? ""
                : root.applet.locationUnavailable ? i18nc("@info:placeholder", "The location service isn't there or is turned off. You can choose a place yourself.") : ""
            helpfulAction: root.applet.configured && !root.applet.locationUnavailable ? retry : choose

            Kirigami.Action {
                id: choose
                icon.name: "configure-symbolic"
                text: i18nc("@action:button", "Set Place…")
                onTriggered: Plasmoid.internalAction("configure").trigger()
            }
            Kirigami.Action {
                id: retry
                icon.name: "view-refresh-symbolic"
                text: i18nc("@action:button", "Try Again")
                onTriggered: root.weather.update()
            }
        }

        PC3.BusyIndicator {
            id: busy
            anchors.centerIn: parent
            visible: !root.weather.current && root.applet.configured && !root.applet.locationUnavailable && !root.weather.failed
            running: visible
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: root.space
            visible: root.weather.current !== null && !root.showAlerts
            spacing: Kirigami.Units.largeSpacing

            PC3.Label {
                Layout.fillWidth: true
                visible: !root.popup || root.inTray
                text: root.applet.place
                textFormat: Text.PlainText
                font.weight: Font.DemiBold
                elide: Text.ElideRight
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: Kirigami.Units.largeSpacing

                Kirigami.Icon {
                    implicitWidth: Kirigami.Units.iconSizes.large
                    implicitHeight: implicitWidth
                    source: root.weather.icon
                }
                PC3.Label {
                    text: root.weather.temperature
                    textFormat: Text.PlainText
                    font.pixelSize: Kirigami.Units.gridUnit * 2
                    font.features: ({"tnum": 1})
                }
                ColumnLayout {
                    Layout.leftMargin: Kirigami.Units.smallSpacing
                    spacing: 0

                    PC3.Label {
                        Layout.fillWidth: true
                        text: root.weather.condition
                        textFormat: Text.PlainText
                        font.weight: Font.DemiBold
                        elide: Text.ElideRight
                    }
                    PC3.Label {
                        Layout.fillWidth: true
                        text: root.weather.current ? i18nc("@info %1 is a temperature", "Feels like %1", root.weather.degrees(root.weather.current.apparent_temperature)) : ""
                        textFormat: Text.PlainText
                        font: Kirigami.Theme.smallFont
                        opacity: 0.7
                        elide: Text.ElideRight
                    }
                }
                ColumnLayout {
                    visible: root.width > Kirigami.Units.gridUnit * 17
                    spacing: 0

                    PC3.Label {
                        Layout.alignment: Qt.AlignRight
                        text: root.weather.windText
                        textFormat: Text.PlainText
                        font: Kirigami.Theme.smallFont
                        opacity: 0.7
                    }
                    PC3.Label {
                        Layout.alignment: Qt.AlignRight
                        text: i18nc("@info relative humidity", "%1% humid", root.weather.current?.relative_humidity_2m ?? 0)
                        textFormat: Text.PlainText
                        font: Kirigami.Theme.smallFont
                        opacity: 0.7
                    }
                }
            }

            AlertCard {
                Layout.fillWidth: true
                visible: root.weather.alerts.length > 0
                alerts: root.weather.alerts
                onClicked: root.showAlerts = true
            }

            Kirigami.Separator {
                Layout.fillWidth: true
                visible: hours.visible
                opacity: 0.6
            }

            HoursView {
                id: hours
                Layout.fillWidth: true
                Layout.fillHeight: !days.visible
                visible: root.height > Kirigami.Units.gridUnit * (root.weather.alerts.length > 0 ? 12 : 9)
                hours: root.weather.hours
            }

            Kirigami.Separator {
                Layout.fillWidth: true
                visible: days.visible
                opacity: 0.6
            }

            DaysView {
                id: days
                Layout.fillWidth: true
                Layout.fillHeight: true
                visible: root.height > Kirigami.Units.gridUnit * 17
                days: root.weather.days
            }

            PC3.Label {
                Layout.alignment: Qt.AlignRight
                visible: days.visible
                text: i18nc("@info the source of the forecast", "Open-Meteo")
                textFormat: Text.PlainText
                font: Kirigami.Theme.smallFont
                opacity: 0.5

                HoverHandler {
                    cursorShape: Qt.PointingHandCursor
                }
                TapHandler {
                    onTapped: Qt.openUrlExternally("https://open-meteo.com/")
                }
            }

            Item {
                Layout.fillHeight: true
                visible: !days.visible && !hours.visible
            }
        }

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: root.space
            visible: root.showAlerts
            spacing: Kirigami.Units.smallSpacing

            PC3.ToolButton {
                icon.name: "go-previous-symbolic"
                text: i18nc("@action:button goes back from the alerts", "Weather")
                onClicked: root.showAlerts = false
            }

            PC3.ScrollView {
                id: scroll

                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: availableWidth
                PC3.ScrollBar.horizontal.policy: PC3.ScrollBar.AlwaysOff

                ColumnLayout {
                    width: scroll.availableWidth
                    spacing: Kirigami.Units.gridUnit

                    Repeater {
                        model: root.weather.alerts

                        ColumnLayout {
                            id: alert

                            required property var modelData

                            Layout.fillWidth: true
                            spacing: Kirigami.Units.smallSpacing

                            PC3.Label {
                                Layout.fillWidth: true
                                text: alert.modelData.title
                                textFormat: Text.PlainText
                                wrapMode: Text.Wrap
                                font.weight: Font.DemiBold
                                color: alert.modelData.severe ? Kirigami.Theme.negativeTextColor : Kirigami.Theme.neutralTextColor
                            }
                            PC3.Label {
                                Layout.fillWidth: true
                                visible: alert.modelData.until > 0
                                text: visible ? i18nc("@info", "Until %1", Qt.locale().toString(new Date(alert.modelData.until), Locale.ShortFormat)) : ""
                                textFormat: Text.PlainText
                                font: Kirigami.Theme.smallFont
                                opacity: 0.7
                            }
                            PC3.Label {
                                Layout.fillWidth: true
                                text: alert.modelData.text
                                textFormat: Text.PlainText
                                wrapMode: Text.Wrap
                            }
                        }
                    }
                }
            }
        }
    }

    Connections {
        target: root.weather
        function onAlertsChanged(): void {
            if (root.weather.alerts.length === 0) {
                root.showAlerts = false;
            }
        }
    }
}
