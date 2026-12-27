"""The qdrnt Glass theme for Quadrant, from the palette's tokens.

From 27.1.1-preview.2 on, Quadrant's window can carry the frost. Everything on it is
matte, because panels, dialogs and menus share their colours. Its warnings, provider pills and
the colours of its pages keep their meaning; what this leaves out comes from Quadrant's
own theme. It refuses a file with a key or a colour it doesn't know, so name none that it
may drop, and set the frost only for a Quadrant that has OPACITY_KEY.
"""
import colorsys

import qdrnt_palette as P

NAME = "qdrnt Glass"
OPACITY_KEY = "backgroundOpacity"


def _hex(c: P.Color) -> str:
    return "#" + "".join(f"{round(v * 255):02x}" for v in (c if c[3] < 1 else c[:3]))


def _contrast(a: P.Color, b: P.Color) -> float:
    light, dark = sorted((P.luminance(a[:3]), P.luminance(b[:3])), reverse=True)
    return (light + 0.05) / (dark + 0.05)


def _fill(accent: P.Color, label: P.Color) -> tuple[P.Color, P.Color]:
    """The accent and its hover. Quadrant has one label colour for the accent, emerald and
    red, which is light, so a bright accent gets darker until that can be read on it."""
    hue, light, sat = colorsys.rgb_to_hls(*accent[:3])
    while _contrast(P.hsla(hue, sat, light), label) < 4.5:
        light -= 0.01
    return P.hsla(hue, sat, light), P.hsla(hue, sat, light * 0.84)


def theme(t: dict[str, P.Color], hue: float, frosted: bool) -> dict:
    """The theme file's contents. `t` is `qdrnt_palette.tokens()` for `hue`."""
    page = P.over(t["window"], t["base"])
    text = t["text"]
    primary, primary_hover = _fill(t["accent"], text)
    neutral_sat = colorsys.rgb_to_hls(*t["base"][:3])[2]
    dark = P.hsla(hue, neutral_sat, 0.05)

    def white(a: float) -> P.Color:
        return P.over((1.0, 1.0, 1.0, a), page)

    def faint(a: float) -> P.Color:
        return P.over((*text[:3], a), page)

    colors = {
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
    }
    frost = {}
    if frosted:
        # the page is the window's tint now, and what is behind it darkens it
        colors["page"] = (*t["window"][:3], 1.0)
        # Linux has one blur, which all of Quadrant's materials turn on
        frost = {OPACITY_KEY: t["window"][3], "backgroundBlur": "acrylic"}
    return {"name": NAME, "mode": "dark", **frost, "colors": {k: _hex(c) for k, c in colors.items()}}
