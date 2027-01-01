/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

import QtQuick
import QtQuick.Layouts
import QtQuick.Templates as T
import org.kde.kirigami as Kirigami
import org.kde.kitemmodels as KItemModels
import org.kde.ksvg as KSvg
import org.kde.plasma.components as PC3
import org.kde.plasma.workspace.components as Workspace

// The first page of the system tray's popup, above its grid of icons: a tile for each of the
// applets below, the volume, the brightness and what plays. Only what the tray has gets a place
// here, and it leaves the grid, so that nothing is there twice. Each leads to the page that the
// applet has in Plasma. Applets puts this into the column of ExpandedRepresentation.qml.
Item {
    id: root

    required property Item view
    required property Item grid

    readonly property Item popup: view.parent.parent
    readonly property var tray: Window.window?.appletInterface ?? null

    // the tray's model without the applets in the panel, and with them
    property var hiddenModel: null
    property var wholeModel: null

    readonly property bool ours: glass.fromCurrentImageSet
    KSvg.FrameSvgItem {
        id: glass
        visible: false
        imagePath: "widgets/qdrnt-tasks"
        prefix: "normal"
    }

    // the applets of the tray, by the name of their plugin
    property var applets: ({})
    Instantiator {
        model: root.ours ? root.wholeModel : null
        delegate: QtObject {
            required property var model
            readonly property Item applet: model.applet ?? null
            onAppletChanged: Qt.callLater(root.count)
        }
        onObjectAdded: Qt.callLater(root.count)
        onObjectRemoved: Qt.callLater(root.count)
        id: items
    }
    function count(): void {
        const found = {};
        for (let i = 0; i < items.count; ++i) {
            const applet = items.objectAt(i)?.applet;
            if (applet?.plasmoid) {
                found[applet.plasmoid.pluginName] = applet;
            }
        }
        applets = found;
    }

    readonly property var tiles: [
        "org.kde.plasma.networkmanagement",
        "org.kde.plasma.bluetooth",
        "org.kde.plasma.notifications",
        "org.kde.plasma.battery"
    ].filter(name => applets[name])
    readonly property Item volume: applets["org.kde.plasma.volume"] ?? null
    readonly property Item brightness: applets["org.kde.plasma.brightness"] ?? null
    readonly property Item media: applets["org.kde.plasma.mediacontroller"] ?? null
    // stopped is 1
    readonly property bool plays: (media?.playbackStatus ?? 0) > 1

    readonly property var taken: {
        const names = tiles.slice();
        if (volumeRow.visible) {
            names.push("org.kde.plasma.volume");
        }
        if (brightnessRow.visible) {
            names.push("org.kde.plasma.brightness");
        }
        if (plays) {
            names.push("org.kde.plasma.mediacontroller");
        }
        return names;
    }
    onTakenChanged: rest.invalidateFilter()

    KItemModels.KSortFilterProxyModel {
        id: rest
        filterRoleName: "itemId"
        filterRowCallback: (row, parent) => !root.taken.includes(sourceModel.data(sourceModel.index(row, 0, parent), filterRole))
    }
    // Plasma hides the arrow in the panel when this model is empty, and then nothing opens the popup
    readonly property bool others: rest.count > 0
    Binding {
        target: root.grid.layout
        property: "model"
        value: root.others ? rest : root.hiddenModel
        when: root.ours && root.hiddenModel !== null
    }
    Binding {
        target: root.grid.layout
        property: "opacity"
        value: root.others ? 1 : 0
        when: root.ours
    }
    Binding {
        target: root.grid.layout
        property: "enabled"
        value: root.others
        when: root.ours
    }

    // Plasma's icons here are made for a grid with the names below them, and larger than all
    // others next to a line of text
    readonly property Item cells: grid.layout.contentItem
    Connections {
        target: root.cells
        function onChildrenChanged(): void {
            Qt.callLater(root.refine);
        }
    }
    function refine(): void {
        for (const cell of cells.children) {
            const icon = cell.item?.iconContainer;
            if (ours && icon && icon.size === Kirigami.Units.iconSizes.medium && icon.implicitWidth === icon.size) {
                const size = Qt.binding(() => ours ? Kirigami.Units.iconSizes.smallMedium : icon.size);
                icon.implicitWidth = size;
                icon.implicitHeight = size;
                icon.Layout.leftMargin = Kirigami.Units.smallSpacing;
                icon.parent.spacing = Kirigami.Units.largeSpacing;
            }
        }
    }

    // the arrow keys go from the heading to the tiles, and on to the grid
    property Item above: null
    Binding {
        target: root.grid.KeyNavigation
        property: "up"
        value: places.itemAt(Math.max(0, places.count - 2))
        when: root.visible && places.count > 0
    }

    Component.onCompleted: {
        above = grid.KeyNavigation.up;
        hiddenModel = grid.layout.model;
        wholeModel = hiddenModel?.sourceModel ?? null;
        if (ours && wholeModel) {
            rest.sourceModel = hiddenModel;
        }
        refine();
    }

    // as high as all of it, with two rows of icons
    readonly property int least: Kirigami.Units.gridUnit * 24
    Binding {
        target: root.popup.Layout
        property: "minimumHeight"
        value: Math.max(root.least, root.view.parent.children[0].height + root.implicitHeight + (root.others ? Math.min(4, Math.ceil(rest.count / 2)) * root.grid.layout.cellHeight + Kirigami.Units.largeSpacing : 0) + Kirigami.Units.gridUnit) + root.nudge
        when: root.ours && root.tiles.length > 0
    }
    // This is made while the popup is being shown for the first time. The compositor may answer with
    // the size from before then, and the window only asks again when the minimum changes
    property int nudge: 0
    property int nudges: 0
    readonly property bool shown: Window.window?.visible ?? false
    onShownChanged: {
        nudges = 0;
        settle.restart();
    }
    Connections {
        target: root.popup
        function onHeightChanged(): void {
            settle.restart();
        }
    }
    Timer {
        id: settle
        interval: 50
        onTriggered: {
            if (root.shown && root.nudges < 3 && root.popup.height + 1 < root.popup.Layout.minimumHeight) {
                ++root.nudges;
                root.nudge = 1 - root.nudge;
                restart();
            }
        }
    }

    objectName: "qdrntTrayOverview"
    Layout.fillWidth: true
    Layout.preferredHeight: implicitHeight
    implicitHeight: content.implicitHeight + 2 * Kirigami.Units.largeSpacing
    visible: ours && !view.activeApplet && content.implicitHeight > 0

    ColumnLayout {
        id: content

        anchors {
            left: parent.left
            right: parent.right
            verticalCenter: parent.verticalCenter
            leftMargin: Kirigami.Units.largeSpacing
            rightMargin: Kirigami.Units.largeSpacing
        }
        spacing: Kirigami.Units.smallSpacing + 2

        GridLayout {
            Layout.fillWidth: true
            visible: root.tiles.length > 0
            columns: 2
            uniformCellWidths: true
            rowSpacing: content.spacing
            columnSpacing: content.spacing

            Repeater {
                id: places
                model: root.tiles

                Tile {
                    required property string modelData
                    required property int index

                    name: modelData
                    applet: root.applets[modelData] ?? null
                    Layout.fillWidth: true
                    Layout.columnSpan: index === root.tiles.length - 1 && index % 2 === 0 ? 2 : 1
                    KeyNavigation.left: places.itemAt(index - 1)
                    KeyNavigation.right: places.itemAt(index + 1)
                    KeyNavigation.up: places.itemAt(index - 2) ?? root.above
                    KeyNavigation.down: places.itemAt(index + 2) ?? root.grid.layout
                }
            }
        }
        Loader {
            id: volumeRow
            Layout.fillWidth: true
            visible: item?.ready ?? false
            active: false
        }
        Loader {
            id: brightnessRow
            Layout.fillWidth: true
            visible: item?.ready ?? false
            active: false
        }
        MediaRow {
            Layout.fillWidth: true
            visible: root.plays
        }
    }
    onVolumeChanged: load(volumeRow, "TrayVolume.qml", volume)
    onBrightnessChanged: load(brightnessRow, "TrayBrightness.qml", brightness)
    function load(row: Loader, file: string, applet: Item): void {
        row.active = applet !== null;
        if (applet) {
            row.setSource(file, {applet: applet});
        }
    }

    // The grid gives each of its applets a place. One that has no place lives here, unseen
    component Home: Item {
        id: home

        property Item applet

        width: Kirigami.Units.iconSizes.smallMedium
        height: width
        opacity: 0
        enabled: false

        function take(): void {
            if (applet && !applet.parent) {
                applet.parent = home;
                applet.anchors.fill = home;
                applet.visible = true;
            }
        }
        onAppletChanged: Qt.callLater(() => home?.take())
        Connections {
            target: home.applet
            function onParentChanged(): void {
                Qt.callLater(() => home?.take());
            }
        }
    }

    component Plate: Rectangle {
        property bool on: false
        property bool hovered: false
        property bool pressed: false
        property bool focused: false

        radius: 12
        color: on ? Kirigami.Theme.highlightColor : Qt.alpha(Kirigami.Theme.textColor, pressed ? 0.16 : hovered ? 0.12 : 0.08)
        border.width: focused ? 2 : 1
        border.color: focused ? (on ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.highlightColor) : Qt.alpha(Kirigami.Theme.textColor, 0.13)

        Rectangle {
            anchors.fill: parent
            radius: parent.radius
            visible: parent.on && (parent.hovered || parent.pressed)
            color: Qt.alpha(Kirigami.Theme.highlightedTextColor, parent.pressed ? 0.16 : 0.08)
        }
    }

    component Tile: T.AbstractButton {
        id: tile

        required property string name
        required property Item applet

        readonly property bool battery: name === "org.kde.plasma.battery"
        // Plasma's own widget for it in the panel: what it knows, and what a click or the wheel does there
        readonly property Item small: applet?.compactRepresentationItem ?? null
        readonly property string iconName: applet?.plasmoid.icon ?? ""
        readonly property bool on: applet?.toggleBluetoothAction?.checked ?? (!battery && !/unavailable|disconnected|flightmode|inactive-symbolic|disabled|offline/.test(name === "org.kde.plasma.notifications" ? iconName.replace("notification-inactive", "") : iconName))
        readonly property color ink: on ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.textColor

        // the first line of its tooltip, without what the mouse buttons do there
        readonly property string state: {
            const lines = (applet?.toolTipSubText ?? "").split("\n").map(line => line.split(/[;；]/)[0].trim());
            if (battery) {
                const left = small?.hasBatteries && (small.model?.smoothedRemainingMsec ?? 0) > 0 ? lines[0] : "";
                if (small?.hasBatteries) {
                    return [Math.round(small.batteryPercent) + "%", left].filter(Boolean).join(" · ");
                }
                return small?.isInBalancedProfile || small?.isInPerformanceProfile || small?.isInPowersaveProfile ? lines[lines.length - 1] : "";
            }
            if (name === "org.kde.plasma.networkmanagement") {
                const hints = ["Middle-click to turn on Airplane Mode", "Middle-click to turn off Airplane Mode"]
                    .map(text => i18ndc("plasma_applet_org.kde.plasma.networkmanagement", "@info:tooltip", text));
                return lines.filter(line => !hints.includes(line))[0] ?? "";
            }
            return lines[0];
        }

        visible: applet !== null
        implicitHeight: Math.max(Math.round(Kirigami.Units.gridUnit * 3), labels.implicitHeight + 2 * Kirigami.Units.smallSpacing)
        hoverEnabled: true
        activeFocusOnTab: true
        text: applet?.plasmoid.title ?? ""
        Accessible.description: state
        onClicked: applet.expanded = true
        Keys.onReturnPressed: click()
        Keys.onEnterPressed: click()

        background: Plate {
            on: tile.on
            hovered: tile.hovered
            pressed: tile.pressed
            focused: tile.visualFocus
        }

        contentItem: RowLayout {
            spacing: 0

            Item {
                Layout.leftMargin: Kirigami.Units.largeSpacing + 2
                implicitWidth: Kirigami.Units.iconSizes.smallMedium
                implicitHeight: implicitWidth

                Kirigami.Icon {
                    anchors.fill: parent
                    visible: !charge.visible
                    source: tile.iconName.endsWith("-symbolic") ? tile.iconName : tile.iconName + "-symbolic"
                    fallback: tile.iconName
                    isMask: true
                    color: tile.ink
                }
                Workspace.BatteryIcon {
                    id: charge
                    anchors.fill: parent
                    visible: tile.battery && (tile.small?.hasInternalBatteries ?? false)
                    hasBattery: tile.small?.hasCumulative ?? false
                    percent: tile.small?.batteryPercent ?? 0
                    pluggedIn: tile.small?.batteryPluggedIn ?? false
                    preferSymbolic: true
                }
                Home {
                    applet: tile.applet
                }
            }
            ColumnLayout {
                id: labels
                Layout.fillWidth: true
                Layout.leftMargin: Kirigami.Units.largeSpacing + 2
                spacing: 0

                PC3.Label {
                    Layout.fillWidth: true
                    text: tile.text
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font.weight: Font.DemiBold
                    color: tile.ink
                }
                PC3.Label {
                    Layout.fillWidth: true
                    visible: text !== ""
                    text: tile.state
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font: Kirigami.Theme.smallFont
                    color: tile.ink
                    opacity: tile.on ? 0.85 : 0.66
                }
            }
            Chevron {
                Layout.rightMargin: Kirigami.Units.largeSpacing + 2
                color: tile.ink
            }
        }

        // the other buttons and the wheel do what they do on Plasma's icon
        MouseArea {
            anchors.fill: parent
            acceptedButtons: Qt.MiddleButton | Qt.RightButton
            // it has one of its own when it does more than to open the page
            readonly property var target: tile.small instanceof MouseArea ? tile.small : null

            onPressed: mouse => {
                if (mouse.button === Qt.RightButton) {
                    root.tray?.plasmoid.showPlasmoidMenu(tile.applet, 0, tile.applet.height);
                }
            }
            onClicked: mouse => {
                if (mouse.button !== Qt.MiddleButton) {
                    return;
                }
                if (target) {
                    target.clicked(mouse);
                } else {
                    tile.applet.plasmoid.secondaryActivated();
                }
            }
            onWheel: wheel => target ? target.wheel(wheel) : wheel.accepted = false
        }
    }

    Home {
        applet: volumeRow.visible ? root.volume : null
    }
    Home {
        applet: brightnessRow.visible ? root.brightness : null
    }

    component Control: PC3.ToolButton {
        display: PC3.AbstractButton.IconOnly

        PC3.ToolTip.text: text
        PC3.ToolTip.visible: hovered
        PC3.ToolTip.delay: Kirigami.Units.toolTipDelay
    }

    component MediaRow: T.AbstractButton {
        id: player

        readonly property Item applet: root.media

        implicitHeight: Math.round(Kirigami.Units.gridUnit * 3.4)
        hoverEnabled: true
        activeFocusOnTab: true
        text: applet?.track ?? ""
        Accessible.description: applet?.artist ?? ""
        onClicked: applet.expanded = true
        Keys.onReturnPressed: click()
        Keys.onEnterPressed: click()

        background: Plate {
            hovered: player.hovered
            pressed: player.pressed
            focused: player.visualFocus
        }

        contentItem: RowLayout {
            spacing: 0

            Kirigami.ShadowedImage {
                Layout.fillHeight: true
                Layout.margins: 1
                implicitWidth: height
                visible: status === Image.Ready
                source: player.applet?.albumArt ?? ""
                sourceSize: Qt.size(256, 256)
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                color: "transparent"
                corners {
                    topLeftRadius: player.mirrored ? 0 : 11
                    bottomLeftRadius: player.mirrored ? 0 : 11
                    topRightRadius: player.mirrored ? 11 : 0
                    bottomRightRadius: player.mirrored ? 11 : 0
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.leftMargin: Kirigami.Units.largeSpacing + 2
                spacing: 0

                PC3.Label {
                    Layout.fillWidth: true
                    text: player.text || (player.applet?.identity ?? "")
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font.weight: Font.DemiBold
                }
                PC3.Label {
                    Layout.fillWidth: true
                    visible: text !== ""
                    text: player.applet?.artist ?? ""
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font: Kirigami.Theme.smallFont
                    opacity: 0.66
                }
            }
            Repeater {
                // the applet has names for these in its menu
                model: [
                    {icon: player.mirrored ? "media-skip-forward" : "media-skip-backward", can: "canGoPrevious", does: "previous"},
                    {icon: player.applet?.isPlaying ? "media-playback-pause" : "media-playback-start", can: player.applet?.isPlaying ? "canPause" : "canPlay", does: "togglePlaying"},
                    {icon: player.mirrored ? "media-skip-backward" : "media-skip-forward", can: "canGoNext", does: "next"}
                ]

                Control {
                    required property var modelData

                    icon.name: modelData.icon + "-symbolic"
                    text: Array.from(player.applet?.plasmoid.contextualActions ?? []).find(action => action.icon.name === modelData.icon)?.text ?? ""
                    enabled: player.applet?.[modelData.can] ?? false
                    onClicked: player.applet[modelData.does]()
                }
            }
            Item {
                implicitWidth: Kirigami.Units.smallSpacing
            }
        }

        Home {
            applet: root.plays ? root.media : null
        }
    }
}
