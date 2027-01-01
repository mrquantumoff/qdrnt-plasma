/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick

import org.kde.kirigami as Kirigami

// The cover of an album. The old one stays until the new one is there.
Item {
    id: root

    property url source
    property string fallback
    property real topLeft: 0
    property real topRight: 0
    property real bottomLeft: 0
    property real bottomRight: 0

    readonly property bool empty: source.toString() === "" || next.status === Image.Error

    Rectangle {
        anchors.fill: parent
        visible: root.empty || shown.status !== Image.Ready
        topLeftRadius: root.topLeft
        topRightRadius: root.topRight
        bottomLeftRadius: root.bottomLeft
        bottomRightRadius: root.bottomRight
        color: Qt.alpha(Kirigami.Theme.textColor, 0.08)

        Kirigami.Icon {
            anchors.centerIn: parent
            width: Math.round(Math.min(parent.width, parent.height) / 2.5)
            height: width
            source: root.fallback || "media-album-cover-symbolic"
            opacity: 0.6
        }
    }

    Item {
        id: images
        anchors.fill: parent
        visible: false

        component Art: Image {
            anchors.fill: parent
            asynchronous: true
            fillMode: Image.PreserveAspectCrop
            sourceSize.height: 768
        }
        Art { id: shown }
        Art {
            id: next
            source: root.source
            opacity: 0
            onStatusChanged: if (status === Image.Ready) fade.restart()
        }
    }
    NumberAnimation {
        id: fade
        target: next
        property: "opacity"
        from: 0
        to: 1
        duration: Kirigami.Units.longDuration
        onFinished: {
            shown.source = next.source;
        }
    }

    Kirigami.ShadowedTexture {
        anchors.fill: parent
        visible: !root.empty
        color: "transparent"
        corners {
            topLeftRadius: root.topLeft
            topRightRadius: root.topRight
            bottomLeftRadius: root.bottomLeft
            bottomRightRadius: root.bottomRight
        }
        source: ShaderEffectSource {
            sourceItem: images
        }
    }
}
