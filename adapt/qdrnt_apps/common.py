"""What the app modules share: where things are, and how a theme file is written."""
import colorsys
import os
import pathlib
import shutil
import signal
from collections.abc import Callable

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
        shutil.copymode(path, partial)
    partial.replace(path)
    return True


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


def turn_on(app: str, path: pathlib.Path, edit: Callable[[str], str | None]) -> None:
    """Turn a theme on in the app's config file, once (see first_time). `edit` gets the file,
    empty if there is none, and gives it back with the theme on, or None if the user has a
    theme already."""
    if first_time(app):
        new = edit(path.read_bytes().decode() if path.exists() else "")
        if new is not None:
            write(path, new)


def folders(folder: str, program: str, flatpak: str | None = None) -> list[tuple[str, pathlib.Path]]:
    """The app's folders in ~/.config, each with a name for turn_on(): its own if it is
    installed or has been, and its Flatpak's."""
    found = []
    if shutil.which(program) or (CONFIG / folder).is_dir():
        found.append((program, CONFIG / folder))
    if flatpak and (HOME / ".var/app" / flatpak).is_dir():
        found.append((f"{program}-flatpak", HOME / ".var/app" / flatpak / "config" / folder))
    return found


def _process(pid: int) -> tuple[str, dict[str, str]]:
    """The name of the program it runs, and its status."""
    proc = pathlib.Path("/proc", str(pid))
    exe = os.readlink(proc / "exe").removesuffix(" (deleted)")  # updated while it runs
    status = (line.partition(":\t") for line in (proc / "status").read_text().splitlines())
    return pathlib.PurePath(exe).name, {key: value for key, _, value in status}


def running(program: str) -> list[int]:
    """The user's processes of exactly this program."""
    pids = []
    for proc in pathlib.Path("/proc").glob("[0-9]*"):
        try:
            if proc.stat().st_uid == os.getuid() and _process(int(proc.name))[0] == program:
                pids.append(int(proc.name))
        except OSError:  # it has ended, or isn't ours to look at
            pass
    return pids


# The terminals whose open windows follow the wallpaper
FOLLOWING = {"kwi", "alacritty", "kitty", "ghostty", "wezterm-gui", "zed-editor"}


def _in_following_terminal(pid: int) -> bool:
    while pid > 1:
        name, status = _process(pid)
        if name in FOLLOWING:
            return True
        pid = int(status["PPid"])
    return False


def reload(program: str, sig: signal.Signals, on_terminal: bool = False) -> None:
    """Make the running ones read their theme again, for a program with a signal for that.
    `on_terminal` is for those that use the terminal's background: in Konsole, which keeps
    its colours, a change to light would leave them dark on dark."""
    for pid in running(program):
        try:
            # the signal would end one that doesn't handle it, such as an older version
            handled = int(_process(pid)[1]["SigCgt"], 16) >> (sig - 1) & 1
            if handled and not (on_terminal and not _in_following_terminal(pid)):
                os.kill(pid, sig)
        except OSError:
            pass


# Code is coloured as in Zed's theme, light or dark
SKY, PINK = P.from_hex(0x38bdf8), P.from_hex(0xf472b6)
LIGHT_SKY, LIGHT_PINK = P.from_hex(0x0369a1), P.from_hex(0xbe185d)


def syntax(t: dict[str, P.Color], hue: float) -> dict[str, P.Color]:
    """One colour per role. Keywords take the wallpaper's hue, so the role whose own colour is
    nearest to that gives way to violet, unless violet is nearer still."""
    sky, pink = (LIGHT_SKY, LIGHT_PINK) if P.is_light(t) else (SKY, PINK)
    roles = {"function": sky, "string": t["positive"], "type": t["neutral"], "constant": pink}

    def distance(c: P.Color) -> float:
        d = abs(colorsys.rgb_to_hls(*c[:3])[0] - hue)
        return min(d, 1 - d)

    nearest = min(roles, key=lambda role: distance(roles[role]))
    if distance(roles[nearest]) < distance(t["violet"]):
        roles[nearest] = t["violet"]
    return roles | {
        "keyword": t["focus"],
        "member": P.over((*t["focus"][:3], 0.45), t["text"]),
        "text": t["text"],
        "punctuation": t["muted"],
        "comment": P.over((*t["muted"][:3], 0.85), t["surface"]),
    }


def selected(t: dict[str, P.Color], strength: float = 0.45) -> P.Color:
    """What selected text or the current row lies on, for what cannot be translucent."""
    return P.over((*t["accent"][:3], strength), opaque(t, "window"))
