"""The qdrnt Glass colour scheme for Vim and Neovim, on the terminal's own background.

Only a file for `:colorscheme qdrnt-glass`. It isn't turned on, because Vim stops loading its
defaults once there is a vimrc, and Neovim's config is a program.
"""
import pathlib
import shutil
import signal

import qdrnt_palette as P

from .common import CONFIG, DATA, HOME, hexa, opaque, reload, selected, selected_code, syntax, write


def theme(t: dict[str, P.Color], hue: float, nvim: bool) -> str:
    code = syntax(t, hue)
    base, text, muted = t["base"], t["text"], t["muted"]
    popup, bar, raised = opaque(t, "glass"), opaque(t, "control"), opaque(t, "raised")
    faint = P.over((*muted[:3], 0.75), t["surface"])
    line = P.over(P.ink(t, 0.2), opaque(t, "window"))
    choice = selected(t)
    accent, added, changed, removed = (P.over((*t[name][:3], 0.2), opaque(t, "window"))
                                       for name in ("focus", "positive", "blue", "negative"))
    # group: text, background, attributes
    groups: dict[str, tuple[P.Color | None, P.Color | None, str]] = {
        "Normal": (text, None, ""),
        "NormalFloat": (text, popup, ""),
        "FloatBorder": (line, popup, ""),
        "FloatTitle": (t["focus"], popup, "bold"),
        "Pmenu": (text, popup, ""),
        "PmenuSel": (text, choice, ""),
        "PmenuSbar": (None, raised, ""),
        "PmenuThumb": (None, muted, ""),
        "Cursor": (base, t["focus"], ""),
        "CursorLine": (None, raised, ""),
        "CursorColumn": (None, raised, ""),
        "ColorColumn": (None, raised, ""),
        "LineNr": (faint, None, ""),
        "CursorLineNr": (t["focus"], None, "bold"),
        "SignColumn": (muted, None, ""),
        "FoldColumn": (faint, None, ""),
        "Folded": (muted, raised, ""),
        "VertSplit": (line, None, ""),
        "WinSeparator": (line, None, ""),
        "StatusLine": (text, bar, ""),
        "StatusLineNC": (muted, raised, ""),
        "TabLine": (muted, raised, ""),
        "TabLineFill": (muted, raised, ""),
        "TabLineSel": (text, choice, "bold"),
        "WildMenu": (text, choice, ""),
        "Visual": (None, selected_code(t, hue), ""),
        "Search": (None, selected_code(t, hue, 0.3), ""),
        "IncSearch": (base, t["neutral"], ""),
        "CurSearch": (base, t["neutral"], ""),
        "MatchParen": (text, choice, "bold"),
        "NonText": (line, None, ""),
        "SpecialKey": (line, None, ""),
        "Conceal": (muted, None, ""),
        "EndOfBuffer": (line, None, ""),
        "Directory": (t["blue"], None, ""),
        "Title": (code["function"], None, "bold"),
        "Question": (t["positive"], None, ""),
        "MoreMsg": (t["positive"], None, ""),
        "ModeMsg": (muted, None, ""),
        "WarningMsg": (t["neutral"], None, ""),
        "ErrorMsg": (t["negative"], None, ""),
        "Comment": (code["comment"], None, "italic"),
        "Constant": (code["constant"], None, ""),
        "String": (code["string"], None, ""),
        "Identifier": (text, None, ""),
        "Function": (code["function"], None, ""),
        "Statement": (code["keyword"], None, ""),
        "Operator": (code["punctuation"], None, ""),
        "Delimiter": (code["punctuation"], None, ""),
        "PreProc": (code["keyword"], None, ""),
        "Type": (code["type"], None, ""),
        "Special": (code["constant"], None, ""),
        "Underlined": (t["focus"], None, "underline"),
        "Error": (t["negative"], None, ""),
        "Todo": (t["neutral"], None, "bold"),
        "Added": (t["positive"], None, ""),
        "Changed": (t["blue"], None, ""),
        "Removed": (t["negative"], None, ""),
        "DiffAdd": (None, added, ""),
        "DiffChange": (None, changed, ""),
        "DiffText": (None, accent, "bold"),
        "DiffDelete": (t["negative"], removed, ""),
    }
    curls = {"SpellBad": "negative", "SpellCap": "blue", "SpellRare": "violet", "SpellLocal": "cyan"}
    neovim = {
        "@variable": (text, None, ""),
        "@variable.parameter": (code["member"], None, ""),
        "@variable.member": (code["member"], None, ""),
        "@property": (code["member"], None, ""),
        "DiagnosticError": (t["negative"], None, ""),
        "DiagnosticWarn": (t["neutral"], None, ""),
        "DiagnosticInfo": (t["blue"], None, ""),
        "DiagnosticHint": (faint, None, ""),
        "DiagnosticOk": (t["positive"], None, ""),
    }

    def highlight(name: str, group: tuple[P.Color | None, P.Color | None, str]) -> str:
        fg, bg, attributes = group
        fg, bg = (hexa(c, alpha=False) if c else "NONE" for c in (fg, bg))
        return f"hi {name} guifg={fg} guibg={bg} gui={attributes or 'NONE'} cterm={attributes or 'NONE'}"

    shades = list(P.ansi(t).values())
    ansi = [hexa(shade[bright]) for bright in (0, 1) for shade in shades]
    return "\n".join([
        '" qdrnt Glass, written by qdrnt-adapt for the current wallpaper. It needs termguicolors:',
        '" without it, the terminal\'s own colours are right.',
        f"set background={'light' if P.is_light(t) else 'dark'}",
        "hi clear",
        'let g:colors_name = "qdrnt-glass"',
        "if !(has('gui_running') || &termguicolors)",
        "  finish",
        "endif",
        *(highlight(name, group) for name, group in groups.items()),
        *(f"hi {name} guifg=NONE guibg=NONE guisp={hexa(t[color])} gui=undercurl cterm=undercurl"
          for name, color in curls.items()),
        "if has('gui_running')",
        f"  hi Normal guibg={hexa(opaque(t, 'window'))}",
        "endif",
        *(highlight(name, group) for name, group in (neovim if nvim else {}).items()),
        *([f'let g:terminal_color_{i} = "{color}"' for i, color in enumerate(ansi)] if nvim
          else [f"let g:terminal_ansi_colors = {ansi}"]),
        '" qdrnt-adapt sends this signal when it has written a new version; Vim notices with the next key',
        "augroup qdrnt_glass",
        "  autocmd!",
        f"  autocmd {'Signal SIGUSR1' if nvim else 'SigUSR1 *'} ++nested "
        "if get(g:, 'colors_name', '') ==# 'qdrnt-glass' | colorscheme qdrnt-glass | redraw! | endif",
        "augroup END",
    ]) + "\n"


def apply(t: dict[str, P.Color], hue: float) -> None:
    vim: list[pathlib.Path] = []
    # Vim is everywhere; one that nobody has configured gets no folder either
    if (HOME / ".vim").is_dir() or (HOME / ".vimrc").exists():
        vim.append(HOME / ".vim")
    elif (CONFIG / "vim").is_dir():
        vim.append(CONFIG / "vim")
    # not in Neovim's config, which many clone from somewhere, into a folder that must be new
    nvim: list[pathlib.Path] = []
    if shutil.which("nvim") or (CONFIG / "nvim").is_dir():
        nvim.append(DATA / "nvim/site")
    if (HOME / ".var/app/io.neovim.nvim").is_dir():
        nvim.append(HOME / ".var/app/io.neovim.nvim/data/nvim/site")
    for program, folders in {"vim": vim, "nvim": nvim}.items():
        text = theme(t, hue, program == "nvim")
        if any([write(folder / "colors" / "qdrnt-glass.vim", text) for folder in folders]):
            reload(program, signal.SIGUSR1, on_terminal=True)
