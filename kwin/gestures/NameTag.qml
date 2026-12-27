/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3

// A name on a pill of glass. A tooltip would be a window, which the overview covers
Pane {
    id: tag

    required property bool shown
    property string text
    property real maximumWidth: 320

    opacity: shown ? 1 : 0
    visible: opacity > 0
    Behavior on opacity { NumberAnimation { duration: (tag.shown ? 120 : 80) * Kirigami.Units.longDuration / 200 } }
    width: name.width + 24
    height: 28
    radius: height / 2

    PC3.Label {
        id: name
        anchors.centerIn: parent
        width: Math.min(implicitWidth, tag.maximumWidth - 24)
        text: tag.text
        elide: Text.ElideRight
        maximumLineCount: 1
        textFormat: Text.PlainText
    }
}
