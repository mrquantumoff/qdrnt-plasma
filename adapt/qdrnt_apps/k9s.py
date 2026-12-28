"""The qdrnt Glass skin for k9s. It has a background of its own: k9s only follows a skin's file
with `reactive: true`, and would else keep its white text on a terminal that has become light."""
import json
import re

import qdrnt_palette as P

from .common import folders, hexa, opaque, running, selected, turn_on, write


def skin(t: dict[str, P.Color]) -> dict:
    text, muted, focus = hexa(t["text"]), hexa(t["muted"]), hexa(t["focus"])
    green, amber, red, blue, violet = (hexa(t[name]) for name in ("positive", "neutral", "negative", "blue", "violet"))
    line, bar, choice = hexa(opaque(t, "control")), hexa(opaque(t, "raised")), hexa(selected(t))
    accent, on_accent = hexa(t["accent"]), hexa(t["on-accent"])
    window = hexa(opaque(t, "window"))
    plain = {"fgColor": text, "bgColor": window}
    # every key: k9s's own colours, for those left out, are for a black background
    return {"k9s": {
        "body": plain | {"logoColor": focus, "logoColorMsg": text, "logoColorInfo": green, "logoColorWarn": amber,
                         "logoColorError": red},
        "prompt": plain | {"suggestColor": muted, "border": {"command": focus, "default": green}},
        "info": {"fgColor": text, "sectionColor": muted, "cpuColor": green, "memColor": blue, "k9sRevColor": focus},
        "help": plain | {"keyColor": focus, "numKeyColor": violet, "sectionColor": green},
        "dialog": plain | {"buttonFgColor": text, "buttonBgColor": bar, "buttonFocusFgColor": on_accent,
                           "buttonFocusBgColor": accent, "labelFgColor": muted, "fieldFgColor": text},
        "frame": {
            "border": {"fgColor": line, "focusColor": focus},
            "menu": {"fgColor": text, "keyColor": focus, "numKeyColor": violet},
            "crumbs": {"fgColor": text, "bgColor": bar, "activeColor": choice},
            "status": {"newColor": blue, "modifyColor": violet, "addColor": green, "pendingColor": amber,
                       "errorColor": red, "highlightColor": amber, "killColor": muted, "completedColor": muted},
            "title": plain | {"highlightColor": focus, "counterColor": violet, "filterColor": green},
        },
        "views": {
            "charts": {"bgColor": window, "dialBgColor": window, "chartBgColor": window, "defaultDialColors": [green, red],
                       "defaultChartColors": [green, red], "focusFgColor": on_accent, "focusBgColor": accent},
            "picker": {"mainColor": text, "focusColor": focus, "shortcutColor": violet},
            # the current row lies on the colour of its status
            "table": plain | {"cursorFgColor": hexa(t["base"]), "cursorBgColor": choice, "markColor": amber,
                              "header": {"fgColor": muted, "bgColor": window, "sorterColor": focus,
                                         "selectedSortColumnColor": focus}},
            "xray": plain | {"cursorColor": choice, "cursorTextColor": text, "graphicColor": focus},
            "yaml": {"keyColor": focus, "colonColor": muted, "valueColor": text},
            "logs": plain | {"indicator": plain | {"toggleOnColor": green, "toggleOffColor": muted}},
        },
    }}


def _choose(text: str) -> str | None:
    if not text:
        return "k9s:\n  ui:\n    skin: qdrnt-glass\n"
    if re.search(r"^\s+skin:", text, re.M):
        return None
    new, found = re.subn(r"^  ui:\n", "  ui:\n    skin: qdrnt-glass\n", text, count=1, flags=re.M)
    return new if found else None


def apply(t: dict[str, P.Color], hue: float) -> None:
    for app, folder in folders("k9s", "k9s"):
        write(folder / "skins" / "qdrnt-glass.yaml", json.dumps(skin(t), indent=2) + "\n")  # JSON is YAML
        if not running("k9s"):  # it writes its config itself
            turn_on(app, folder / "config.yaml", _choose)
