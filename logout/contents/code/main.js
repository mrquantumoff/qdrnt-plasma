/*
 * The windows fade to black while the session ends, instead of vanishing one by one. KWin's own
 * sessionquit keeps the last picture of the desktop until the screen goes off. From Tokamak's.
 *
 * SPDX-FileCopyrightText: 2019 David Edmundson <davidedmundson@kde.org>
 * SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
"use strict";

function fadeOut(window) {
    // an animation would show windows that are minimized or on other desktops
    if (window.modal || !window.visible) {
        return;
    }
    if (window.quitFade) {
        if (redirect(window.quitFade, Effect.Forward)) {
            return;
        }
        cancel(window.quitFade);
    }
    window.quitFade = set({
        window: window,
        curve: QEasingCurve.InOutSine,
        duration: animationTime(600),
        keepAlive: false,
        type: Effect.Brightness,
        from: 1.0,
        to: 0.0
    });
}

function fadeIn(window) {
    if (!window.quitFade) {
        return;
    }
    if (!redirect(window.quitFade, Effect.Backward)) {
        cancel(window.quitFade);
    }
    delete window.quitFade;
}

// What opens from then on stays visible: a program may ask whether to save something.
effects.sessionStateChanged.connect(() => {
    effects.stackingOrder.forEach(effects.sessionState === Globals.Quitting ? fadeOut : fadeIn);
    effects.addRepaintFull(); // an animation that is turned back after its end doesn't ask for a frame
});
