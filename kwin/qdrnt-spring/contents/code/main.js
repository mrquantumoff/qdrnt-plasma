/*
    Windows and popups spring open. Forked from KWin's Scale effect.

    SPDX-FileCopyrightText: 2018, 2021 Vlad Zahorodnii <vlad.zahorodnii@kde.org>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

"use strict";

const blacklist = {
    // The logout screen has to be animated only by the logout effect.
    "ksmserver ksmserver": [],
    "ksmserver-logout-greeter ksmserver-logout-greeter": [],

    // The lock screen isn't a window that opens.
    "kscreenlocker_greet kscreenlocker_greet": [],

    // KDE Plasma splash screen has to be animated only by the login effect.
    "ksplashqml ksplashqml": [],

    "spectacle org.kde.spectacle": ["region-editor"],
};

// OutBack passes the end by a tenth of the distance: 1 % of the window here.
const kinds = {
    window: { from: 0.90, to: 0.94, open: 320, close: 160 },
    // KWin's Fading Popups effect does the fade of these.
    popup: { from: 0.94, open: 260 },
};

class SpringEffect {
    constructor() {
        effect.configChanged.connect(this.loadConfig.bind(this));
        effect.animationEnded.connect(this.slotAnimationEnded.bind(this));
        effects.windowAdded.connect(this.slotWindowAdded.bind(this));
        effects.windowClosed.connect(this.slotWindowClosed.bind(this));
        effects.windowDataChanged.connect(this.slotWindowDataChanged.bind(this));

        this.loadConfig();
    }

    loadConfig() {
        this.times = {
            windowOpen: animationTime(kinds.window.open),
            windowClose: animationTime(kinds.window.close),
            popupOpen: animationTime(kinds.popup.open),
        };
    }

    static kindOf(window) {
        const tags = blacklist[window.windowClass];
        if (tags && (tags.length === 0 || tags.includes(window.tag))) {
            return null;
        }
        if (window.lockScreen || window.outline) {
            return null;
        }
        // Most of plasmashell's windows are panels and applets, which slide.
        // The ones with a decoration are dialogs.
        if (window.windowClass == "plasmashell plasmashell"
                || window.windowClass == "plasmashell org.kde.plasmashell") {
            return window.hasDecoration ? "window" : null;
        }
        if (window.hasDecoration) {
            return "window";
        }
        if (window.popupWindow) {
            return "popup";
        }
        if (!window.managed) {
            return null;
        }
        return window.normalWindow || window.dialog ? "window" : null;
    }

    setForcedRoles(window, value) {
        window.setData(Effect.WindowForceBackgroundContrastRole, value);
        window.setData(Effect.WindowForceBlurRole, value);
    }

    slotAnimationEnded(window) {
        this.setForcedRoles(window, null);
    }

    slotWindowAdded(window) {
        if (effects.hasActiveFullScreenEffect || !window.visible) {
            return;
        }
        const kind = SpringEffect.kindOf(window);
        if (kind === "popup") {
            this.setForcedRoles(window, true);
            window.qdrntOpen = animate({
                window: window,
                curve: QEasingCurve.OutBack,
                duration: this.times.popupOpen,
                type: Effect.Scale,
                from: kinds.popup.from
            });
        } else if (kind === "window" && effect.grab(window, Effect.WindowAddedGrabRole)) {
            this.setForcedRoles(window, true);
            window.qdrntOpen = animate({
                window: window,
                duration: this.times.windowOpen,
                animations: [
                    {
                        type: Effect.Scale,
                        curve: QEasingCurve.OutBack,
                        from: kinds.window.from
                    },
                    {
                        // Mostly done halfway, but it has to last as long as the
                        // scale: the first animation to end takes the forced blur
                        // away, and KWin doesn't blur a window that's still scaled.
                        type: Effect.Opacity,
                        curve: QEasingCurve.OutExpo,
                        from: 0
                    }
                ]
            });
        }
    }

    slotWindowClosed(window) {
        if (effects.hasActiveFullScreenEffect || !window.visible || window.skipsCloseAnimation) {
            return;
        }
        if (SpringEffect.kindOf(window) !== "window" || !effect.grab(window, Effect.WindowClosedGrabRole)) {
            return;
        }
        this.cancelOpen(window);
        this.setForcedRoles(window, true);
        window.qdrntClose = animate({
            window: window,
            curve: QEasingCurve.InCubic,
            duration: this.times.windowClose,
            animations: [
                {
                    type: Effect.Scale,
                    to: kinds.window.to
                },
                {
                    type: Effect.Opacity,
                    to: 0
                }
            ]
        });
    }

    cancelOpen(window) {
        if (window.qdrntOpen) {
            cancel(window.qdrntOpen);
            delete window.qdrntOpen;
        }
    }

    // Another effect took the window over.
    slotWindowDataChanged(window, role) {
        if (!effect.isGrabbed(window, role)) {
            return;
        }
        if (role == Effect.WindowAddedGrabRole && SpringEffect.kindOf(window) === "window") {
            this.cancelOpen(window);
            this.setForcedRoles(window, null);
        } else if (role == Effect.WindowClosedGrabRole && window.qdrntClose) {
            cancel(window.qdrntClose);
            delete window.qdrntClose;
            this.setForcedRoles(window, null);
        }
    }
}

new SpringEffect();
