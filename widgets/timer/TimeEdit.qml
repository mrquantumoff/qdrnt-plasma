/*
    SPDX-License-Identifier: GPL-2.0-or-later
*/
pragma ComponentBehavior: Bound

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.plasma.components as PC3

// Hours, minutes and seconds. Each is set with the wheel, the arrow keys or by typing
Item {
    id: root

    property int value
    property bool editable
    property bool quiet
    signal edited(int value)
    signal accepted

    readonly property int size: Math.max(12, Math.min(height * 0.8, width / 5.2))

    implicitWidth: Kirigami.Units.gridUnit * 10
    implicitHeight: Kirigami.Units.gridUnit * 3

    Row {
        anchors.centerIn: parent

        Repeater {
            model: [3600, 60, 1]

            Row {
                id: part

                required property int modelData
                required property int index
                readonly property int number: Math.floor(root.value / modelData) % (index === 0 ? 100 : 60)

                PC3.Label {
                    visible: part.index > 0
                    text: ":"
                    font: digits.font
                    opacity: 0.45
                }

                PC3.Label {
                    id: digits

                    function change(steps: int): void {
                        root.edited(Math.max(0, root.value + steps * part.modelData));
                    }

                    text: String(part.number).padStart(2, "0")
                    textFormat: Text.PlainText
                    font.pixelSize: root.size
                    font.weight: Font.DemiBold
                    font.features: ({"tnum": 1})
                    // hours that aren't there yet are quiet
                    opacity: root.quiet || (part.index === 0 && part.number === 0) ? 0.45 : 1
                    activeFocusOnTab: root.editable

                    Accessible.role: Accessible.SpinBox
                    Accessible.name: [i18nc("@label", "Hours"), i18nc("@label", "Minutes"), i18nc("@label", "Seconds")][part.index]
                    Accessible.description: text

                    Keys.enabled: root.editable
                    Keys.onUpPressed: change(1)
                    Keys.onDownPressed: change(-1)
                    Keys.onReturnPressed: root.accepted()
                    Keys.onEnterPressed: root.accepted()
                    Keys.onPressed: event => {
                        if (event.key >= Qt.Key_0 && event.key <= Qt.Key_9 && !(event.modifiers & Qt.ControlModifier)) {
                            let number = (part.number * 10 + event.key - Qt.Key_0) % 100;
                            if (number > (part.index === 0 ? 23 : 59)) {
                                number = event.key - Qt.Key_0;
                            }
                            change(number - part.number);
                            event.accepted = true;
                        }
                    }

                    WheelHandler {
                        property int pending: 0

                        enabled: root.editable
                        acceptedDevices: PointerDevice.Mouse | PointerDevice.TouchPad
                        onWheel: event => {
                            pending += event.angleDelta.y * (event.inverted ? -1 : 1);
                            const steps = Math.trunc(pending / 120);
                            pending -= steps * 120;
                            if (steps !== 0) {
                                digits.change(steps);
                            }
                        }
                    }
                    TapHandler {
                        enabled: root.editable
                        onTapped: digits.forceActiveFocus(Qt.MouseFocusReason)
                    }
                    HoverHandler {
                        id: hover
                        enabled: root.editable
                        cursorShape: Qt.IBeamCursor
                    }

                    Rectangle {
                        z: -1
                        anchors.fill: parent
                        anchors.leftMargin: -2
                        anchors.rightMargin: -2
                        radius: 10
                        color: digits.activeFocus ? Kirigami.Theme.highlightColor : Kirigami.Theme.textColor
                        opacity: digits.activeFocus ? 0.35 : hover.hovered ? 0.07 : 0
                    }
                }
            }
        }
    }
}
