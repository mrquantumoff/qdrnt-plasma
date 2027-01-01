/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.plasmoid

Item {
    id: root

    required property var applet
    readonly property bool both: applet.sink !== null && !!applet.source && (Plasmoid.formFactor !== PlasmaCore.Types.Planar || height >= Kirigami.Units.gridUnit * 5)

    implicitHeight: rows.implicitHeight + 2 * Kirigami.Units.largeSpacing

    ColumnLayout {
        id: rows

        anchors {
            left: parent.left
            right: parent.right
            verticalCenter: parent.verticalCenter
            margins: Kirigami.Units.largeSpacing
        }
        spacing: Math.min(Kirigami.Units.gridUnit, Math.max(Kirigami.Units.smallSpacing, root.height / 12))

        DeviceRow {
            applet: root.applet
            device: root.applet.sink
            visible: device !== null
        }
        DeviceRow {
            applet: root.applet
            device: root.applet.source ?? null
            microphone: true
            visible: device !== null && (root.both || root.applet.sink === null)
        }
    }

    PlasmaExtras.PlaceholderMessage {
        anchors.centerIn: parent
        width: parent.width - Kirigami.Units.gridUnit * 2
        visible: root.applet.sink === null && !root.applet.source
        text: i18nc("@info:placeholder", "No speakers or microphone")
    }
}
