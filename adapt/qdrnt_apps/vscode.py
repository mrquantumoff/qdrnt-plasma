"""The qdrnt Glass themes for Visual Studio Code and its builds: VSCodium, Code - OSS and
Cursor. They are an extension, a folder with a manifest, a dark theme and a light one, and
the editor goes from one to the other with the desktop. Its window is opaque."""
import colorsys
import json
import pathlib

import qdrnt_palette as P

from .common import CONFIG, HOME, NAME, first_time, hexa, opaque, running, variants, write

FOLDER = "qdrnt.qdrnt-glass-1.0.0"
FLATPAK = HOME / ".var/app"
# Where each build has its extensions and its settings, and the name of its program
BUILDS = (
    (HOME / ".vscode/extensions", CONFIG / "Code", "code"),
    (HOME / ".vscode-oss/extensions", CONFIG / "Code - OSS", "code-oss"),
    (HOME / ".vscode-oss/extensions", CONFIG / "VSCodium", "codium"),
    (HOME / ".cursor/extensions", CONFIG / "Cursor", "cursor"),
    (FLATPAK / "com.visualstudio.code/data/vscode/extensions", FLATPAK / "com.visualstudio.code/config/Code", "code"),
    (FLATPAK / "com.vscodium.codium/data/codium/extensions", FLATPAK / "com.vscodium.codium/config/VSCodium", "codium"),
)
MANIFEST = {
    "name": "qdrnt-glass", "displayName": NAME, "publisher": "qdrnt", "version": "1.0.0",
    "description": "Follows the colours of the wallpaper", "engines": {"vscode": "^1.80.0"}, "categories": ["Themes"],
    # with _watch, a running editor loads a theme again when its file changes
    "contributes": {"themes": [
        {"label": f"{NAME} Dark", "uiTheme": "vs-dark", "path": "./themes/dark.json", "_watch": True},
        {"label": f"{NAME} Light", "uiTheme": "vs", "path": "./themes/light.json", "_watch": True},
    ]},
}


def _roles(t: dict[str, P.Color], hue: float) -> dict[str, P.Color]:
    """Keywords have the wallpaper's hue, and the role that is nearest to it turns violet."""
    roles = {"function": t["blue"], "string": t["positive"], "type": t["neutral"],
             "constant": P.from_hex(0xbe185d if P.is_light(t) else 0xf472b6)}

    def distance(c: P.Color) -> float:
        d = abs(colorsys.rgb_to_hls(*c[:3])[0] - hue)
        return min(d, 1 - d)

    nearest = min(roles, key=lambda role: distance(roles[role]))
    if distance(roles[nearest]) < distance(t["violet"]):
        roles[nearest] = t["violet"]
    return roles | {"keyword": t["focus"]}


def _colors(t: dict[str, P.Color]) -> dict[str, P.Color]:
    window, popup, field = opaque(t, "window"), opaque(t, "glass"), t["matte-control"]
    surface, text, muted = t["surface"], t["text"], t["muted"]
    accent, on_accent, focus = t["accent"], t["on-accent"], t["focus"]
    good, warn, bad = t["positive"], t["neutral"], t["negative"]
    clear, line = (0.0, 0.0, 0.0, 0.0), P.ink(t, 0.11)

    def soft(c: P.Color, alpha: float) -> P.Color:
        return (*c[:3], alpha)

    hover = P.over(soft(on_accent, 0.15), accent)
    colors = {
        "foreground": text, "disabledForeground": soft(muted, 0.6), "descriptionForeground": muted, "errorForeground": bad,
        "icon.foreground": muted, "focusBorder": focus, "selection.background": soft(accent, 0.4),
        "textLink.foreground": focus, "textLink.activeForeground": focus, "textCodeBlock.background": P.ink(t, 0.07),
        "textPreformat.foreground": focus, "textPreformat.background": P.ink(t, 0.07), "textSeparator.foreground": line,
        "textBlockQuote.background": P.ink(t, 0.04), "textBlockQuote.border": accent,
        "button.background": accent, "button.foreground": on_accent, "button.hoverBackground": hover, "button.border": clear,
        "button.secondaryBackground": P.ink(t, 0.13), "button.secondaryForeground": text,
        "button.secondaryHoverBackground": P.ink(t, 0.2), "button.secondaryBorder": clear,
        "checkbox.background": field, "checkbox.border": P.ink(t, 0.2), "checkbox.foreground": text,
        "dropdown.background": field, "dropdown.border": clear, "dropdown.foreground": text, "dropdown.listBackground": popup,
        "input.background": field, "input.border": clear, "input.foreground": text, "input.placeholderForeground": muted,
        "inputOption.activeBackground": t["accent-soft"], "inputOption.activeForeground": text, "inputOption.activeBorder": accent,
        "scrollbar.shadow": clear, "scrollbarSlider.background": P.ink(t, 0.16),
        "scrollbarSlider.hoverBackground": P.ink(t, 0.28), "scrollbarSlider.activeBackground": P.ink(t, 0.36),
        "minimapSlider.background": P.ink(t, 0.08), "minimapSlider.hoverBackground": P.ink(t, 0.13), "minimapSlider.activeBackground": P.ink(t, 0.18),
        "badge.background": accent, "badge.foreground": on_accent, "progressBar.background": focus,
        "list.activeSelectionBackground": accent, "list.activeSelectionForeground": on_accent, "list.activeSelectionIconForeground": on_accent,
        "list.inactiveSelectionBackground": P.ink(t, 0.13), "list.inactiveSelectionForeground": text,
        "list.hoverBackground": P.ink(t, 0.07), "list.hoverForeground": text, "list.focusOutline": focus, "list.dropBackground": t["accent-soft"],
        "list.highlightForeground": focus, "list.focusHighlightForeground": on_accent, "list.errorForeground": bad, "list.warningForeground": warn,
        "tree.indentGuidesStroke": P.ink(t, 0.13), "toolbar.hoverBackground": P.ink(t, 0.1), "toolbar.activeBackground": P.ink(t, 0.16),
        # The frame is one colour, and only what is read or typed in differs from it.
        "titleBar.activeBackground": window, "titleBar.activeForeground": text, "titleBar.inactiveBackground": window,
        "titleBar.inactiveForeground": muted, "titleBar.border": clear,
        "activityBar.background": window, "activityBar.foreground": text, "activityBar.inactiveForeground": muted, "activityBar.border": clear,
        "activityBar.activeBorder": focus, "activityBarBadge.background": accent, "activityBarBadge.foreground": on_accent,
        "activityBarTop.foreground": text, "activityBarTop.inactiveForeground": muted, "activityBarTop.activeBorder": focus,
        "sideBar.background": window, "sideBar.foreground": text, "sideBar.border": clear, "sideBarTitle.foreground": text,
        "sideBarSectionHeader.background": window, "sideBarSectionHeader.foreground": text, "sideBarSectionHeader.border": line,
        "statusBar.background": window, "statusBar.foreground": muted, "statusBar.border": clear, "statusBar.noFolderBackground": window,
        "statusBar.debuggingBackground": warn, "statusBar.debuggingForeground": window,
        "statusBarItem.hoverBackground": P.ink(t, 0.1), "statusBarItem.activeBackground": P.ink(t, 0.16),
        "statusBarItem.remoteBackground": accent, "statusBarItem.remoteForeground": on_accent,
        "panel.background": surface, "panel.border": line, "panelTitle.activeBorder": focus, "panelTitle.activeForeground": text,
        "panelTitle.inactiveForeground": muted,
        "editorGroup.border": line, "editorGroup.dropBackground": t["accent-soft"], "editorGroupHeader.tabsBackground": window,
        "editorGroupHeader.noTabsBackground": surface, "editorGroupHeader.tabsBorder": clear,
        "tab.activeBackground": surface, "tab.activeForeground": text, "tab.activeBorderTop": focus, "tab.activeBorder": clear,
        "tab.inactiveBackground": window, "tab.inactiveForeground": muted, "tab.hoverBackground": P.over(P.ink(t, 0.07), window),
        "tab.hoverForeground": text, "tab.border": clear, "tab.unfocusedActiveBorderTop": line,
        "breadcrumb.background": surface, "breadcrumb.foreground": muted, "breadcrumb.focusForeground": text,
        "breadcrumb.activeSelectionForeground": text, "breadcrumbPicker.background": popup,
        "commandCenter.background": P.ink(t, 0.07), "commandCenter.activeBackground": P.ink(t, 0.13), "commandCenter.foreground": text,
        "commandCenter.activeForeground": text, "commandCenter.border": clear, "commandCenter.activeBorder": clear,
        "menu.background": popup, "menu.foreground": text, "menu.border": line, "menu.separatorBackground": line,
        "menu.selectionBackground": t["accent-faint"], "menu.selectionForeground": text, "menu.selectionBorder": accent,
        "menubar.selectionBackground": P.ink(t, 0.1), "menubar.selectionForeground": text,
        "quickInput.background": popup, "quickInput.foreground": text, "quickInputTitle.background": popup,
        "quickInputList.focusBackground": accent, "quickInputList.focusForeground": on_accent, "quickInputList.focusIconForeground": on_accent,
        "pickerGroup.border": line, "pickerGroup.foreground": focus, "widget.border": line, "widget.shadow": (0.0, 0.0, 0.0, 0.3),
        "notifications.background": popup, "notifications.foreground": text, "notifications.border": line,
        "notificationCenterHeader.background": popup, "notificationToast.border": line, "notificationLink.foreground": focus,
        "notificationsErrorIcon.foreground": bad, "notificationsWarningIcon.foreground": warn, "notificationsInfoIcon.foreground": t["blue"],
        "editor.background": surface, "editor.foreground": text, "editorCursor.foreground": focus, "editorLineNumber.foreground": soft(muted, 0.6),
        "editorLineNumber.activeForeground": focus, "editor.lineHighlightBackground": P.ink(t, 0.04), "editor.lineHighlightBorder": clear,
        "editor.selectionBackground": soft(accent, 0.4), "editor.inactiveSelectionBackground": soft(accent, 0.22),
        "editor.selectionHighlightBackground": soft(accent, 0.2), "editor.wordHighlightBackground": soft(accent, 0.2),
        "editor.wordHighlightStrongBackground": soft(accent, 0.3), "editor.findMatchBackground": soft(warn, 0.45),
        "editor.findMatchHighlightBackground": soft(accent, 0.3), "editorLink.activeForeground": focus,
        "editorWhitespace.foreground": soft(muted, 0.35), "editorIndentGuide.background1": P.ink(t, 0.07),
        "editorIndentGuide.activeBackground1": P.ink(t, 0.22), "editorRuler.foreground": P.ink(t, 0.07), "editorCodeLens.foreground": muted,
        "editorBracketMatch.background": soft(focus, 0.2), "editorBracketMatch.border": clear, "editorGutter.background": surface,
        "editorStickyScroll.background": surface, "editorStickyScrollHover.background": P.over(P.ink(t, 0.07), surface),
        "editorWidget.background": popup, "editorWidget.foreground": text, "editorWidget.border": line,
        "editorSuggestWidget.background": popup, "editorSuggestWidget.border": line, "editorSuggestWidget.foreground": text,
        "editorSuggestWidget.highlightForeground": focus, "editorSuggestWidget.selectedBackground": P.ink(t, 0.13),
        "editorHoverWidget.background": popup, "editorHoverWidget.border": line, "editorInlayHint.background": P.ink(t, 0.05),
        "editorInlayHint.foreground": muted, "editorOverviewRuler.border": clear,
        "peekView.border": accent, "peekViewEditor.background": popup, "peekViewResult.background": popup, "peekViewTitle.background": popup,
        "peekViewResult.selectionBackground": accent, "peekViewResult.selectionForeground": on_accent,
        "editorError.foreground": bad, "editorWarning.foreground": warn, "editorInfo.foreground": t["blue"],
        "editorGutter.addedBackground": good, "editorGutter.modifiedBackground": warn, "editorGutter.deletedBackground": bad,
        "diffEditor.insertedTextBackground": soft(good, 0.25), "diffEditor.removedTextBackground": soft(bad, 0.25),
        "diffEditor.insertedLineBackground": soft(good, 0.12), "diffEditor.removedLineBackground": soft(bad, 0.12),
        "gitDecoration.addedResourceForeground": good, "gitDecoration.untrackedResourceForeground": good,
        "gitDecoration.modifiedResourceForeground": warn, "gitDecoration.stageModifiedResourceForeground": warn,
        "gitDecoration.deletedResourceForeground": bad, "gitDecoration.stageDeletedResourceForeground": bad,
        "gitDecoration.conflictingResourceForeground": t["violet"], "gitDecoration.ignoredResourceForeground": soft(muted, 0.6),
        "extensionButton.prominentBackground": accent, "extensionButton.prominentForeground": on_accent, "extensionButton.prominentHoverBackground": hover,
        "terminal.background": surface, "terminal.foreground": text, "terminalCursor.foreground": focus, "terminal.selectionBackground": soft(accent, 0.4),
        "terminal.border": line, "terminal.tab.activeBorder": focus, "chat.requestBubbleBackground": t["accent-soft"],
        "charts.foreground": text, "charts.lines": line, "charts.blue": t["blue"], "charts.red": bad, "charts.yellow": warn,
        "charts.green": good, "charts.purple": t["violet"],
    }
    for name, (normal, bright, _) in P.ansi(t).items():
        colors[f"terminal.ansi{name.title()}"] = normal
        colors[f"terminal.ansiBright{name.title()}"] = bright
    return colors


def theme(t: dict[str, P.Color], hue: float) -> str:
    role = _roles(t, hue)
    text, muted = t["text"], t["muted"]
    member = P.over((*role["keyword"][:3], 0.45), text)
    groups: list[tuple[P.Color, str, list[str]]] = [
        (P.over((*muted[:3], 0.85), t["surface"]), "italic", ["comment", "punctuation.definition.comment", "string.comment"]),
        (role["keyword"], "", ["keyword", "storage", "entity.name.tag", "variable.language", "support.type.property-name.json",
                               "punctuation.definition.heading", "meta.preprocessor"]),
        (muted, "", ["punctuation", "keyword.operator", "meta.brace"]),
        (role["function"], "", ["entity.name.function", "support.function", "meta.function-call.generic", "variable.function"]),
        (role["string"], "", ["string", "markup.inline.raw", "markup.inserted", "punctuation.definition.string"]),
        (role["type"], "", ["entity.name.type", "entity.name.class", "entity.name.namespace", "support.type", "support.class",
                            "entity.other.inherited-class", "entity.other.attribute-name", "storage.type.java", "storage.type.cs"]),
        (role["constant"], "", ["constant", "support.constant", "variable.other.constant", "variable.other.enummember",
                                "constant.character.escape", "string.regexp"]),
        (member, "", ["variable.parameter", "variable.other.property", "variable.other.object.property", "meta.object-literal.key",
                      "support.type.property-name"]),
        (text, "", ["variable", "variable.other.readwrite", "meta.embedded", "source"]),
        (role["function"], "bold", ["markup.heading", "entity.name.section"]),
        (text, "bold", ["markup.bold"]),
        (text, "italic", ["markup.italic"]),
        (t["focus"], "", ["markup.underline.link", "string.other.link"]),
        (t["negative"], "", ["markup.deleted", "invalid"]),
    ]
    tokens = [{"scope": scopes, "settings": {"foreground": hexa(c)} | ({"fontStyle": style} if style else {})}
              for c, style, scopes in groups]
    meaning = {"variable.readonly": role["constant"], "enumMember": role["constant"], "property": member, "parameter": member,
               "namespace": role["type"], "class": role["type"], "interface": role["type"], "enum": role["type"], "type": role["type"],
               "function": role["function"], "method": role["function"]}
    return json.dumps({"$schema": "vscode://schemas/color-theme", "name": f"{NAME} {'Light' if P.is_light(t) else 'Dark'}",
                       "type": "light" if P.is_light(t) else "dark", "semanticHighlighting": True,
                       "colors": {k: hexa(c) for k, c in _colors(t).items()}, "tokenColors": tokens,
                       "semanticTokenColors": {k: hexa(c) for k, c in meaning.items()}}, indent=2) + "\n"


def _register(extensions: pathlib.Path) -> None:
    """A running editor adds a new folder to this list, one that starts does not. Without
    the list, it makes one of all the folders."""
    known = extensions / "extensions.json"
    if known.is_file():
        entries = json.loads(known.read_text() or "[]")
        if all(e["identifier"]["id"] != "qdrnt.qdrnt-glass" for e in entries):
            where = {"$mid": 1, "path": str(extensions / FOLDER), "scheme": "file"}
            write(known, json.dumps([*entries, {"identifier": {"id": "qdrnt.qdrnt-glass"}, "version": MANIFEST["version"],
                                                "location": where, "relativeLocation": FOLDER}]))


def _turn_on(user: pathlib.Path) -> None:
    """At the top of the settings, which can have comments and are not read any further."""
    settings = user / "User" / "settings.json"
    text = settings.read_text() if settings.exists() else ""
    if "workbench.colorTheme" in text or "window.autoDetectColorScheme" in text or "{" not in (text or "{"):
        return
    ours = {"window.autoDetectColorScheme": True, "workbench.preferredDarkColorTheme": f"{NAME} Dark",
            "workbench.preferredLightColorTheme": f"{NAME} Light"}
    lines = "".join(f"    {json.dumps(k)}: {json.dumps(v)},\n" for k, v in ours.items())
    before, _, after = (text or "{}").partition("{")
    if before.strip():
        return  # a comment, and the brace may be in it
    if after.strip() == "}":
        lines = lines.rstrip(",\n")
    write(settings, f"{before}{{\n{lines}\n{after.lstrip(chr(10))}")


def apply(t: dict[str, P.Color], hue: float) -> None:
    for extensions, user, program in BUILDS:
        if not user.is_dir():
            continue
        new = not (extensions / FOLDER).is_dir()
        if new and not first_time(f"vscode-extension-{extensions.parent.name}"):
            continue  # they removed it
        # The editor looks into a new folder at once, so it gets there whole.
        folder = extensions / (f".{FOLDER}.partial" if new else FOLDER)
        write(folder / "package.json", json.dumps(MANIFEST, indent=2) + "\n")
        for name, tokens in variants(t, hue).items():
            write(folder / "themes" / f"{name}.json", theme(tokens, hue))
        if new:
            folder.rename(extensions / FOLDER)
            if not running(program):
                _register(extensions)
        if first_time(f"vscode-{user.parent.parent.name}-{user.name}"):
            _turn_on(user)
