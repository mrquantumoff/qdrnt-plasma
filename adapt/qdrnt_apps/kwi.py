"""The qdrnt Glass colour scheme for Kwi, which reads Konsole's.

The scheme has no opacity for Kwi: that and the blur are settings of its own. A running Kwi
follows both the scheme's file and its settings.
"""
import pathlib
import shutil
import subprocess

import qdrnt_palette as P

from .common import CONFIG, DATA, HOME, STATE, first_time, write
from .konsole import scheme

FILE = "QdrntGlass.colorscheme"
FLATPAK = HOME / ".var/app/org.kde.kwi"


def _get(rc: str, key: str) -> str:
    """Through KConfig, which knows the system's defaults too."""
    return subprocess.run(["kreadconfig6", "--file", rc, "--group", "Appearance", "--key", key],
                          capture_output=True, text=True, check=False).stdout.strip()


def _set(rc: str, key: str, value: str) -> None:
    subprocess.run(["kwriteconfig6", "--notify", "--file", rc, "--group", "Appearance", "--key", key, value],
                   check=False, capture_output=True)


def _settings(app: str, rc: str, opacity: str) -> None:
    """Pick the scheme and the frost once, unless the user has picked something. The opacity
    then stays the theme's for as long as the user leaves it."""
    ours = STATE / f"{app}-opacity"
    if first_time(app):
        if not _get(rc, "ColorScheme"):
            _set(rc, "ColorScheme", f"konsole:{FILE}")
        if not _get(rc, "BackgroundOpacity") and not _get(rc, "BackgroundBlur"):
            _set(rc, "BackgroundBlur", "true")
            _set(rc, "BackgroundOpacity", opacity)
            write(ours, opacity)
    elif ours.exists() and ours.read_text() != opacity and _get(rc, "BackgroundOpacity") == ours.read_text():
        _set(rc, "BackgroundOpacity", opacity)
        write(ours, opacity)


def apply(t: dict[str, P.Color], hue: float) -> None:
    places: list[tuple[str, pathlib.Path, str]] = []
    if shutil.which("kwi") or (DATA / "kwi").is_dir() or (CONFIG / "kwiterminalrc").exists():
        places.append(("kwi", DATA, "kwiterminalrc"))
    if FLATPAK.is_dir():
        places.append(("kwi-flatpak", FLATPAK / "data", str(FLATPAK / "config/kwiterminalrc")))
    for app, data, rc in places:
        write(data / "konsole" / FILE, scheme(t))
        _settings(app, rc, f"{t['window'][3]:.2f}")
