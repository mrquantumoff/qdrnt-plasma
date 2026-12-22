/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import org.kde.kirigami as Kirigami

// The number of unread things on an app's icon.
Rectangle {
    id: root

    required property Item cell
    // the icon's size; everything here follows from it
    required property real iconSize

    readonly property int count: cell.smartLauncherItem?.count ?? 0
    readonly property bool shown: cell.smartLauncherItem?.countVisible ?? false
    // the speaker of an app that plays sound has the upper corner
    readonly property bool low: cell.audioStreamIcon !== null

    Kirigami.Theme.inherit: false
    Kirigami.Theme.colorSet: Kirigami.Theme.Selection

    // it overhangs the icon a little, but stays on the dock
    x: iconSize * 1.08 - width
    y: low ? iconSize * 1.02 - height : -iconSize * 0.06
    height: iconSize * 0.42
    width: Math.max(height, label.implicitWidth + height * 0.6)
    radius: height / 2
    antialiasing: true
    color: Kirigami.Theme.highlightColor

    // a gap between badge and icon, in the colour of the dock
    Rectangle {
        z: -1
        anchors.fill: parent
        anchors.margins: -root.iconSize * 0.04
        radius: height / 2
        antialiasing: true
        Kirigami.Theme.inherit: false
        Kirigami.Theme.colorSet: Kirigami.Theme.Window
        color: Kirigami.Theme.backgroundColor
    }

    Text {
        id: label
        anchors.centerIn: parent
        text: root.count > 9999 ? "9k+" : root.count > 999 ? Math.floor(root.count / 1000) + "k" : root.count
        color: Kirigami.Theme.highlightedTextColor
        font.family: Kirigami.Theme.defaultFont.family
        font.weight: Font.DemiBold
        font.pixelSize: Math.max(1, Math.round(root.height * 0.68))
        // stays sharp while the icon grows
        renderType: Text.QtRendering
    }

    visible: scale > 0
    scale: shown ? 1 : 0
    Behavior on scale {
        NumberAnimation {
            duration: Kirigami.Units.longDuration * 1.5
            easing.type: root.shown ? Easing.OutBack : Easing.InCubic
        }
    }
}
