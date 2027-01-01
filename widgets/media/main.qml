/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import org.kde.plasma.private.mpris as Mpris

PlasmoidItem {
    id: root

    readonly property alias players: players
    readonly property var player: players.currentPlayer
    readonly property bool playing: player?.playbackStatus === Mpris.PlaybackStatus.Playing
    readonly property bool stopped: !player || player.playbackStatus === Mpris.PlaybackStatus.Stopped
    readonly property string track: player?.track ?? ""
    readonly property string artist: player?.artist ?? ""
    readonly property string album: player?.album ?? ""
    readonly property string name: track || (stopped ? i18nc("@info:status", "Nothing is playing") : i18nc("@info:status", "No title"))

    // both in microseconds. A player only tells the position when it jumps, so it is counted here
    readonly property double length: player?.length ?? 0
    property double position: 0

    function toggle(): void {
        if (playing) {
            player.Pause();
        } else {
            player?.Play();
        }
    }
    function seek(to: double): void {
        position = to;
        player.position = to;
    }
    // asked for, the answer comes as a change
    function askPosition(): void {
        player?.updatePosition();
    }

    Mpris.Mpris2Model {
        id: players
    }

    onPlayerChanged: {
        position = player?.position ?? 0;
        askPosition();
    }
    onPlayingChanged: askPosition()
    onExpandedChanged: askPosition()

    Connections {
        target: root.player
        function onPositionChanged(): void {
            root.position = root.player.position;
        }
        function onTrackChanged(): void {
            root.position = 0;
            root.askPosition();
        }
    }
    Timer {
        interval: 1000
        repeat: true
        running: root.playing && (root.expanded || Plasmoid.formFactor === PlasmaCore.Types.Planar)
        onTriggered: root.position = Math.min(root.length, root.position + 1000000 * (root.player.rate || 1))
    }

    Plasmoid.icon: playing ? "media-playback-playing-symbolic" : stopped ? "media-playback-stopped-symbolic" : "media-playback-paused-symbolic"
    Plasmoid.backgroundHints: PlasmaCore.Types.DefaultBackground | PlasmaCore.Types.ConfigurableBackground
    Plasmoid.status: stopped ? PlasmaCore.Types.PassiveStatus : PlasmaCore.Types.ActiveStatus
    switchWidth: Kirigami.Units.gridUnit * 10
    switchHeight: Kirigami.Units.gridUnit * 4
    toolTipMainText: name
    toolTipSubText: stopped ? "" : [artist, i18nc("@info:tooltip", "Middle-click to play or pause")].filter(Boolean).join("\n")

    compactRepresentation: MouseArea {
        property bool wasExpanded: false

        activeFocusOnTab: true
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.MiddleButton
        onPressed: wasExpanded = root.expanded
        onClicked: mouse => {
            if (mouse.button === Qt.MiddleButton) {
                root.toggle();
            } else {
                root.expanded = !wasExpanded;
            }
        }
        Keys.onReturnPressed: root.expanded = !root.expanded
        Keys.onSpacePressed: root.expanded = !root.expanded

        Accessible.role: Accessible.Button
        Accessible.name: root.toolTipMainText
        Accessible.description: root.toolTipSubText

        Kirigami.Icon {
            anchors.fill: parent
            source: Plasmoid.icon
            active: parent.containsMouse
        }
    }

    fullRepresentation: Player {
        applet: root
        Layout.minimumWidth: Kirigami.Units.gridUnit * 10
        Layout.minimumHeight: Kirigami.Units.gridUnit * 4
        Layout.preferredWidth: Kirigami.Units.gridUnit * (Plasmoid.formFactor === PlasmaCore.Types.Planar ? 28 : 20)
        Layout.preferredHeight: Kirigami.Units.gridUnit * (Plasmoid.formFactor === PlasmaCore.Types.Planar ? 11 : 26)
    }
}
