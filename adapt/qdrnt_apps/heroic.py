"""The qdrnt Glass theme for the Heroic Games Launcher: a stylesheet in the folder that its
settings name for custom themes. Heroic gives the page the file's name as a class."""
import json
import pathlib

import qdrnt_palette as P

from .common import CONFIG, HOME, css_block, each, first_time, opaque, running, write

FILE = "qdrnt-glass.css"
FOLDERS = (CONFIG / "heroic", HOME / ".var/app/com.heroicgameslauncher.hgl/config/heroic")


def theme(t: dict[str, P.Color]) -> str:
    window, text, muted, accent, focus = opaque(t, "window"), t["text"], t["muted"], t["accent"], t["focus"]
    raised, control = opaque(t, "raised"), opaque(t, "control")
    accent_hover = P.over((*t["on-accent"][:3], 0.15), accent)
    white = P.from_hex(0xffffff)
    create, delete = P.from_hex(0x047857), P.from_hex(0xdc2626)
    names = {
        "color-scheme": "light" if P.is_light(t) else "dark",
        "--accent": focus,
        "--accent-overlay": P.over(P.ink(t, 0.3), focus),
        "--background": window,
        "--background-darker": t["surface"],
        "--background-darker-80": (*t["surface"][:3], 0.8),
        "--background-lighter": control,
        "--background-light": raised,
        "--background-secondary": raised,
        "--body-background": window,
        "--current-background": window,
        "--gradient-body-background": window,
        "--input-background": t["matte-control"],
        "--modal-background": opaque(t, "glass"),
        "--modal-backdrop": (0.0, 0.0, 0.0, 0.5),
        "--modal-border": P.ink(t, 0.11),
        "--navbar-background": t["surface"],
        "--navbar-active-background": control,
        "--navbar-accent": text,
        "--navbar-active": text,
        "--navbar-inactive": muted,
        "--search-bar-background": t["matte-control"],
        "--search-bar-border": "transparent",
        "--divider": P.ink(t, 0.11),
        "--border-color": P.ink(t, 0.11),
        "--icons-background": raised,
        "--icon-disabled": P.over(P.ink(t, 0.35), window),
        "--action-icon": muted,
        "--action-icon-hover": text,
        "--action-icon-active": focus,
        "--text-default": text,
        "--text-primary": text,
        "--text-title": text,
        "--text-gametitle": text,
        "--text-secondary": muted,
        "--text-hover": focus,
        "--text-quartenary": muted,
        "--text-tertiary": t["on-accent"],
        "--text-log": t["neutral"],
        "--text-warning": t["neutral"],
        "--text-danger": t["negative"],
        "--link-highlight": focus,
        "--brand-primary": focus,
        "--primary": accent,
        "--primary-hover": accent_hover,
        "--primary-active": accent_hover,
        "--primary-button": accent,
        "--secondary": accent,
        "--secondary-button": accent,
        "--secondary-button-overlay": accent_hover,
        "--tertiary-button": control,
        "--install-button": accent,
        "--download-button": accent,
        "--download-button-overlay": accent_hover,
        "--play-button": create,
        "--success-button": create,
        "--success": t["positive"],
        "--success-hover": t["positive"],
        "--danger": t["negative"],
        "--danger-hover": t["negative"],
        "--cancel-button": t["negative"],
        "--status-success": t["positive"],
        "--status-warning": t["neutral"],
        "--status-danger": t["negative"],
        "--status-info": t["blue"],
        "--osk-background": window,
        "--osk-button-background": control,
        "--osk-button-border": P.ink(t, 0.11),
    }
    page = "body.qdrnt-glass"
    # "--accent" is for text and icons. What Heroic fills with it and writes on:
    filled = (".offline-message, .button:not(.outline, .is-link), [class^=discount]:is([class*='--active'], :hover), "
              ".discountFilters__toggleBadge, .discountFilters__chip")
    return "\n".join((
        css_block(page, names),
        css_block(f"{page} :is({filled})", {"--accent": accent, "--accent-overlay": accent_hover, "--brand-primary": accent}),
        css_block(f"{page} .alphabet-filter-button--active", {"--alphabet-filter-accent-color": accent}),
        css_block(f"{page} :is(.goToLibrary, .button.is-text)", {"color": t["on-accent"]}),
        css_block(f"{page} .button:is(.is-tertiary, .settings)", {"background": control, "color": text}),
        css_block(f"{page} .button.is-danger", {"background": delete, "color": white}),
        css_block(f"{page} :is(.button.is-success, .playIcon > span, .discountCard__badge)", {"background": create, "color": white}),
        css_block(f"{page} :is(.button, .goToLibrary, .SearchBar, .selectFieldWrapper select, .Sidebar__item, "
                  "input[type=text], .MuiInputBase-root:has(.MuiSelect-select))", {"border-radius": "999px"}),
        css_block(f"{page} :is(.Dialog__element, .MuiDialog-paper)", {"border-radius": "20px"}),
        css_block(f"{page} .setting.log-box", {"background-color": t["surface"], "border-radius": "12px"}),
        css_block(f"{page} .log-info", {"color": text}),
        css_block(f"{page} .log-error", {"color": t["negative"]}),
        css_block(f"{page} .log-warning", {"color": t["neutral"]}),
        css_block(f"{page} ::-webkit-scrollbar-thumb", {"background": P.ink(t, 0.3)}),
        css_block(f"{page} .button", {"font-weight": "800"}),
    ))


def _turn_on(folder: pathlib.Path) -> None:
    """Heroic lists the themes of one folder, and of none until the settings name one. It
    keeps its settings in memory, so not while it runs."""
    settings, chosen = folder / "config.json", folder / "store" / "config.json"
    if not (settings.is_file() and chosen.is_file()) or running("heroic", "heroic-games-launcher") or not first_time(f"heroic-{folder.parent.parent.name}"):
        return
    config, store = json.loads(settings.read_text()), json.loads(chosen.read_text())
    if config["defaultSettings"].get("customThemesPath"):
        return
    config["defaultSettings"]["customThemesPath"] = str(folder / "themes")
    write(settings, json.dumps(config, indent=2))
    if "theme" not in store:
        write(chosen, json.dumps(store | {"theme": FILE}, indent="\t"))


def _themes(folder: pathlib.Path) -> pathlib.Path:
    """The folder that the user named, if they did."""
    settings = folder / "config.json"
    named = json.loads(settings.read_text())["defaultSettings"].get("customThemesPath") if settings.is_file() else None
    return pathlib.Path(named) if named else folder / "themes"


def apply(t: dict[str, P.Color], hue: float) -> None:
    def client(folder: pathlib.Path) -> None:
        write(_themes(folder) / FILE, theme(t))
        _turn_on(folder)

    each("heroic", (folder for folder in FOLDERS if folder.is_dir()), client)
