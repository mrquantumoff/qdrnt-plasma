"""The qdrnt Glass theme for WezTerm: a Lua module, because its colour schemes have no
opacity, and because WezTerm watches every module that its config requires."""
import json

import qdrnt_palette as P

from .common import HOME, folders, hexa, opaque, selected, turn_on, write

USE = """local config = require("wezterm").config_builder()
require("qdrnt-glass").apply(config)
return config
"""


def _lua(value, indent: str = "") -> str:
    if isinstance(value, dict):
        inner = indent + "  "
        return "{\n" + "".join(f"{inner}{key} = {_lua(v, inner)},\n" for key, v in value.items()) + indent + "}"
    if isinstance(value, list):
        return "{ " + ", ".join(_lua(v) for v in value) + " }"
    return json.dumps(value)


def theme(t: dict[str, P.Color]) -> str:
    window, base = hexa(t["window"], alpha=False), hexa(t["base"])
    text, muted, focus = hexa(t["text"]), hexa(t["muted"]), hexa(t["focus"])
    clear, raised = "rgba(0, 0, 0, 0)", hexa(opaque(t, "raised"))
    shades = list(P.ansi(t).values())
    r, g, b = (round(v * 255) for v in t["window"][:3])
    frost = f"rgba({r}, {g}, {b}, {t['window'][3]:.2f})"
    colors = {
        "foreground": text,
        "background": window,
        "cursor_bg": focus,
        "cursor_border": focus,
        "cursor_fg": base,
        "selection_fg": text,
        "selection_bg": hexa(selected(t)),
        "scrollbar_thumb": hexa(opaque(t, "control")),
        "split": hexa(opaque(t, "control")),
        "ansi": [hexa(shade[0]) for shade in shades],
        "brights": [hexa(shade[1]) for shade in shades],
        "compose_cursor": hexa(t["neutral"]),
        "tab_bar": {
            "background": frost,
            "active_tab": {"bg_color": hexa(selected(t)), "fg_color": text},
            "inactive_tab": {"bg_color": clear, "fg_color": muted},
            "inactive_tab_hover": {"bg_color": raised, "fg_color": text},
            "new_tab": {"bg_color": clear, "fg_color": muted},
            "new_tab_hover": {"bg_color": raised, "fg_color": text},
        },
    }
    return f"""-- qdrnt Glass, written by qdrnt-adapt for the current wallpaper. In wezterm.lua:
--   require("qdrnt-glass").apply(config)
local M = {{}}

M.colors = {_lua(colors)}

function M.apply(config)
  config.colors = M.colors
  config.window_background_opacity = {t['window'][3]:.2f}
  if require("wezterm").version:sub(1, 8) > "20240203" then -- the last stable release has no blur
    config.wayland_window_background_blur = {'true' if t['window'][3] < 1 else 'false'}
  end
  config.window_frame = {{ active_titlebar_bg = "{frost}", inactive_titlebar_bg = "{frost}" }}
end

return M
"""


def apply(t: dict[str, P.Color], hue: float) -> None:
    """A config is a program, so it is only written where there is none."""
    for app, folder in folders("wezterm", "wezterm", "org.wezfurlong.wezterm"):
        write(folder / "qdrnt-glass.lua", theme(t))
        if not (HOME / ".wezterm.lua").exists():
            turn_on(app, folder / "wezterm.lua", lambda text: None if text else USE)
