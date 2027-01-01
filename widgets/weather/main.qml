/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.notification
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid

PlasmoidItem {
    id: root

    readonly property var config: Plasmoid.configuration
    readonly property var location: locationLoader.item
    readonly property bool locationUnavailable: config.automatic && (locationLoader.status === Loader.Error || (location?.unavailable ?? false))
    readonly property bool configured: config.automatic || config.place !== ""
    readonly property string place: config.automatic ? i18nc("@title the weather where you are", "Current Location") : config.place
    readonly property alias weather: weather

    Loader {
        id: locationLoader
        active: root.config.automatic
        source: "Location.qml"
    }

    Weather {
        id: weather

        located: root.config.automatic ? root.location?.found ?? false : root.config.place !== ""
        latitude: root.config.automatic ? root.location?.latitude || 0 : root.config.latitude
        longitude: root.config.automatic ? root.location?.longitude || 0 : root.config.longitude
        temperatureUnit: root.config.temperatureUnit
        windUnit: root.config.windUnit

        onAlertsChanged: root.notifyAlerts()
    }

    Component {
        id: alertNotification

        Notification {
            componentName: "qdrnt_weather"
            eventId: "weatherAlert"
            autoDelete: true
            defaultAction: NotificationAction {
                label: i18nc("@action:button", "Show Details")
                onActivated: root.expanded = true
            }
        }
    }

    // each one once
    function notifyAlerts(): void {
        if (!config.notifyAlerts || weather.alerts.length === 0) {
            return;
        }
        for (const alert of weather.alerts) {
            if (!config.notifiedAlerts.includes(alert.key)) {
                alertNotification.createObject(root, {
                    "title": i18nc("@title:notification %1 is a place", "Weather alert for %1", place),
                    "text": alert.title,
                    "urgency": alert.severe ? Notification.HighUrgency : Notification.NormalUrgency,
                }).sendEvent();
            }
        }
        config.notifiedAlerts = weather.alerts.map(alert => alert.key);
    }

    switchWidth: Kirigami.Units.gridUnit * 9
    switchHeight: Kirigami.Units.gridUnit * 6

    Plasmoid.icon: weather.current ? weather.icon : "weather-few-clouds-symbolic"
    Plasmoid.status: weather.alerts.length > 0 ? PlasmaCore.Types.NeedsAttentionStatus : PlasmaCore.Types.ActiveStatus
    Plasmoid.busy: weather.loading && !weather.current
    toolTipMainText: configured ? place : Plasmoid.title
    toolTipSubText: weather.current ? [weather.temperature + " " + weather.condition].concat(weather.alerts.map(a => a.title), weather.alertFailures > 0 ? [i18nc("@info:tooltip", "No answer about alerts")] : []).join("\n") : configured ? "" : i18nc("@info:tooltip", "Choose a place in the settings")

    Plasmoid.contextualActions: [
        PlasmaCore.Action {
            text: i18nc("@action:inmenu", "Update Now")
            icon.name: "view-refresh"
            enabled: root.configured
            onTriggered: weather.update()
        }
    ]

    compactRepresentation: CompactRepresentation {
        applet: root
    }
    fullRepresentation: FullRepresentation {
        applet: root
    }
}
