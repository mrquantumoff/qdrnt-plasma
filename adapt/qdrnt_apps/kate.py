"""The qdrnt Glass colour themes for KDE's text editors: Kate, KWrite, KDevelop and what else
uses KSyntaxHighlighting.

They pick a theme by themselves: the one whose background and selection are the colour
scheme's, unless the user has chosen another. So those two have to be exactly that.
"""
import json
import shutil

import qdrnt_palette as P

from .common import DATA, HOME, NAME, hexa, opaque, syntax, variants, write

PROGRAMS = ("kate", "kwrite", "kdevelop")


def theme(t: dict[str, P.Color], hue: float) -> dict:
    code = syntax(t, hue)
    surface, text, muted = t["surface"], t["text"], t["muted"]
    red, amber, green, blue = t["negative"], t["neutral"], t["positive"], t["blue"]

    def on(color: P.Color, alpha: float) -> P.Color:
        return P.over((*color[:3], alpha), surface)

    plain, keyword, value = code["text"], code["keyword"], code["constant"]
    styles = {
        "Normal": plain, "Keyword": keyword, "Function": code["function"], "Variable": code["member"],
        "ControlFlow": keyword, "Operator": code["punctuation"], "BuiltIn": code["function"],
        "Extension": code["type"], "Preprocessor": keyword, "Attribute": code["type"], "Char": code["string"],
        "SpecialChar": value, "String": code["string"], "VerbatimString": code["string"], "SpecialString": value,
        "Import": keyword, "DataType": code["type"], "DecVal": value, "BaseN": value, "Float": value,
        "Constant": value, "Comment": code["comment"], "Documentation": code["comment"], "Annotation": code["type"],
        "CommentVar": muted, "RegionMarker": blue, "Information": blue, "Warning": amber, "Alert": red, "Error": red,
        "Others": code["string"],
    }
    more = {
        "ControlFlow": {"bold": True}, "Comment": {"italic": True}, "Documentation": {"italic": True},
        "Alert": {"bold": True, "background-color": hexa(on(red, 0.15))}, "Error": {"underline": True},
        "RegionMarker": {"background-color": hexa(on(blue, 0.12))},
    }
    return {
        "metadata": {"name": f"{NAME} {'Light' if P.is_light(t) else 'Dark'}", "revision": 1, "copyright": ["qdrnt"],
                     "license": "SPDX-License-Identifier: GPL-3.0-or-later"},
        "text-styles": {name: {"text-color": hexa(c), "selected-text-color": hexa(t["on-accent"]), **more.get(name, {})}
                        for name, c in styles.items()},
        "editor-colors": {name: hexa(c) for name, c in {
            "BackgroundColor": surface,
            "TextSelection": t["accent"],
            "CurrentLine": on(t["ink"], 0.05),
            "IconBorder": surface,
            "Separator": on(t["ink"], 0.07),
            "LineNumbers": on(muted, 0.7),
            "CurrentLineNumber": t["focus"],
            "BracketMatching": on(t["accent"], 0.45),
            "CodeFolding": on(t["accent"], 0.2),
            "SearchHighlight": on(t["accent"], 0.4),
            "ReplaceHighlight": on(green, 0.35),
            "IndentationLine": on(t["ink"], 0.1),
            "TabMarker": on(t["ink"], 0.2),
            "WordWrapMarker": on(t["ink"], 0.1),
            "ModifiedLines": amber,
            "SavedLines": green,
            "SpellChecking": red,
            "MarkBookmark": blue,
            "MarkBreakpointActive": red,
            "MarkBreakpointReached": amber,
            "MarkBreakpointDisabled": t["violet"],
            "MarkExecution": muted,
            "MarkWarning": amber,
            "MarkError": red,
            "TemplateBackground": opaque(t, "window"),
            "TemplatePlaceholder": on(green, 0.2),
            "TemplateFocusedPlaceholder": on(green, 0.35),
            "TemplateReadOnlyPlaceholder": on(red, 0.2),
        }.items()},
    }


def apply(t: dict[str, P.Color], hue: float) -> None:
    """An editor reads its themes when it starts. One that is open goes from the dark theme to
    the light one with the desktop, but finds none for a new wallpaper, and shows Breeze's
    until it starts again."""
    places = [DATA] if any(map(shutil.which, PROGRAMS)) else []
    places += [folder / "data" for name in PROGRAMS if (folder := HOME / ".var/app" / f"org.kde.{name}").is_dir()]
    for data in places:
        for name, tokens in variants(t, hue).items():
            write(data / "org.kde.syntax-highlighting" / "themes" / f"qdrnt-glass-{name}.theme",
                  json.dumps(theme(tokens, hue), indent=2) + "\n")
