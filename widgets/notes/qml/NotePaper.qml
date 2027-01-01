/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

import org.kde.kirigami as Kirigami

// The paper of a note, a card like the other widgets on the desktop
Kirigami.ShadowedRectangle {
    property string paper

    readonly property var colors: ({
        "white": "#fbfafb",
        "yellow": "#f9e59f",
        "orange": "#fbd9b0",
        "red": "#f7c5c0",
        "pink": "#f9d0e4",
        "blue": "#cbe3fb",
        "green": "#d3efc6",
        "black": "#2b2c33",
        "translucent": "#5cffffff",
        "translucent-light": "#5c000000",
    })

    color: colors[paper] ?? "transparent"
    radius: 20
    border.width: paper ? 1 : 0
    border.color: paper.endsWith("light") || paper === "black" ? "#1cffffff" : "#14000000"
    shadow.size: paper && !paper.startsWith("translucent") ? 10 : 0
    shadow.yOffset: 2
    shadow.color: "#38000000"
}
