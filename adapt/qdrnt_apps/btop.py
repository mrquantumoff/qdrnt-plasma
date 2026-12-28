"""The qdrnt Glass theme for btop, on the terminal's own background."""
import re
import signal

import qdrnt_palette as P

from .common import folders, hexa, opaque, reload, running, selected, turn_on, write

ORANGE, LIGHT_ORANGE = P.from_hex(0xfb923c), P.from_hex(0xc2410c)


def theme(t: dict[str, P.Color]) -> str:
    text, muted, edge = t["text"], t["muted"], opaque(t, "control")
    load = t["positive"], t["neutral"], LIGHT_ORANGE if P.is_light(t) else ORANGE
    alarm = t["positive"], t["neutral"], t["negative"]
    colors = {
        "main_fg": text,
        "title": text,
        "hi_fg": t["focus"],
        "selected_bg": selected(t),
        "selected_fg": text,
        "inactive_fg": P.over((*muted[:3], 0.8), t["surface"]),
        "graph_text": muted,
        "meter_bg": edge,
        "proc_misc": t["focus"],
        **dict.fromkeys(("cpu_box", "mem_box", "net_box", "proc_box"), P.over((*muted[:3], 0.55), t["surface"])),
        "div_line": edge,
    }
    gradients = {
        "temp": alarm,
        "cpu": load,
        "process": (muted, text, t["neutral"]),
        "free": (t["positive"], t["positive"], t["positive"]),
        "cached": (t["blue"], t["blue"], t["cyan"]),
        "available": (t["cyan"], t["cyan"], t["positive"]),
        "used": load,
        "download": (t["blue"], t["cyan"], t["cyan"]),
        "upload": (t["violet"], t["violet"], t["negative"]),
    }
    for name, shades in gradients.items():
        colors |= {f"{name}_{part}": c for part, c in zip(("start", "mid", "end"), shades)}
    return "\n".join(["# qdrnt Glass, written by qdrnt-adapt for the current wallpaper", 'theme[main_bg]=""',
                      *(f'theme[{name}]="{hexa(c)}"' for name, c in colors.items())]) + "\n"


def _choose(text: str) -> str | None:
    """btop writes its default into its config, so that is no choice."""
    if not re.search(r"^color_theme\b", text, re.M):
        return text + ("" if text.endswith("\n") or not text else "\n") + 'color_theme = "qdrnt-glass"\n'
    new, found = re.subn(r'^(color_theme\s*=\s*)"Default"', r'\1"qdrnt-glass"', text, count=1, flags=re.M)
    return new if found else None


def apply(t: dict[str, P.Color], hue: float) -> None:
    for app, folder in folders("btop", "btop"):
        changed = write(folder / "themes" / "qdrnt-glass.theme", theme(t))
        config = folder / "btop.conf"
        if not running("btop"):  # it writes its config when it ends
            turn_on(app, config, _choose)
        # it reads all its settings again with the theme, so only if that is in use
        elif changed and config.exists() and 'color_theme = "qdrnt-glass"' in config.read_text(errors="replace"):
            reload("btop", signal.SIGUSR2, on_terminal=True)
