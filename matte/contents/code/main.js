/*
 * Reduce transparency: while it is in force, every window that lets something through is drawn
 * solid, and the effects that only serve transparency are unloaded.
 *
 * It is a script because KWin loads compiled effects only if they are built for exactly its
 * version. After an update there may be no blur, and none of our own effects either.
 *
 * A scripted effect can put a shader only on a picture of a window that is taken once, so the
 * picture is taken again whenever the window has drawn something. At most once for each frame:
 * every picture is a new buffer.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
"use strict";

// kwin-settings/effectssettings.kcfg has the same
const Mode = {Off: 0, Automatic: 1, Always: 2};

const Blurs = ["blur", "better_blur_dx"];
const Veil = "qdrnt_veil";
const Corners = "kwin4_effect_shapecorners";
// they move the windows off the screen themselves
const DesktopShowers = ["windowaperture", "qdrnt_peek", "eyeonscreen"];

const CornerRadius = 22; // of the decoration

// Proton, gamescope, Minecraft (not its launcher), and what Unreal, Source and Unity call their programs
const Game = /steam_app_|gamescope|minecraft(?!.?launcher)|-linux-shipping|_linux(64)?( |$)|\.x86_64( |$)/i;
// Wine also runs programs that aren't games
const Wine = /\.exe( |$)/i;
// Any other program in fullscreen is left alone, as it may be a video or a game that isn't known here
const Glass = /org\.kde\.(konsole|yakuake|dolphin|kate|kwrite)|dev\.zed\.zed|ghostty|kitty|alacritty|foot|wezterm/i;

const GameGrace = 5000; // a game that comes back from another window or restarts
const StartGrace = 3000; // KWin is still loading effects
const BlurGrace = 200; // apps have heard that there is a blur again

// Windows outlive a reload of this script, so they also know what it has unloaded.
const UnloadedRole = 0x716d;

const shader = effect.addFragmentShader(Effect.MapTexture | Effect.Modulate | Effect.AdjustSaturation, "box.frag");

const started = Date.now();
let mode = effect.readConfig("Mode", Mode.Automatic);
let toggled; // what the shortcut asks for, until the mode wants the same
let solid = false;
let released = 0; // when it was last in force
let lastGame = -Infinity;
let unloaded = [];
let locked = false;
let active = effects.activeWindow;
let timer = null; // the window that carries it
let capturing = false;
let updating = false;

const boxes = new Map(); // window -> its box

// ---- the box

function capture(box) {
    const w = box.window;
    const frame = w.geometry, all = w.expandedGeometry, scale = w.screen.devicePixelRatio;
    const uniforms = {radius: w.hasDecoration ? CornerRadius * scale : 0};
    if (w.hasDecoration) {
        uniforms.left = (frame.x - all.x) * scale;
        uniforms.top = (frame.y - all.y) * scale;
        uniforms.right = uniforms.left + frame.width * scale;
        uniforms.bottom = uniforms.top + frame.height * scale;
    }
    box.size = [frame.width, frame.height].join();

    capturing = true;
    clear(box);
    // frozen at its end: an animation that still runs would ask for more frames
    box.animations = set({
        window: w, duration: 1, frozenTime: 1, keepAlive: false, fragmentShader: shader,
        animations: Object.keys(uniforms).map(name => ({type: Effect.ShaderUniform, uniform: name, from: uniforms[name], to: uniforms[name]}))
    });
    capturing = false;

    // ends with the next frame
    box.waiting = animate({window: w, type: Effect.Saturation, duration: 1, frozenTime: 1, to: 1, keepAlive: false});
}

function clear(box) {
    if (box.animations) {
        const animations = box.animations;
        box.animations = null;
        cancel(animations);
    }
    if (box.waiting) {
        const animation = box.waiting;
        box.waiting = null;
        cancel(animation);
    }
}

// The window has changed. Never at once: windowDamaged also comes while KWin takes an animation off
// its list, when that hides the window, and the list must not change then.
function renew(box) {
    if (box.animations && !box.stale) {
        box.stale = true;
        later(() => retake(box));
    }
}

function retake(box) {
    if (box.stale && !box.waiting) {
        box.stale = false;
        if (box.animations && !box.window.deleted) {
            capture(box);
        }
    }
}

// KWin draws a window for as long as it has an animation, so one that is hidden must not have a box.
// The effects that show it nevertheless, on its way out or on another desktop, ask for blur behind it.
// So does the slide between desktops for every window, minimised ones too: those get no new box.
function shown(box) {
    const w = box.window;
    if (w.hiddenByShowDesktop && !DesktopShowers.some(name => effects.isEffectLoaded(name))) {
        return false;
    }
    const elsewhere = !w.minimized && !(w.onCurrentDesktop && w.onCurrentActivity);
    return w.visible || w.data(Effect.WindowForceBlurRole) && (box.animations || elsewhere);
}

function refresh() {
    const gameAbove = []; // the screens on which a game covers everything further down
    for (const w of Array.from(effects.stackingOrder).reverse()) {
        const box = boxes.get(w);
        if (!box || w.deleted) {
            continue; // a window that closes keeps what it has
        }
        const wanted = (solid || box.redrawn && box.animations) && shown(box) && (!w.fullScreen || Glass.test(w.windowClass)) && !isGame(w) && !gameAbove.includes(w.screen);
        if (!wanted) {
            clear(box);
        } else if (!box.animations) {
            capture(box);
        }
        if (w.fullScreen && w.visible && isGame(w)) {
            gameAbove.push(w.screen);
        }
    }
}

// The corners effect draws its outline into the window, and fades to another one with the focus.
function captureOutline(w) {
    const box = boxes.get(w);
    if (box && box.animations && effects.isEffectLoaded(Corners)) {
        renew(box);
        box.outline = Date.now() + 300;
        endIn(300);
    }
}

// ---- when it is in force

function isGame(w) {
    return Game.test(w.windowClass) || w.fullScreen && Wine.test(w.windowClass);
}

// What is left of a grace time, also when the clock was set back meanwhile
function left(since, grace) {
    const rest = since + grace - Date.now();
    return rest > 0 && rest <= grace ? rest : 0;
}

function blurred() {
    return unloaded.some(name => Blurs.includes(name)) || effects.activeEffects.some(name => Blurs.includes(name));
}

function due() {
    if (mode !== Mode.Automatic) {
        return mode === Mode.Always;
    }
    if (effects.stackingOrder.some(w => isGame(w) && !w.minimized && !w.deleted)) {
        lastGame = Date.now();
        return true;
    }
    const game = left(lastGame, GameGrace), start = left(started, StartGrace);
    if (game) {
        updateIn(game);
        return true;
    }
    if (start) {
        updateIn(start);
        return solid;
    }
    return locked ? solid : !blurred(); // no blur is active on the lock screen
}

function update() {
    const wanted = due(), last = solid;
    if (toggled === wanted) {
        toggled = undefined;
    }
    solid = toggled ?? wanted;
    if (last && !solid) {
        released = Date.now();
    }

    if (solid) {
        // a blur that is loaded but doesn't work stays, to be noticed when it does
        const names = effects.activeEffects.filter(name => Blurs.includes(name));
        if (effects.isEffectLoaded(Veil)) {
            names.push(Veil);
        }
        if (names.length) {
            names.forEach(name => effects.unloadEffect(name));
            // of two blurs, the later one is what was chosen meanwhile
            const blurs = names.some(name => Blurs.includes(name)) ? Blurs : [];
            remember(unloaded.filter(name => !names.includes(name) && !blurs.includes(name)).concat(names));
        }
    } else if (unloaded.length) {
        const names = unloaded;
        remember([]);
        // the settings page tells if the veil was switched off meanwhile
        names.filter(name => name !== Veil || effect.readConfig("Veil", true)).forEach(name => effects.loadEffect(name));
    }
    refresh();
}

function remember(names) {
    unloaded = names;
    effects.stackingOrder.forEach(note);
}

function note(w) {
    w.setData(UnloadedRole, unloaded.join() || undefined);
}

// Not at once: KWin may be going through its effects, or its animations, when it calls.
function later(action) {
    Promise.resolve().then(action).catch(error => console.error(error, error.stack));
}

function updateSoon() {
    if (!updating) {
        updating = true;
        later(() => {
            updating = false;
            update();
        });
    }
}

// Scripts have no timers here, only animations: animationEnded comes for the returned window after
// ms. It is one that is visible anyway, as KWin draws it that long. KWin looks after them a bit too
// early, so the second one makes it look again.
function endIn(ms) {
    const order = effects.stackingOrder;
    const carrier = order.find(w => w.desktopWindow && w.visible) ?? order.find(w => w.visible);
    for (const delay of carrier ? [ms, ms * 1.1 + 50] : []) {
        animate({window: carrier, type: Effect.Saturation, duration: 1, frozenTime: 1, delay: delay, to: 1, keepAlive: false});
    }
    return carrier;
}

function updateIn(ms) {
    timer = timer ?? endIn(ms);
}

// ---- what KWin tells

function added(w) {
    note(w);
    w.minimizedChanged.connect(updateSoon);
    w.windowFullScreenChanged.connect(updateSoon);
    w.windowHiddenChanged.connect(updateSoon);
    w.windowDesktopsChanged.connect(updateSoon);
    if (w.desktopWindow || w.lockScreen || w.outline || w.dndIcon) {
        return;
    }
    const box = {window: w, animations: null, waiting: null, stale: false, redrawn: false, outline: 0, size: ""};
    boxes.set(w, box);
    // A window that has drawn something while there was no blur asks for it anew the next time it
    // does. Until then its box stays.
    w.windowDamaged.connect(() => {
        if (solid) {
            box.redrawn = true;
        } else if (box.redrawn && Date.now() > released + BlurGrace) {
            box.redrawn = false;
            updateSoon();
        }
        renew(box);
    });
    w.windowDecorationChanged.connect(() => renew(box));
    w.windowExpandedGeometryChanged.connect(() => {
        if (box.size !== [w.width, w.height].join()) {
            renew(box);
        }
    });
}

effect.animationEnded.connect(w => {
    for (const other of boxes.values()) {
        if (other.outline && Date.now() >= other.outline) {
            other.outline = 0;
            renew(other);
        }
    }
    const box = boxes.get(w);
    if (box && box.waiting) {
        box.waiting = null;
        later(() => retake(box));
    }
    if (w === timer) {
        timer = null;
        updateSoon();
    }
});

effects.windowAdded.connect(w => {
    added(w);
    updateSoon();
});
effects.windowDeleted.connect(w => {
    if (boxes.has(w)) {
        boxes.get(w).animations = null;
        boxes.delete(w);
    }
    if (w === timer) {
        timer = null;
    }
    if (w === active) {
        active = null;
    }
    updateSoon();
});
effects.windowActivated.connect(w => {
    const last = active;
    active = w;
    for (const changed of [last, w]) {
        if (changed) {
            captureOutline(changed);
        }
    }
    updateSoon();
});
effects.windowDataChanged.connect((w, role) => {
    if (role === Effect.WindowForceBlurRole && !capturing && (solid || boxes.get(w)?.animations)) {
        updateSoon();
    }
});
effects.stackingOrderChanged.connect(updateSoon);
effects.desktopChanged.connect(updateSoon);
effects.showingDesktopChanged.connect(updateSoon);
effects.currentActivityChanged.connect(updateSoon);
effects.screenLockingChanged.connect(now => {
    locked = now;
    updateSoon();
});
effect.configChanged.connect(() => {
    const last = mode;
    mode = effect.readConfig("Mode", Mode.Automatic);
    if (mode !== last) {
        toggled = undefined;
    }
    updateSoon();
});

registerShortcut("qdrnt_matte_toggle", "Reduce Transparency", "", () => {
    toggled = !solid;
    updateSoon();
});

for (const w of effects.stackingOrder) {
    locked = locked || w.lockScreen;
    unloaded = unloaded.length ? unloaded : (w.data(UnloadedRole) ?? "").split(",").filter(name => name);
}
solid = unloaded.length > 0;
effects.stackingOrder.forEach(added);
update();
