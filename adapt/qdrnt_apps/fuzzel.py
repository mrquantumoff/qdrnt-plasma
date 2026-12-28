"""The qdrnt Glass theme for fuzzel: a file its config includes. It is matte, because fuzzel
has no blur to ask for."""
import re

import qdrnt_palette as P

from .common import HOME, folders, opaque, turn_on, write

CHOSEN = re.compile(r"^\s*(include\s*=|\[colors\]|\[border\])", re.M)


def theme(t: dict[str, P.Color]) -> str:
    text, muted, glass = t["text"], t["muted"], opaque(t, "glass")
    colors = {
        "background": glass, "text": text, "message": muted, "prompt": t["focus"], "placeholder": muted, "input": text,
        "match": t["focus"], "selection": t["accent"], "selection-text": t["on-accent"],
        "selection-match": t["on-accent"], "counter": muted, "border": P.over(P.ink(t, 0.11), glass),
    }
    return "\n".join(["# qdrnt Glass, written by qdrnt-adapt for the current wallpaper", "[colors]",
                      *(f"{name}={''.join(f'{round(v * 255):02x}' for v in c)}" for name, c in colors.items()),
                      "", "[border]", "width=1", "radius=20", "selection-radius=14", ""])


def apply(t: dict[str, P.Color], hue: float) -> None:
    for app, folder in folders("fuzzel", "fuzzel"):
        path = folder / "themes" / "qdrnt-glass.ini"
        write(path, theme(t))
        # it takes an absolute path or ~/, before the first section
        name = f"~/{path.relative_to(HOME)}" if path.is_relative_to(HOME) else path
        turn_on(app, folder / "fuzzel.ini", lambda text: None if CHOSEN.search(text) else f"include={name}\n{text}")
