/*
    SPDX-FileCopyrightText: 2016 Michael Abrahams <miabraha@gmail.com>

    SPDX-License-Identifier: GPL-3.0-or-later
*/

import QtQuick

import org.kde.kirigami as Kirigami
import org.kde.notification
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid

import plasma.applet.org.qdrnt.timer as Private

// Both keep the moment they end or began instead of counting, so they are right after sleep and a new login too
PlasmoidItem {
    id: root

    readonly property var config: Plasmoid.configuration
    readonly property bool stopwatchMode: config.stopwatchMode

    property double now: Date.now()

    readonly property bool timerRunning: config.endsAt > 0
    readonly property bool timerPaused: !timerRunning && config.left >= 0
    readonly property double remaining: timerRunning ? Math.max(0, config.endsAt - now) : timerPaused ? config.left : config.duration * 1000

    readonly property bool stopwatchRunning: config.startedAt > 0
    readonly property double elapsed: config.elapsed + (stopwatchRunning ? Math.max(0, now - config.startedAt) : 0)

    readonly property bool active: stopwatchMode ? stopwatchRunning : timerRunning
    readonly property int seconds: stopwatchMode ? Math.floor(elapsed / 1000) : Math.ceil(remaining / 1000)
    readonly property string title: config.title || i18nc("@title", "Timer")

    function text(seconds: int): string {
        const two = n => String(n).padStart(2, "0");
        const minutes = Math.floor(seconds / 60);
        return (minutes >= 60 ? [Math.floor(minutes / 60), two(minutes % 60)] : [two(minutes)]).concat(two(seconds % 60)).join(":");
    }

    function toggle(): void {
        now = Date.now();
        if (stopwatchMode) {
            if (stopwatchRunning) {
                config.elapsed = elapsed;
                config.startedAt = 0;
            } else {
                config.startedAt = now;
            }
        } else if (timerRunning) {
            config.left = remaining;
            config.endsAt = 0;
        } else if (remaining > 0) {
            config.endsAt = now + remaining;
            config.left = -1;
        }
        tick();
    }

    function reset(): void {
        if (stopwatchMode) {
            config.startedAt = 0;
            config.elapsed = 0;
        } else {
            config.endsAt = 0;
            config.left = -1;
        }
        tick();
    }

    function setDuration(seconds: int): void {
        config.duration = Math.max(0, Math.min(seconds, 24 * 3600 - 1));
        config.endsAt = 0;
        config.left = -1;
    }

    // one minute more
    function extend(): void {
        if (timerRunning) {
            config.endsAt += 60000;
        } else if (timerPaused) {
            config.left += 60000;
        } else {
            setDuration(config.duration + 60);
        }
        tick();
    }

    // the stopwatch may be the one that is shown, and it goes on
    function finish(): void {
        config.endsAt = 0;
        config.left = -1;
        if (config.showNotification) {
            notification.sendEvent();
        }
        if (config.runCommand) {
            Private.Command.run(config.command);
        }
        tick();
    }

    // wakes up when the next second begins
    function tick(): void {
        now = Date.now();
        if (timerRunning && remaining <= 0) {
            finish();
            return;
        }
        const waits = [];
        if (timerRunning) {
            waits.push(remaining % 1000 || 1000);
        }
        if (stopwatchRunning) {
            waits.push(1000 - elapsed % 1000);
        }
        if (waits.length > 0) {
            ticker.interval = Math.min(...waits) + 5;
            ticker.restart();
        } else {
            ticker.stop();
        }
    }

    Timer {
        id: ticker
        onTriggered: root.tick()
    }

    Notification {
        id: notification
        componentName: "qdrnt_timer"
        eventId: "timerFinished"
        title: root.title
        text: root.config.notificationText || i18nc("@info", "The time is up")
    }

    switchWidth: Kirigami.Units.gridUnit * 10
    switchHeight: Kirigami.Units.gridUnit * 8

    Plasmoid.icon: "chronometer-symbolic"
    Plasmoid.status: timerRunning || stopwatchRunning ? PlasmaCore.Types.ActiveStatus : PlasmaCore.Types.PassiveStatus
    toolTipMainText: stopwatchMode ? i18nc("@title", "Stopwatch") : title
    toolTipSubText: text(seconds)

    Plasmoid.contextualActions: [
        PlasmaCore.Action {
            text: root.active ? i18nc("@action:inmenu", "Pause") : i18nc("@action:inmenu", "Start")
            icon.name: root.active ? "media-playback-pause" : "media-playback-start"
            onTriggered: root.toggle()
        },
        PlasmaCore.Action {
            text: i18nc("@action:inmenu", "Reset")
            icon.name: "view-refresh"
            onTriggered: root.reset()
        },
        PlasmaCore.Action {
            text: i18nc("@action:inmenu", "Stopwatch")
            checkable: true
            checked: root.stopwatchMode
            onTriggered: root.config.stopwatchMode = !root.stopwatchMode
        }
    ]

    compactRepresentation: CompactRepresentation {
        applet: root
    }
    fullRepresentation: FullRepresentation {
        applet: root
    }

    Component.onCompleted: tick()
}
