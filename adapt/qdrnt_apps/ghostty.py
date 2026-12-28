"""The qdrnt Glass theme for Ghostty, whose themes can have an opacity too."""
import re
import signal

import qdrnt_palette as P

from .common import folders, hexa, opaque, reload, selected, turn_on, write

CHOSEN = re.compile(r"^\s*(theme|background|foreground|palette|config-file)\s*=", re.M)


def theme(t: dict[str, P.Color]) -> str:
    window, text = t["window"], t["text"]
    colors = {
        "background": window,
        "foreground": text,
        "cursor-color": t["focus"],
        "cursor-text": t["base"],
        "selection-background": selected(t),
        "selection-foreground": text,
        "search-background": selected(t, 0.3),
        "search-foreground": text,
        "search-selected-background": t["neutral"],
        "search-selected-foreground": t["base"],
        "split-divider-color": opaque(t, "control"),
        "unfocused-split-fill": window,
    }
    shades = P.ansi(t).values()
    lines = ["# qdrnt Glass, written by qdrnt-adapt for the current wallpaper",
             f"background-opacity = {window[3]:.2f}", f"background-blur = {'true' if window[3] < 1 else 'false'}",
             "faint-opacity = 0.8", "window-theme = ghostty",
             "# or each new wallpaper shows one", "app-notifications = no-config-reload"]
    lines += [f"{name} = {hexa(c, alpha=False)}" for name, c in colors.items()]
    lines += [f"palette = {i + 8 * bright}={hexa(shade[bright])}" for bright in (0, 1) for i, shade in enumerate(shades)]
    return "\n".join(lines) + "\n"


def _choose(text: str) -> str | None:
    if CHOSEN.search(text):
        return None
    return text + ("" if text.endswith("\n") or not text else "\n") + "theme = qdrnt-glass\n"


def apply(t: dict[str, P.Color], hue: float) -> None:
    for app, folder in folders("ghostty", "ghostty", "com.mitchellh.ghostty"):
        changed = write(folder / "themes" / "qdrnt-glass", theme(t))
        # the old name of the config is still read, before the new one
        configs = [folder / "config.ghostty", folder / "config"]
        used = [path for path in configs if path.exists()]
        if len(used) < 2:
            turn_on(app, (used or configs)[0], _choose)
        if changed:
            reload("ghostty", signal.SIGUSR2)
