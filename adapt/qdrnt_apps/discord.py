"""The qdrnt Glass theme for Discord's clients that load themes: Vencord and Vesktop,
Equicord and Equibop, and BetterDiscord. One stylesheet with the variables of Discord's own
design system, so it holds as long as those keep their names. Discord's own client loads none."""
import json
import pathlib

import qdrnt_palette as P

from .common import CONFIG, HOME, NAME, css_block, each, first_time, opaque, running, write

FILE = "qdrnt-glass.theme.css"
FLATPAK = HOME / ".var/app"
CONFIGS = (CONFIG, *(FLATPAK / app / "config" for app in
                     ("com.discordapp.Discord", "dev.vencord.Vesktop", "io.github.equicord.equibop")))
VENCORD = ("Vencord", "vesktop", "Equicord", "equibop")
# Any of them, as a program or as a folder of an Electron app
RUNNING = ("Discord", "discord", "vesktop", "vesktop.bin", "equibop", "equibop.bin")


def theme(t: dict[str, P.Color]) -> str:
    light = P.is_light(t)
    window, text, muted = opaque(t, "window"), t["text"], t["muted"]
    accent, on_accent, focus = t["accent"], t["on-accent"], t["focus"]
    raised, control, field, popup = opaque(t, "raised"), opaque(t, "control"), t["matte-control"], opaque(t, "glass")
    line = P.ink(t, 0.11)
    white, create, delete = P.from_hex(0xffffff), P.from_hex(0x047857), P.from_hex(0xdc2626)

    def shade(fill: P.Color, label: P.Color) -> tuple[P.Color, P.Color, P.Color]:
        """A button at rest, pointed at and pressed."""
        return fill, P.over((*label[:3], 0.15), fill), P.over((*label[:3], 0.25), fill)

    def feedback(name: str) -> P.Color:
        return (*t[name][:3], 0.18)

    names: dict[str, P.Color | str] = {
        "color-scheme": "light" if light else "dark",
        # from what lies behind everything up to menus
        "--background-base-lowest": window,
        "--background-base-lower": window,
        "--background-base-low": t["surface"],
        "--background-surface-high": popup,
        "--background-surface-higher": raised,
        "--background-surface-highest": control,
        "--app-frame-background": window,
        "--app-frame-border": line,
        "--home-background": t["surface"],
        "--chat-background-default": field,
        "--channeltextarea-background": field,
        "--modal-background": popup,
        "--modal-footer-background": popup,
        "--card-background-default": raised,
        "--background-code": t["base"],
        "--background-accent": control,
        "--background-brand": accent,
        "--background-mod-subtle": P.ink(t, 0.05),
        "--background-mod-muted": P.ink(t, 0.05),
        "--background-mod-normal": P.ink(t, 0.10),
        "--background-mod-strong": P.ink(t, 0.15),
        "--background-secondary-alt": raised,
        "--background-scrim": (0.0, 0.0, 0.0, 0.5),
        "--border-subtle": line,
        "--border-muted": P.ink(t, 0.07),
        "--border-normal": line,
        "--border-strong": P.ink(t, 0.2),
        "--border-focus": focus,
        "--text-default": text,
        "--text-strong": text,
        "--text-subtle": muted,
        "--text-muted": muted,
        "--text-link": focus,
        "--text-brand": focus,
        "--channels-default": muted,
        "--channel-icon": muted,
        "--channel-text-area-placeholder": muted,
        "--chat-text-muted": muted,
        "--icon-default": text,
        "--icon-strong": text,
        "--icon-subtle": muted,
        "--icon-muted": muted,
        "--icon-link": focus,
        "--interactive-text-default": muted,
        "--interactive-text-hover": text,
        "--interactive-text-active": text,
        "--interactive-icon-default": muted,
        "--interactive-icon-hover": text,
        "--interactive-icon-active": text,
        "--interactive-muted": P.ink(t, 0.35),
        "--interactive-background-hover": P.ink(t, 0.07),
        "--interactive-background-active": P.ink(t, 0.13),
        "--interactive-background-selected": P.ink(t, 0.13),
        "--control-icon-only-icon-default": muted,
        "--control-icon-only-icon-hover": text,
        "--control-icon-only-icon-active": text,
        "--control-icon-only-background-hover": P.ink(t, 0.08),
        "--control-icon-only-background-active": P.ink(t, 0.13),
        "--control-brand-foreground": focus,
        "--input-background-default": field,
        "--input-border-default": "transparent",
        "--input-border-hover": P.ink(t, 0.2),
        "--input-border-active": focus,
        "--input-border-error-default": t["negative"],
        "--input-text-default": text,
        "--input-placeholder-text-default": muted,
        "--input-icon-default": muted,
        "--message-background-hover": P.ink(t, 0.03),
        "--mention-background": t["accent-soft"],
        "--mention-foreground": focus,
        "--message-mentioned-background-default": t["accent-faint"],
        "--message-mentioned-background-hover": t["accent-soft"],
        "--message-reacted-background-default": t["accent-soft"],
        "--message-reacted-text-default": text,
        "--reaction-background-default": P.ink(t, 0.07),
        "--reaction-background-hover": P.ink(t, 0.13),
        "--reaction-background-reacted-default": t["accent-soft"],
        "--reaction-border-reacted-default": accent,
        "--reaction-text-default": text,
        "--reaction-text-reacted-default": text,
        "--badge-background-default": accent,
        "--badge-text-default": on_accent,
        "--badge-notification-background": delete,
        "--scrollbar-auto-thumb": P.ink(t, 0.25),
        "--scrollbar-auto-track": "transparent",
        "--scrollbar-thin-thumb": P.ink(t, 0.25),
        "--scrollbar-thin-track": "transparent",
        "--progressbar-indicator-background": accent,
        "--progressbar-track-background": control,
        "--slider-indicator-background": accent,
        "--slider-track-background": control,
        "--switch-background-default": control,
        "--switch-background-hover": control,
        "--switch-background-selected-default": accent,
        "--switch-background-selected-hover": accent,
        "--switch-thumb-background-default": white,
        "--switch-thumb-background-selected-default": on_accent,
        "--status-online": t["positive"],
        "--status-positive": t["positive"],
        "--status-speaking": t["positive"],
        "--status-warning": t["neutral"],
        "--status-danger": t["negative"],
        "--icon-status-online": t["positive"],
        "--icon-status-idle": t["neutral"],
        "--icon-status-dnd": t["negative"],
        "--icon-status-offline": muted,
        "--brand-500": accent,
    }
    for kind in ("checkbox", "radio"):
        names |= {f"--{kind}-background-default": "transparent", f"--{kind}-background-hover": P.ink(t, 0.08),
                  f"--{kind}-border-default": muted, f"--{kind}-border-hover": text,
                  f"--{kind}-background-selected-default": accent, f"--{kind}-background-selected-hover": accent,
                  f"--{kind}-border-selected-default": accent, f"--{kind}-border-selected-hover": accent}
    names |= {"--checkbox-icon-active": on_accent, "--radio-thumb-background-active": on_accent}
    for name, token in (("critical", "negative"), ("positive", "positive"), ("warning", "neutral"), ("info", "blue")):
        names |= {f"--text-feedback-{name}": t[token], f"--icon-feedback-{name}": t[token], f"--background-feedback-{name}": feedback(token)}
    for name, fill, label in (("primary", accent, on_accent), ("connect", create, white),
                              ("critical-primary", delete, white), ("secondary", control, text),
                              ("critical-secondary", control, t["negative"])):
        for state, colour in zip(("default", "hover", "active"), shade(fill, label)):
            names |= {f"--control-{name}-background-{state}": colour, f"--control-{name}-text-{state}": label,
                      f"--control-{name}-icon-{state}": label, f"--control-{name}-border-{state}": "transparent"}
    head = f"/**\n * @name {NAME}\n * @author qdrnt\n * @description Follows the colours of the wallpaper\n * @version 1.0.0\n */\n"
    # Someone's profile keeps the colours they picked for it. Class names end in a hash that
    # changes, so nothing hangs on them but round buttons, which are only that.
    return (head + css_block("body, .theme-dark:not(.custom-user-profile-theme), .theme-light:not(.custom-user-profile-theme)", names, True)
            + css_block("button[class*='button_'][class*='lookFilled_'], button[class*='button_'][class*='primary_'], "
                        "button[class*='button_'][class*='secondary_'], button[class*='button_'][class*='critical-primary_']",
                        {"border-radius": "999px", "font-weight": "700"}))


def _turn_on(folder: pathlib.Path) -> None:
    """In the client's settings, which it holds in memory while it runs."""
    if running(*RUNNING):
        return
    if folder.name == "BetterDiscord":
        for settings in folder.glob("data/*/themes.json"):
            states = json.loads(settings.read_text())
            if not any(states.values()) and first_time(f"discord-{folder.parent.parent.name}-BetterDiscord-{settings.parent.name}"):
                write(settings, json.dumps(states | {NAME: True}, indent=4))
        return
    settings = folder / "settings" / "settings.json"
    if not settings.is_file():
        return
    config = json.loads(settings.read_text())
    if not config.get("enabledThemes") and not config.get("themeLinks") and first_time(f"discord-{folder.parent.parent.name}-{folder.name}"):
        write(settings, json.dumps(config | {"enabledThemes": [FILE]}, indent=4))


def apply(t: dict[str, P.Color], hue: float) -> None:
    """The clients watch their folder, so a running one follows."""
    def client(folder: pathlib.Path) -> None:
        write(folder / "themes" / FILE, theme(t))
        _turn_on(folder)

    folders = (config / name for config in CONFIGS for name in (*VENCORD, "BetterDiscord"))
    each("discord", (folder for folder in folders if folder.is_dir()), client)
