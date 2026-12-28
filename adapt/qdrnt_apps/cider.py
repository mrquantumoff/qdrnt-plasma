"""The qdrnt Glass theme for Cider 4: a folder of its own in Cider's themes, dark and light in
one stylesheet. Which themes are on is kept in the browser storage of the running app, so the
user picks it there."""
import re

import qdrnt_palette as P

from .common import CONFIG, NAME, css_block, opaque, variants, write

FOLDER = CONFIG / "cider"
MANIFEST = f"""name: {NAME}
description: Follows the colours of the wallpaper
version: 1.0.0
author: qdrnt
stylesheets:
  - name: {NAME}
    file: main.css
"""


def _names(t: dict[str, P.Color]) -> dict[str, P.Color | str]:
    window, popup = opaque(t, "window"), opaque(t, "glass")
    text, muted, accent, focus = t["text"], t["muted"], t["accent"], t["focus"]
    card = P.ink(t, 0.08) if not P.is_light(t) else (1.0, 1.0, 1.0, 0.55)
    line = P.ink(t, 0.1)
    names: dict[str, P.Color | str] = {f"--{key}{state}": focus for key in ("keyColor", "musicKeyColor")
                                       for state in ("-rollover", "-pressed", "-deepPressed")}
    return names | {
        # Cider writes with its key colour as often as it fills with it, and has a colour for
        # what is on it
        "--keyColor": focus,
        "--keyColor-rgb": ", ".join(str(round(v * 255)) for v in focus[:3]),
        "--keyColor-onAccent": t["on-accent"] if P.is_light(t) else window,
        "--musicKeyColor": accent,
        "--q-primary": accent,
        "--keyColor-tonal": P.over(P.ink(t, 0.13), window),
        "--keyColorBG": accent,
        "--selectionColor": accent,
        "--textDefault": text,
        "--systemPrimary": text,
        "--systemSecondary": muted,
        "--systemTertiary": P.ink(t, 0.3),
        "--systemQuaternary": P.ink(t, 0.13),
        "--systemQuinary": P.ink(t, 0.07),
        "--systemRed": t["negative"],
        "--systemOrange": t["neutral"],
        "--systemGreen": t["positive"],
        "--systemBlue": t["blue"],
        "--qDarkPage": window,
        "--qDark": popup,
        "--lightBackgroundColor": window,
        "--mats-darkBackgroundBase": window,
        "--mats-lightBackgroundBase": window,
        "--mats-accentBackground": popup,
        "--mats-accentOutline": line,
        "--mats-accentOutlineDark": line,
        "--mats-accentOutlineThickness": "1px",
        "--controlSurface": card,
        "--hudBGColor": card,
        "--chromeColor": card,
        "--chromeLines": line,
        "--chromeLines2": line,
        "--labelDivider": line,
        "--vibrantDivider": line,
        "--contextMenuBorderColor": line,
        "--contextMenuTextColor": text,
        "--qDarkHUD": (*popup[:3], 0.92),
    }


def stylesheet(t: dict[str, P.Color], hue: float, frosted: bool) -> str:
    css = ""
    for name, tokens in variants(t, hue).items():
        body, popup = f"body.body--{name}", opaque(tokens, "glass")
        css += css_block(body, _names(tokens) | {"background": opaque(tokens, "window")}, True)
        css += css_block(f"{body} .st-scope", {
            "--st-frame": popup, "--st-sheet": popup, "--st-tile": tokens["group"], "--st-accent": tokens["accent"]}, True)
        css += css_block(f"{body} :is(.settings-window, .q-dialog__inner > .q-card, .q-menu:not(.solarium-menu, .chrome-popover))",
                         {"background": popup}, True)
        # white on the key colour, whatever the theme says
        css += css_block(f"{body} :is(.ri-list-item.selected, .vctx-item, .sidebar-library-pill.active, .c-switch)", {
            "--keyColor": tokens["accent"], "--keyColor-onAccent": tokens["on-accent"], "--vctx-text-hover": tokens["on-accent"]}, True)
        css += css_block(f"{body} ::selection", {"background": tokens["accent"], "color": tokens["on-accent"]}, True)
        if frosted:
            # what Cider paints its page with has no alpha; KWin blurs what is behind it
            css += css_block(f"html:not([no-glass]) {body}", {"background": tokens["window"]}, True)
    return css + css_block("body", {"--chromeCornerRadius": "18px", "--vctx-radius": "16px"}, True) \
        + css_block(".q-menu", {"border-radius": "16px"}, True) \
        + css_block(".vctx-item, .q-menu .q-item", {"border-radius": "10px"}, True) \
        + css_block(".q-dialog__inner:not(.q-dialog__inner--maximized, .q-dialog__inner--square) > .q-card, .cider-dialog-window", {
            "border-radius": "20px"}, True) \
        + css_block(".c-input", {"border-radius": "999px"}, True) \
        + css_block(".c-btn", {"font-weight": "700"}, True)


def apply(t: dict[str, P.Color], hue: float) -> None:
    settings = FOLDER / "spa-config.yml"
    if not settings.is_file():
        return
    # without its transparent window there is nothing behind Cider's page
    frosted = bool(re.search(r"^  transparency: true$", settings.read_text(), re.M))
    write(FOLDER / "themes/qdrnt-glass/theme.yml", MANIFEST)
    write(FOLDER / "themes/qdrnt-glass/main.css", stylesheet(t, hue, frosted))
