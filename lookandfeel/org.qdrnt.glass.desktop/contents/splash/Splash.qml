/*
    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick
import org.kde.kirigami as Kirigami

Rectangle {
    id: root

    // Set by ksplashqml: 1 at the start, 6 when the desktop is up and the
    // splash is about to close.
    property int stage

    readonly property int readyStage: 5
    readonly property bool animated: Kirigami.Units.longDuration > 1

    // a critically damped spring to 99.9 % of its way, and how much longer that takes than the
    // 99 % its time is given for
    readonly property var spring: [0.0549, 0, 0.1214, 0.3763, 0.2333, 0.6347, 0.3864, 0.9884, 0.5587, 0.9963, 1, 1]
    readonly property real span: 1.39
    // one ms at an animation speed factor of 1
    readonly property real ms: Kirigami.Units.longDuration / 200

    // qdrnt-adapt's colour scheme, so the splash has the wallpaper's hue.
    color: Kirigami.Theme.backgroundColor

    onStageChanged: {
        if (stage >= readyStage) {
            intro.stop();
            outro.start();
        } else if (stage >= 2 && content.opacity === 0) {
            intro.start();
        }
    }

    Item {
        id: content
        anchors.fill: parent
        opacity: 0

        Item {
            id: logo
            anchors.centerIn: parent
            width: Kirigami.Units.gridUnit * 8
            height: width

            Image {
                anchors.fill: parent
                source: "images/disc.png"
                mipmap: true
            }
            Image {
                id: swoosh
                anchors.fill: parent
                source: "images/swoosh.png"
                mipmap: true
            }
        }

        Rectangle {
            id: track
            anchors.top: logo.bottom
            anchors.topMargin: Kirigami.Units.gridUnit * 4
            anchors.horizontalCenter: parent.horizontalCenter
            width: Kirigami.Units.gridUnit * 10
            height: Math.round(Kirigami.Units.gridUnit / 3)
            radius: height / 2
            color: Qt.alpha(Kirigami.Theme.textColor, 0.13)

            // The brand gradient: emerald, amber, orange
            Rectangle {
                height: parent.height
                width: Math.max(height, parent.width * Math.min(root.stage / root.readyStage, 1))
                radius: height / 2
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0; color: "#10b981" }
                    GradientStop { position: 0.6; color: "#fbbf24" }
                    GradientStop { position: 1; color: "#ea580c" }
                }

                Behavior on width {
                    enabled: root.animated
                    NumberAnimation {
                        duration: 240 * root.span * root.ms
                        easing.type: Easing.Bezier
                        easing.bezierCurve: root.spring
                    }
                }

                // A moving highlight, so a long stage doesn't look stuck. It
                // stays off the round ends, because clipping is rectangular.
                Item {
                    anchors.fill: parent
                    anchors.leftMargin: parent.radius
                    anchors.rightMargin: parent.radius
                    clip: true
                    visible: root.animated

                    Rectangle {
                        id: sheen
                        x: -width
                        width: track.width / 3
                        height: parent.height
                        gradient: Gradient {
                            orientation: Gradient.Horizontal
                            GradientStop { position: 0; color: "#00ffffff" }
                            GradientStop { position: 0.5; color: "#80ffffff" }
                            GradientStop { position: 1; color: "#00ffffff" }
                        }
                        XAnimator on x {
                            from: -sheen.width
                            to: track.width
                            duration: 1600
                            loops: Animation.Infinite
                            running: root.animated
                        }
                    }
                }
            }
        }
    }

    // Animators run on the render thread, so they stay smooth while login
    // keeps the main thread busy.
    ParallelAnimation {
        id: intro
        OpacityAnimator {
            target: content
            from: 0
            to: 1
            duration: 120 * root.ms
        }
        ScaleAnimator {
            target: logo
            from: 0.8
            to: 1
            duration: 350 * root.span * root.ms
            easing.type: Easing.Bezier
            easing.bezierCurve: root.spring
        }
        RotationAnimator {
            target: swoosh
            from: -150
            to: 0
            direction: RotationAnimator.Numerical
            duration: 350 * root.span * root.ms
            easing.type: Easing.Bezier
            easing.bezierCurve: root.spring
        }
    }

    OpacityAnimator {
        id: outro
        target: content
        from: 1
        to: 0
        duration: 80 * root.ms
    }
}
