"""The qdrnt Glass theme for Firefox and what is built from it: Zen, LibreWolf, Waterfox,
Floorp and Thunderbird.

It is one stylesheet in the profile's `chrome` folder, imported by `userChrome.css` for the
window and by `userContent.css` for the browser's own pages. It sets the variables these
apps have for themes and leaves their layout alone. Zen's window is frosted, because its
sidebar lies on the window itself. The others are opaque. A theme the user picked in
the browser, a Zen space with colours of its own and private windows keep their look.
"""
import configparser
import pathlib
import re

import qdrnt_palette as P

from .common import CONFIG, HOME, css_block, each, first_time, opaque, write

SHEET = "qdrnt-glass.css"
IMPORT = f'@import "{SHEET}";'
PREF = "toolkit.legacyUserProfileCustomizations.stylesheets"
FLATPAK = HOME / ".var/app"

# The window as the browser has it when no theme was picked in it
ROOT = ":root:not([lwtheme]):not([privatebrowsingmode])"
PILL = "999px"


def _shared(t: dict[str, P.Color]) -> dict[str, P.Color | str]:
    """What all of them have from Firefox's design system."""
    window, text = opaque(t, "window"), t["text"]
    hover = P.over((*t["on-accent"][:3], 0.15), t["accent"])
    return {
        "color-scheme": "light" if P.is_light(t) else "dark",
        "--color-accent-primary": t["accent"],
        "--color-accent-primary-hover": hover,
        "--color-accent-primary-active": hover,
        "--color-accent-primary-selected": t["accent"],
        "--text-color-accent-primary-selected": t["on-accent"],
        "--color-accent-attention": t["focus"],
        "--text-color": text,
        "--text-color-deemphasized": t["muted"],
        "--text-color-error": t["negative"],
        "--link-color": t["focus"],
        "--link-color-hover": t["focus"],
        "--link-color-active": t["focus"],
        "--focus-outline-color": t["focus"],
        "--background-color-canvas": window,
        "--background-color-box": opaque(t, "raised"),
        "--border-color": P.ink(t, 0.11),
        "--border-color-deemphasized": P.ink(t, 0.11),
        "--button-background-color-primary": t["accent"],
        "--button-background-color-primary-hover": hover,
        "--button-background-color-primary-active": hover,
        "--button-text-color": text,
        "--button-text-color-primary": t["on-accent"],
        "--button-text-color-primary-hover": t["on-accent"],
        "--button-text-color-primary-active": t["on-accent"],
        "--input-background-color": t["matte-control"],
        "--input-text-color": text,
    }


def _window(t: dict[str, P.Color]) -> dict[str, P.Color | str]:
    """The browser window's parts, in Firefox's names."""
    window, text = opaque(t, "window"), t["text"]
    return {
        "--toolbox-background-color": window,
        "--toolbox-background-color-inactive": window,
        "--toolbox-text-color": text,
        "--toolbox-text-color-inactive": t["muted"],
        "--toolbar-background-color": window,
        "--toolbar-text-color": text,
        "--toolbar-field-background-color": t["matte-control"],
        "--toolbar-field-background-color-focus": opaque(t, "glass"),
        "--toolbar-field-text-color": text,
        "--toolbar-field-text-color-focus": text,
        "--toolbarbutton-background-color-hover": t["raised"],
        "--toolbarbutton-background-color-active": t["control"],
        "--toolbarbutton-icon-fill": text,
        "--toolbarbutton-icon-fill-attention": t["focus"],
        "--tab-background-color": "transparent",
        "--tab-background-color-hover": t["raised"],
        "--tab-background-color-selected": P.ink(t, 0.13),
        "--tab-text-color-selected": text,
        "--tabs-navbar-separator-color": "transparent",
        "--chrome-content-separator-color": P.ink(t, 0.07),
        "--sidebar-background-color": window,
        "--sidebar-text-color": text,
        "--sidebar-border-color": P.ink(t, 0.07),
        "--urlbarview-background-color-hover": t["raised"],
        "--urlbarview-background-color-selected": t["accent-soft"],
        "--urlbarview-text-color-selected": text,
        "--urlbarview-text-color-secondary": t["muted"],
        "--urlbarview-text-color-action": t["focus"],
    }


def _document(url: str, *rules: str) -> str:
    return f'@-moz-document url-prefix("{url}") {{\n' + "\n".join(rules) + "}\n"


def _popups(t: dict[str, P.Color]) -> str:
    """Matte, because KWin cannot blur them, with a ring in a pill for the item that is
    pointed at, like the style's menus."""
    return css_block(":is(menupopup, panel)", {
        "color-scheme": "light" if P.is_light(t) else "dark",
        "--panel-background-color": opaque(t, "glass"),
        "--panel-text-color": t["text"],
        "--panel-border-color": P.ink(t, 0.11),
        "--panel-separator-color": P.ink(t, 0.11),
        "--panel-border-radius": "16px",
        "--menuitem-margin": "0 4px",
    }, True) + css_block("menupopup > :is(menu, menuitem)[_moz-menuactive]:not([disabled])", {
        "background-color": t["accent-faint"],
        "box-shadow": f"inset 0 0 0 1.5px {P.css(t['accent'])}",
        "color": t["text"],
        "border-radius": PILL,
    }, True)


def _pages(t: dict[str, P.Color], more: dict[str, P.Color | str] | None = None) -> str:
    """The browser's settings, new tab and the like. They do not know of the theme that was
    picked, so ask for it."""
    picked = '-moz-pref("extensions.activeThemeID"'
    return (f'@media (not {picked})) or {picked}, "default-theme@mozilla.org") {{\n'
            + _document("about:", css_block(":root:not(.private)", _shared(t) | (more or {}), True),
                        _popups(t)) + "}\n")


def firefox(t: dict[str, P.Color]) -> str:
    return _document("chrome:", css_block(ROOT, _shared(t) | _window(t), True), _popups(t)) + _pages(t)


def zen(t: dict[str, P.Color]) -> str:
    """Zen paints one background behind everything, which is the frost here. A space with
    colours of its own keeps them; what pops up is the same in every space."""
    text, glass = t["text"], opaque(t, "glass")
    plain = ROOT + "[zen-default-theme]"
    scheme = {"color-scheme": "light" if P.is_light(t) else "dark"}
    popups = {
        "--arrowpanel-background": glass,
        "--zen-dialog-background": glass,
        "--zen-colors-tertiary": opaque(t, "window"),
        "--zen-in-content-dialog-background": glass,
        "--zen-sidebar-notification-bg": opaque(t, "raised"),
        "--zen-colors-border": P.ink(t, 0.11),
        "--zen-colors-input-bg": t["matte-control"],
        "--in-content-page-background": opaque(t, "window"),
        "--in-content-primary-button-background": t["accent"],
        "--in-content-primary-button-text-color": t["on-accent"],
    }
    space = scheme | {
        "background": "transparent",
        "--zen-themed-toolbar-bg-transparent": "transparent",
        "--zen-primary-color": t["accent"],
        "--toolbox-textcolor": text,
        "--toolbar-color-scheme": scheme["color-scheme"],
    }
    frost = {"--zen-main-browser-background": t["window"], "--zen-main-browser-background-toolbar": t["window"]}
    shared = _shared(t)
    del shared["color-scheme"]
    return _document(
        "chrome:",
        css_block(ROOT, shared | _window(t) | popups, True),
        css_block(f"{ROOT} :is(panel, menupopup, #urlbar[breakout-extend])", scheme, True),
        css_block(plain, space, True),
        css_block(f"{plain} #browser", scheme, True),
        css_block(f"{plain} .zen-browser-generic-background", frost, True),
        # Zen greys an inactive window, which would hide the frost
        css_block(f"{plain} #zen-main-app-wrapper", {"background": "transparent"}, True),
        css_block(f"{ROOT} #urlbar[breakout-extend] .urlbar-background",
                  {"--zen-urlbar-background-base": glass, "--zen-urlbar-background-transparent": t["glass"]}, True),
        css_block(f"{ROOT} #urlbar[breakout-extend] .urlbarView-row[selected]",
                  {"--zen-selected-bg": t["accent"], "border-radius": PILL}, True),
        css_block(f"{ROOT} #urlbar[breakout-extend] .urlbarView-row[selected] *", {"color": t["on-accent"]}, True),
        css_block(f"{ROOT} :is(#tabbrowser-tabs, #urlbar:not([breakout-extend]))", {"--border-radius-medium": "18px"}, True),
        _popups(t)) + _pages(t)


def _mail(t: dict[str, P.Color]) -> dict[str, P.Color | str]:
    """Thunderbird's own variables, for its window and the panes in it."""
    window, text, muted = opaque(t, "window"), t["text"], t["muted"]
    raised, control, line = opaque(t, "raised"), opaque(t, "control"), P.ink(t, 0.11)
    return {
        "--layout-background-0": t["surface"],
        "--layout-background-1": window,
        "--layout-background-2": window,
        "--layout-background-3": raised,
        "--layout-background-4": control,
        "--layout-color-0": text,
        "--layout-color-1": text,
        "--layout-color-2": muted,
        "--layout-color-3": muted,
        "--layout-border-0": line,
        "--layout-border-1": line,
        "--layout-border-2": line,
        "--color-surface-base": window,
        "--color-surface-subtle": raised,
        "--color-surface-lower": t["surface"],
        "--color-surface-deep": t["base"],
        "--color-surface-raised": raised,
        "--color-surface-border": line,
        "--color-surface-border-intense": P.ink(t, 0.2),
        "--color-primary-soft": t["accent-soft"],
        # mostly text, icons and outlines; buttons have the accent through "selected-item"
        "--color-primary-default": t["focus"],
        "--color-primary-hover": t["focus"],
        "--color-primary-pressed": t["focus"],
        "--color-text-base": text,
        "--color-text-secondary": muted,
        "--color-text-muted": muted,
        "--color-text-brand": t["focus"],
        "--color-text-highlight": t["focus"],
        "--color-text-success": t["positive"],
        "--color-text-warning": t["neutral"],
        "--color-text-critical": t["negative"],
        "--selected-item-color": t["accent"],
        "--selected-item-text-color": t["on-accent"],
        "--button-border-radius": PILL,
        "--border-radius-medium": "8px",
        "--spaces-bg-color": window,
        "--spaces-bg-image": "none",
        "--search-bar-background": t["matte-control"],
        "--search-bar-focus-background": t["matte-control"],
        "--search-bar-border-color": "transparent",
    }


def thunderbird(t: dict[str, P.Color]) -> str:
    mail = _mail(t)
    toolbar = css_block(f"{ROOT} #navigation-toolbox", {"background-color": opaque(t, "window"), "color": t["text"]}, True)
    return (_document("chrome:", css_block(ROOT, _shared(t) | _window(t) | mail, True), toolbar, _popups(t))
            + _pages(t, mail))


# Each app's profile folders: in the home folder, in ~/.config, where Firefox has them since
# version 147, and in its Flatpak.
SHEETS = {
    firefox: [HOME / ".mozilla/firefox", CONFIG / "mozilla/firefox",
              *(FLATPAK / "org.mozilla.firefox" / d for d in (".mozilla/firefox", "config/mozilla/firefox")),
              HOME / ".librewolf", CONFIG / "librewolf/librewolf",
              *(FLATPAK / "io.gitlab.librewolf-community" / d for d in (".librewolf", "config/librewolf/librewolf")),
              HOME / ".waterfox", CONFIG / "waterfox",
              *(FLATPAK / "net.waterfox.waterfox" / d for d in (".waterfox", "config/waterfox")),
              HOME / ".floorp", CONFIG / "floorp",
              *(FLATPAK / "one.ablaze.floorp" / d for d in (".floorp", "config/floorp"))],
    zen: [HOME / ".zen", CONFIG / "zen", *(FLATPAK / "app.zen_browser.zen" / d for d in (".zen", "config/zen"))],
    thunderbird: [HOME / ".thunderbird", CONFIG / "thunderbird",
                  *(FLATPAK / "org.mozilla.Thunderbird" / d for d in (".thunderbird", "config/thunderbird"))],
}


def _profiles(root: pathlib.Path) -> list[pathlib.Path]:
    """The profiles that were used at least once."""
    ini = configparser.ConfigParser(interpolation=None, strict=False)
    ini.read(root / "profiles.ini")
    found = (root / ini[s]["Path"] for s in ini.sections() if "Path" in ini[s])  # an absolute one stays that
    return [p for p in found if (p / "prefs.js").is_file()]


def _allowed(profile: pathlib.Path) -> bool | None:
    """Whether the browser loads the user's stylesheets, None if nobody said."""
    said = [value for name in ("prefs.js", "user.js") if (profile / name).exists()
            for value in re.findall(rf'^user_pref\("{re.escape(PREF)}",\s*(\w+)\)', (profile / name).read_text(errors="replace"), re.M)]
    return said[-1] == "true" if said else None


def _turn_on(profile: pathlib.Path) -> None:
    """Import the sheet, above what the user has, so that theirs wins. Read at the next start."""
    sheets = [profile / "chrome" / name for name in ("userChrome.css", "userContent.css")]
    allowed = _allowed(profile)
    if allowed is False or allowed is None and any(s.exists() for s in sheets):
        return  # stylesheets of theirs that are off would come on with ours
    for sheet in sheets:
        text = sheet.read_text() if sheet.exists() else ""
        if SHEET not in text:
            write(sheet, f"{IMPORT}\n{text}")
    if allowed is None:
        user = profile / "user.js"
        text = user.read_text() if user.exists() else ""
        write(user, text + ("\n" if text and not text.endswith("\n") else "") + f'user_pref("{PREF}", true);\n')


def apply(t: dict[str, P.Color], hue: float) -> None:
    """The apps read their stylesheets when they start, so a running one keeps its colours."""
    for sheet, roots in SHEETS.items():
        def app(root: pathlib.Path) -> None:
            for profile in _profiles(root):
                write(profile / "chrome" / SHEET, sheet(t))
                if first_time(f"mozilla-{profile.name}"):
                    _turn_on(profile)

        each("mozilla", roots, app)
