"""The qdrnt Glass theme for Telegram Desktop. The user picks the file once, in Settings →
Chat Settings → Choose from file. From then on Telegram watches it and follows. It lists only
the colours that Telegram does not take from another one, and leaves out calls and the media
viewer, which are dark in every theme."""
import io
import pathlib
import struct
import zipfile
import zlib

import qdrnt_palette as P

from .common import DATA, HOME, hexa, opaque

FILE = "qdrnt-glass.tdesktop-theme"
FOLDERS = (DATA / "TelegramDesktop", HOME / ".var/app/org.telegram.desktop/data/TelegramDesktop")


def _chat(t: dict[str, P.Color]) -> P.Color:
    """What the messages lie on: darker than their bubbles in both variants."""
    return t["base"] if P.is_light(t) else t["surface"]


def palette(t: dict[str, P.Color]) -> dict[str, P.Color]:
    light = P.is_light(t)
    window, text, muted = opaque(t, "window"), t["text"], t["muted"]
    accent, on_accent, focus = t["accent"], t["on-accent"], t["focus"]
    good, bad, warn = t["positive"], t["negative"], t["neutral"]
    clear = (*window[:3], 0.0)

    def on(alpha: float, below: P.Color = window) -> P.Color:
        return P.over(P.ink(t, alpha), below)

    def tint(color: P.Color, alpha: float, below: P.Color = window) -> P.Color:
        return P.over((*color[:3], alpha), below)

    hover = tint(on_accent, 0.15, accent)
    received = t["surface"] if light else on(0.05)
    sent = tint(accent, 0.22 if light else 0.38)
    # the number on a muted chat's badge has the colour of the one on the accent
    badge = max(on(0.25), muted, key=lambda c: P.contrast(c, on_accent))
    button = {"Primary": accent, "Danger": P.from_hex(0xdc2626), "Success": P.from_hex(0x059669)}
    colours = {
        "windowBg": window, "windowFg": text, "windowBgOver": on(0.07), "windowBgRipple": on(0.13),
        "windowSubTextFg": muted, "windowSubTextFgOver": muted, "windowBoldFg": text, "windowBoldFgOver": text,
        "windowBgActive": accent, "windowFgActive": on_accent, "windowActiveTextFg": focus,
        "windowShadowFgFallback": window, "shadowFg": P.ink(t, 0.11),
        "activeButtonBgOver": hover, "activeButtonBgRipple": tint(on_accent, 0.25, accent),
        "activeButtonSecondaryFg": tint(on_accent, 0.8, accent), "activeLineFg": focus, "activeLineFgError": bad,
        "lightButtonBgOver": tint(accent, 0.12), "lightButtonBgRipple": tint(accent, 0.25),
        "attentionButtonFg": bad, "attentionButtonFgOver": bad,
        "attentionButtonBgOver": tint(bad, 0.12), "attentionButtonBgRipple": tint(bad, 0.2),
        "menuIconFg": muted, "menuIconFgOver": text, "menuSubmenuArrowFg": muted, "menuFgDisabled": on(0.35),
        "menuSeparatorFg": on(0.11), "menuBg": opaque(t, "glass"),
        "scrollBarBg": P.ink(t, 0.3), "scrollBarBgOver": P.ink(t, 0.45), "scrollBg": clear, "scrollBgOver": P.ink(t, 0.08),
        "historyScrollBarBg": P.ink(t, 0.3), "historyScrollBarBgOver": P.ink(t, 0.45),
        "historyScrollBg": clear, "historyScrollBgOver": P.ink(t, 0.08),
        "smallCloseIconFg": muted, "smallCloseIconFgOver": text, "placeholderFgActive": muted,
        "inputBorderFg": on(0.2), "filterInputBorderFg": focus, "filterInputInactiveBg": t["matte-control"],
        "filterInputActiveBg": t["matte-control"], "checkboxFg": muted, "sliderBgInactive": on(0.2),
        "tooltipBg": opaque(t, "glass"), "tooltipFg": text, "tooltipBorderFg": on(0.11),
        "titleShadow": clear, "titleButtonFg": muted, "titleButtonBgOver": on(0.13), "titleButtonFgOver": text,
        "titleButtonCloseBgOver": P.from_hex(0xdc2626), "titleFg": muted, "titleFgActive": text,
        "boxTextFgGood": good, "secretChatFg": good, "boxTextFgError": bad, "boxTitleFg": text, "boxTitleAdditionalFg": muted,
        "paymentsTipActive": P.from_hex(0x059669),
        "introCoverTopBg": tint((0.0, 0.0, 0.0), 0.35, accent), "introCoverBottomBg": accent, "introCoverIconsFg": hover,
        "introCoverPlaneTrace": (1.0, 1.0, 1.0, 0.25),
        "dialogsDraftFg": bad, "dialogsSendingIconFg": muted, "dialogsSentIconFg": focus, "dialogsSentIconFgOver": focus,
        "dialogsUnreadBgMuted": badge, "dialogsBgActive": accent, "dialogsDraftFgActive": tint(on_accent, 0.8, accent),
        "dialogsSendingIconFgActive": tint(on_accent, 0.6, accent), "dialogsOnlineBadgeFgActive": on_accent,
        "dialogsArchiveFg": text, "dialogsArchiveFgOver": text, "dialogsOnlineBadgeFg": good,
        "emojiIconFg": muted, "emojiSubIconFgActive": text, "emojiPanCategories": window,
        "emojiPanHeaderBg": (*window[:3], 0.95), "stickerPreviewBg": (*t["base"][:3], 0.7),
        "historyOutIconFg": focus, "historyOutIconFgSelected": text, "historySendingOutIconFg": muted, "historySendingInIconFg": muted,
        "historyCallArrowInFg": good, "historyCallArrowInFgSelected": text,
        "historyUnreadBarBg": window, "historyUnreadBarFg": focus,
        "msgInBg": received, "msgInBgSelected": tint(accent, 0.45, received), "msgOutBg": sent, "msgOutBgSelected": tint(accent, 0.6),
        "msgSelectOverlay": (*accent[:3], 0.3), "msgStickerOverlay": (*accent[:3], 0.5),
        "msgOutServiceFg": focus, "msgOutServiceFgSelected": text, "msgOutReplyBarColor": focus,
        "msgInDateFg": muted, "msgInDateFgSelected": text, "msgOutDateFg": P.over((*text[:3], 0.65), sent), "msgOutDateFgSelected": text,
        "msgServiceBg": (*on(0.1, _chat(t))[:3], 0.9), "msgServiceBgSelected": tint(accent, 0.45, _chat(t)), "msgServiceFg": text,
        "msgInMonoFg": t["cyan"], "msgOutMonoFg": t["cyan"],
        "msgFileThumbLinkOutFg": focus, "msgFileThumbLinkOutFgSelected": text,
        "msgFileInBgOver": hover, "msgFileInBgSelected": accent, "msgFileOutBg": accent, "msgFileOutBgSelected": accent,
        "historyFileInIconFg": on_accent, "historyFileInIconFgSelected": on_accent,
        "historyFileOutIconFg": on_accent, "historyFileOutIconFgSelected": on_accent,
        "historyFileThumbIconFg": P.from_hex(0xffffff), "historyFileThumbIconFgSelected": P.from_hex(0xffffff),
        "msgFile1Bg": accent, "msgFile1BgDark": accent, "msgFile1BgOver": hover, "msgFile1BgSelected": accent,
        "msgWaveformInActive": focus, "msgWaveformInActiveSelected": text, "msgWaveformInInactive": on(0.25), "msgWaveformInInactiveSelected": muted,
        "msgWaveformOutActive": focus, "msgWaveformOutActiveSelected": text,
        "msgWaveformOutInactive": tint(focus, 0.4, sent), "msgWaveformOutInactiveSelected": muted,
        "msgBotKbOverBgAdd": P.ink(t, 0.1), "msgBotKbRippleBg": P.ink(t, 0.12),
        "toastBg": opaque(t, "glass"), "toastFg": text, "overviewPhotoSelectOverlay": (*accent[:3], 0.2),
        "profileStatusFgOver": muted, "mediaPlayerDisabledFg": tint(accent, 0.4),
        "historyPeer1NameFg": bad, "historyPeer2NameFg": good, "historyPeer3NameFg": warn, "historyPeer5NameFg": t["violet"],
        "historyPeer6NameFg": P.from_hex(0xbe185d if light else 0xf472b6), "historyPeer7NameFg": t["cyan"],
        "historyPeer8NameFg": P.from_hex(0xc2410c if light else 0xfb923c),
        "sideBarBg": _chat(t), "sideBarBgActive": on(0.13, _chat(t)), "sideBarBgRipple": on(0.2, _chat(t)),
        "sideBarTextFg": muted, "sideBarTextFgActive": focus, "sideBarIconFg": muted, "sideBarIconFgActive": focus,
        "sideBarBadgeBg": accent, "sideBarBadgeBgMuted": badge, "sideBarBadgeFg": on_accent,
        "rankAdminFg": good, "rankOwnerFg": t["violet"], "currencyFg": focus,
        "callArrowFg": good, "callArrowMissedFg": bad,
    }
    # bubbles without the pale edge that Telegram gives them
    colours |= {f"msg{side}Shadow{state}": clear for side in ("In", "Out") for state in ("", "Selected")}
    for kind, colour in button.items():
        colours[f"botKb{kind}Bg"] = (*colour[:3], 0.8)
        colours[f"botKbInline{kind}Bg"] = (*colour[:3], 0.7)
    return colours


def _png(c: P.Color, size: int = 64) -> bytes:
    """A square of one colour."""
    def chunk(kind: bytes, data: bytes) -> bytes:
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))
    row = b"\0" + bytes(round(v * 255) for v in c[:3]) * size
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(row * size)) + chunk(b"IEND", b""))


def theme(t: dict[str, P.Color]) -> bytes:
    colours = "".join(f"{name}: {hexa(c)};\n" for name, c in palette(t).items())
    packed = io.BytesIO()
    with zipfile.ZipFile(packed, "w") as z:
        # ZipInfo's own date, 1980, so that the same colours are the same file
        z.writestr(zipfile.ZipInfo("colors.tdesktop-theme"), colours)
        z.writestr(zipfile.ZipInfo("tiled.png"), _png(_chat(t)))
    return packed.getvalue()


def apply(t: dict[str, P.Color], hue: float) -> None:
    for folder in FOLDERS:
        if folder.is_dir():
            path, data = folder / FILE, theme(t)
            if not path.exists() or path.read_bytes() != data:
                partial = folder / f".{FILE}.partial"
                partial.write_bytes(data)
                partial.replace(path)
