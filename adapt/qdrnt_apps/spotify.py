"""The qdrnt Glass theme for Spotify, by way of Spicetify if that is there. Spicetify copies
a theme into Spotify's own files, so this only keeps the theme up to date: which one is
applied, and when, stays with the user."""
import qdrnt_palette as P

from .common import CONFIG, css_block, hexa, opaque, write

FOLDER = CONFIG / "spicetify/Themes/qdrnt-glass"


def colours(t: dict[str, P.Color]) -> str:
    window, muted, focus = opaque(t, "window"), t["muted"], t["focus"]
    names = {
        "text": t["text"],
        "subtext": muted,
        "main": t["surface"],
        "main-elevated": opaque(t, "glass"),
        "highlight": P.over(P.ink(t, 0.07), t["surface"]),
        "highlight-elevated": opaque(t, "control"),
        # also what Spotify writes with on its bright buttons
        "sidebar": window,
        "player": window,
        "card": opaque(t, "raised"),
        "shadow": (0.0, 0.0, 0.0, 1.0),
        "selected-row": t["text"],
        # both the round play button and the text of what is playing
        "button": focus,
        "button-active": P.over(P.ink(t, 0.2), focus),
        "button-disabled": P.over(P.ink(t, 0.3), window),
        "tab-active": opaque(t, "control"),
        "notification": t["accent"],
        "notification-error": P.from_hex(0xdc2626),
        "misc": muted,
    }
    return "[qdrnt]\n" + "".join(f"{name:<18} = {hexa(c)[1:]}\n" for name, c in names.items())


def theme(t: dict[str, P.Color]) -> str:
    """Class names as Spicetify maps them."""
    return "\n".join((
        css_block(":root", {"color-scheme": "light" if P.is_light(t) else "dark"}),
        css_block(".main-card-card, .main-entityHeader-image, .main-contextMenu-menu", {"border-radius": "16px"}, True),
        css_block(".main-contextMenu-menuItemButton, .main-rootlist-rootlistItem, .main-yourLibraryX-navLink, "
                  ".x-searchInput-searchInputInput", {"border-radius": "999px"}, True),
        css_block(".main-trackList-trackListRow", {"border-radius": "12px"}),
        # A cover's colour as a wash over the page, which the wallpaper has already tinted
        css_block(".main-entityHeader-backgroundColor, .main-actionBarBackground-background, .main-home-homeHeader", {"opacity": "0.35"}, True),
    ))


def apply(t: dict[str, P.Color], hue: float) -> None:
    if (CONFIG / "spicetify").is_dir():
        write(FOLDER / "color.ini", colours(t))
        write(FOLDER / "user.css", theme(t))
