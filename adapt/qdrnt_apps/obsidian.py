"""The qdrnt Glass theme for Obsidian, whose themes are in each vault: one stylesheet, dark
and light, made of the variables that Obsidian documents for themes."""
import hashlib
import json
import pathlib

import qdrnt_palette as P

from .common import CONFIG, HOME, NAME, STATE, css_block, each, first_time, opaque, running, variants, write

SETTINGS = (CONFIG / "obsidian/obsidian.json", HOME / ".var/app/md.obsidian.Obsidian/config/obsidian/obsidian.json")
MANIFEST = {"name": NAME, "version": "1.0.0", "minAppVersion": "1.0.0", "author": "qdrnt"}


def _names(t: dict[str, P.Color]) -> dict[str, P.Color | str]:
    window, popup, field = opaque(t, "window"), opaque(t, "glass"), t["matte-control"]
    text, muted, accent, focus = t["text"], t["muted"], t["accent"], t["focus"]
    line = P.ink(t, 0.11)
    colours = {"red": t["negative"], "orange": P.from_hex(0xc2410c if P.is_light(t) else 0xfb923c), "yellow": t["neutral"],
               "green": t["positive"], "cyan": t["cyan"], "blue": t["blue"], "purple": t["violet"],
               "pink": P.from_hex(0xbe185d if P.is_light(t) else 0xf472b6)}
    names: dict[str, P.Color | str] = {f"--color-{name}": c for name, c in colours.items()}
    names |= {f"--color-{name}-rgb": ", ".join(str(round(v * 255)) for v in c[:3]) for name, c in colours.items()}
    # Obsidian's scale of greys, from the page to the text
    names |= {f"--color-base-{step}": P.over(P.ink(t, a), t["surface"]) for step, a in
              (("05", 0.02), ("10", 0.03), ("20", 0.05), ("25", 0.07), ("30", 0.11), ("35", 0.16), ("40", 0.24), ("50", 0.36))}
    return names | {
        "--color-base-00": t["surface"],
        "--color-base-60": muted,
        "--color-base-70": muted,
        "--color-base-100": text,
        "--color-accent": accent,
        "--color-accent-1": focus,
        "--color-accent-2": focus,
        "--background-primary": t["surface"],
        "--background-primary-alt": P.over(P.ink(t, 0.04), t["surface"]),
        "--background-secondary": window,
        "--background-secondary-alt": window,
        "--background-modifier-border": line,
        "--background-modifier-border-hover": P.ink(t, 0.2),
        "--background-modifier-border-focus": focus,
        "--background-modifier-hover": P.ink(t, 0.07),
        "--background-modifier-active-hover": t["accent-soft"],
        "--background-modifier-form-field": field,
        "--background-modifier-error": P.from_hex(0xdc2626),
        "--background-modifier-error-hover": P.from_hex(0xb91c1c),
        "--background-modifier-success": P.from_hex(0x059669),
        "--titlebar-background": window,
        "--titlebar-background-focused": window,
        "--tab-container-background": window,
        "--divider-color": line,
        "--interactive-normal": P.ink(t, 0.13),
        "--interactive-hover": P.ink(t, 0.2),
        "--interactive-accent": accent,
        "--interactive-accent-hover": P.over((*t["on-accent"][:3], 0.15), accent),
        "--text-on-accent": t["on-accent"],
        "--text-normal": text,
        "--text-muted": muted,
        "--text-faint": P.over((*muted[:3], 0.7), window),
        "--text-accent": focus,
        "--text-accent-hover": focus,
        "--text-selection": (*accent[:3], 0.4),
        "--text-highlight-bg": (*P.from_hex(0xfbbf24)[:3], 0.35),
        "--text-error": t["negative"],
        "--text-success": t["positive"],
        "--text-warning": t["neutral"],
        "--menu-background": popup,
        "--modal-background": popup,
        "--prompt-background": popup,
        "--input-shadow": "none",
        "--input-shadow-hover": "none",
    }


def theme(t: dict[str, P.Color], hue: float) -> str:
    both = "".join(css_block(f".theme-{name}", _names(tokens)) for name, tokens in variants(t, hue).items())
    return both + css_block("body", {
        "--font-interface-theme": "Inter",
        "--button-radius": "999px",
        "--input-radius": "999px",
        "--search-input-radius": "999px",
        "--menu-radius": "16px",
        "--modal-radius": "20px",
        "--prompt-radius": "20px",
        "--nav-item-radius": "999px",
        "--callout-radius": "16px",
        "--code-radius": "12px",
    }) + css_block("button:not(.clickable-icon)", {"font-weight": "700"}) + css_block("textarea", {"border-radius": "12px"})


def _turn_on(vault: pathlib.Path) -> None:
    chosen = vault / ".obsidian/appearance.json"
    config = json.loads(chosen.read_text()) if chosen.is_file() else {}
    if (STATE / f"obsidian-{vault.name}").exists() and "cssTheme" in config:
        return  # the mark before 1.0. Two vaults can have one name
    mark = f"obsidian-{vault.name}-{hashlib.sha256(str(vault).encode()).hexdigest()[:8]}"
    if not running("obsidian") and not config.get("cssTheme") and first_time(mark):
        write(chosen, json.dumps(config | {"cssTheme": NAME}, indent=2))


def apply(t: dict[str, P.Color], hue: float) -> None:
    def apply_vault(vault: dict) -> None:
        path = pathlib.Path(vault["path"])
        if (path / ".obsidian").is_dir():
            folder = path / ".obsidian/themes" / NAME
            write(folder / "manifest.json", json.dumps(MANIFEST, indent=2) + "\n")
            write(folder / "theme.css", theme(t, hue))
            _turn_on(path)

    for settings in SETTINGS:
        if settings.is_file():
            each("obsidian", json.loads(settings.read_text()).get("vaults", {}).values(), apply_vault)
