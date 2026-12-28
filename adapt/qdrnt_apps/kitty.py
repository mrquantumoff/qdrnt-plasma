"""The qdrnt Glass theme for kitty: a file its config includes. Its header lets
`kitten themes` list it too, but that copies the file, and the copy stays as it is."""
import re
import signal

import qdrnt_palette as P

from .common import folders, hexa, opaque, reload, selected, turn_on, write

INCLUDE = "include themes/qdrnt-glass.conf\n"
CHOSEN = re.compile(r"^\s*(\w*include|foreground|background|color\d+)\s", re.M)


def theme(t: dict[str, P.Color]) -> str:
    window, text, muted, base = t["window"], t["text"], t["muted"], t["base"]
    colors = {
        "foreground": text,
        "background": window,
        "selection_foreground": text,
        "selection_background": selected(t),
        "cursor": t["focus"],
        "cursor_text_color": base,
        "url_color": t["focus"],
        "visual_bell_color": opaque(t, "control"),
        "active_border_color": t["focus"],
        "inactive_border_color": opaque(t, "control"),
        "bell_border_color": t["neutral"],
        "active_tab_foreground": text,
        "active_tab_background": selected(t),
        "inactive_tab_foreground": muted,
        "inactive_tab_background": opaque(t, "raised"),
        "tab_bar_background": window,
        "mark1_foreground": base,
        "mark1_background": t["blue"],
        "mark2_foreground": base,
        "mark2_background": t["neutral"],
        "mark3_foreground": base,
        "mark3_background": t["violet"],
    }
    for i, (normal, bright, _) in enumerate(P.ansi(t).values()):
        colors |= {f"color{i}": normal, f"color{i + 8}": bright}
    lines = ["## name: qdrnt Glass", "## author: qdrnt", "## blurb: The wallpaper's colours, written by qdrnt-adapt", "",
             f"background_opacity {window[3]:.2f}", f"background_blur {1 if window[3] < 1 else 0}", "dim_opacity 0.8"]
    return "\n".join(lines + [f"{name} {hexa(c, alpha=False)}" for name, c in colors.items()]) + "\n"


def apply(t: dict[str, P.Color], hue: float) -> None:
    for app, folder in folders("kitty", "kitty"):
        changed = write(folder / "themes" / "qdrnt-glass.conf", theme(t))
        # first in the file, so that what the user sets wins; *.auto.conf are a theme by themselves
        if not any(folder.glob("*-theme.auto.conf")):
            turn_on(app, folder / "kitty.conf", lambda text: None if CHOSEN.search(text) else INCLUDE + text)
        if changed:
            reload("kitty", signal.SIGUSR1)
