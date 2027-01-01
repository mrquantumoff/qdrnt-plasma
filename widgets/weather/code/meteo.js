/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/
.pragma library

// The codes of the World Meteorological Organization that Open-Meteo uses: icon for the day
const ICONS = {
    0: "clear", 1: "few-clouds", 2: "clouds", 3: "overcast", 45: "fog", 48: "fog",
    51: "showers-scattered", 53: "showers-scattered", 55: "showers", 56: "freezing-rain", 57: "freezing-rain",
    61: "showers-scattered", 63: "showers", 65: "showers", 66: "freezing-rain", 67: "freezing-rain",
    71: "snow-scattered", 73: "snow", 75: "snow", 77: "snow-scattered",
    80: "showers-scattered", 81: "showers", 82: "showers", 85: "snow-scattered", 86: "snow",
    95: "storm", 96: "storm", 99: "storm",
}
const NIGHT = ["clear", "few-clouds", "clouds", "showers-scattered", "snow-scattered", "storm"]

function icon(code, day) {
    const name = ICONS[code]
    return "weather-" + (name === undefined ? "none-available" : name + (!day && NIGHT.includes(name) ? "-night" : "")) + "-symbolic"
}

function get(url, done) {
    const request = new XMLHttpRequest()
    request.onreadystatechange = () => {
        if (request.readyState !== XMLHttpRequest.DONE) {
            return
        }
        let answer = null
        if (request.status === 200) {
            try {
                answer = JSON.parse(request.responseText)
            } catch (error) {
                console.warn("no JSON from", url.split("?")[0])
            }
        }
        done(answer, request.status)
    }
    request.open("GET", url)
    request.send()
    return request
}

function forecastUrl(latitude, longitude, fahrenheit, wind) {
    return "https://api.open-meteo.com/v1/forecast?latitude=" + latitude.toFixed(2) + "&longitude=" + longitude.toFixed(2)
        + "&current=temperature_2m,apparent_temperature,relative_humidity_2m,is_day,weather_code,wind_speed_10m"
        + "&hourly=temperature_2m,weather_code,is_day,precipitation_probability"
        + "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_probability_max"
        + "&timezone=auto&timeformat=unixtime&forecast_days=7"
        + (fahrenheit ? "&temperature_unit=fahrenheit" : "") + "&wind_speed_unit=" + wind
}

function searchUrl(name, language) {
    return "https://geocoding-api.open-meteo.com/v1/search?count=8&name=" + encodeURIComponent(name) + "&language=" + language
}

// What the national services publish, for the countries whose alerts can be asked for by coordinates.
// Each gives a list of {key, title, text, severe, until}
const SERVICES = [
    {
        name: "dwd",
        covers: (lat, lon) => lat > 47 && lat < 55.3 && lon > 5.8 && lon < 15.1,
        url: (lat, lon) => "https://maps.dwd.de/geoserver/dwd/ows?service=WFS&version=2.0.0&request=GetFeature&typeName=dwd:Warnungen_Gemeinden"
            + "&outputFormat=application/json&propertyName=IDENTIFIER,EVENT,HEADLINE,DESCRIPTION,INSTRUCTION,SEVERITY,ONSET,EXPIRES"
            + "&cql_filter=" + encodeURIComponent("INTERSECTS(THE_GEOM,POINT(" + lat + " " + lon + "))"),
        read: answer => answer.features.map(f => f.properties).map(p => ({
            // an update can end later, but begins at the same time
            key: p.EVENT + p.ONSET,
            title: p.HEADLINE,
            text: [p.DESCRIPTION, p.INSTRUCTION].filter(t => t).join("\n\n"),
            severe: p.SEVERITY === "Severe" || p.SEVERITY === "Extreme",
            until: Date.parse(p.EXPIRES),
        })),
    },
    {
        name: "nws",
        covers: (lat, lon) => lat > 13 && lat < 72 && (lon < -64 || lon > 144),
        url: (lat, lon) => "https://api.weather.gov/alerts/active?status=actual&point=" + lat + "," + lon,
        read: answer => answer.features.map(f => f.properties).map(p => {
            // an update gets a new id but keeps this part of its code
            const code = ((p.parameters && p.parameters.VTEC || [])[0] || "").split(".")
            return {
                key: code.length >= 6 ? code.slice(2, 6).join(".") : p.id,
                title: p.event,
                text: [p.description, p.instruction].filter(t => t).join("\n\n"),
                severe: p.severity === "Severe" || p.severity === "Extreme",
                until: Date.parse(p.ends || p.expires),
            }
        }),
    },
    {
        name: "eccc",
        covers: (lat, lon) => lat > 41.6 && lat < 84 && lon > -141.1 && lon < -52.5,
        url: (lat, lon) => "https://api.weather.gc.ca/collections/weather-alerts/items?f=json&bbox="
            + [lon, lat, lon + 0.001, lat + 0.001].map(n => n.toFixed(3)).join(","),
        read: answer => answer.features.map(f => f.properties).filter(p => p.status_en !== "ended").map(p => ({
            key: p.alert_code + p.feature_id + String(p.validity_datetime).slice(0, 10),
            title: p.alert_name_en[0].toUpperCase() + p.alert_name_en.slice(1),
            text: p.alert_text_en,
            severe: p.alert_type === "warning",
            until: Date.parse(p.event_end_datetime || p.expiration_datetime),
        })),
    },
]

function alertServices(latitude, longitude) {
    return SERVICES.filter(service => service.covers(latitude, longitude))
}
