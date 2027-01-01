/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.clock
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import org.kde.plasma.workspace.calendar as PlasmaCalendar

PlasmoidItem {
    id: root

    readonly property var time: clock.dateTime
    readonly property var digits: {
        const two = n => [Math.floor(n / 10), n % 10];
        const digits = two(time.getHours()).concat(two(time.getMinutes()));
        return Plasmoid.configuration.showSeconds ? digits.concat(two(time.getSeconds())) : digits;
    }

    preferredRepresentation: compactRepresentation
    Plasmoid.backgroundHints: PlasmaCore.Types.DefaultBackground | PlasmaCore.Types.ConfigurableBackground

    toolTipMainText: Qt.locale().toString(time, Qt.locale().timeFormat(Locale.ShortFormat))
    toolTipSubText: Qt.locale().toString(time, Qt.locale().dateFormat(Locale.LongFormat))

    Clock {
        id: clock
        trackSeconds: Plasmoid.configuration.showSeconds
    }

    compactRepresentation: MouseArea {
        id: dots

        readonly property bool vertical: Plasmoid.formFactor === PlasmaCore.Types.Vertical
        readonly property bool planar: Plasmoid.formFactor === PlasmaCore.Types.Planar
        readonly property int count: root.digits.length

        // in dots: the space between two of them, and the wider one between two numbers
        readonly property real gap: 0.38
        readonly property real pairGap: 0.85
        readonly property real across: count + count / 2 * gap + (count / 2 - 1) * pairGap
        readonly property real down: 4 + 3 * gap
        readonly property real padding: planar ? Kirigami.Units.smallSpacing : Math.round(Math.min(width, height) * 0.12)
        readonly property real dot: Math.max(1, Math.min((width - 2 * padding) / across, (height - 2 * padding) / down))

        Layout.minimumWidth: planar ? Kirigami.Units.gridUnit * 4 : vertical ? 0 : Math.round(height * 0.76 / down * across + height * 0.24)
        Layout.minimumHeight: planar ? Kirigami.Units.gridUnit * 3 : vertical ? Math.round(width * 0.76 / across * down + width * 0.24) : 0
        Layout.preferredWidth: planar ? Kirigami.Units.gridUnit * 10 : -1
        Layout.preferredHeight: planar ? Kirigami.Units.gridUnit * 6 : -1

        property bool wasExpanded: false

        activeFocusOnTab: true
        hoverEnabled: true
        onPressed: wasExpanded = root.expanded
        onClicked: root.expanded = !wasExpanded
        Keys.onReturnPressed: root.expanded = !root.expanded
        Keys.onSpacePressed: root.expanded = !root.expanded

        Accessible.role: Accessible.Button
        Accessible.name: root.toolTipMainText
        Accessible.description: root.toolTipSubText

        Repeater {
            model: dots.count * 4

            Rectangle {
                required property int index
                readonly property int column: Math.floor(index / 4)
                readonly property int row: index % 4
                readonly property bool on: (root.digits[column] >> (3 - row)) & 1

                x: (dots.width - dots.across * dots.dot) / 2 + dots.dot * (column * (1 + dots.gap) + Math.floor(column / 2) * (dots.pairGap - dots.gap))
                y: (dots.height - dots.down * dots.dot) / 2 + dots.dot * row * (1 + dots.gap)
                width: dots.dot
                height: width
                radius: width / 2
                antialiasing: true
                color: on ? Kirigami.Theme.highlightColor : Qt.alpha(Kirigami.Theme.textColor, 0.13)

                Behavior on color {
                    ColorAnimation { duration: Kirigami.Units.shortDuration }
                }
            }
        }
    }

    fullRepresentation: PlasmaCalendar.MonthView {
        Layout.minimumWidth: Kirigami.Units.gridUnit * 20
        Layout.minimumHeight: Kirigami.Units.gridUnit * 20
        today: clock.dateTime
    }
}
