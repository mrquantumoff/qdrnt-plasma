"""The qdrnt Glass colour scheme for micro.

In the terminal's own colours and on its background: an open micro cannot load a scheme
again, so with others a change to light would leave it white on white.
"""
import json

import qdrnt_palette as P

from .common import folders, turn_on, write

THEME = """# qdrnt Glass: the terminal's colours, which follow the wallpaper
color-link default "default"
color-link comment "italic brightblack"
color-link identifier "cyan"
color-link identifier.var "default"
color-link constant "magenta"
color-link constant.string "green"
color-link constant.string.url "underline green"
color-link statement "blue"
color-link preproc "blue"
color-link preproc.shebang "brightblack"
color-link type "yellow"
color-link type.keyword "blue"
color-link special "magenta"
color-link symbol "default"
color-link symbol.tag "blue"
color-link underlined "underline blue"
color-link error "red"
color-link todo "bold yellow"
color-link selection "default,brightblack"
color-link hlsearch "black,yellow"
color-link match-brace "bold default,brightblack"
color-link statusline "default,black"
color-link statusline.inactive "brightblack,black"
color-link tabbar "brightblack,black"
color-link tabbar.active "bold default,black"
color-link indent-char "black"
color-link line-number "brightblack"
color-link current-line-number "blue"
color-link cursor-line "black"
color-link color-column "black"
color-link gutter-info "blue"
color-link gutter-error "red"
color-link gutter-warning "yellow"
color-link diff-added "green"
color-link diff-modified "yellow"
color-link diff-deleted "red"
color-link scrollbar "brightblack"
color-link divider "brightblack"
color-link message "default"
color-link error-message "red"
color-link tab-error "red"
color-link trailingws "red"
"""


def _choose(text: str) -> str | None:
    settings = json.loads(text or "{}")
    if "colorscheme" in settings:
        return None
    if not settings:
        return '{\n    "colorscheme": "qdrnt-glass"\n}\n'
    return text.replace("{", '{\n    "colorscheme": "qdrnt-glass",', 1)


def apply(t: dict[str, P.Color], hue: float) -> None:
    for app, folder in folders("micro", "micro"):
        write(folder / "colorschemes" / "qdrnt-glass.micro", THEME)
        turn_on(app, folder / "settings.json", _choose)
