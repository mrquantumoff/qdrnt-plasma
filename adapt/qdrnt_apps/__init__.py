"""The apps that get a qdrnt Glass theme of their own, one module for each.

A module has `apply(t, hue)`: `t` is `qdrnt_palette.tokens()`, light or dark, for `hue`.
It writes the theme if the app is there, and does nothing otherwise. Every wallpaper change
calls it, so it has to end up at the same files each time, and leave alone what the user
wrote. A new module is found on its own.
"""
import importlib
import pkgutil
import sys

import qdrnt_palette as P


def apply_all(t: dict[str, P.Color], hue: float) -> None:
    for module in pkgutil.iter_modules(__path__):
        if module.name == "common":
            continue
        try:
            importlib.import_module(f"{__name__}.{module.name}").apply(t, hue)
        except Exception as e:  # one app's odd files must not cost the others their colours
            print(f"qdrnt-adapt: {module.name}: {e!r}", file=sys.stderr, flush=True)
