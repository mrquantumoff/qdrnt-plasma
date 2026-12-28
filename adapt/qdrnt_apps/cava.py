"""The qdrnt Glass theme for cava: the gradient of the theme's progress bars."""
import re
import signal

import qdrnt_palette as P

from .common import folders, hexa, reload, turn_on, write


def theme(t: dict[str, P.Color]) -> str:
    # emerald, amber and orange, as in the style
    colors = [t["positive"], P.from_hex(0xd97706 if P.is_light(t) else 0xfbbf24), P.from_hex(0xea580c)]
    return "\n".join(["[color]", "gradient = 1",
                      *(f"gradient_color_{i} = '{hexa(c)}'" for i, c in enumerate(colors, 1))]) + "\n"


def _choose(text: str) -> str | None:
    line = "theme = 'qdrnt-glass'\n"
    head, found, tail = text.partition("[color]\n")
    if not found:
        return text + ("" if text.endswith("\n") or not text else "\n") + "[color]\n" + line
    # what is set in that section; the config cava writes for you has it all as comments
    if re.search(r"^\s*\w+\s*=", tail.partition("\n[")[0], re.M):
        return None
    return head + found + line + tail


def apply(t: dict[str, P.Color], hue: float) -> None:
    for app, folder in folders("cava", "cava"):
        changed = write(folder / "themes" / "qdrnt-glass", theme(t))
        turn_on(app, folder / "config", _choose)
        if changed:
            reload("cava", signal.SIGUSR2)
