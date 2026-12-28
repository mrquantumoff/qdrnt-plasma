"""The qdrnt Glass theme for Quadrant, from the palette's tokens.

From 27.1.1-preview.2 on, Quadrant's window can carry the frost. Everything on it is
matte, because panels, dialogs and menus share their colours. Its warnings, provider pills and
the colours of its pages keep their meaning; what this leaves out comes from Quadrant's
own theme. It refuses a file with a key or a colour it doesn't know, so name none that it
may drop, and set the frost only for a Quadrant that has OPACITY_KEY, and the shapes and
the colours of `_look` only for one that has LOOK_KEY.
"""
import colorsys
import json
import mmap
import pathlib
import shutil

import qdrnt_palette as P

from .common import DATA, HOME, NAME, write

OPACITY_KEY = "backgroundOpacity"
# Not in the file: it came to Quadrant with everything in `_look`, and as part of an error
# message it is sure to be in the program as it is spelled.
LOOK_KEY = "backgroundGradient"
WHITE = (1.0, 1.0, 1.0, 1.0)
READABLE = 4.6  # WCAG asks 4.5 of text; the rest is for rounding to hex


def _hex(c: P.Color) -> str:
    return "#" + "".join(f"{round(v * 255):02x}" for v in (c if c[3] < 1 else c[:3]))


def _fill(accent: P.Color, label: P.Color) -> tuple[P.Color, P.Color]:
    """The accent and its hover. Quadrant has one label colour for the accent, emerald and
    red, which is light, so a bright accent gets darker until that can be read on it."""
    hue, light, sat = colorsys.rgb_to_hls(*accent[:3])
    while P.contrast(P.hsla(hue, sat, light), label) < READABLE:
        light -= 0.01
    return P.hsla(hue, sat, light), P.hsla(hue, sat, light * 0.84)


def _label(color: P.Color, *fills: P.Color) -> P.Color:
    """`color`, made lighter, or darker on light fills, until it can be read on each of `fills`."""
    hue, light, sat = colorsys.rgb_to_hls(*color[:3])
    step = -0.01 if P.luminance(fills[0][:3]) > 0.4 else 0.01
    while 0 < light < 1 and min(P.contrast(P.hsla(hue, sat, light), fill) for fill in fills) < READABLE:
        light = min(max(light + step, 0), 1)
    return P.hsla(hue, sat, light)


def _look(t: dict[str, P.Color], page: P.Color) -> dict[str, P.Color]:
    """What a Quadrant with LOOK_KEY can tell apart: cards that rise from their panel, a
    rail without boxes, and one bright button to a card, with the others in soft tints."""
    text = t["text"]
    primary, _ = _fill(t["accent"], text)
    white = (1.0, 1.0, 1.0)

    def on_page(a: float) -> P.Color:
        return P.over((*white, a), page)

    def tint(color: P.Color, a: float) -> P.Color:
        return P.over((*color[:3], a), card)

    panel, card, card_hover, control = on_page(0.045), on_page(0.085), on_page(0.115), on_page(0.16)
    backs = (panel, card, card_hover)
    action, action_hover, done = tint(primary, 0.45), tint(primary, 0.62), tint(t["positive"], 0.16)
    positive, positive_hover = _fill(t["positive"], text)
    return {
        "surface": panel,
        "card": card,
        "cardBorder": (*white, 0.08),
        "cardHover": card_hover,
        "chrome": (0.0, 0.0, 0.0, 0.14),
        "divider": (*white, 0.08),
        "titleFill": (*white, 0.09),
        "control": control,
        "controlHover": on_page(0.24),
        "neutral": control,
        "neutralHover": on_page(0.24),
        "disabled": on_page(0.09),
        "railButton": (*white, 0.0),
        "railButtonActive": (*primary[:3], 0.45),
        "railModpacks": positive,
        "railCurrentModpack": _fill(t["blue"], text)[0],
        "railSearch": _fill(t["cyan"], text)[0],
        "railInstalledContent": _fill(t["violet"], text)[0],
        "railAccount": _fill(t["neutral"], text)[0],
        "railSettings": on_page(0.2),
        "textMuted": _label(t["muted"], *backs),
        "textSubtle": _label(P.over((*text[:3], 0.55), page), *backs),
        "onPrimary": text,
        "action": action,
        "actionHover": action_hover,
        "onAction": _label(t["focus"], action, action_hover),
        "positive": positive,
        "positiveHover": positive_hover,
        "onPositive": text,
        "positiveDone": done,
        "onPositiveDone": _label(t["positive"], done),
        "onDanger": text,
        "caution": _fill(t["neutral"], text)[0],
        "onSearch": text,
    }


def _light(t: dict[str, P.Color], page: P.Color, looks: bool) -> dict[str, P.Color]:
    """What the wallpaper decides in light. The rest, such as the pills, the warnings and the
    reds, is Quadrant's own light theme, which this one builds on."""
    text = t["text"]
    primary, primary_hover = _fill(t["accent"], WHITE)

    def on_page(a: float) -> P.Color:
        return P.over((*WHITE[:3], a), page)

    panel, card, card_hover = on_page(0.45), on_page(0.85), on_page(0.7)
    backs = (panel, card, card_hover, page)
    control, control_hover = (P.over(P.ink(t, a), card) for a in (0.10, 0.18))
    colors = {
        "page": page,
        "surface": panel,
        "control": control,
        "controlHover": control_hover,
        "cardHover": card_hover,
        "text": text,
        "textBright": text,
        "textBadge": _label(P.over((*text[:3], 0.9), page), control),
        "textSoft": P.over((*text[:3], 0.8), page),
        "textMuted": _label(t["muted"], *backs),
        "textSubtle": _label(P.over((*text[:3], 0.55), page), *backs),
        "textDisabled": P.over((*text[:3], 0.38), page),
        "primary": primary,
        "primaryHover": primary_hover,
        "search": primary,
        "searchHover": primary_hover,
        "switchOn": primary,
        "switchOnHover": primary_hover,
        "spinnerRing": control,
        "spinnerArc": t["focus"],
    }
    if looks:
        action, action_hover = (P.over((*primary[:3], a), card) for a in (0.16, 0.26))
        colors |= {
            "card": card,
            "neutral": control,
            "neutralHover": control_hover,
            "disabled": P.over(P.ink(t, 0.05), card),
            "railButtonActive": (*primary[:3], 0.22),
            "railSettings": control_hover,
            "action": action,
            "actionHover": action_hover,
            "onAction": _label(primary, action, action_hover),
        }
    return colors


def _dark(t: dict[str, P.Color], hue: float, page: P.Color, looks: bool) -> dict[str, P.Color]:
    text = t["text"]
    primary, primary_hover = _fill(t["accent"], text)
    neutral_sat = colorsys.rgb_to_hls(*t["base"][:3])[2]
    dark = P.hsla(hue, neutral_sat, 0.05)

    def white(a: float) -> P.Color:
        return P.over((1.0, 1.0, 1.0, a), page)

    def faint(a: float) -> P.Color:
        return P.over((*text[:3], a), page)

    return {
        "page": page,
        "surface": white(0.06),
        "control": white(0.13),
        "controlHover": white(0.2),
        "cardHover": t["base"],
        "text": text,
        "textBright": text,
        "textBadge": faint(0.9),
        "textSoft": faint(0.8),
        "textMuted": t["muted"],
        "textSubtle": faint(0.55),
        "textDisabled": faint(0.38),
        "onAccent": text,
        "primary": primary,
        "primaryHover": primary_hover,
        "search": primary,
        "searchHover": primary_hover,
        "switchOn": primary,
        "switchOnHover": primary_hover,
        "spinnerRing": white(0.2),
        "spinnerArc": t["focus"],
        "overlay": (*dark[:3], 0.45),
        "backdrop": (*dark[:3], 0.15),
        "scrim": (*page[:3], 0.5),
        "scrimHover": (*page[:3], 0.7),
    } | (_look(t, page) if looks else {})


def theme(t: dict[str, P.Color], hue: float, frosted: bool, looks: bool) -> dict:
    """The theme file's contents. `t` is `qdrnt_palette.tokens()` for `hue`; `frosted` and
    `looks` say whether every Quadrant that reads it has OPACITY_KEY and LOOK_KEY."""
    page = P.over(t["window"], t["base"])
    if P.is_light(t):
        mode, colors = {"mode": "light", "extends": "light"}, _light(t, page, looks)
    else:
        mode, colors = {"mode": "dark"}, _dark(t, hue, page, looks)
    shapes = {"dividerWidth": 1} if looks else {}
    frost = {}
    if frosted:
        # the page is the window's tint now, and what is behind it shows through
        colors["page"] = (*t["window"][:3], 1.0)
        # Linux has one blur, which all of Quadrant's materials turn on
        frost = {OPACITY_KEY: t["window"][3], "backgroundBlur": "acrylic"}
    return {"name": NAME, **mode, **frost, **shapes, "colors": {k: _hex(c) for k, c in colors.items()}}


APP_ID = "dev.mrquantumoff.mcmodpackmanager"


def _apps() -> list[tuple[pathlib.Path, list[pathlib.Path]]]:
    """Each data folder Quadrant may have, with the installed programs that read it."""
    native = [pathlib.Path(p) for p in map(shutil.which, ("quadrant", "quadrant_next")) if p]
    flatpak = [root / "app" / APP_ID / "current/active/files/bin/quadrant_next"
               for root in (DATA / "flatpak", pathlib.Path("/var/lib/flatpak"))]
    return [
        (DATA / APP_ID, native),
        (HOME / ".var/app" / APP_ID / "data" / APP_ID, [p for p in flatpak if p.is_file()]),
    ]


def _knows(program: pathlib.Path, key: str) -> bool:
    """Whether this Quadrant reads `key` from a theme. An older one refuses the whole file
    for it. Quadrant has no `--version` to ask."""
    with program.open("rb") as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as binary:
        return binary.find(key.encode()) >= 0


def apply(t: dict[str, P.Color], hue: float) -> None:
    """Quadrant reads its themes when it starts and when its settings open."""
    for data, programs in _apps():
        if not data.is_dir():
            continue
        frosted, looks = (bool(programs) and all(_knows(p, key) for p in programs) for key in (OPACITY_KEY, LOOK_KEY))
        write(data / "themes" / "qdrnt-glass.json", json.dumps(theme(t, hue, frosted, looks), indent=2) + "\n")
