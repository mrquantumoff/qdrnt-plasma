"""The qdrnt Glass colours for mpv's controls, menus and messages: a file its config includes.
They lie on a video, so they are dark in a light theme too."""
import colorsys
import re

import qdrnt_palette as P

from .common import folders, hexa, turn_on, write

INCLUDE = 'include="~~/qdrnt-glass.conf"\n'
CHOSEN = re.compile(r"^\s*(include|osc|osd-\w+-color|osd-color|script-opts?(-\w+)?)\s*=", re.M)


def theme(t: dict[str, P.Color], hue: float) -> str:
    _, _, vivid = colorsys.rgb_to_hls(*t["accent"][:3])
    neutral = colorsys.rgb_to_hls(*t["surface"][:3])[2]
    back, text, muted = P.hsla(hue, neutral, 0.1), P.hsla(hue, 0.2, 0.97), P.hsla(hue, 0.14, 0.72)
    focus = P.hsla(hue, vivid, 0.72)
    options = {
        "osd-color": text,
        "osd-outline-color": back,
        "osd-selected-color": focus,
        "osd-selected-outline-color": back,
    }
    scripts = {
        "osc-background_color": back,
        "osc-timecode_color": focus,
        "osc-title_color": text,
        "osc-time_pos_color": text,
        "osc-time_pos_outline_color": back,
        "osc-buttons_color": text,
        "osc-small_buttonsL_color": text,
        "osc-small_buttonsR_color": text,
        "osc-top_buttons_color": text,
        "osc-held_element_color": focus,
    }
    for menu in ("console", "context_menu"):
        scripts |= {f"{menu}-focused_color": t["on-accent"], f"{menu}-focused_back_color": t["accent"],
                    f"{menu}-menu_outline_color": muted}
    scripts |= {"console-match_color": focus, "context_menu-disabled_color": P.over((*muted[:3], 0.7), back)}
    return "\n".join(["# qdrnt Glass, written by qdrnt-adapt for the current wallpaper",
                      *(f"{name}='{hexa(c)}'" for name, c in options.items()),
                      *(f"script-opts-append='{name}={hexa(c)}'" for name, c in scripts.items())]) + "\n"


def apply(t: dict[str, P.Color], hue: float) -> None:
    """mpv reads it when it starts."""
    for app, folder in folders("mpv", "mpv", "io.mpv.Mpv"):
        write(folder / "qdrnt-glass.conf", theme(t, hue))
        # these files are weaker than the options above
        scripts = [folder / "script-opts" / f"{name}.conf" for name in ("osc", "console", "context_menu")]
        if not any(path.exists() for path in scripts):
            turn_on(app, folder / "mpv.conf", lambda text: None if CHOSEN.search(text) else INCLUDE + text)
