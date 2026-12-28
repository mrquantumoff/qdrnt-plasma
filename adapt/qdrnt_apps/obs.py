"""The qdrnt Glass theme for OBS Studio (30.2 and newer): a variant of its own Yami theme,
which keeps up with OBS's widgets. OBS lays its preview over the window, so it is opaque."""
import pathlib

import qdrnt_palette as P

from .common import CONFIG, HOME, NAME, css_block, first_time, opaque, running, write

ID = "dev.qdrnt.glass"
FOLDERS = (CONFIG / "obs-studio", HOME / ".var/app/com.obsproject.Studio/config/obs-studio")


def theme(t: dict[str, P.Color]) -> str:
    light = P.is_light(t)
    window, text = opaque(t, "window"), t["text"]

    def ink(alpha: float) -> P.Color:
        return P.over(P.ink(t, alpha), window)

    accent = t["accent"]
    hover = P.over((*t["on-accent"][:3], 0.15), accent)
    # the icons are drawn for the parent's brightness
    meta = {"name": f"'{NAME}'", "id": f"'{ID}'", "extends": "'com.obsproject.Yami.Light'" if light else "'com.obsproject.Yami'",
            "author": "'qdrnt'", "dark": "'false'" if light else "'true'"}
    names = {
        # from borders down to what lies behind everything
        "--grey1": ink(0.32), "--grey2": ink(0.25), "--grey3": ink(0.18), "--grey4": ink(0.13),
        "--grey5": ink(0.07), "--grey6": t["surface"], "--grey7": window, "--grey8": t["base"],
        "--bg_window": window,
        "--bg_base": t["surface"],
        "--bg_preview": t["base"],
        "--primary": accent,
        "--primary_light": hover,
        "--primary_lighter": t["focus"],
        "--primary_dark": accent,
        "--primary_darker": accent,
        "--text": text,
        "--text_light": text,
        "--text_muted": t["muted"],
        "--text_disabled": ink(0.4),
        "--text_inactive": text,
        "--border_color": ink(0.11),
        "--border_radius": "8px",
        "--border_radius_large": "12px",
        # Qt draws a radius that is more than half the height as none at all
        "--qdrnt_pill": "calc(1px * var(--input_height_half))",
        "--input_bg": t["matte-control"],
        "--input_bg_hover": t["matte-control"],
        "--input_bg_focus": t["matte-control"],
        "--input_border_hover": ink(0.3),
        "--input_border_focus": t["focus"],
        "--button_bg": ink(0.13),
        "--button_bg_hover": ink(0.2),
        "--button_bg_down": ink(0.26),
        "--button_bg_disabled": ink(0.06),
        "--button_border_hover": ink(0.2),
        "--button_border_focus": t["focus"],
        "--scrollbar_bg": t["surface"],
        "--scrollbar_handle": ink(0.2),
        "--scrollbar_hover": ink(0.3),
        "--scrollbar_down": ink(0.36),
        "--scrollbar_border": ink(0.2),
        "--separator_hover": t["focus"],
        "--palette_highlightedText": t["on-accent"],
        "--palette_link": t["focus"],
        "--palette_linkVisited": t["focus"],
    }
    on_accent = {"color": t["on-accent"]}
    return "\n".join((
        css_block("@OBSThemeMeta", meta),
        css_block("@OBSThemeVars", names),
        css_block("QPushButton, QComboBox, QLineEdit, QSpinBox, QDoubleSpinBox", {"border-radius": "var(--qdrnt_pill)"}),
        css_block("QPushButton", {"font-weight": "800"}),
        css_block("QMenu", {"border-radius": "12px"}),
        css_block("QMenu::item:selected, QMenu::item:selected:hover",
                  {"background": P.over(t["accent-faint"], window), "border": f"1px solid {P.css(accent)}", "color": text}),
        css_block("QPushButton:checked, QTabBar::tab:selected, QListView::item:selected, QListWidget::item:selected, "
                  "QListView::item:selected:hover, QListWidget::item:selected:hover", on_accent),
    ))


def _turn_on(folder: pathlib.Path) -> None:
    """In user.ini, which OBS writes when it quits."""
    settings = folder / "user.ini"
    if not settings.is_file() or running("obs"):
        return
    text = settings.read_text(encoding="utf-8-sig")
    lines = text.splitlines()
    if any(line.startswith(("Theme=", "CurrentTheme")) for line in lines) or not first_time(f"obs-{folder.parent.parent.name}"):
        return
    if "[Appearance]" not in lines:
        lines += ["", "[Appearance]"]
    lines.insert(lines.index("[Appearance]") + 1, f"Theme={ID}")
    write(settings, "\n".join(lines) + "\n")


def apply(t: dict[str, P.Color], hue: float) -> None:
    for folder in FOLDERS:
        if folder.is_dir():
            write(folder / "themes" / "qdrnt_glass.ovt", theme(t))
            _turn_on(folder)
