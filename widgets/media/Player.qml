/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.coreaddons as KCoreAddons
import org.kde.kirigami as Kirigami
import org.kde.ksvg as KSvg
import org.kde.plasma.components as PC3
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.plasmoid
import org.kde.plasma.private.mpris as Mpris

// The cover fills its side of the card up to the edge, next to the title and the controls or above them
Item {
    id: root

    required property var applet
    readonly property var player: applet.player

    readonly property bool wide: width > height * 1.4
    readonly property bool low: height < Kirigami.Units.gridUnit * 7
    readonly property bool onDesktop: Plasmoid.formFactor === PlasmaCore.Types.Planar
    readonly property bool onCard: onDesktop && Plasmoid.effectiveBackgroundHints !== PlasmaCore.Types.NoBackground

    // the space that the card has around what is in it, which the cover covers too
    readonly property int bleed: onCard ? card.margins.left - 1 : 0
    readonly property int corner: onCard ? 19 : 12

    Accessible.role: Accessible.Pane
    Accessible.name: applet.name

    KSvg.FrameSvgItem {
        id: card
        visible: false
        imagePath: "widgets/background"
    }

    function timeText(time: double): string {
        return KCoreAddons.Format.formatDuration(time / 1000, length >= 3600000000 ? 0 : KCoreAddons.FormatTypes.FoldHours);
    }
    readonly property double length: applet.length

    Cover {
        id: cover
        x: root.LayoutMirroring.enabled && root.wide ? root.width - width + root.bleed : -root.bleed
        y: -root.bleed
        width: root.wide ? Math.min(height, root.width * 0.42 + root.bleed) : root.width + 2 * root.bleed
        height: root.wide ? root.height + 2 * root.bleed : root.height - details.height - Kirigami.Units.largeSpacing + root.bleed
        visible: height > Kirigami.Units.gridUnit * 2
        source: root.applet.player?.artUrl ?? ""
        fallback: root.player?.iconName ?? ""

        readonly property bool mirrored: root.LayoutMirroring.enabled && root.wide
        topLeft: mirrored ? 0 : root.corner
        bottomLeft: root.onCard && !root.wide || mirrored ? 0 : root.corner
        topRight: root.onCard && root.wide && !mirrored ? 0 : root.corner
        bottomRight: root.onCard && !mirrored ? 0 : root.corner

        TapHandler {
            enabled: root.player?.canRaise ?? false
            cursorShape: Qt.PointingHandCursor
            onTapped: root.player.Raise()
        }
    }

    ColumnLayout {
        id: details

        anchors {
            left: parent.left
            leftMargin: root.wide ? cover.width - root.bleed + Kirigami.Units.gridUnit : Kirigami.Units.smallSpacing
            right: parent.right
            rightMargin: Kirigami.Units.smallSpacing
            bottom: parent.bottom
            bottomMargin: Kirigami.Units.smallSpacing
        }
        height: root.wide ? parent.height - 2 * Kirigami.Units.smallSpacing : implicitHeight
        spacing: Kirigami.Units.smallSpacing

        RowLayout {
            Layout.fillWidth: true
            spacing: Kirigami.Units.smallSpacing

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                PC3.Label {
                    Layout.fillWidth: true
                    text: root.applet.name
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    wrapMode: Text.Wrap
                    maximumLineCount: root.low || root.height < Kirigami.Units.gridUnit * 9 ? 1 : 2
                    font.pointSize: Kirigami.Theme.defaultFont.pointSize * (root.low ? 1.1 : 1.3)
                    font.weight: Font.DemiBold
                }
                PC3.Label {
                    Layout.fillWidth: true
                    visible: text !== ""
                    text: [root.applet.artist, root.applet.album].filter(Boolean).join(" · ") || (root.applet.stopped ? "" : root.player?.identity ?? "")
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font: Kirigami.Theme.smallFont
                    opacity: 0.66
                }
            }

            // only when there is a choice: the first one is whichever plays
            PC3.ToolButton {
                id: choose
                Layout.alignment: Qt.AlignTop
                visible: root.applet.players.rowCount() > 2
                icon.name: root.player?.iconName || "applications-multimedia-symbolic"
                text: i18nc("@action:button", "Choose Player")
                display: PC3.AbstractButton.IconOnly
                checked: menu.status === PlasmaExtras.Menu.Open
                onPressed: menu.openRelative()
                Accessible.role: Accessible.ButtonMenu

                PC3.ToolTip.text: text
                PC3.ToolTip.visible: hovered
                PC3.ToolTip.delay: Kirigami.Units.toolTipDelay

                Connections {
                    target: root.applet.players
                    function onRowsInserted(): void {
                        choose.visible = root.applet.players.rowCount() > 2;
                    }
                    function onRowsRemoved(): void {
                        choose.visible = root.applet.players.rowCount() > 2;
                    }
                }
                PlasmaExtras.Menu {
                    id: menu
                    visualParent: choose
                    placement: PlasmaExtras.Menu.BottomPosedRightAlignedPopup
                }
                Instantiator {
                    model: root.applet.players
                    delegate: PlasmaExtras.MenuItem {
                        required property int index
                        required property string identity
                        required property string iconName
                        required property bool isMultiplexer

                        text: isMultiplexer ? i18nc("@item:inmenu", "Whichever Plays") : identity
                        icon: iconName
                        checkable: true
                        checked: index === root.applet.players.currentIndex
                        onClicked: root.applet.players.currentIndex = index
                    }
                    onObjectAdded: (index, object) => menu.addMenuItem(object)
                    onObjectRemoved: (index, object) => menu.removeMenuItem(object)
                }
            }
        }

        Item {
            Layout.fillHeight: true
        }

        RowLayout {
            Layout.fillWidth: true
            visible: root.length > 0 && !root.low
            spacing: Kirigami.Units.largeSpacing

            component Time: PC3.Label {
                textFormat: Text.PlainText
                font.pointSize: Kirigami.Theme.smallFont.pointSize
                font.features: ({tnum: 1})
                opacity: 0.66
            }

            Time {
                text: root.timeText(slider.value)
            }
            PC3.Slider {
                id: slider

                Layout.fillWidth: true
                enabled: root.player?.canSeek ?? false
                from: 0
                to: Math.max(1, root.length)
                // Plasma's slider has marks under it when there are 20 steps or fewer
                stepSize: Math.min(5000000, to / 21)
                snapMode: PC3.Slider.NoSnap
                Accessible.name: i18nc("@label:slider", "Position")
                // once it is let go, and not at every pixel
                onPressedChanged: if (!pressed) root.applet.seek(value)
                onMoved: if (!pressed) root.applet.seek(value)

                Binding {
                    target: slider
                    property: "value"
                    value: root.applet.position
                    when: !slider.pressed
                    restoreMode: Binding.RestoreNone
                }
            }
            Time {
                text: "−" + root.timeText(Math.max(0, root.length - slider.value))
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.bottomMargin: root.wide ? 0 : Kirigami.Units.smallSpacing
            spacing: Kirigami.Units.smallSpacing

            component Control: PC3.ToolButton {
                display: PC3.AbstractButton.IconOnly
                icon.width: Kirigami.Units.iconSizes.smallMedium
                icon.height: Kirigami.Units.iconSizes.smallMedium

                PC3.ToolTip.text: text
                PC3.ToolTip.visible: hovered
                PC3.ToolTip.delay: Kirigami.Units.toolTipDelay
            }

            Control {
                icon.name: "media-playlist-shuffle-symbolic"
                text: i18nc("@action:button", "Shuffle")
                visible: (root.player?.shuffle ?? Mpris.ShuffleStatus.Unknown) !== Mpris.ShuffleStatus.Unknown
                enabled: root.player?.canControl ?? false
                checkable: false
                checked: root.player?.shuffle === Mpris.ShuffleStatus.On
                onClicked: root.player.shuffle = checked ? Mpris.ShuffleStatus.Off : Mpris.ShuffleStatus.On
            }
            Item {
                Layout.fillWidth: true
            }
            Control {
                icon.name: mirrored ? "media-skip-forward-symbolic" : "media-skip-backward-symbolic"
                text: i18nc("@action:button", "Previous Track")
                enabled: root.player?.canGoPrevious ?? false
                onClicked: root.player.Previous()
            }
            RoundButton {
                implicitWidth: root.low ? Kirigami.Units.iconSizes.medium : Kirigami.Units.iconSizes.large - 4
                icon.name: root.applet.playing ? "media-playback-pause-symbolic" : "media-playback-start-symbolic"
                text: root.applet.playing ? i18nc("@action:button", "Pause") : i18nc("@action:button", "Play")
                enabled: (root.applet.playing ? root.player?.canPause : root.player?.canPlay) ?? false
                onClicked: root.applet.toggle()
            }
            Control {
                icon.name: mirrored ? "media-skip-backward-symbolic" : "media-skip-forward-symbolic"
                text: i18nc("@action:button", "Next Track")
                enabled: root.player?.canGoNext ?? false
                onClicked: root.player.Next()
            }
            Item {
                Layout.fillWidth: true
            }
            Control {
                readonly property int status: root.player?.loopStatus ?? Mpris.LoopStatus.Unknown

                icon.name: status === Mpris.LoopStatus.Track ? "media-playlist-repeat-song-symbolic" : "media-playlist-repeat-symbolic"
                text: status === Mpris.LoopStatus.Track ? i18nc("@action:button", "Repeat Track") : i18nc("@action:button", "Repeat")
                visible: status !== Mpris.LoopStatus.Unknown
                enabled: root.player?.canControl ?? false
                checkable: false
                checked: status === Mpris.LoopStatus.Playlist || status === Mpris.LoopStatus.Track
                onClicked: root.player.loopStatus = status === Mpris.LoopStatus.None ? Mpris.LoopStatus.Playlist : status === Mpris.LoopStatus.Playlist ? Mpris.LoopStatus.Track : Mpris.LoopStatus.None
            }
        }
    }
}
