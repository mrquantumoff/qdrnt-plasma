"""The qdrnt Glass theme for rofi. It is matte, because rofi has no blur to ask for."""
import re

import qdrnt_palette as P

from .common import folders, hexa, opaque, turn_on, write


def theme(t: dict[str, P.Color]) -> str:
    glass = opaque(t, "glass")
    colors = {
        "glass": glass, "field": t["matte-control"], "edge": P.over(P.ink(t, 0.11), glass), "text": t["text"],
        "muted": t["muted"], "focus": t["focus"], "accent": t["accent"], "on-accent": t["on-accent"],
        "urgent": t["negative"], "active": t["positive"],
    }
    values = "\n".join(f"  {name}: {hexa(c)};" for name, c in colors.items())
    return f"""/* qdrnt Glass, written by qdrnt-adapt for the current wallpaper */
* {{
{values}
  background-color: transparent;
  text-color: @text;
}}
window {{ width: 40em; background-color: @glass; border: 1px; border-color: @edge; border-radius: 20px; }}
mainbox {{ padding: 12px; spacing: 10px; }}
inputbar {{ padding: 9px 16px; spacing: 8px; background-color: @field; border-radius: 18px; }}
prompt {{ text-color: @focus; }}
entry {{ placeholder-color: @muted; }}
num-rows, num-filtered-rows, textbox-num-sep, case-indicator {{ text-color: @muted; }}
listview {{ lines: 9; scrollbar: false; spacing: 2px; }}
element {{ padding: 7px 16px; spacing: 10px; border-radius: 16px; }}
element-icon {{ size: 1.4em; }}
element-text, element-icon {{ text-color: inherit; highlight: bold; }}
element.normal.urgent, element.alternate.urgent {{ text-color: @urgent; }}
element.normal.active, element.alternate.active {{ text-color: @active; }}
element selected {{ background-color: @accent; text-color: @on-accent; }}
mode-switcher {{ spacing: 4px; }}
button {{ padding: 6px; border-radius: 16px; text-color: @muted; }}
button selected {{ background-color: @field; text-color: @text; }}
message {{ padding: 8px 16px; }}
"""


def _choose(text: str) -> str | None:
    # any block but the options is a theme
    if re.search(r"^\s*(@theme|@import|\*|[a-z-]+\s*\{)", text.replace("configuration", "", 1), re.M):
        return None
    return text + ("" if text.endswith("\n") or not text else "\n") + '@theme "qdrnt-glass"\n'


def apply(t: dict[str, P.Color], hue: float) -> None:
    for app, folder in folders("rofi", "rofi"):
        write(folder / "themes" / "qdrnt-glass.rasi", theme(t))
        turn_on(app, folder / "config.rasi", _choose)
