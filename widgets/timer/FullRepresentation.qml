/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.plasmoid

PlasmaExtras.Representation {
    id: root

    required property var applet

    readonly property bool stopwatch: applet.stopwatchMode
    readonly property list<int> presets: applet.config.presets.split(/[,; ]+/).map(t => Math.round(parseFloat(t) * 60)).filter(s => s > 0 && s < 86400)
    readonly property bool untouched: stopwatch ? applet.elapsed === 0 : !applet.timerRunning && !applet.timerPaused

    collapseMarginsHint: true

    Layout.minimumWidth: Kirigami.Units.gridUnit * 10
    Layout.minimumHeight: Kirigami.Units.gridUnit * 8
    Layout.preferredWidth: Kirigami.Units.gridUnit * 17
    Layout.preferredHeight: Kirigami.Units.gridUnit * 17

    header: PlasmaExtras.PlasmoidHeading {
        contentItem: ColumnLayout {
            spacing: 0

            Kirigami.Heading {
                Layout.fillWidth: true
                Layout.leftMargin: Kirigami.Units.largeSpacing
                Layout.bottomMargin: Kirigami.Units.smallSpacing
                visible: text !== "" && root.height > Kirigami.Units.gridUnit * 12
                level: 4
                font.weight: Font.DemiBold
                text: root.applet.config.title
                textFormat: Text.PlainText
                elide: Text.ElideRight
            }

            PC3.TabBar {
                Layout.fillWidth: true
                currentIndex: root.stopwatch ? 1 : 0

                PC3.TabButton {
                    text: i18nc("@title:tab", "Timer")
                    onClicked: root.applet.config.stopwatchMode = false
                }
                PC3.TabButton {
                    text: i18nc("@title:tab", "Stopwatch")
                    onClicked: root.applet.config.stopwatchMode = true
                }
            }
        }
    }

    contentItem: ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        TimeEdit {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: Kirigami.Units.gridUnit * 2
            Layout.maximumHeight: Kirigami.Units.gridUnit * 5
            Layout.margins: Kirigami.Units.smallSpacing
            value: root.applet.seconds
            editable: !root.stopwatch && root.untouched
            quiet: root.stopwatch && root.untouched
            onEdited: value => root.applet.setDuration(value)
            onAccepted: root.applet.toggle()
        }

        PC3.ProgressBar {
            Layout.fillWidth: true
            Layout.leftMargin: Kirigami.Units.gridUnit
            Layout.rightMargin: Kirigami.Units.gridUnit
            visible: !root.stopwatch && !root.untouched
            from: 0
            to: Math.max(root.applet.config.duration * 1000, root.applet.remaining)
            value: root.applet.remaining
        }

        RowLayout {
            Layout.alignment: Qt.AlignHCenter
            Layout.bottomMargin: presetGrid.visible ? 0 : Kirigami.Units.largeSpacing
            spacing: Kirigami.Units.gridUnit

            PC3.ToolButton {
                icon.name: "view-refresh-symbolic"
                text: i18nc("@action:button", "Reset")
                display: PC3.AbstractButton.IconOnly
                enabled: !root.untouched
                onClicked: root.applet.reset()

                PC3.ToolTip.text: text
                PC3.ToolTip.visible: hovered
                PC3.ToolTip.delay: Kirigami.Units.toolTipDelay
            }

            RoundButton {
                id: playButton
                focus: true
                Keys.onReturnPressed: clicked()
                Keys.onEnterPressed: clicked()
                enabled: root.applet.active || root.stopwatch || root.applet.remaining > 0
                icon.name: root.applet.active ? "media-playback-pause-symbolic" : "media-playback-start-symbolic"
                text: root.applet.active ? i18nc("@action:button", "Pause") : i18nc("@action:button", "Start")
                onClicked: root.applet.toggle()
            }

            PC3.ToolButton {
                // keeps its place, so the round button stays in the middle
                opacity: root.stopwatch ? 0 : 1
                enabled: !root.stopwatch
                icon.name: "list-add-symbolic"
                text: i18nc("@action:button", "One Minute More")
                display: PC3.AbstractButton.IconOnly
                onClicked: root.applet.extend()

                PC3.ToolTip.text: text
                PC3.ToolTip.visible: hovered
                PC3.ToolTip.delay: Kirigami.Units.toolTipDelay
            }
        }

        GridLayout {
            id: presetGrid

            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.largeSpacing
            Layout.topMargin: 0
            visible: !root.stopwatch && root.untouched && root.presets.length > 0 && root.height > Kirigami.Units.gridUnit * 14
            columns: 4
            uniformCellWidths: true
            rowSpacing: Kirigami.Units.smallSpacing
            columnSpacing: Kirigami.Units.smallSpacing

            Repeater {
                model: root.presets

                PC3.Button {
                    required property int modelData

                    Layout.fillWidth: true
                    checked: modelData === root.applet.config.duration
                    text: modelData % 3600 === 0 ? i18nc("@action:button short for hours", "%1 h", modelData / 3600)
                        : modelData % 60 === 0 ? i18nc("@action:button short for minutes", "%1 min", modelData / 60)
                        : root.applet.text(modelData)
                    onClicked: root.applet.setDuration(modelData)
                }
            }
        }
    }

    Connections {
        target: root.applet
        function onExpandedChanged(): void {
            if (root.applet.expanded) {
                playButton.forceActiveFocus(Qt.PopupFocusReason);
            }
        }
    }
}
