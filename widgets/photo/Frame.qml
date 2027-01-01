/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/
pragma ComponentBehavior: Bound

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.extras as PlasmaExtras
import org.kde.plasma.plasmoid

// The picture is the card: no frame around it, only the corners and the hairline of one
MouseArea {
    id: root

    required property var applet

    readonly property bool popup: Plasmoid.formFactor !== PlasmaCore.Types.Planar
    readonly property int corner: popup ? 12 : 20
    readonly property bool several: applet.pictures.length > 1

    hoverEnabled: true
    acceptedButtons: Qt.NoButton

    // the new picture fades in over the old one
    property Image front: first
    function load(): void {
        const back = front === first ? second : first;
        if (back.source.toString() === root.applet.current.toString() && back.status === Image.Ready) {
            front = back;
        } else {
            back.source = root.applet.current;
        }
    }
    Connections {
        target: root.applet
        function onCurrentChanged() {
            root.load();
        }
    }
    Component.onCompleted: load()

    component Picture: Image {
        id: picture
        anchors.fill: parent
        asynchronous: true
        autoTransform: true
        fillMode: root.applet.config.fit ? Image.PreserveAspectFit : Image.PreserveAspectCrop
        // enough for the size it has, in steps, or every step of a resize would load it again
        sourceSize: {
            const side = Math.ceil(Math.max(root.width, root.height, 1) * Screen.devicePixelRatio / 512) * 512;
            return root.applet.config.fit ? Qt.size(side, side) : Qt.size(side, 0);
        }
        opacity: root.front === picture ? 1 : 0
        z: root.front === picture ? 1 : 0
        onStatusChanged: {
            if (status === Image.Ready && source.toString() === root.applet.current.toString()) {
                root.front = picture;
            }
        }
        Behavior on opacity {
            NumberAnimation { duration: Kirigami.Units.veryLongDuration }
        }
    }

    Kirigami.ShadowedRectangle {
        anchors.fill: parent
        radius: root.corner
        color: Kirigami.Theme.backgroundColor
        opacity: 0.75
        visible: !root.popup && (root.front.status !== Image.Ready || root.applet.config.fit)
    }

    Item {
        id: pictures
        anchors.fill: parent
        visible: false

        Picture { id: first }
        Picture { id: second }
    }

    Kirigami.ShadowedTexture {
        anchors.fill: parent
        visible: root.applet.pictures.length > 0
        color: "transparent"
        radius: root.corner
        border.width: 1
        border.color: Qt.alpha(Kirigami.Theme.textColor, 0.13)
        source: ShaderEffectSource {
            sourceItem: pictures
        }
    }

    PlasmaExtras.PlaceholderMessage {
        anchors.centerIn: parent
        width: parent.width - Kirigami.Units.gridUnit
        visible: root.applet.pictures.length === 0
        iconName: root.height > Kirigami.Units.gridUnit * 14 ? "folder-pictures-symbolic" : ""
        text: i18nc("@info:placeholder", "No picture")
        explanation: root.height > Kirigami.Units.gridUnit * 14 ? i18nc("@info:placeholder", "Drop pictures or a folder here") : ""
        helpfulAction: Kirigami.Action {
            icon.name: "configure-symbolic"
            text: i18nc("@action:button", "Choose…")
            onTriggered: Plasmoid.internalAction("configure").trigger()
        }
    }

    component StepButton: PC3.ToolButton {
        id: step
        anchors.verticalCenter: parent.verticalCenter
        z: 2
        visible: root.several && opacity > 0
        opacity: root.containsMouse || hovered || activeFocus ? 1 : 0
        display: PC3.AbstractButton.IconOnly
        implicitWidth: implicitHeight

        PC3.ToolTip.text: text
        PC3.ToolTip.visible: hovered
        PC3.ToolTip.delay: Kirigami.Units.toolTipDelay

        background: Rectangle {
            radius: height / 2
            color: Qt.alpha(Kirigami.Theme.backgroundColor, step.hovered ? 0.95 : 0.8)
            border.width: step.visualFocus ? 2 : 1
            border.color: step.visualFocus ? Kirigami.Theme.highlightColor : Qt.alpha(Kirigami.Theme.textColor, 0.13)
        }

        Behavior on opacity {
            NumberAnimation { duration: Kirigami.Units.shortDuration }
        }
    }

    StepButton {
        anchors.left: parent.left
        anchors.leftMargin: Kirigami.Units.largeSpacing
        visible: root.several && opacity > 0 && !root.applet.config.shuffle
        icon.name: mirrored ? "go-next-symbolic" : "go-previous-symbolic"
        text: i18nc("@action:button", "Previous Picture")
        onClicked: root.applet.go(-1)
    }
    StepButton {
        anchors.right: parent.right
        anchors.rightMargin: Kirigami.Units.largeSpacing
        icon.name: mirrored ? "go-previous-symbolic" : "go-next-symbolic"
        text: i18nc("@action:button", "Next Picture")
        onClicked: root.applet.go(1)
    }

    DropArea {
        anchors.fill: parent
        keys: ["text/uri-list"]
        onDropped: drop => {
            root.applet.add(drop.urls);
            drop.accept(Qt.CopyAction);
        }
    }
}
