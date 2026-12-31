"""The qdrnt Glass theme for Helix, on the terminal's own background."""
import shutil
import signal
import tomllib

import qdrnt_palette as P

from .common import folders, hexa, opaque, reload, selected, selected_code, syntax, turn_on, write


def theme(t: dict[str, P.Color], hue: float) -> str:
    code = syntax(t, hue)
    base, text, muted = t["base"], t["text"], t["muted"]
    popup, bar, raised = opaque(t, "glass"), opaque(t, "control"), opaque(t, "raised")
    faint = P.over((*muted[:3], 0.75), t["surface"])
    line = P.over(P.ink(t, 0.2), opaque(t, "window"))

    def style(fg: P.Color | None = None, bg: P.Color | None = None, *modifiers: str) -> str:
        parts = [f'{key} = "{hexa(c, alpha=False)}"' for key, c in (("fg", fg), ("bg", bg)) if c]
        if modifiers:
            parts.append(f"modifiers = {list(modifiers)}")
        return "{ " + ", ".join(parts) + " }" if parts else "{}"

    def wavy(c: P.Color) -> str:
        return f'{{ underline = {{ color = "{hexa(c)}", style = "curl" }} }}'

    keys = {
        "attribute": style(code["type"]),
        "type": style(code["type"]),
        "constructor": style(code["function"]),
        "constant": style(code["constant"]),
        "constant.character.escape": style(code["constant"]),
        "string": style(code["string"]),
        "string.regexp": style(code["constant"]),
        "string.special": style(code["constant"]),
        "comment": style(code["comment"], None, "italic"),
        "variable": style(text),
        "variable.builtin": style(code["keyword"]),
        "variable.parameter": style(code["member"]),
        "variable.other.member": style(code["member"]),
        "label": style(code["keyword"]),
        "punctuation": style(code["punctuation"]),
        "keyword": style(code["keyword"]),
        "operator": style(code["punctuation"]),
        "function": style(code["function"]),
        "function.macro": style(code["keyword"]),
        "tag": style(code["keyword"]),
        "namespace": style(code["type"]),
        "special": style(code["constant"]),
        "markup.heading": style(code["function"], None, "bold"),
        "markup.list": style(muted),
        "markup.bold": style(None, None, "bold"),
        "markup.italic": style(None, None, "italic"),
        "markup.strikethrough": style(None, None, "crossed_out"),
        "markup.link.url": style(code["string"]),
        "markup.link.text": style(code["keyword"]),
        "markup.quote": style(muted, None, "italic"),
        "markup.raw": style(code["string"]),
        "diff.plus": style(t["positive"]),
        "diff.minus": style(t["negative"]),
        "diff.delta": style(t["neutral"]),
        "ui.background": "{}",
        "ui.background.separator": style(line),
        "ui.cursor": style(base, muted),
        "ui.cursor.primary": style(base, t["focus"]),
        "ui.cursor.match": style(text, selected(t)),
        "ui.cursorline.primary": style(None, raised),
        "ui.debug.active": style(t["neutral"]),
        "ui.debug.breakpoint": style(t["negative"]),
        "ui.gutter": "{}",
        "ui.linenr": style(faint),
        "ui.linenr.selected": style(t["focus"]),
        "ui.statusline": style(text, bar),
        "ui.statusline.inactive": style(muted, raised),
        "ui.statusline.normal": style(t["on-accent"], t["accent"], "bold"),
        "ui.statusline.insert": style(base, t["positive"], "bold"),
        "ui.statusline.select": style(base, t["violet"], "bold"),
        "ui.bufferline": style(muted, raised),
        "ui.bufferline.active": style(text, selected(t)),
        "ui.popup": style(text, popup),
        "ui.window": style(line),
        "ui.help": style(text, popup),
        "ui.text": style(text),
        "ui.text.focus": style(t["focus"]),
        "ui.text.inactive": style(faint),
        "ui.text.directory": style(t["blue"]),
        "ui.virtual": style(line),
        "ui.virtual.ruler": style(None, raised),
        "ui.virtual.inlay-hint": style(faint),
        "ui.virtual.jump-label": style(t["neutral"], None, "bold"),
        "ui.menu": style(text, bar),
        "ui.menu.selected": style(text, selected(t)),
        "ui.menu.scroll": style(muted, raised),
        "ui.selection": style(None, selected_code(t, hue, 0.3)),
        "ui.selection.primary": style(None, selected_code(t, hue)),
        "ui.highlight": style(None, selected_code(t, hue, 0.3)),
        "ui.picker.header": style(muted, None, "bold"),
        "warning": style(t["neutral"]),
        "error": style(t["negative"]),
        "info": style(t["blue"]),
        "hint": style(faint),
        "diagnostic.warning": wavy(t["neutral"]),
        "diagnostic.error": wavy(t["negative"]),
        "diagnostic.info": wavy(t["blue"]),
        "diagnostic.hint": wavy(faint),
        "diagnostic.unnecessary": style(None, None, "dim"),
        "diagnostic.deprecated": style(None, None, "crossed_out"),
    }
    return "\n".join(["# qdrnt Glass, written by qdrnt-adapt for the current wallpaper",
                      *(f'"{key}" = {value}' for key, value in keys.items())]) + "\n"


def _choose(text: str) -> str | None:
    if "theme" in tomllib.loads(text):
        return None
    return 'theme = "qdrnt-glass"\n' + text  # a key of its own has to be before the first table


def apply(t: dict[str, P.Color], hue: float) -> None:
    # Arch calls it helix, others hx; the process is hx
    program = "hx" if shutil.which("hx") else "helix"
    for app, folder in folders("helix", program, "com.helix_editor.Helix"):
        changed = write(folder / "themes" / "qdrnt-glass.toml", theme(t, hue))
        turn_on(app, folder / "config.toml", _choose)
        if changed:
            reload("hx", signal.SIGUSR1, on_terminal=True)
