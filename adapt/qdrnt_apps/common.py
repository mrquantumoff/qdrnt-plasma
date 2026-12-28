"""What the app modules share: where things are, and how a theme file is written."""
import colorsys
import os
import pathlib

import qdrnt_palette as P

NAME = "qdrnt Glass"
HOME = pathlib.Path.home()
CONFIG = pathlib.Path(os.environ.get("XDG_CONFIG_HOME", HOME / ".config"))
DATA = pathlib.Path(os.environ.get("XDG_DATA_HOME", HOME / ".local/share"))
STATE = pathlib.Path(os.environ.get("XDG_STATE_HOME", HOME / ".local/state")) / "qdrnt-adapt"


def hexa(c: P.Color, alpha: bool = True) -> str:
    """#rrggbb, or #rrggbbaa for a translucent colour."""
    return "#" + "".join(f"{round(v * 255):02x}" for v in (c if alpha and c[3] < 1 else c[:3]))


def opaque(t: dict[str, P.Color], token: str) -> P.Color:
    """A token as it looks on the window, for what cannot be translucent."""
    window = P.over(t["window"], t["base"])
    return window if token == "window" else P.over(t[token], window)


def variants(t: dict[str, P.Color], hue: float) -> dict[str, dict[str, P.Color]]:
    """The dark and the light palette of this wallpaper, for an app that goes from one to
    the other by itself."""
    saturation = colorsys.rgb_to_hls(*t["accent"][:3])[2]
    return {name: t if light == P.is_light(t) else P.tokens(hue, saturation, 0, light=light)
            for name, light in (("dark", False), ("light", True))}


def write(path: pathlib.Path, text: str, partial: pathlib.Path | None = None) -> bool:
    """Write a file whole, so that an app that watches it never sees half of one. Not at all
    if it is right already. `partial` is for apps that load anything new next to it."""
    if path.exists() and path.read_text(errors="replace") == text:
        return False
    path = path.resolve()  # a dotfile manager's symlink stays one
    path.parent.mkdir(parents=True, exist_ok=True)
    partial = partial or path.with_name(f".{path.name}.partial")
    partial.write_text(text)
    if path.exists():
        partial.chmod(path.stat().st_mode & 0o777)  # settings can be private
    partial.replace(path)
    return True


def css_block(selector: str, values: dict[str, P.Color | str], important: bool = False) -> str:
    """One CSS rule: colours or plain CSS values."""
    end = " !important;" if important else ";"
    lines = (f"  {k}: {v if isinstance(v, str) else P.css(v)}{end}" for k, v in values.items())
    return "\n".join([selector + " {", *lines, "}", ""])


def rgb(c: P.Color) -> str:
    """r,g,b as in KDE's files."""
    return ",".join(str(round(v * 255)) for v in c[:3])


def first_time(app: str) -> bool:
    """Whether this app's theme has yet to be turned on, true only once. A theme is turned on
    for the user at most once, and only if they have not picked another: what they choose
    afterwards stays."""
    mark = STATE / app
    if mark.exists():
        return False
    mark.parent.mkdir(parents=True, exist_ok=True)
    mark.touch()
    return True


def running(*names: str) -> bool:
    """Whether a program with one of these names runs, so has its settings in memory and
    would write them over ours. An Electron app may only be its folder's name in the arguments."""
    for proc in pathlib.Path("/proc").glob("[0-9]*"):
        try:
            args = (proc / "cmdline").read_text(errors="replace").split("\0")[:2]
        except OSError:  # it ended meanwhile
            continue
        if any(part in names for arg in args for part in pathlib.PurePath(arg).parts[-2:]):
            return True
    return False
