"""The qdrnt Glass theme for Alacritty: a file its config imports."""
import json
import pathlib
import shutil
import tomllib

import qdrnt_palette as P

from .common import CONFIG, HOME, hexa, opaque, selected, turn_on, write

THEME = CONFIG / "alacritty" / "themes" / "qdrnt-glass.toml"
# Alacritty reads the first of these that exists
CONFIGS = (CONFIG / "alacritty/alacritty.toml", CONFIG / "alacritty.toml", HOME / ".alacritty.toml",
           pathlib.Path("/etc/alacritty/alacritty.toml"))


def theme(t: dict[str, P.Color]) -> str:
    window, text, base = t["window"], t["text"], t["base"]
    shades = P.ansi(t)
    tables = {
        "colors.primary": {"background": window, "foreground": text, "bright_foreground": text,
                           "dim_foreground": t["muted"]},
        "colors.cursor": {"text": base, "cursor": t["focus"]},
        "colors.vi_mode_cursor": {"text": base, "cursor": t["neutral"]},
        "colors.selection": {"text": text, "background": selected(t)},
        "colors.search.matches": {"foreground": text, "background": selected(t, 0.3)},
        "colors.search.focused_match": {"foreground": base, "background": t["neutral"]},
        "colors.hints.start": {"foreground": base, "background": t["neutral"]},
        "colors.hints.end": {"foreground": text, "background": opaque(t, "control")},
        "colors.line_indicator": {"foreground": text, "background": opaque(t, "control")},
        "colors.footer_bar": {"foreground": text, "background": opaque(t, "control")},
        **{f"colors.{shade}": {name: colors[i] for name, colors in shades.items()}
           for i, shade in enumerate(("normal", "bright", "dim"))},
    }
    lines = ["# qdrnt Glass, written by qdrnt-adapt for the current wallpaper", "",
             "[window]", f"opacity = {window[3]:.2f}", f"blur = {'true' if window[3] < 1 else 'false'}", ""]
    for table, colors in tables.items():
        lines += [f"[{table}]", *(f'{name} = "{hexa(c, alpha=False)}"' for name, c in colors.items()), ""]
    return "\n".join(lines)


def _import(text: str) -> str | None:
    config = tomllib.loads(text)
    general = config.get("general", {})
    if "colors" in config or "import" in config or "import" in general:
        return None
    path = f"~/{THEME.relative_to(HOME)}" if THEME.is_relative_to(HOME) else str(THEME)
    line = f"import = [{json.dumps(path)}]\n"
    head, found, tail = text.partition("[general]\n")
    if found:
        new = head + found + line + tail
    else:
        new = text + ("" if text.endswith("\n") or not text else "\n") + ("\n" if text else "") + "[general]\n" + line
    # the file can have the table written in another way, or the header in a string
    return new if tomllib.loads(new) == config | {"general": general | {"import": [path]}} else None


def apply(t: dict[str, P.Color], hue: float) -> None:
    """Alacritty watches its config with all it imports, so open windows follow."""
    config = next((path for path in CONFIGS if path.exists()), CONFIGS[0])
    if not shutil.which("alacritty") and not config.exists():
        return
    write(THEME, theme(t))
    if config != CONFIGS[-1]:
        turn_on("alacritty", config, _import)
