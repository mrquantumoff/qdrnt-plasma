/*
    SPDX-FileCopyrightText: 2021 Vlad Zahorodnii <vlad.zahorodnii@kde.org>
    SPDX-FileCopyrightText: 2022 ivan tkachenko <me@ratijas.tk>
    SPDX-FileCopyrightText: 2023 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

// The Main.qml of KWin 6.8.4's overview effect. The changes are marked "qdrnt:"; when
// you take a new version, update DerivedFrom in overview.cpp.

import QtQuick
import Qt5Compat.GraphicalEffects
import QtQuick.Layouts
import QtQuick.Effects // qdrnt
import org.kde.kirigami as Kirigami
import org.kde.kwin as KWinComponents
import org.kde.kwin.private.effects
import org.kde.kwin.overview // qdrnt: this file is not part of it
import org.kde.milou as Milou
import org.kde.plasma.components as PC3
import org.kde.plasma.extras as PlasmaExtras
import org.kde.kcmutils as KCM

FocusScope {
    id: container
    focus: true

    readonly property KWinComponents.QuickSceneEffect effect: KWinComponents.SceneView.effect
    readonly property KWinComponents.Output targetScreen: KWinComponents.SceneView.screen

    readonly property bool lightBackground: Math.max(Kirigami.Theme.backgroundColor.r,
                                                     Kirigami.Theme.backgroundColor.g,
                                                     Kirigami.Theme.backgroundColor.b) > 0.5

    property bool animationEnabled: false
    property bool organized: false

    // qdrnt: laid out as GNOME's: the search on top, then the desktops, the dash at the bottom
    property bool verticalDesktopBar: false
    property QtObject currentDesktop: KWinComponents.SceneView.currentDesktop
    property point targetScreenDesktopOffset: effect.desktopOffsetForScreen(targetScreen);

    // qdrnt: the springs decide, by axis; the effect's states only say where they go
    readonly property real overviewVal: qdrntOverview.horizontal
    readonly property real overviewVertical: qdrntOverview.vertical
    readonly property real gridVal: qdrntOverview.grid
    readonly property bool searching: effect.searchText.length > 0 && qdrntOverview.open
    // the results in place of the desktops
    property real searchVal: searching ? 1 : 0
    Behavior on searchVal { NumberAnimation { duration: 120 * Kirigami.Units.longDuration / 200 } }

    function currentDesktopIndex() {
        for (let i = 0; i < allDesktopHeaps.count; i++) {
            if (allDesktopHeaps.itemAt(i).current) {
                return i;
            }
        }
        return 0;
    }

    function switchTo(desktop) {
        KWinComponents.SceneView.currentDesktop = desktop;
        effect.deactivate();
    }

    function selectNext(direction) {
        if (effect.searchText !== "") return false;
        const currentIndex = currentDesktopIndex();
        let x = currentIndex % container.columns;
        let y = Math.floor(currentIndex / container.columns);

        // the direction we move in is the opposite of the window to select
        // i.e pressing left should select the rightmost window on the desktop
        // to the left
        let invertedDirection;
        switch(direction) {
            case WindowHeap.Direction.Up:
                y--;
                invertedDirection = WindowHeap.Direction.Down;
                break;
            case WindowHeap.Direction.Down:
                y++
                invertedDirection = WindowHeap.Direction.Up;
                break;
            case WindowHeap.Direction.Left:
                x--;
                invertedDirection = WindowHeap.Direction.Right;
                break;
            case WindowHeap.Direction.Right:
                x++;
                invertedDirection = WindowHeap.Direction.Left;
                break;
        }

        if (x < 0 || x >= container.columns) {
            return false;
        }
        if (y < 0 || y >= container.rows) {
            return false;
        }
        let newIndex = y * container.columns + x;

        KWinComponents.SceneView.currentDesktop = allDesktopHeaps.itemAt(newIndex).desktop;
        allDesktopHeaps.itemAt(newIndex).nestedHeap.focus = true
        allDesktopHeaps.itemAt(newIndex).selectLastItem(invertedDirection);
        return true;
    }

    Keys.onPressed: (event) => {
        if (event.key === Qt.Key_Escape) {
            if (effect.searchText !== "") {
                effect.searchText = ""
            } else {
                effect.deactivate();
            }
        } else if (event.key === Qt.Key_Plus || event.key === Qt.Key_Equal) {
            desktopModel.create(desktopModel.rowCount());
        } else if (event.key === Qt.Key_Minus) {
            desktopModel.remove(desktopModel.rowCount() - 1);
        } else if (event.key >= Qt.Key_F1 && event.key <= Qt.Key_F12) {
            const desktopId = event.key - Qt.Key_F1;
            if (desktopId < allDesktopHeaps.count) {
                switchTo(allDesktopHeaps.itemAt(desktopId).desktop);
            }
        } else if (event.key >= Qt.Key_0 && event.key <= Qt.Key_9) {
            const desktopId = event.key === Qt.Key_0 ? 9 : (event.key - Qt.Key_1);
            if (desktopId < allDesktopHeaps.count) {
                switchTo(allDesktopHeaps.itemAt(desktopId).desktop);
            }
        } else if (event.key === Qt.Key_Up) {
            event.accepted = selectNext(WindowHeap.Direction.Up);
            if (!event.accepted) {
                let view = effect.getView(Qt.TopEdge)
                if (view) {
                    effect.activateView(view)
                }
            }
        } else if (event.key === Qt.Key_Down) {
            event.accepted = selectNext(WindowHeap.Direction.Down);
            if (!event.accepted) {
                let view = effect.getView(Qt.BottomEdge)
                if (view) {
                    effect.activateView(view)
                }
            }
        } else if (event.key === Qt.Key_Left) {
            event.accepted = selectNext(WindowHeap.Direction.Left);
            if (!event.accepted) {
                let view = effect.getView(Qt.LeftEdge)
                if (view) {
                    effect.activateView(view)
                }
            }
        } else if (event.key === Qt.Key_Right) {
            event.accepted = selectNext(WindowHeap.Direction.Right);
            if (!event.accepted) {
                let view = effect.getView(Qt.RightEdge)
                if (view) {
                    effect.activateView(view)
                }
            }
        } else if (event.key === Qt.Key_PageUp || event.key === Qt.Key_PageDown) {
            const oldIndex = currentDesktopIndex();
            const delta = event.key === Qt.Key_PageUp ? -1 : +1;

            let newIndex;
            if (KWinComponents.Workspace.virtualDesktopNavigationWrapsAround) {
                newIndex = (oldIndex + allDesktopHeaps.count + delta) % allDesktopHeaps.count;
            } else {
                newIndex = Math.max(0, Math.min(allDesktopHeaps.count - 1, oldIndex + delta));
            }

            KWinComponents.Workspace.currentDesktop = allDesktopHeaps.itemAt(newIndex).desktop;
            event.accepted = (newIndex !== oldIndex);
        } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Space) {
            for (let i = 0; i < allDesktopHeaps.count; i++) {
                if (allDesktopHeaps.itemAt(i).current) {
                    switchTo(allDesktopHeaps.itemAt(i).desktop)
                    break;
                }
            }
        }
    }
    Keys.priority: Keys.AfterItem
    Keys.forwardTo: searching ? [searchField, searchResults] : [allDesktopHeaps.currentHeap, searchField] // qdrnt

    WheelHandler {
        property int wheelDelta: 0
        acceptedDevices: PointerDevice.Mouse

        onWheel: (event) => {
            const delta = (event.inverted ? -1 : 1) * (event.angleDelta.y ? event.angleDelta.y : -event.angleDelta.x);
            wheelDelta += delta;

            let currentIndex = container.currentDesktopIndex();
            // Magic number 120 for common "one click"
            // See: https://qt-project.org/doc/qt-5/qml-qtquick-wheelevent.html#angleDelta-prop
            while (wheelDelta >= 120) {
                wheelDelta -= 120;
                if (KWinComponents.Workspace.virtualDesktopNavigationWrapsAround) {
                    currentIndex = (currentIndex - 1 + allDesktopHeaps.count) % allDesktopHeaps.count;
                } else {
                    currentIndex = Math.max(0, currentIndex - 1);
                }
            }
            while (wheelDelta <= -120) {
                wheelDelta += 120;
                if (KWinComponents.Workspace.virtualDesktopNavigationWrapsAround) {
                    currentIndex = (currentIndex + 1) % allDesktopHeaps.count;
                } else {
                    currentIndex = Math.min(allDesktopHeaps.count - 1, currentIndex + 1);
                }
            }
            KWinComponents.Workspace.currentDesktop = allDesktopHeaps.itemAt(currentIndex).desktop;
        }
    }

    Item {
        width: backgroundItem.width
        height: backgroundItem.height
        KWinComponents.DesktopBackground {
            id: backgroundItem
            activity: KWinComponents.Workspace.currentActivity
            desktop: currentDesktop
            outputName: targetScreen.name
            visible: false
        }
        FastBlur {
            anchors.fill: parent
            source: backgroundItem
            radius: 64
        }
    }

    // qdrnt: what is behind the windows with glass
    readonly property var look: qdrntOverview.look()
    MultiEffect {
        id: blurredWallpaper
        // its blur has one good strength, so the picture is made smaller for a wider one
        readonly property real sigma: 16.5
        readonly property real shrinks: Math.max(1, look.sigma / sigma)
        width: backgroundItem.width / shrinks
        height: backgroundItem.height / shrinks
        source: backgroundItem
        autoPaddingEnabled: false
        blurEnabled: true
        blurMax: Math.max(2, Math.round(64 * Math.min(1, look.sigma / sigma)))
        blur: 1
        visible: false
        layer.enabled: true
    }

    Rectangle {
        id: underlay
        anchors.fill: parent
        opacity: 0.7
        color: Kirigami.Theme.backgroundColor

        TapHandler {
            onTapped: effect.deactivate();
        }
    }

    Item {
        id: desktopBar

        // (overviewVal, gridVal) represents the state of the overview
        // in a 2D coordinate plane. Math.atan2 returns the angle between
        // the x axis and that point. By using this to set the opacity,
        // we can have an opaque desktopBar when the point moves from
        // the origin to the "overviewVal" direction, which has angle pi/2,
        // and a transparent desktopBar when the point moves from
        // the origin to the "gridVal" direction, which has angle 0,
        // whilst still animating when the point moves from overviewVal to
        // gridVal too.
        // qdrnt: comes in over the second half of the way
        // with one desktop it is only there to take a window to a new one
        opacity: (2 * overviewVal - 1) * (1 - searchVal) * (container.manyDesktops || (allDesktopHeaps.currentHeap?.dragActive ?? false))
        visible: opacity > 0
        z: container.manyDesktops ? 0 : 1

        anchors.top: topBar.bottom
        anchors.left: parent.left
        anchors.right: container.verticalDesktopBar ? undefined : parent.right
        anchors.bottom: container.verticalDesktopBar ? parent.bottom : undefined
        height: bar.implicitHeight + 2 * Kirigami.Units.smallSpacing
        width: bar.implicitWidth + 2 * Kirigami.Units.smallSpacing

        DesktopBar {
            id: bar
            anchors.fill: parent
            windowModel: stackModel
            desktopModel: desktopModel
            verticalDesktopBar: container.verticalDesktopBar
            selectedDesktop: currentDesktop
            heap: allDesktopHeaps.currentHeap
        }

        // qdrnt: with one desktop the bar is over it, and the button for a new one is see-through
        Frost {
            readonly property var row: bar.children[0].contentItem.children[0]
            parent: Array.from(row.children).find(item => item instanceof PC3.Button) ?? desktopBar
            anchors.fill: parent
            z: -1
            visible: parent !== desktopBar && !container.manyDesktops
            radius: 14 // the button's
            source: blurredWallpaper
            wallpaper: allDesktopHeaps.currentBackgroundItem?.wallpaper ?? Qt.rect(0, 0, container.width, container.height)
            screen: Qt.size(container.width, container.height)
            look: container.look
        }
    }

    Item {
        id: topBar
        opacity: 2 * overviewVal - 1 // qdrnt
        z: 2
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.topMargin: container.topPanel + Kirigami.Units.largeSpacing
        height: searchField.height + 1 * Kirigami.Units.largeSpacing

        PlasmaExtras.SearchField {
            id: searchField
            anchors.centerIn: parent
            width: Math.min(parent.width, 20 * Kirigami.Units.gridUnit)
            focus: enabled
            readOnly: gridVal == 1
            onReadOnlyChanged: {
                text = ""
                effect.searchText = ""
                effect.searchTextChanged()
            }
            text: effect.searchText
            // not onTextEdited so that the UI always stays in sync
            onTextChanged: {
                effect.searchText = text;
                allDesktopHeaps.currentHeap.resetSelected();
                allDesktopHeaps.currentHeap.selectNextItem(WindowHeap.Direction.Down);
                searchField.focus = true;
            }
        }
    }

    property var currentGeometry: targetScreen.geometry

    // These are the minimum position of maximum size of the desktop preview in the overview
    // qdrnt: between the search and the dash, with the next desktops at the sides
    readonly property bool manyDesktops: bar.desktopCount > 1
    // the panel at the top stays
    property real topPanel: 0
    readonly property real belowSearch: topPanel + topBar.height + 2 * Kirigami.Units.largeSpacing
    property int minX: Kirigami.Units.gridUnit * 5
    property int minY: belowSearch + (manyDesktops ? desktopBar.height + Kirigami.Units.largeSpacing : 0)
    readonly property real belowCard: dash.height + 2 * dash.margin
    property int maxWidth: currentGeometry.width - 2 * minX
    property int maxHeight: currentGeometry.height - minY - belowCard
    readonly property real cardScale: Math.min(maxWidth / currentGeometry.width, maxHeight / currentGeometry.height)
    // from the middle of the screen to the middle of that place
    readonly property real shift: (minY - belowCard) / 2
    // from one desktop to the next
    readonly property real pitch: width * (1 - overviewVal) + (width * cardScale + Kirigami.Units.gridUnit * 2) * overviewVal

    property int desktops: Math.max(bar.desktopCount, 2)
    property int columns: Math.ceil(desktops / rows)
    property int rows: KWinComponents.Workspace.desktopGridHeight

    // The desktop might shuffle around as soon as it's
    // created since the rows/columns are updated after
    // the desktop is added. We don't want to see that.
    property bool desktopJustCreated: false
    onDesktopsChanged: {
        desktopJustCreated = true
        startTimer.running = true
    }

    Timer {
        id: startTimer
        interval: effect.animationDuration
        running: false
        onTriggered: desktopJustCreated = false
    }

    Item {
        id: desktopGrid
        anchors.fill: parent
        property var dndManagerStore: ({})

        // qdrnt: they go for the search
        opacity: 1 - searchVal
        visible: opacity > 0

        // qdrnt: the windows, over all desktops
        Item {
            id: windowLayer
            anchors.fill: parent
            z: 2
        }

        // qdrnt: a window taken past the last desktop gets a new one, which would be here
        Rectangle {
            id: newDesktop
            readonly property bool wanted: overviewVal === 1 && (allDesktopHeaps.currentHeap?.dragActive ?? false)
                && allDesktopHeaps.currentBackgroundItem.index === bar.desktopCount - 1 && bar.desktopCount < desktopModel.maximum
            readonly property Spring way: Spring { to: newDesktop.wanted ? 1 : 0 }
            z: 1
            width: parent.width * container.cardScale
            height: parent.height * container.cardScale
            x: (parent.width - width) / 2 + container.pitch + (1 - way.value) * Kirigami.Units.gridUnit * 4
            y: (parent.height - height) / 2 + container.shift
            radius: 22
            color: Qt.alpha(Kirigami.Theme.textColor, newDrop.containsDrag ? 0.2 : 0.08)
            Behavior on color { ColorAnimation { duration: 120 * Kirigami.Units.longDuration / 200 } }
            border.color: Qt.alpha(Kirigami.Theme.textColor, newDrop.containsDrag ? 0.3 : 0.12)
            opacity: wanted ? Math.min(1, 2 * way.value) : 0
            visible: opacity > 0

            Kirigami.Icon {
                source: "list-add"
                width: Kirigami.Units.iconSizes.large
                height: width
                // in the middle of what is on the screen
                x: (container.width - parent.x - width) / 2
                anchors.verticalCenter: parent.verticalCenter
            }

            DropArea {
                id: newDrop
                anchors.fill: parent
                enabled: newDesktop.wanted
                onEntered: drag => {
                    drag.accepted = true;
                }
                onDropped: drop => {
                    drop.accepted = true;
                    drop.source.desktops = [desktopModel.create(desktopModel.rowCount())];
                }
            }
        }

        ColumnLayout {
            x: Math.round(parent.width / 2) + Math.round(parent.width / 8)
            width: Math.round(parent.width / 2) - Math.round(parent.width / 8) * 2
            anchors.verticalCenter: parent.verticalCenter
            visible: bar.desktopCount === 1
            opacity: gridVal
            spacing: Kirigami.Units.largeSpacing

            Kirigami.PlaceholderMessage {
                text: i18ndc("kwin", "@info:placeholder", "No other Virtual Desktops to show")
                icon.name: "virtual-desktops-symbolic"
            }

            PC3.Button {
                Layout.alignment: Qt.AlignHCenter
                text: i18ndc("kwin", "@action:button", "Add Virtual Desktop")
                icon.name: "list-add-symbolic"
                onClicked: desktopModel.create(desktopModel.rowCount())
            }

            PC3.Button {
                Layout.alignment: Qt.AlignHCenter
                text: i18ndc("kwin", "@action:button", "Configure Virtual Desktops…")
                icon.name: "preferences-virtual-desktops"
                onClicked: {
                    KCM.KCMLauncher.openSystemSettings("kcm_kwin_virtualdesktops")
                    effect.deactivate();
                }
            }

        }


        Repeater {
            id: allDesktopHeaps
            model: desktopModel

            property Item currentHeap
            property Item currentBackgroundItem

            Item {
                id: mainBackground

                // visible when in the overview 'grid' mode, but also keep neighbouring items visible as they can appear during gestures
                visible: gridVal > 0 || nearCurrent
                // Avoid handling drops for offscreen visible items
                // qdrnt: but take a window for the desktops at the sides
                enabled: gridVal > 0 || current || (nearCurrent && (allDesktopHeaps.currentHeap?.dragActive ?? false))

                anchors.fill: parent
                property bool shouldBeVisibleInOverview: true // qdrnt: see desktopGrid
                opacity: 1 - overviewVal * (shouldBeVisibleInOverview ? 0 : 1)

                function selectLastItem(direction) {
                    heap.selectLastItem(direction);
                }


                required property KWinComponents.VirtualDesktop desktop
                required property int index
                readonly property bool current: currentDesktop === desktop
                readonly property bool nearCurrent: Math.abs(deltaColumn) <= 1 && Math.abs(deltaRow) <= 1
                readonly property var nestedHeap: heap

                z: dragActive ? 1 : 0
                readonly property bool dragActive: heap.dragActive || dragHandler.active

                property int gridSize: Math.max(rows, columns)
                property real row: (index - column) / columns
                property real column: index % columns
                // deltaX and deltaY are used to move all the desktops together to 1:1 animate the
                // switching between different desktops
                property real deltaX: (!current ? targetScreenDesktopOffset.x :
                                       column == 0 ? Math.max(0, targetScreenDesktopOffset.x) :
                                       column == columns - 1 ? Math.min(0, targetScreenDesktopOffset.x) :
                                           targetScreenDesktopOffset.x)
                property real deltaY: (!current ? targetScreenDesktopOffset.y :
                                       row == 0 ? Math.max(0, targetScreenDesktopOffset.y) :
                                       row == rows - 1 ? Math.min(0, targetScreenDesktopOffset.y) :
                                           targetScreenDesktopOffset.y)
                // deltaColumn and deltaRows are the difference between the column/row of this desktop
                // compared to the column/row of the active one
                property real deltaColumn: column - allDesktopHeaps.currentBackgroundItem.column - deltaX
                property real deltaRow: row - allDesktopHeaps.currentBackgroundItem.row - deltaY

                onDeltaColumnChanged: heap.layout.updateCellsMapping()
                onDeltaRowChanged: heap.layout.updateCellsMapping()

                // qdrnt: no Behavior on them, the offset already springs

                // Note that transforms should be read from the last one to the first one
                transform: [
                    // Scales down further, still in grid, to have some gaps between
                    // the desktops.
                    Scale {
                        id: gapScale
                        origin.x: width / 2
                        origin.y: height / 2
                        xScale: 1 - 0.02 * gridVal
                        yScale: xScale
                    },
                    // Scales down the desktops so that they do not overlap in the grid
                    Scale {
                        id: gridScale
                        xScale: 1 + (1 / gridSize - 1) * gridVal
                        yScale: xScale
                    },
                    // Further little translation in the grids to align the elements
                    // to the center of their cell
                    Translate{
                        id: cellTranslation
                        x: (gridSize / columns - 1) * (width / gridSize) / 2 * gridVal
                        y: (gridSize / rows - 1) * (height / gridSize) / 2 * gridVal
                    },
                    // When in desktop grid, translates the desktop so that the whole
                    // grid fits in the view
                    Translate {
                        id: gridTranslation
                        x: column * (width / columns) * gridVal
                        y: row * (height / rows) * gridVal
                    },
                    // Initially places transition desktops in a grid around the current one,
                    // and moves them slightly to avoid overlapping the UI
                    Translate {
                        id: desktopTranslation
                        x: deltaColumn * container.pitch * (1 - gridVal) // qdrnt
                        y: container.shift * overviewVertical + deltaRow * height * (1 - gridVal)
                    }
                ]

                // qdrnt: where the wallpaper is on the screen
                readonly property rect wallpaper: {
                    // mapToItem() does not say what it depends on
                    [gapScale.xScale, gridScale.xScale, cellTranslation.x, cellTranslation.y,
                     gridTranslation.x, gridTranslation.y, desktopTranslation.x, desktopTranslation.y,
                     mainBackground.width, mainBackground.height];
                    return mainBackground.mapToItem(container, backgroundArea.x, backgroundArea.y, backgroundArea.width, backgroundArea.height);
                }

                Item {
                    id: backgroundArea
                    property real sizeAdjust: Math.min(maxWidth / parent.width, maxHeight / parent.height)
                    width: parent.width * (1 + (sizeAdjust - 1) * overviewVal)
                    height: parent.height * (1 + (sizeAdjust - 1) * overviewVertical)
                    x: parent.width / 2 - width / 2
                    y: parent.height / 2 - height / 2
                    KWinComponents.DesktopBackground {
                        id: desktopElement
                        anchors.fill: parent
                        anchors.margins: gridVal !== 0 ? Math.round(mainBackground.current * gridVal * (1.5 / gridScale.xScale)) : 0
                        activity: KWinComponents.Workspace.currentActivity
                        desktop: currentDesktop
                        outputName: targetScreen.name
                        visible: false
                    }

                    Kirigami.ShadowedTexture {
                        anchors.fill: parent

                        color: "transparent"
                        source: desktopElement

                        radius: 22 * (overviewVal + gridVal) // qdrnt

                        shadow {
                            size: Kirigami.Units.gridUnit * 2
                            color: Qt.rgba(0, 0, 0, 0.3)
                            yOffset: 3
                        }

                        property var borderWidth: desktopHover.hovered ? Kirigami.Units.largeSpacing : (mainBackground.current ? Kirigami.Units.smallSpacing : 0);
                        property var borderColor: desktopHover.hovered ? Kirigami.Theme.focusColor : (mainBackground.current ? Kirigami.Theme.highlightColor : "transparent")
                        border.width: gridVal == 1 ? borderWidth : 0
                        border.color: gridVal == 1 ? borderColor : "transparent"
                    }

                    DropArea {
                        anchors.fill: parent
                        onEntered: (drag) => {
                            drag.accepted = true;
                        }
                        onDropped: (drop) => {
                            drop.accepted = true;
                            if (drop.keys.includes("kwin-desktop")) {
                                // dragging a desktop as a whole
                                if (drag.source === mainBackground) {
                                    drop.action = Qt.IgnoreAction;
                                    return;
                                }
                                KWinComponents.Workspace.moveDesktop(drag.source.desktop, desktop.x11DesktopNumber - 1);
                            } else {
                                // dragging a KWin::Window
                                if (drag.source.desktops.length === 0 || drag.source.desktops.indexOf(mainBackground.desktop) !== -1) {
                                    drop.action = Qt.IgnoreAction;
                                    return;
                                }
                                drag.source.desktops = [mainBackground.desktop];
                            }
                        }
                    }
                    Connections {
                        target: effect
                        function onItemDroppedOutOfScreen(globalPos, item, screen) {
                            if (screen !== targetScreen) {
                                return;
                            }
                            const pos = screen.mapFromGlobal(globalPos);
                            if (!mainBackground.contains(mainBackground.mapFromItem(null, pos.x, pos.y))) {
                                return;
                            }
                            // moving the window to the client screen is handled by WindowHeap's similarly named function that is also run
                            item.client.desktops = [mainBackground.desktop];
                        }
                    }
                    TapHandler {
                        acceptedButtons: Qt.LeftButton
                        onTapped: {
                            container.KWinComponents.SceneView.currentDesktop = mainBackground.desktop;
                            container.effect.deactivate();
                        }
                    }
                    DragHandler {
                        id: dragHandler
                        target: heap
                        enabled: gridVal !== 0
                        grabPermissions: PointerHandler.ApprovesTakeOverByHandlersOfSameType
                        onActiveChanged: {
                            if (!active) {
                                heap.Drag.drop();
                                Qt.callLater(heap.resetPosition)
                            }
                        }
                    }

                    HoverHandler {
                        id: desktopHover
                    }
                }

                WindowHeap {
                    id: heap
                    visible: true // qdrnt: see desktopGrid
                    width: parent.width * (1 + (backgroundArea.sizeAdjust - 1))
                    height: parent.height * (1 + (backgroundArea.sizeAdjust - 1))
                    x: parent.width / 2 - width / 2
                    y: parent.height / 2 - height / 2

                    function resetPosition() {
                        x = parent.width / 2 - width / 2;
                        y = parent.height / 2 - height / 2;
                    }
                    z: 9999
                    Drag.active: dragHandler.active
                    Drag.proposedAction: Qt.MoveAction
                    Drag.supportedActions: Qt.MoveAction
                    Drag.source: mainBackground
                    Drag.hotSpot: Qt.point(width * 0.5, height * 0.5)
                    Drag.keys: ["kwin-desktop"]

                    focus: current
                    padding: Kirigami.Units.largeSpacing
                    animationDuration: effect.animationDuration
                    animationEnabled:  (gridVal !== 0 || mainBackground.current) && organized
                    organized: qdrntOverview.open && container.organized // qdrnt
                    dndManagerStore: desktopGrid.dndManagerStore
                    model: KWinComponents.WindowFilterModel {
                        activity: KWinComponents.Workspace.currentActivity
                        desktop: mainBackground.desktop
                        screenName: targetScreen.name
                        windowModel: stackModel
                        minimizedWindows: !effect.ignoreMinimized
                        windowType: ~KWinComponents.WindowFilterModel.Dock &
                                    ~KWinComponents.WindowFilterModel.Desktop &
                                    ~KWinComponents.WindowFilterModel.Notification &
                                    ~KWinComponents.WindowFilterModel.CriticalNotification
                    }
                    delegate: WindowHeapDelegate {
                        id: heapDelegate // qdrnt
                        windowHeap: heap
                        offsetX: mainBackground.deltaColumn * container.pitch * (gridVal > 0 ? 0 : 1) + (dragHandler.active ? (dragHandler.centroid.pressPosition.x - dragHandler.centroid.position.x) : 0)
                        offsetY: mainBackground.deltaRow * container.height * (1 - gridVal) + (dragHandler.active ? (dragHandler.centroid.pressPosition.y - dragHandler.centroid.position.y) : 0)

                        // qdrnt: only what fades follows this; place() moves the window, by axis
                        partialActivationFactor: Math.max(0, 2 * container.overviewVal - 1) + container.gridVal * effect.organizedGrid
                        readonly property real horizontal: container.overviewVal + container.gridVal * effect.organizedGrid
                        readonly property real vertical: container.overviewVertical + container.gridVal * effect.organizedGrid
                        onHorizontalChanged: place()
                        onVerticalChanged: place()
                        onOffsetXChanged: place()
                        onOffsetYChanged: place()

                        function place() {
                            const cell = mapToItem(mainBackground, 0, 0, width, height);
                            if (contentItem.parent !== mainBackground) {
                                // where the desktop will be, not where it is on the way
                                cell.x += mainBackground.deltaColumn * container.pitch;
                                cell.y += container.shift + mainBackground.deltaRow * container.height;
                            }
                            contentItem.x = cell.x * horizontal + (naturalX + offsetX) * (1 - horizontal);
                            contentItem.y = cell.y * vertical + (naturalY + offsetY) * (1 - vertical);
                            contentItem.width = cell.width * horizontal + naturalWidth * (1 - horizontal);
                            contentItem.height = cell.height * vertical + naturalHeight * (1 - vertical);
                        }

                        // qdrnt: the title only under the pointer or the keys
                        windowTitleVisible: titleHover.hovered || selected
                        readonly property HoverHandler titleHover: HoverHandler { parent: contentItem }

                        readonly property Glass glass: Glass {
                            parent: contentItem.children[0] // the thumbnail
                            client: heapDelegate.window
                            source: blurredWallpaper
                            wallpaper: mainBackground.wallpaper
                            screen: Qt.size(container.width, container.height)
                            look: container.look
                        }

                        // the outline of the window under the pointer or the keys, with the window's corners
                        readonly property Rectangle outline: Array.from(contentItem.children[0].children).find(item => item instanceof Rectangle) ?? null
                        readonly property Binding outlineRadius: Binding {
                            target: heapDelegate.outline
                            property: "radius"
                            value: heapDelegate.glass.corner + 3
                        }

                        // for the veil
                        readonly property bool opens: mainBackground.current
                        onOpensChanged: qdrntOverview?.draws(window, contentItem, opens)
                        Component.onCompleted: {
                            qdrntOverview?.draws(window, contentItem, opens);
                            if (outline) {
                                outline.border.width = 3;
                            }
                        }
                        Component.onDestruction: qdrntOverview?.draws(window, contentItem, false)

                        // the cell has just placed it, with its one factor for both axes
                        readonly property Connections placed: Connections {
                            target: contentItem
                            function onXChanged() { place(); }
                            function onYChanged() { place(); }
                            function onWidthChanged() { place(); }
                            function onHeightChanged() { place(); }
                        }

                        // Parent switch needed for the option "organize windows in gridview"  to work correctly
                        contentItemParent: container.gridVal > 0 ? mainBackground : windowLayer // qdrnt

                        // This is preferable over using gestureInProgress values since gridVal and
                        // overviewVal are animated even after the gesture ends, and since the partial
                        // activation factor follows those two values, this results in a more
                        // fluent animation.
                        gestureInProgress: !Number.isInteger(gridVal) || !Number.isInteger(overviewVal)

                        targetScale: {
                            if (overviewVal != 1) return targetScale;
                            let coordinate = container.verticalDesktopBar ? 'x' : 'y'
                            if (!activeDragHandler.active) {
                                return targetScale; // leave it alone, so it won't affect transitions before they start
                            }
                            var localPressPosition = activeDragHandler.centroid.scenePressPosition[coordinate] - heap.layout.Kirigami.ScenePosition[coordinate];
                            if (localPressPosition === 0) {
                                return 0.1;
                            } else {
                                var localPosition = activeDragHandler.centroid.scenePosition[coordinate] - heap.layout.Kirigami.ScenePosition[coordinate];
                                return Math.max(0.1, Math.min(localPosition / localPressPosition, 1));
                            }
                        }

                        opacity: 1 - downGestureProgress
                        onDownGestureTriggered: window.closeWindow()
                        TapHandler {
                            acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                            acceptedButtons: Qt.MiddleButton | Qt.RightButton
                            onTapped: (eventPoint, button) => {
                                if (button === Qt.MiddleButton) {
                                    window.closeWindow();
                                } else if (button === Qt.RightButton) {
                                    if (window.desktops.length > 0) {
                                        window.desktops = [];
                                    } else {
                                        window.desktops = [mainBackground.desktop];
                                    }
                                }
                            }
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        z: -1
                        acceptedButtons: Qt.NoButton
                        cursorShape: dragHandler.active ? Qt.ClosedHandCursor : Qt.ArrowCursor
                    }

                    onActivated: effect.deactivate()
                }

                onCurrentChanged: {
                    if (current) {
                        allDesktopHeaps.currentHeap = heap;
                        allDesktopHeaps.currentBackgroundItem = mainBackground;
                    }
                }
                Component.onCompleted: {
                    if (current) {
                        allDesktopHeaps.currentHeap = heap;
                        allDesktopHeaps.currentBackgroundItem = mainBackground;
                    }
                    startTimer.running = true
                }
            }

        }

    }

    // qdrnt: what KRunner finds, in place of the desktops
    Loader {
        id: searchResults
        active: false
        readonly property bool wanted: container.searching
        onWantedChanged: if (wanted) active = true
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: topBar.bottom
        anchors.bottom: dash.top
        anchors.margins: Kirigami.Units.largeSpacing
        width: Math.min(parent.width - 4 * Kirigami.Units.gridUnit, 40 * Kirigami.Units.gridUnit)

        function unload() {
            if (!wanted) {
                active = false;
            }
        }

        sourceComponent: Results {
            manager: effect.manager
            query: ""
            onActivated: effect.deactivate()
            onGoneChanged: if (gone) Qt.callLater(searchResults.unload)
            Component.onCompleted: shown = Qt.binding(() => container.searching)

            // keeps the last text while it goes
            Binding on query {
                value: effect.searchText
                when: container.searching
                restoreMode: Binding.RestoreNone
            }
        }

        Keys.forwardTo: item
    }

    // qdrnt
    Dash {
        id: dash
        readonly property real margin: Kirigami.Units.gridUnit * 0.75
        maximumWidth: parent.width - 2 * Kirigami.Units.gridUnit
        anchors.horizontalCenter: parent.horizontalCenter
        y: parent.height - (height + margin) * Math.min(1, overviewVertical)
        opacity: 2 * overviewVal - 1
        onDone: effect.deactivate()
    }

    Repeater {
        model: KWinComponents.WindowFilterModel {
            desktop: currentDesktop
            screenName: targetScreen.name
            windowModel: stackModel
            windowType: KWinComponents.WindowFilterModel.Dock
        }

        KWinComponents.WindowThumbnail {
            id: windowThumbnail
            visible: !model.window.hidden && opacity > 0
            wId: model.window.internalId
            x: model.window.x - targetScreen.geometry.x
            y: model.window.y - targetScreen.geometry.y
            z: model.window.stackingOrder
            width: model.window.width
            height: model.window.height
            // qdrnt: a panel at the top stays in the overview, others are gone halfway
            readonly property bool stays: y <= 0 && width > height && height < container.height / 4
            opacity: 1 - 2 * (gridVal + (stays ? 0 : overviewVal))
            Binding {
                target: container
                property: "topPanel"
                value: windowThumbnail.y + windowThumbnail.height
                when: windowThumbnail.stays && !model.window.hidden
            }

            Glass { // qdrnt
                client: model.window
                source: blurredWallpaper
                wallpaper: Qt.rect(0, 0, container.width, container.height)
                screen: Qt.size(container.width, container.height)
                look: container.look
            }
        }
    }

    KWinComponents.WindowModel {
        id: stackModel
    }

    KWinComponents.VirtualDesktopModel {
        id: desktopModel
    }

    Component.onCompleted: {
        // The following line unbinds the verticalDesktopBar, meaning that it
        // won't react to changes in number of desktops or rows. This is because we
        // don't want the desktop bar changing screenside whilst the user is
        // interacting with it, e.g. by adding desktops
        container.verticalDesktopBar = container.verticalDesktopBar
        organized = true
    }

    Connections {
        target: effect
        function onDesktopOffsetChanged(screen) {
            if (screen !== container.targetScreen) {
                return;
            }

            container.targetScreenDesktopOffset = effect.desktopOffsetForScreen(screen);
        }
    }
}
