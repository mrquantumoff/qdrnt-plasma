"""The qdrnt Glass theme for the Zed editor, from the palette's tokens.

The title bar, the status bar and the window background lie side by side and each
carry the frost; panels and tabs lie on the background, so they add little to it. What
you read or type in is matte, as in the rest of the theme, and so is anything Zed
draws on top of its own content, which KWin cannot blur.
"""
import colorsys

import qdrnt_palette as P

NAME = "qdrnt Glass"
CLEAR: P.Color = (0.0, 0.0, 0.0, 0.0)


def _rgb(value: int) -> P.Color:
    return (value >> 16) / 255, (value >> 8 & 0xff) / 255, (value & 0xff) / 255, 1.0


SKY, VIOLET, PINK = _rgb(0x38bdf8), _rgb(0xa78bfa), _rgb(0xf472b6)
BLUE, CYAN = _rgb(0x60a5fa), _rgb(0x22d3ee)
ORANGE = _rgb(0xfb923c)


def _hex(c: P.Color) -> str:
    return "#" + "".join(f"{round(v * 255):02x}" for v in c)


def _alpha(c: P.Color, a: float) -> P.Color:
    return (*c[:3], a)


def _white(a: float) -> P.Color:
    return 1.0, 1.0, 1.0, a


def syntax_roles(hue: float) -> dict[str, P.Color]:
    """One fixed colour per role. Keywords take the wallpaper's hue, so the role
    whose own colour is nearest to that gives way to violet, unless violet is nearer still."""
    roles = {"function": SKY, "string": P.POSITIVE, "type": P.NEUTRAL, "constant": PINK}

    def distance(c: P.Color) -> float:
        d = abs(colorsys.rgb_to_hls(*c[:3])[0] - hue)
        return min(d, 1 - d)

    nearest = min(roles, key=lambda role: distance(roles[role]))
    if distance(roles[nearest]) < distance(VIOLET):
        roles[nearest] = VIOLET
    return roles


def _syntax(t: dict[str, P.Color], roles: dict[str, P.Color]) -> dict[str, dict]:
    keyword, text, muted = t["focus"], t["text"], t["muted"]
    comment = P.over(_alpha(muted, 0.72), t["surface"])
    member = P.over(_alpha(keyword, 0.45), text)
    groups = [
        (keyword, ("keyword", "preproc", "tag", "label", "selector", "variable.special", "link_text", "primary")),
        (roles["function"], ("function", "constructor", "title")),
        (roles["string"], ("string", "text.literal", "link_uri", "diff.plus")),
        (roles["type"], ("type", "enum", "attribute", "namespace", "selector.pseudo")),
        (roles["constant"], ("constant", "number", "boolean", "variant", "string.escape", "string.regex",
                             "string.special", "string.special.symbol")),
        (member, ("property", "variable.parameter")),
        (text, ("variable", "embedded", "emphasis", "emphasis.strong")),
        (muted, ("operator", "punctuation", "punctuation.bracket", "punctuation.delimiter",
                 "punctuation.list_marker", "punctuation.markup", "punctuation.special")),
        (comment, ("comment", "comment.doc", "hint", "predictive")),
        (P.NEGATIVE, ("diff.minus",)),
    ]
    styles = {name: {"color": _hex(color)} for color, names in groups for name in names}
    for name in ("comment", "comment.doc", "predictive", "emphasis"):
        styles[name]["font_style"] = "italic"
    for name in ("title", "emphasis.strong"):
        styles[name]["font_weight"] = 700
    return styles


def _terminal(t: dict[str, P.Color]) -> dict[str, P.Color]:
    surface = t["surface"]
    ansi = {
        "black": t["matte-control"], "red": P.NEGATIVE, "green": P.POSITIVE, "yellow": P.NEUTRAL,
        "blue": BLUE, "magenta": VIOLET, "cyan": CYAN, "white": P.over(_alpha(t["text"], 0.85), surface),
    }
    out = {
        "terminal.background": surface,
        "terminal.ansi.background": surface,
        "terminal.foreground": t["text"],
        "terminal.bright_foreground": t["text"],
        "terminal.dim_foreground": t["muted"],
    }
    for name, color in ansi.items():
        out[f"terminal.ansi.{name}"] = color
        out[f"terminal.ansi.bright_{name}"] = P.over(_white(0.3), color)
        out[f"terminal.ansi.dim_{name}"] = P.over(_alpha(color, 0.65), surface)
    return out


def _status(t: dict[str, P.Color]) -> dict[str, P.Color]:
    faint = P.over(_alpha(t["muted"], 0.72), t["surface"])
    colors = {
        "created": P.POSITIVE, "success": P.POSITIVE,
        "modified": P.NEUTRAL, "warning": P.NEUTRAL, "conflict": ORANGE,
        "deleted": P.NEGATIVE, "error": P.NEGATIVE,
        "info": t["focus"], "renamed": t["focus"],
        "hint": faint, "hidden": faint, "ignored": faint, "predictive": faint, "unreachable": faint,
    }
    out = {}
    for name, color in colors.items():
        out[name] = color
        out[f"{name}.background"] = P.over(_alpha(color, 0.14), t["surface"])
        out[f"{name}.border"] = _alpha(color, 0.35)
    return out


def _chrome(t: dict[str, P.Color]) -> dict[str, P.Color]:
    surface, accent, focus = t["surface"], t["accent"], t["focus"]
    popup = P.over(t["glass"], t["base"])
    text, muted = t["text"], t["muted"]
    disabled = _alpha(muted, 0.55)
    # fainter than accent-soft: the project panel puts git colours on selected rows
    selection = _alpha(accent, 0.18)
    colors = {
        "background": t["window"],
        "title_bar.background": t["window"],
        "title_bar.inactive_background": t["window"],
        "status_bar.background": t["window"],
        "surface.background": popup,
        "elevated_surface.background": popup,
        "panel.overlay_background": popup,
        "panel.overlay_hover": P.over(t["raised"], popup),
        "editor.background": surface,
        "editor.gutter.background": surface,
        "editor.subheader.background": P.over(t["raised"], surface),
        "toolbar.background": surface,
        "tab.active_background": surface,
        "tab.inactive_background": _alpha(t["window"], 0.6),  # also the label of a tab being dragged

        "border": _white(0.11),
        "border.variant": _white(0.07),
        "border.focused": focus,
        "border.selected": accent,
        "border.disabled": _white(0.05),
        "pane_group.border": _white(0.07),
        "panel.focused_border": focus,

        "element.background": t["raised"],
        "element.hover": P.over(t["control"], popup),
        "element.active": _white(0.18),
        "element.selected": selection,
        "element.disabled": _white(0.04),
        "element.selection_background": _alpha(accent, 0.4),
        "ghost_element.hover": t["raised"],
        "ghost_element.active": selection,
        "ghost_element.selected": selection,
        "drop_target.background": t["accent-soft"],
        "drop_target.border": focus,

        "text": text,
        "text.muted": muted,
        "text.placeholder": _alpha(muted, 0.75),
        "text.disabled": disabled,
        "text.accent": focus,
        "icon": text,
        "icon.muted": muted,
        "icon.placeholder": _alpha(muted, 0.75),
        "icon.disabled": disabled,
        "icon.accent": focus,
        "link_text.hover": focus,
        "debugger.accent": P.NEGATIVE,

        "search.match_background": _alpha(accent, 0.25),
        "search.active_match_background": _alpha(P.NEUTRAL, 0.45),

        "version_control.conflict": ORANGE,
        "version_control.renamed": focus,
        "version_control.word_added": _alpha(P.POSITIVE, 0.3),
        "version_control.word_deleted": _alpha(P.NEGATIVE, 0.3),
        "version_control.conflict_marker.ours": _alpha(P.POSITIVE, 0.12),
        "version_control.conflict_marker.theirs": _alpha(BLUE, 0.12),

        "panel.indent_guide": _white(0.07),
        "panel.indent_guide_hover": _white(0.18),
        "panel.indent_guide_active": _alpha(focus, 0.6),
        "scrollbar.thumb.background": _white(0.16),
        "scrollbar.thumb.hover_background": _white(0.28),
        "scrollbar.thumb.active_background": _white(0.36),
        "minimap.thumb.background": _white(0.08),
        "minimap.thumb.hover_background": _white(0.13),
        "minimap.thumb.active_background": _white(0.18),

        "editor.foreground": text,
        "editor.code_lens.foreground": _alpha(muted, 0.75),
        "editor.active_line.background": _white(0.04),
        "editor.highlighted_line.background": t["accent-faint"],
        "editor.debugger_active_line.background": _alpha(P.NEUTRAL, 0.16),
        "editor.line_number": _alpha(muted, 0.55),
        "editor.hover_line_number": muted,
        "editor.active_line_number": focus,
        "editor.invisible": _alpha(muted, 0.35),
        "editor.wrap_guide": _white(0.05),
        "editor.active_wrap_guide": _white(0.11),
        "editor.indent_guide": _white(0.07),
        "editor.indent_guide_active": _white(0.22),
        "editor.document_highlight.read_background": _alpha(accent, 0.2),
        "editor.document_highlight.write_background": _alpha(accent, 0.32),
        "editor.document_highlight.bracket_background": _alpha(focus, 0.2),
    }
    # Zed paints panel.background again under each row, so any fill shows as bands. The cost of a
    # clear one is the hatch that marks missing lines in a split diff, which uses the same key.
    clear = ("panel.background", "tab_bar.background", "ghost_element.background", "ghost_element.disabled",
             "border.transparent", "scrollbar.thumb.border", "scrollbar.track.background", "scrollbar.track.border",
             "minimap.thumb.border")
    return colors | dict.fromkeys(clear, CLEAR)


def theme(t: dict[str, P.Color], hue: float) -> dict:
    """The theme file's contents. `t` is `qdrnt_palette.tokens()` for `hue`."""
    roles = syntax_roles(hue)
    people = [t["focus"], *roles.values()]
    style = {
        "background.appearance": "blurred",
        "accents": [_hex(c) for c in people],
        **{key: _hex(c) for key, c in (_chrome(t) | _terminal(t) | _status(t)).items()},
        "players": [{"cursor": _hex(c), "background": _hex(c), "selection": _hex(_alpha(c, 0.25))} for c in people],
        "syntax": _syntax(t, roles),
    }
    return {
        "$schema": "https://zed.dev/schema/themes/v0.2.0.json",
        "name": NAME,
        "author": "qdrnt",
        "themes": [{"name": NAME, "appearance": "dark", "style": style}],
    }
