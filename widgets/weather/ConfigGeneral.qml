/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts

import org.kde.kcmutils as KCM
import org.kde.kirigami as Kirigami

import "code/meteo.js" as Meteo

KCM.SimpleKCM {
    id: root

    property string cfg_place
    property double cfg_latitude
    property double cfg_longitude
    property alias cfg_automatic: automatic.checked
    property alias cfg_temperatureUnit: temperatureUnit.currentIndex
    property alias cfg_windUnit: windUnit.currentIndex
    property alias cfg_showTemperature: showTemperature.checked
    property alias cfg_notifyAlerts: notifyAlerts.checked

    property var results: []
    property string problem

    function search(): void {
        const name = field.text.trim();
        if (name.length < 2) {
            results = [];
            problem = "";
            return;
        }
        Meteo.get(Meteo.searchUrl(name, Qt.locale().name.split("_")[0]), answer => {
            if (name !== field.text.trim()) {
                return;
            }
            results = answer?.results ?? [];
            problem = !answer ? i18nc("@info", "The search doesn't answer. Is there an internet connection?")
                : results.length === 0 ? i18nc("@info", "No place with this name") : "";
        });
    }

    Timer {
        id: typing
        interval: 400
        onTriggered: root.search()
    }

    Kirigami.FormLayout {
        QQC2.Label {
            Kirigami.FormData.label: i18nc("@label", "Weather for:")
            text: automatic.checked ? i18nc("@info", "Where this computer is") : root.cfg_place || i18nc("@info", "No place yet")
            textFormat: Text.PlainText
            font.weight: Font.DemiBold
        }

        QQC2.CheckBox {
            id: automatic
            text: i18nc("@option:check", "Find my location automatically")
        }

        QQC2.Label {
            Layout.maximumWidth: Kirigami.Units.gridUnit * 22
            visible: automatic.checked
            text: i18nc("@info", "GeoClue, the location service of the system, finds it with Wi-Fi networks or the internet address and may ask a service of its own. Only a rounded location goes to the weather services.")
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            font: Kirigami.Theme.smallFont
        }

        Kirigami.SearchField {
            id: field
            Layout.preferredWidth: Kirigami.Units.gridUnit * 18
            visible: !automatic.checked
            placeholderText: i18nc("@info:placeholder", "Search for a place…")
            onTextChanged: typing.restart()
            onAccepted: root.search()
        }

        QQC2.Label {
            visible: !automatic.checked && text !== ""
            text: root.problem
            textFormat: Text.PlainText
        }

        ColumnLayout {
            Layout.preferredWidth: Kirigami.Units.gridUnit * 18
            visible: !automatic.checked && root.results.length > 0
            spacing: 0

            Repeater {
                model: root.results

                QQC2.ItemDelegate {
                    required property var modelData

                    Layout.fillWidth: true
                    text: [modelData.name, modelData.admin1, modelData.country].filter((t, i, all) => t && all.indexOf(t) === i).join(", ")
                    onClicked: {
                        root.cfg_place = modelData.name;
                        root.cfg_latitude = modelData.latitude;
                        root.cfg_longitude = modelData.longitude;
                        field.clear();
                    }
                }
            }
        }

        Item {
            Kirigami.FormData.isSection: true
        }

        QQC2.ComboBox {
            id: temperatureUnit
            Kirigami.FormData.label: i18nc("@label:listbox", "Temperature:")
            model: [i18nc("@item:inlistbox", "As in my region"), i18nc("@item:inlistbox", "Celsius"), i18nc("@item:inlistbox", "Fahrenheit")]
        }

        QQC2.ComboBox {
            id: windUnit
            Kirigami.FormData.label: i18nc("@label:listbox", "Wind:")
            model: [i18nc("@item:inlistbox", "As in my region"), "km/h", "m/s", "mph", "kn"]
        }

        QQC2.CheckBox {
            id: showTemperature
            Kirigami.FormData.label: i18nc("@label", "In a panel:")
            text: i18nc("@option:check", "Show the temperature")
        }

        QQC2.CheckBox {
            id: notifyAlerts
            Kirigami.FormData.label: i18nc("@label", "Alerts:")
            text: i18nc("@option:check", "Show new ones as notifications")
        }

        QQC2.Label {
            Layout.maximumWidth: Kirigami.Units.gridUnit * 22
            text: i18nc("@info", "Alerts come from the weather services of Germany, the United States and Canada. The forecast is from Open-Meteo.")
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            font: Kirigami.Theme.smallFont
        }
    }
}
