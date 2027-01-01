/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3

// A row for each day, with a bar from its lowest to its highest temperature on the scale of the week
ColumnLayout {
    id: root

    property var days: []

    readonly property int rowHeight: Kirigami.Units.gridUnit * 1.7
    readonly property var shown: days.slice(0, Math.max(0, Math.floor(height / rowHeight)))
    readonly property int coldest: Math.min(...shown.map(d => d.low))
    readonly property int warmest: Math.max(...shown.map(d => d.high))

    spacing: 0

    // the names of the days end where the longest does
    FontMetrics {
        id: metrics
        font: Kirigami.Theme.defaultFont
    }
    readonly property int nameWidth: Math.min(width * 0.4, Math.max(...shown.map(d => Math.ceil(metrics.advanceWidth(d.day)))) + 1)

    TextMetrics {
        id: number
        font.weight: Font.DemiBold
        text: "−88°"
    }

    Repeater {
        model: root.shown

        RowLayout {
            id: day

            required property var modelData

            Layout.fillWidth: true
            Layout.preferredHeight: root.rowHeight
            Layout.maximumHeight: root.rowHeight
            spacing: Kirigami.Units.largeSpacing
            Accessible.role: Accessible.StaticText
            Accessible.name: i18nc("@info:whatsthis the weather of a day", "%1: %2, %3° to %4°", modelData.day, modelData.condition, modelData.low, modelData.high)

            PC3.Label {
                Layout.fillWidth: !track.visible
                Layout.preferredWidth: root.nameWidth
                Layout.minimumWidth: root.nameWidth
                text: day.modelData.day
                textFormat: Text.PlainText
                elide: Text.ElideRight
            }
            PC3.Label {
                Layout.preferredWidth: number.width
                horizontalAlignment: Text.AlignRight
                text: day.modelData.rain >= 10 ? i18nc("how likely rain is", "%1%", day.modelData.rain) : ""
                textFormat: Text.PlainText
                font: Kirigami.Theme.smallFont
                color: Kirigami.Theme.linkColor
            }
            Kirigami.Icon {
                implicitWidth: Kirigami.Units.iconSizes.smallMedium
                implicitHeight: implicitWidth
                source: day.modelData.icon
            }
            PC3.Label {
                Layout.preferredWidth: number.width
                horizontalAlignment: Text.AlignRight
                text: i18nc("a temperature", "%1°", day.modelData.low)
                textFormat: Text.PlainText
                font.features: ({"tnum": 1})
                opacity: 0.66
            }
            Item {
                id: track

                visible: root.width > Kirigami.Units.gridUnit * 14
                Layout.fillWidth: true
                implicitHeight: 5

                readonly property real degree: width / Math.max(1, root.warmest - root.coldest)

                Rectangle {
                    anchors.fill: parent
                    radius: height / 2
                    color: Kirigami.Theme.textColor
                    opacity: 0.12
                }
                Rectangle {
                    x: Math.min((day.modelData.low - root.coldest) * track.degree, track.width - width)
                    width: Math.max(height, (day.modelData.high - day.modelData.low) * track.degree)
                    height: parent.height
                    radius: height / 2
                    color: Kirigami.Theme.highlightColor
                }
            }
            PC3.Label {
                Layout.preferredWidth: number.width
                horizontalAlignment: Text.AlignRight
                text: i18nc("a temperature", "%1°", day.modelData.high)
                textFormat: Text.PlainText
                font.weight: Font.DemiBold
                font.features: ({"tnum": 1})
            }
        }
    }

    Item {
        Layout.fillHeight: true
    }
}
