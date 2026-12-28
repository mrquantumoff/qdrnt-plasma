"""The qdrnt Glass colours for qt5ct and qt6ct, which are for Qt apps outside of Plasma, or
that Plasma's own theme plugin doesn't reach."""
import re

import qdrnt_palette as P

from .common import folders, opaque, turn_on, write


def scheme(t: dict[str, P.Color]) -> str:
    text, muted, base = t["text"], t["muted"], t["surface"]
    window, button = opaque(t, "window"), opaque(t, "raised")

    def ink(alpha: float) -> P.Color:
        return P.over(P.ink(t, alpha), window)

    def dark(alpha: float) -> P.Color:
        return P.over((0.0, 0.0, 0.0, alpha), window)

    def roles(text: P.Color, highlight: P.Color, highlighted: P.Color) -> str:
        # QPalette's order: WindowText, Button, Light, Midlight, Dark, Mid, Text, BrightText, ButtonText,
        # Base, Window, Shadow, Highlight, HighlightedText, Link, LinkVisited, AlternateBase, NoRole,
        # ToolTipBase, ToolTipText, PlaceholderText, and Accent, which qt5ct ignores
        colors = [text, button, ink(0.2), ink(0.13), dark(0.4), dark(0.2), text, t["on-accent"], text,
                  base, window, dark(0.6), highlight, highlighted, t["focus"], t["violet"],
                  P.over(P.ink(t, 0.03), base), base, opaque(t, "glass"), text, muted, highlight]
        return ", ".join("#ff" + "".join(f"{round(v * 255):02x}" for v in c[:3]) for c in colors)

    faint = P.over((*muted[:3], 0.55), window)
    return "\n".join([
        "[ColorScheme]",
        f"active_colors={roles(text, t['accent'], t['on-accent'])}",
        f"disabled_colors={roles(faint, ink(0.13), faint)}",
        f"inactive_colors={roles(text, t['accent'], t['on-accent'])}",
        ""])


def _choose(text: str, path: str) -> str | None:
    if re.search(r"^color_scheme_path=", text, re.M):
        return None
    keys = f"color_scheme_path={path}\n"
    if not re.search(r"^custom_palette=", text, re.M):
        keys += "custom_palette=true\n"
    if not text:
        return "[Appearance]\n" + keys
    head, found, tail = text.partition("[Appearance]\n")
    return head + found + keys + tail if found else None


def apply(t: dict[str, P.Color], hue: float) -> None:
    for name in ("qt5ct", "qt6ct"):
        for app, folder in folders(name, name):
            path = folder / "colors" / "qdrnt-glass.conf"
            write(path, scheme(t))
            turn_on(app, folder / f"{name}.conf", lambda text: _choose(text, str(path)))
