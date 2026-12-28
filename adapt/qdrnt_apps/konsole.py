"""The qdrnt Glass colour scheme for Konsole."""
import shutil

import qdrnt_palette as P

from .common import DATA, rgb, write


def scheme(t: dict[str, P.Color]) -> str:
    """A .colorscheme file. The background is the window's frost, opacity included."""
    window, text = t["window"], t["text"]
    colors = {
        "Background": (window, window, window),
        "Foreground": (text, text, t["muted"]),
        **{f"Color{i}": shades for i, shades in enumerate(P.ansi(t).values())},
    }
    lines = ["[General]", "Description=qdrnt Glass", f"Opacity={window[3]:.3f}", "Blur=true", ""]
    for name, shades in colors.items():
        for suffix, color in zip(("", "Intense", "Faint"), shades):
            lines += [f"[{name}{suffix}]", f"Color={rgb(color)}", ""]
    return "\n".join(lines)


def apply(t: dict[str, P.Color], hue: float) -> None:
    """Konsole reads the file when it starts, so open windows keep their colours."""
    if shutil.which("konsole"):
        write(DATA / "konsole" / "QdrntGlass.colorscheme", scheme(t))
