/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/
pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3
import org.kde.plasma.plasmoid

FocusScope {
    id: root

    readonly property int size: Math.max(3, Math.min(6, Plasmoid.configuration.size))
    readonly property int count: size * size

    // the number of the piece on each place, and 0 for the gap
    property var places: []
    property int moves: 0
    property int seconds: 0
    property bool started: false
    property bool solved: false
    // the first game is set up without motion
    property bool still: true

    readonly property bool hasPicture: picture.status === Image.Ready
    readonly property bool showNumbers: Plasmoid.configuration.showNumbers || !hasPicture

    onSizeChanged: shuffle()
    Component.onCompleted: shuffle()

    // Every move can be undone, so a board that was mixed by moves can be solved
    function shuffle(): void {
        const board = Array.from({length: count}, (_, place) => (place + 1) % count);
        let gap = count - 1;
        let last = -1;
        for (let i = 0; i < count * 30; ++i) {
            const next = [gap - size, gap + size, gap % size > 0 ? gap - 1 : -1, gap % size < size - 1 ? gap + 1 : -1]
                .filter(place => place >= 0 && place < count && place !== last);
            const place = next[Math.floor(Math.random() * next.length)];
            board[gap] = board[place];
            board[place] = 0;
            last = gap;
            gap = place;
        }
        places = board;
        moves = 0;
        seconds = 0;
        started = false;
        solved = false;
        Qt.callLater(() => still = false);
    }

    // Moves the pieces between this place and the gap, which has to be in the same row or column
    function push(place: int): void {
        const gap = places.indexOf(0);
        const sameRow = Math.floor(place / size) === Math.floor(gap / size);
        if (solved || place === gap || (!sameRow && place % size !== gap % size)) {
            return;
        }
        const step = (place > gap ? 1 : -1) * (sameRow ? 1 : size);
        const board = places.slice();
        for (let to = gap; to !== place; to += step) {
            board[to] = board[to + step];
        }
        board[place] = 0;
        places = board;
        ++moves;
        started = true;
        solved = board.every((number, at) => number === (at + 1) % count);
    }

    // An arrow key moves the piece that can go that way
    function pushFrom(columns: int, rows: int): void {
        const gap = places.indexOf(0);
        const column = gap % size + columns;
        const row = Math.floor(gap / size) + rows;
        if (column >= 0 && column < size && row >= 0 && row < size) {
            push(row * size + column);
        }
    }

    focus: true
    activeFocusOnTab: true
    Keys.onLeftPressed: pushFrom(1, 0)
    Keys.onRightPressed: pushFrom(-1, 0)
    Keys.onUpPressed: pushFrom(0, 1)
    Keys.onDownPressed: pushFrom(0, -1)

    Timer {
        interval: 1000
        repeat: true
        running: root.started && !root.solved && root.visible
        onTriggered: ++root.seconds
    }

    Item {
        id: board

        readonly property real gap: Kirigami.Units.smallSpacing
        readonly property real cell: (width - (root.size - 1) * gap) / root.size

        anchors.horizontalCenter: parent.horizontalCenter
        y: Math.max(0, (footer.y - Kirigami.Units.largeSpacing - height) / 2)
        width: Math.max(1, Math.min(parent.width, footer.y - Kirigami.Units.largeSpacing))
        height: width
        // the order of the numbers, also where text goes from right to left
        LayoutMirroring.enabled: false
        LayoutMirroring.childrenInherit: true

        Accessible.role: Accessible.Table
        Accessible.name: Plasmoid.title
        Accessible.description: i18nc("@info:whatsthis", "The arrow keys move a piece into the gap")

        Image {
            id: picture
            anchors.fill: parent
            visible: false
            source: Plasmoid.configuration.picture
            sourceSize: Qt.size(1024, 1024)
            fillMode: Image.PreserveAspectCrop
            autoTransform: true
            asynchronous: true
        }

        Repeater {
            model: root.count - 1

            Kirigami.ShadowedRectangle {
                id: piece

                required property int index
                readonly property int number: index + 1
                readonly property int place: root.places.indexOf(number)
                readonly property bool atHome: place === index

                x: place % root.size * (width + board.gap)
                y: Math.floor(place / root.size) * (height + board.gap)
                width: board.cell
                height: width
                radius: Math.min(12, width * 0.2)
                color: root.hasPicture ? "transparent" : atHome ? Kirigami.Theme.highlightColor : Qt.alpha(Kirigami.Theme.textColor, mouse.containsMouse ? 0.16 : 0.1)
                scale: mouse.pressed ? 0.96 : 1

                Accessible.role: Accessible.Button
                Accessible.name: number
                Accessible.onPressAction: root.push(place)

                Behavior on x {
                    enabled: !root.still
                    NumberAnimation { duration: Kirigami.Units.longDuration; easing.type: Easing.OutCubic }
                }
                Behavior on y {
                    enabled: !root.still
                    NumberAnimation { duration: Kirigami.Units.longDuration; easing.type: Easing.OutCubic }
                }
                Behavior on scale {
                    NumberAnimation { duration: Kirigami.Units.shortDuration }
                }

                Loader {
                    anchors.fill: parent
                    active: root.hasPicture
                    sourceComponent: Kirigami.ShadowedTexture {
                        radius: piece.radius
                        border.width: 1
                        border.color: Qt.alpha(Kirigami.Theme.textColor, 0.13)
                        source: ShaderEffectSource {
                            sourceItem: picture
                            sourceRect: Qt.rect(piece.index % root.size * (board.cell + board.gap), Math.floor(piece.index / root.size) * (board.cell + board.gap), board.cell, board.cell)
                        }
                    }
                }

                PC3.Label {
                    visible: root.showNumbers
                    x: root.hasPicture ? Math.round(parent.width * 0.09) : (parent.width - width) / 2
                    y: root.hasPicture ? parent.height - height - Math.round(parent.height * 0.05) : (parent.height - height) / 2
                    text: Qt.locale().toString(piece.number)
                    textFormat: Text.PlainText
                    font.pixelSize: Math.max(8, piece.width * (root.hasPicture ? 0.2 : 0.32))
                    font.weight: Font.DemiBold
                    color: root.hasPicture ? "white" : piece.atHome ? Kirigami.Theme.highlightedTextColor : Kirigami.Theme.textColor
                    style: root.hasPicture ? Text.Outline : Text.Normal
                    styleColor: Qt.rgba(0, 0, 0, 0.6)
                }

                MouseArea {
                    id: mouse
                    anchors.fill: parent
                    hoverEnabled: true
                    onClicked: {
                        root.forceActiveFocus();
                        root.push(piece.place);
                    }
                }
            }
        }
    }

    ColumnLayout {
        id: footer

        anchors {
            left: parent.left
            right: parent.right
            bottom: parent.bottom
        }
        spacing: 0

        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 1
            color: Qt.alpha(Kirigami.Theme.textColor, 0.13)
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.topMargin: Kirigami.Units.smallSpacing
            spacing: Kirigami.Units.largeSpacing

            PC3.Label {
                text: Math.floor(root.seconds / 60) + ":" + String(root.seconds % 60).padStart(2, "0")
                textFormat: Text.PlainText
                font.features: ({tnum: 1})
                opacity: 0.66
                Accessible.name: i18nc("@info accessible, how long a game has taken", "Time: %1", text)
            }
            PC3.Label {
                Layout.fillWidth: true
                text: root.solved ? i18ncp("@info", "Solved in one move", "Solved in %1 moves", root.moves) : i18ncp("@info", "%1 move", "%1 moves", root.moves)
                textFormat: Text.PlainText
                elide: Text.ElideRight
                font.weight: root.solved ? Font.DemiBold : Font.Normal
            }
            PC3.ToolButton {
                icon.name: "media-playlist-shuffle-symbolic"
                text: i18nc("@action:button mix the pieces of a puzzle", "Shuffle")
                display: PC3.AbstractButton.IconOnly
                onClicked: root.shuffle()

                PC3.ToolTip.text: text
                PC3.ToolTip.visible: hovered
                PC3.ToolTip.delay: Kirigami.Units.toolTipDelay
            }
        }
    }
}
