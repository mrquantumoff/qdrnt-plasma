"""The qdrnt Glass theme for foot: a file its config includes."""
import re

import qdrnt_palette as P

from .common import HOME, folders, hexa, opaque, selected, turn_on, write

CHOSEN = re.compile(r"^\s*(include\s*=|\[colors)", re.M)


def theme(t: dict[str, P.Color]) -> str:
    window, text, base = t["window"], t["text"], t["base"]
    colors = {
        "foreground": [text],
        "background": [window],
        "cursor": [base, t["focus"]],
        "selection-foreground": [text],
        "selection-background": [selected(t)],
        "jump-labels": [base, t["neutral"]],
        "scrollback-indicator": [text, opaque(t, "control")],
        "search-box-match": [text, opaque(t, "control")],
        "search-box-no-match": [base, t["negative"]],
        "urls": [t["focus"]],
    }
    for i, shades in enumerate(P.ansi(t).values()):
        colors |= {f"{name}{i}": [c] for name, c in zip(("regular", "bright", "dim"), shades)}
    values = [f"{name}={' '.join(hexa(c, alpha=False)[1:] for c in pair)}" for name, pair in colors.items()]
    values += [f"alpha={window[3]:.2f}", f"blur={'yes' if window[3] < 1 else 'no'}", ""]
    # both, because it is foot's own setting that says which of them is in use
    return "\n".join(["# qdrnt Glass, written by qdrnt-adapt for the current wallpaper",
                      "[colors-dark]", *values, "[colors-light]", *values])


def apply(t: dict[str, P.Color], hue: float) -> None:
    """foot reads its config when it starts, and `foot --server` for all its windows."""
    for app, folder in folders("foot", "foot", "org.codeberg.dnkl.foot"):
        path = folder / "themes" / "qdrnt-glass.ini"
        write(path, theme(t))
        # it takes an absolute path or ~/, before the first section
        name = f"~/{path.relative_to(HOME)}" if path.is_relative_to(HOME) else path
        turn_on(app, folder / "foot.ini", lambda text: None if CHOSEN.search(text) else f"include={name}\n{text}")
