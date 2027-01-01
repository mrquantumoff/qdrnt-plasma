/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

import "code/meteo.js" as Meteo

// The forecast of Open-Meteo and the alerts of the national services
QtObject {
    id: root

    property bool located
    property double latitude
    property double longitude
    property int temperatureUnit
    property int windUnit

    readonly property bool fahrenheit: temperatureUnit === 2 || (temperatureUnit === 0 && Qt.locale().measurementSystem === Locale.ImperialUSSystem)
    readonly property int wind: windUnit || (Qt.locale().measurementSystem === Locale.MetricSystem ? 1 : 3)
    readonly property string place: located ? [latitude.toFixed(2), longitude.toFixed(2), fahrenheit, wind].join() : ""

    property bool loading: false
    property bool failed: false
    property var forecast: null
    property var alerts: []

    property int generation: 0
    property int failures: 0
    property int alertFailures: 0
    property double updated: 0

    readonly property var current: forecast?.current ?? null
    readonly property string temperature: current ? degrees(current.temperature_2m) : ""
    readonly property string icon: current ? Meteo.icon(current.weather_code, current.is_day) : "weather-none-available-symbolic"
    readonly property string condition: current ? describe(current.weather_code, current.is_day) : ""
    readonly property string windText: {
        const speed = Math.round(current?.wind_speed_10m ?? 0);
        switch (wind) {
        case 2: return i18nc("wind speed", "%1 m/s", speed);
        case 3: return i18nc("wind speed", "%1 mph", speed);
        case 4: return i18nc("wind speed", "%1 kn", speed);
        default: return i18nc("wind speed", "%1 km/h", speed);
        }
    }

    readonly property var hours: {
        const hourly = forecast?.hourly;
        if (!hourly) {
            return [];
        }
        const first = Math.max(0, hourly.time.filter(t => t <= forecast.current.time).length - 1);
        return hourly.time.slice(first, first + 25).map((time, i) => ({
            "time": i === 0 ? i18nc("@label the current hour", "Now") : hour(time),
            "temperature": degrees(i === 0 ? forecast.current.temperature_2m : hourly.temperature_2m[first + i]),
            "icon": i === 0 ? icon : Meteo.icon(hourly.weather_code[first + i], hourly.is_day[first + i]),
            "condition": describe(hourly.weather_code[first + i], hourly.is_day[first + i]),
            "rain": hourly.precipitation_probability[first + i] ?? 0,
        }));
    }
    readonly property var days: {
        const daily = forecast?.daily;
        if (!daily) {
            return [];
        }
        return daily.time.map((time, i) => ({
            "day": i === 0 ? i18nc("@label", "Today") : capital(Qt.locale().standaloneDayName(at(time).getDay(), Locale.LongFormat)),
            "low": Math.round(daily.temperature_2m_min[i]),
            "high": Math.round(daily.temperature_2m_max[i]),
            "icon": Meteo.icon(daily.weather_code[i], true),
            "condition": describe(daily.weather_code[i], true),
            "rain": daily.precipitation_probability_max[i] ?? 0,
        }));
    }

    function degrees(value: real): string {
        return i18nc("a temperature", "%1°", Math.round(value));
    }

    function capital(text: string): string {
        return text.charAt(0).toLocaleUpperCase() + text.slice(1);
    }

    // the time there, whatever the time is here
    function at(time: double): date {
        const shown = new Date((time + forecast.utc_offset_seconds) * 1000);
        return new Date(shown.getTime() + shown.getTimezoneOffset() * 60000);
    }

    function hour(time: double): string {
        const locale = Qt.locale();
        return locale.toString(at(time), /a/i.test(locale.timeFormat(Locale.ShortFormat)) ? "h AP" : "HH:mm");
    }

    function describe(code: int, day: bool): string {
        switch (code) {
        case 0: return day ? i18nc("weather", "Sunny") : i18nc("weather", "Clear");
        case 1: return day ? i18nc("weather", "Mostly Sunny") : i18nc("weather", "Mostly Clear");
        case 2: return i18nc("weather", "Partly Cloudy");
        case 3: return i18nc("weather", "Overcast");
        case 45: return i18nc("weather", "Fog");
        case 48: return i18nc("weather", "Freezing Fog");
        case 51: return i18nc("weather", "Light Drizzle");
        case 53: return i18nc("weather", "Drizzle");
        case 55: return i18nc("weather", "Heavy Drizzle");
        case 56: case 57: return i18nc("weather", "Freezing Drizzle");
        case 61: return i18nc("weather", "Light Rain");
        case 63: return i18nc("weather", "Rain");
        case 65: return i18nc("weather", "Heavy Rain");
        case 66: case 67: return i18nc("weather", "Freezing Rain");
        case 71: return i18nc("weather", "Light Snow");
        case 73: return i18nc("weather", "Snow");
        case 75: return i18nc("weather", "Heavy Snow");
        case 77: return i18nc("weather", "Snow Grains");
        case 80: return i18nc("weather", "Light Showers");
        case 81: return i18nc("weather", "Showers");
        case 82: return i18nc("weather", "Heavy Showers");
        case 85: case 86: return i18nc("weather", "Snow Showers");
        case 95: return i18nc("weather", "Thunderstorm");
        case 96: case 99: return i18nc("weather", "Thunderstorm with Hail");
        }
        return i18nc("weather that isn't known", "Unknown");
    }

    function update(): void {
        if (!located) {
            return;
        }
        const ours = ++generation;
        loading = true;
        Meteo.get(Meteo.forecastUrl(latitude, longitude, fahrenheit, ["", "kmh", "ms", "mph", "kn"][wind]), answer => {
            if (ours !== root.generation) {
                return;
            }
            loading = false;
            failed = !answer?.current;
            if (failed) {
                ++failures;
            } else {
                failures = 0;
                forecast = answer;
                updated = Date.now();
            }
        });

        const services = Meteo.alertServices(latitude, longitude);
        let waiting = services.length;
        let found = [];
        let missing = false;
        for (const service of services) {
            Meteo.get(service.url(Number(latitude.toFixed(2)), Number(longitude.toFixed(2))), (answer, status) => {
                if (ours !== root.generation) {
                    return;
                }
                if (answer?.features) {
                    found = found.concat(service.read(answer).map(a => Object.assign(a, {"service": service.name})));
                } else if (status !== 400 && status !== 404) {
                    // Outside its country the American one answers with these two. Anything else says nothing about the
                    // alerts, so the ones from before stay
                    missing = true;
                    found = found.concat(alerts.filter(a => a.service === service.name));
                }
                if (--waiting === 0) {
                    alertFailures = missing ? alertFailures + 1 : 0;
                    found = found.filter(a => !(a.until < Date.now())).sort((a, b) => b.severe - a.severe || b.until - a.until);
                    const keys = found.map(a => a.key);
                    alerts = found.filter((a, i) => keys.indexOf(a.key) === i);
                }
            });
        }
    }

    onPlaceChanged: {
        ++generation;
        forecast = null;
        alerts = [];
        failed = false;
        failures = 0;
        alertFailures = 0;
        updated = 0;
        Qt.callLater(update);
    }

    // looks often and asks seldom, so the weather is new soon after the computer wakes up
    readonly property Timer timer: Timer {
        running: root.located
        repeat: true
        interval: 30000
        onTriggered: {
            const failures = Math.max(root.failures, root.alertFailures);
            const wait = failures > 0 ? Math.min(20, Math.pow(2, failures - 1)) : 20;
            if (Date.now() - Math.max(root.updated, root.asked) > wait * 60000) {
                root.asked = Date.now();
                root.update();
            }
        }
    }
    property double asked: 0
}
