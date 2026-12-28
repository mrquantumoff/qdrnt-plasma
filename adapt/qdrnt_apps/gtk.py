"""GTK apps: colours and shapes for libadwaita, and the GTK theme for all others.

GTK 3 apps and GTK 4 apps without libadwaita take the theme in gtk/, which is installed with
the rest and has its colours from the scheme, through kde-gtk-config. libadwaita ignores
themes. All it takes from outside is ~/.config/gtk-4.0/gtk.css, so its part is a file next
to that, with one line that imports it. kde-gtk-config rewrites gtk.css for its own import and
keeps every other line.

GTK reads all this when an app starts. When the desktop turns light or dark it reads the
import again, so that has both palettes, and a running app has the right one at once.
"""
import colorsys
import json
import os
import pathlib
import subprocess
import time

import qdrnt_palette as P

from .common import CONFIG, DATA, STATE, first_time, opaque, write

THEME = "qdrnt-glass"
FALLBACK_THEME = "Breeze"
IMPORT = "@import 'qdrnt.css';"

# The same as the style's, whatever the wallpaper
CREATE = P.from_hex(0x059669)
DESTROY = P.from_hex(0xb91c1c)
WHITE = P.from_hex(0xffffff)
BLACK = P.from_hex(0x000000)

# What the user's CSS says wins over what an app says about its own widgets, however exact
# that is. So there is little here, and a radius is half a button's height instead of a
# pill's: a large picture button must not become an ellipse.
RULES = """
:root {
    --accent-color: @accent_color; --destructive-color: @destructive_color; --success-color: @success_color;
    --warning-color: @warning_color; --error-color: @error_color;
    --active-toggle-bg-color: @qdrnt_toggle; --active-toggle-fg-color: @window_fg_color;
    --overview-bg-color: @sidebar_bg_color; --overview-fg-color: @window_fg_color; }
/* a window that is maximized or tiled keeps the 0 it has */
:root:not(.maximized):not(.fullscreen):not(.solid-csd):not(.tiled):not(.tiled-top):not(.tiled-right):not(.tiled-bottom):not(.tiled-left) {
    --window-radius: 22px; }

/* buttons and entries */
button, splitbutton, entry, spinbutton, menubutton.suggested-action, menubutton.opaque, popover.menu modelbutton,
popover.menu listview > row, popover.menu list > row, menubar > item, tabbar tab, toggle-group { border-radius: 17px; }
button.circular, button.pill, menubutton.circular, menubutton.pill, menubutton.pill > button { border-radius: 9999px; }
toggle-group > toggle { border-radius: 14px; }
button.text-button:not(.link):not(.flat) { font-weight: 800; }
stackswitcher { background-color: alpha(@window_fg_color, 0.07); border-radius: 17px; }
stackswitcher > button.text-button { background: transparent; font-weight: normal; box-shadow: none; }
stackswitcher > button.text-button:hover { background: alpha(@window_fg_color, 0.05); }
stackswitcher > button.text-button:checked { background: @qdrnt_toggle; }
columnview > header > button, treeview.view > header > button, bottom-sheet > sheet > stack > button,
entry.flat, spinbutton.flat, treeview entry, treeview spinbutton { border-radius: 0; }
/* the GTK theme has round ones */
spinbutton > button { border-radius: var(--qdrnt-spin, 0); }
spinbutton:not(.vertical) > button:last-child:dir(ltr), spinbutton:not(.vertical) > button:first-child:dir(rtl) {
    border-radius: var(--qdrnt-spin, 0 17px 17px 0); }
spinbutton.vertical > button:first-child { border-radius: 17px 17px 0 0; }
spinbutton.vertical > button:last-child { border-radius: 0 0 17px 17px; }
row.spin spinbutton > button.image-button:nth-child(n) { border-radius: 9999px; }
splitbutton > button:dir(ltr), splitbutton > menubutton > button:dir(rtl) { border-radius: 17px 0 0 17px; }
splitbutton > button:dir(rtl), splitbutton > menubutton > button:dir(ltr) { border-radius: 0 17px 17px 0; }
LINKED

/* emerald adds and confirms; what deletes says so once the pointer is on it */
.suggested-action { --accent-bg-color: @qdrnt_create; --accent-fg-color: white; }
button.destructive-action, .destructive-action > button { color: @window_fg_color; }
button.destructive-action:hover, .destructive-action > button:hover { background-color: @qdrnt_destroy; color: white; }
button.destructive-action:active, .destructive-action > button:active { background-color: mix(@qdrnt_destroy, black, 0.2); color: white; }

/* cards, sidebars and lists */
.card, button.card, menubutton.card > button, list.boxed-list, list.content, list.boxed-list-separate > row, frame { border-radius: 16px; }
list.boxed-list > row:first-child, list.content > row:first-child, list.boxed-list > row:first-child.expander row.header,
list.boxed-list-separate > row.expander row.header { border-top-left-radius: 16px; border-top-right-radius: 16px; }
list.boxed-list > row:last-child, list.content > row:last-child, list.boxed-list > row:last-child.expander:not(:checked) row.header,
list.boxed-list > row:last-child.expander:checked list.nested, list.boxed-list > row:last-child.expander:checked list.nested > row:last-child,
list.boxed-list-separate > row.expander:not(:checked) row.header, list.boxed-list-separate > row.expander:checked list.nested,
list.boxed-list-separate > row.expander:checked list.nested > row:last-child { border-bottom-left-radius: 16px; border-bottom-right-radius: 16px; }
flowbox > flowboxchild, gridview > child { border-radius: 12px; }
scrolledwindow.frame { border-radius: 14px; padding: 3px; background-color: @view_bg_color; }
notebook.frame { border-radius: 16px; }
notebook > stack { border-radius: 15px; }
notebook > header > tabs > tab { border-radius: 9999px; margin: 4px 2px; min-height: 24px; }
notebook > header > tabs > tab, notebook > header > tabs > tab:hover, notebook > header > tabs > tab:checked { box-shadow: none; }
notebook > header > tabs > tab:checked { background-color: @qdrnt_toggle; }
.sidebar-pane { margin: 6px; border-radius: 16px; box-shadow: inset 0 0 0 1px @qdrnt_rim; }
.navigation-sidebar > row { border-radius: 14px; }
.navigation-sidebar > row.activatable:hover, popover.menu modelbutton:hover, popover.menu modelbutton:selected,
popover.menu listview > row:hover, popover.menu list > row:hover {
    background-color: alpha(@accent_bg_color, 0.14); box-shadow: inset 0 0 0 1.5px alpha(@accent_bg_color, 0.8); }
.navigation-sidebar > row.activatable:selected, .navigation-sidebar > row.activatable:selected:hover {
    background-color: @accent_bg_color; color: @accent_fg_color; box-shadow: none; }

/* menus and dialogs */
popover > contents { border-radius: 20px; box-shadow: 0 0 0 1px @qdrnt_rim, 0 4px 16px rgba(0, 0, 0, 0.25); }
.solid-csd popover > contents { border-radius: 0; }
tooltip.background { border-radius: 12px; background-color: @popover_bg_color; color: @popover_fg_color; border: 1px solid @qdrnt_rim; box-shadow: none; }
floating-sheet > sheet, dialog-host > dialog.alert sheet, window.messagedialog.csd:not(.solid-csd), window.dialog-window.alert.csd:not(.solid-csd) {
    border-radius: 22px; }
dialog-host > dialog.alert sheet .body-scrolled-window > viewport { border-radius: 22px 22px 0 0; }
bottom-sheet > sheet, bottom-sheet > sheet > outline, bottom-sheet > sheet > stack > widget { border-radius: 22px 22px 0 0; }

/* the brand gradient */
progressbar.horizontal > trough > progress { background-image: linear-gradient(to right, #10b981, #fbbf24 55%, #ea580c); }
progressbar.horizontal > trough > progress:dir(rtl) { background-image: linear-gradient(to left, #10b981, #fbbf24 55%, #ea580c); }
progressbar.vertical > trough > progress { background-image: linear-gradient(to top, #10b981, #fbbf24 55%, #ea580c); }
"""

GLYPHS = ("close", "down", "up", "restore")


def _linked() -> str:
    """Buttons and entries side by side share one outline, which only its ends round."""
    def each(place: str) -> str:
        return ", ".join([f"{place} > button{{}}", f"{place} > entry{{}}", f"{place} > spinbutton{{}}"]
                         + [f"{place} > {box}{{}} > button" for box in ("menubutton", "dropdown", "combobox", "colorbutton", "fontbutton", "tabbutton")]
                         + [f"{place} > combobox{{}} > box > button.combo"])
    row, column = each(".linked:not(.vertical):not(stackswitcher)"), each(".linked.vertical")
    return "\n".join(f"{selectors.replace('{}', state)} {{ {'; '.join(f'border-{corner}-radius: 0' for corner in corners)}; }}"
                     for selectors, state, corners in (
                         (row, ":not(:first-child):dir(ltr)", ("top-left", "bottom-left")),
                         (row, ":not(:last-child):dir(ltr)", ("top-right", "bottom-right")),
                         (row, ":not(:first-child):dir(rtl)", ("top-right", "bottom-right")),
                         (row, ":not(:last-child):dir(rtl)", ("top-left", "bottom-left")),
                         (column, ":not(:first-child)", ("top-left", "top-right")),
                         (column, ":not(:last-child)", ("bottom-left", "bottom-right"))))


def colours(t: dict[str, P.Color]) -> dict[str, P.Color]:
    """libadwaita's named colours. The window is the solid tint of our title bar, because GTK
    cannot blur what is behind it."""
    light = P.is_light(t)
    window, text, view = opaque(t, "window"), t["text"], opaque(t, "surface")
    group = opaque(t, "group")
    side = P.over(P.ink(t, 0.04), window)
    rim = P.ink(t, 0.08)
    shade = (*BLACK[:3], 0.07 if light else 0.2)

    def states(name: str, back: P.Color, plain: P.Color) -> dict[str, P.Color]:
        return {f"{name}_bg_color": back, f"{name}_fg_color": WHITE, f"{name}_color": plain}

    def surface(name: str, back: P.Color) -> dict[str, P.Color]:
        return {f"{name}_bg_color": back, f"{name}_fg_color": text}

    def pane(name: str, back: P.Color) -> dict[str, P.Color]:
        return surface(name, back) | {f"{name}_backdrop_color": back, f"{name}_shade_color": shade, f"{name}_border_color": rim}

    return {
        "accent_bg_color": t["accent"], "accent_fg_color": t["on-accent"], "accent_color": t["focus"],
        **states("destructive", DESTROY, t["negative"]),
        **states("error", DESTROY, t["negative"]),
        **states("success", CREATE, t["positive"]),
        "warning_bg_color": P.NEUTRAL, "warning_fg_color": (*BLACK[:3], 0.8), "warning_color": t["neutral"],
        **surface("window", window), **surface("view", view), **surface("dialog", window), **surface("thumbnail", side),
        **surface("card", group), "card_shade_color": rim,
        **surface("popover", window), "popover_shade_color": shade,
        **pane("headerbar", window), "headerbar_darker_shade_color": rim,
        **pane("sidebar", side), **pane("secondary_sidebar", window),
        "shade_color": shade, "scrollbar_outline_color": (*window[:3], 0.5),
        "qdrnt_rim": P.ink(t, 0.11), "qdrnt_toggle": P.ink(t, 0.13), "qdrnt_create": CREATE, "qdrnt_destroy": DESTROY,
    }


def both(t: dict[str, P.Color], hue: float) -> dict[str, dict[str, P.Color]]:
    """The palette for light and for dark. `t` is one of them, and from its colours follows
    the wallpaper's saturation, as far as `tokens` still tells it apart."""
    neutral, accent = (colorsys.rgb_to_hls(*t[token][:3])[2] for token in ("base", "accent"))
    sat = neutral / 0.55 if neutral < 0.274 else accent
    light = P.is_light(t)
    other = P.tokens(hue, sat, 0, light=not light)
    return {"light": t, "dark": other} if light else {"light": other, "dark": t}


def stylesheet(t: dict[str, P.Color], hue: float, controls: str = "") -> str:
    """qdrnt.css. The first palette is for a GTK older than 4.20, which has no @media."""
    def block(palette: dict[str, P.Color]) -> str:
        return "".join(f"@define-color {name} {P.css(c)};\n" for name, c in colours(palette).items())
    return ("/* qdrnt Glass for libadwaita, written by qdrnt-adapt on every wallpaper change */\n" + block(t)
            + "".join(f"@media (prefers-color-scheme: {mode}) {{\n{block(palette)}}}\n" for mode, palette in both(t, hue).items())
            + RULES.replace("LINKED", _linked()) + controls)


def import_line(there: bool) -> None:
    """Put our line first in gtk.css, so that the user's own rules come after and win, or take
    it out. The rest stays as it is."""
    file = CONFIG / "gtk-4.0" / "gtk.css"
    text = file.read_text() if file.exists() else ""
    if not text.strip():
        time.sleep(0.5)  # kde-gtk-config deletes the file just before it writes it again
        text = file.read_text() if file.exists() else ""
    lines = [line for line in text.splitlines() if line.strip() != IMPORT]
    new = "\n".join([IMPORT, *lines] if there else lines) + "\n"
    if new.strip() != text.strip():
        write(file, new)


def _gtk_config(method: str, *args: str) -> str | None:
    """Ask kde-gtk-config, which keeps GTK's settings in step wherever GTK looks for them.
    None if it is not there."""
    reply = subprocess.run(["busctl", "--user", "--json=short", "--timeout=5", "call", "org.kde.GtkConfig", "/GtkConfig",
                            "org.kde.GtkConfig", method, *args], capture_output=True, text=True, check=False)
    if reply.returncode:
        return None
    data = json.loads(reply.stdout or "{}").get("data", [""])
    return data[0] if data else ""


def installed() -> pathlib.Path | None:
    """Where the theme is. It imports Breeze's, from the same folder."""
    folders = os.environ.get("XDG_DATA_DIRS") or "/usr/local/share:/usr/share"
    themes = (root / "themes" for root in (DATA, *map(pathlib.Path, folders.split(":"))))
    return next((folder / THEME for folder in themes if (folder / THEME).is_dir() and (folder / FALLBACK_THEME).is_dir()), None)


def in_use() -> bool:
    """Whether the desktop is qdrnt Glass still, and not only its colours."""
    style = subprocess.run(["kreadconfig6", "--file", "kdeglobals", "--group", "KDE", "--key", "widgetStyle"],
                           capture_output=True, text=True, check=False)
    return style.stdout.strip().lower() == "qdrnt"


def apply(t: dict[str, P.Color], hue: float) -> None:
    """Give GTK apps the look, or take it from them if the user went back to another."""
    theme, folder, ours = _gtk_config("gtkTheme"), CONFIG / "gtk-4.0", installed()
    glyphs = {glyph: folder / f"qdrnt-{glyph}-symbolic.svg" for glyph in GLYPHS}
    if in_use():
        controls = ""
        if ours:  # the title bar's buttons are the theme's, copied because a Flatpak app does not see it
            for glyph, file in glyphs.items():
                write(file, (ours / "assets" / f"{glyph}-symbolic.svg").read_text())
            controls = (ours / "gtk-4.0" / "controls.css").read_text().replace("../assets/", "qdrnt-")
        write(folder / "qdrnt.css", stylesheet(t, hue, controls))
        import_line(True)
        if theme is not None and ours and first_time("gtk") and theme in ("", FALLBACK_THEME):
            _gtk_config("setGtkTheme", "s", THEME)
        return
    import_line(False)
    for file in (folder / "qdrnt.css", *glyphs.values()):
        file.unlink(missing_ok=True)
    if theme == THEME:
        _gtk_config("setGtkTheme", "s", FALLBACK_THEME)
        (STATE / "gtk").unlink(missing_ok=True)
