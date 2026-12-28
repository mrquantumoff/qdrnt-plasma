"""Derive the qdrnt Glass palette from a wallpaper.

This is the reference for the algorithm the style and decoration will use.
There is no fixed slate: every neutral is a very dark, low-saturation shade
of the wallpaper's dominant hue, and the accent is that hue made vivid.
Only the semantic colours (positive emerald, destructive red) stay fixed.
"""
import colorsys
import math
import pathlib
import subprocess
import tempfile

# Quadrant's blue: the fallback for wallpapers with no clear colour.
FALLBACK_HUE = 221 / 360
FALLBACK_SAT = 0.83
ACCENT_L = 0.48
# Frost: the tint over the blurred backdrop. The rest of the recipe (blur,
# saturation, contrast, brightness) is KWin's, see README.
FROST_A = 0.75


def sample(path: pathlib.Path, size: int = 64) -> list[tuple[float, float, float]]:
    """The wallpaper as about size x size/aspect RGB pixels, each channel 0..1."""
    with tempfile.TemporaryDirectory() as tmp:
        ppm = pathlib.Path(tmp) / "s.ppm"
        subprocess.run(
            ["vips", "thumbnail", str(path), str(ppm), str(size)],
            check=True, capture_output=True,
        )
        data = ppm.read_bytes()
    # P6 header: magic, width, height, maxval, separated by whitespace, with
    # optional "#" comment lines (vips writes one).
    fields, pos = [], 0
    while len(fields) < 4:
        while data[pos:pos + 1].isspace() or data[pos:pos + 1] == b"#":
            if data[pos:pos + 1] == b"#":
                pos = data.index(b"\n", pos)
            pos += 1
        start = pos
        while not data[pos:pos + 1].isspace():
            pos += 1
        fields.append(data[start:pos])
    body = data[pos + 1:]
    return [(body[i] / 255, body[i + 1] / 255, body[i + 2] / 255) for i in range(0, len(body) - 2, 3)]


def luminance(rgb) -> float:
    def lin(c):
        return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4
    r, g, b = (lin(c) for c in rgb)
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def dominant(pixels) -> tuple[float, float, float]:
    """(hue, saturation, mean luminance). Hue is the most *visible* colour:
    pixels count by how vivid they are, so a small bright sunset outweighs a
    large dark wall."""
    bins = [0.0] * 36
    hls = []
    for rgb in pixels:
        h, l, s = colorsys.rgb_to_hls(*rgb)
        w = s * (1 - abs(2 * l - 1))  # chroma: 0 for greys, blacks and whites
        hls.append((h, s, w))
        bins[int(h * 36) % 36] += w
    mean_lum = sum(luminance(p) for p in pixels) / len(pixels)
    total = sum(bins)
    if total / len(pixels) < 0.02:
        return FALLBACK_HUE, FALLBACK_SAT, mean_lum
    smooth = [bins[i - 1] + 2 * bins[i] + bins[(i + 1) % 36] for i in range(36)]
    peak = (max(range(36), key=smooth.__getitem__) + 0.5) / 36
    x = y = sw = sat = 0.0
    for h, s, w in hls:
        d = abs(h - peak)
        if min(d, 1 - d) <= 1.5 / 36:
            x += w * math.cos(2 * math.pi * h)
            y += w * math.sin(2 * math.pi * h)
            sat += w * s
            sw += w
    hue = (math.atan2(y, x) / (2 * math.pi)) % 1
    return hue, sat / sw, mean_lum


Color = tuple[float, float, float, float]  # r, g, b, alpha, each 0..1

# Fixed semantic colours (see docs/concept.md), for a dark theme. Read them from the tokens
# instead, which have the shades for a light one too.
NEGATIVE: Color = (0xf8 / 255, 0x71 / 255, 0x71 / 255, 1.0)
NEUTRAL: Color = (0xfb / 255, 0xbf / 255, 0x24 / 255, 1.0)
POSITIVE: Color = (0x34 / 255, 0xd3 / 255, 0x99 / 255, 1.0)
BLUE: Color = (0x60 / 255, 0xa5 / 255, 0xfa / 255, 1.0)
VIOLET: Color = (0xa7 / 255, 0x8b / 255, 0xfa / 255, 1.0)
CYAN: Color = (0x22 / 255, 0xd3 / 255, 0xee / 255, 1.0)


DARK_SEMANTIC: dict[str, Color] = {"negative": NEGATIVE, "neutral": NEUTRAL, "positive": POSITIVE,
                                   "blue": BLUE, "violet": VIOLET, "cyan": CYAN}


def from_hex(value: int) -> Color:
    return (value >> 16) / 255, (value >> 8 & 255) / 255, (value & 255) / 255, 1.0


# The same roles in a light theme: each can be read (4.5:1) as text on its surfaces
LIGHT_SEMANTIC: dict[str, Color] = {name: from_hex(value) for name, value in {
    "negative": 0xb91c1c, "neutral": 0x92400e, "positive": 0x065f46,
    "blue": 0x1d4ed8, "violet": 0x6d28d9, "cyan": 0x155e75}.items()}

# Where the accent could be taken for the emerald of "create" or the red of "delete": the middle
# in degrees, and how far from it the accent has to stay. At these distances it is at least 0.07
# from their button fills in OKLab, three times what can be told apart side by side.
RESERVED_HUES = ((157, 24), (358, 22))


def hsla(h, s, l, a=1.0) -> Color:
    return (*colorsys.hls_to_rgb(h, l, s), a)


def css(c: Color) -> str:
    r, g, b = (round(v * 255) for v in c[:3])
    a = c[3]
    return "#%02x%02x%02x" % (r, g, b) if a >= 1 else "rgba(%d, %d, %d, %.2f)" % (r, g, b, a)


def over(top: Color, below: Color) -> Color:
    """`top` composited over an opaque `below`."""
    a = top[3]
    return (*(t * a + b * (1 - a) for t, b in zip(top[:3], below[:3])), 1.0)


def contrast(a: Color, b: Color) -> float:
    """WCAG contrast of two opaque colours."""
    light, dark = sorted((luminance(a[:3]), luminance(b[:3])), reverse=True)
    return (light + 0.05) / (dark + 0.05)


def accent_hue(hue: float) -> float:
    """The wallpaper's hue, or on a green or red wallpaper the nearest one that keeps clear of
    RESERVED_HUES. The hues around are moved a little less the further out they are, so similar
    wallpapers get similar accents; only in the very middle does it go one way or the other."""
    for middle, gap in RESERVED_HUES:
        reach = 1.6 * gap
        off = (hue * 360 - middle + 180) % 360 - 180
        if abs(off) < reach:
            return (middle + math.copysign(gap + abs(off) * (1 - gap / reach), off)) / 360 % 1
    return hue


def tokens(hue: float, sat: float, mean_lum: float, light: bool = False) -> dict[str, Color]:
    """The palette. "ink" is what overlays are made of, white on dark and dark on light: a
    theme that needs one more shade takes `ink(t, alpha)`, never white."""
    tint_sat = min(sat, 0.5) * 0.55          # neutrals lean toward the hue, never loud
    accent_sat = min(max(sat, 0.6), 0.85)
    vivid = accent_hue(hue)
    accent = hsla(vivid, accent_sat, ACCENT_L)
    # White text like macOS, unless it falls under 4.5:1 on a light accent.
    lum = luminance(accent[:3])
    white = (1.0, 1.0, 1.0, 1.0)
    on_accent = white if 1.05 / (lum + 0.05) >= 4.5 else (11 / 255, 13 / 255, 18 / 255, 1.0)
    shared = {
        "accent": accent,
        "accent-soft": hsla(vivid, accent_sat, ACCENT_L, 0.25),
        "accent-faint": hsla(vivid, accent_sat, ACCENT_L, 0.12),
        "on-accent": on_accent,
    }
    if light:
        base = hsla(hue, tint_sat, 0.90)
        focus_l = 0.45
        while contrast(hsla(vivid, accent_sat, focus_l), base) < 5.5:
            focus_l -= 0.01
        dark = hsla(hue, tint_sat, 0.12)
        return shared | LIGHT_SEMANTIC | {
            "base": base,
            "glass": hsla(hue, tint_sat, 0.95, FROST_A),
            "window": hsla(hue, tint_sat, 0.95, FROST_A),
            "surface": hsla(hue, tint_sat, 0.985),
            "group": hsla(hue, tint_sat, 0.975),
            "matte-control": hsla(hue, tint_sat * 0.8, 0.88),
            "ink": dark,
            "raised": (*dark[:3], 0.06),
            "control": (*dark[:3], 0.10),
            "text": hsla(hue, 0.2, 0.11),
            "muted": hsla(hue, 0.14, 0.25),  # 4.5:1 on frost over black
            "focus": hsla(vivid, accent_sat, focus_l),
        }
    return shared | DARK_SEMANTIC | {
        "base": hsla(hue, tint_sat, 0.10),
        # Frost, on popups and window chrome alike.
        "glass": hsla(hue, tint_sat, 0.14, FROST_A),
        "window": hsla(hue, tint_sat, 0.14, FROST_A),
        "surface": hsla(hue, tint_sat, 0.10),
        # Matte: what you read or type in.
        "group": hsla(hue, tint_sat, 0.105),
        "matte-control": hsla(hue, tint_sat * 0.8, 0.2),
        "ink": white,
        "raised": (1.0, 1.0, 1.0, 0.08),
        "control": (1.0, 1.0, 1.0, 0.13),
        "text": hsla(hue, 0.2, 0.97),
        "muted": hsla(hue, 0.14, 0.72),
        "focus": hsla(vivid, accent_sat, 0.72),
    }


def ink(t: dict[str, Color], alpha: float) -> Color:
    return (*t["ink"][:3], alpha)


def is_light(t: dict[str, Color]) -> bool:
    return luminance(t["base"][:3]) > luminance(t["text"][:3])


def ansi(t: dict[str, Color]) -> dict[str, tuple[Color, Color, Color]]:
    """The eight terminal colours in ANSI order, each as (normal, bright, dim). Bright black
    is what programs write comments and hints in, so it and the dim ones keep 3:1."""
    surface = t["surface"]
    grey, dim = (0.57, 0.8) if is_light(t) else (0.33, 0.75)
    normal = {
        "black": t["matte-control"], "red": t["negative"], "green": t["positive"], "yellow": t["neutral"],
        "blue": t["blue"], "magenta": t["violet"], "cyan": t["cyan"], "white": over((*t["text"][:3], 0.85), surface),
    }
    return {name: (c, over(ink(t, grey if name == "black" else 0.3), c), over((*c[:3], dim), surface))
            for name, c in normal.items()}


def derive(hue: float, sat: float, mean_lum: float) -> dict[str, str]:
    """The tokens as CSS colours, for the mockup."""
    return {k: css(v) for k, v in tokens(hue, sat, mean_lum).items()}


# Papirus folder colours and the hue each one is closest to.
FOLDER_HUES = {
    "red": 0, "deeporange": 14, "orange": 30, "yellow": 48, "green": 122,
    "teal": 174, "cyan": 187, "blue": 207, "indigo": 231, "violet": 262,
    "magenta": 291, "pink": 340,
}


def folder_color(hue: float, sat: float) -> str:
    """The Papirus folder colour (papirus-folders -C <name>) nearest the hue."""
    if sat < 0.15:
        return "grey"
    deg = hue * 360
    return min(FOLDER_HUES, key=lambda k: min(abs(deg - FOLDER_HUES[k]), 360 - abs(deg - FOLDER_HUES[k])))


def from_wallpaper(path: pathlib.Path) -> tuple[dict[str, str], tuple[float, float, float]]:
    found = dominant(sample(path))
    return derive(*found), found


def fallback() -> dict[str, str]:
    return derive(FALLBACK_HUE, FALLBACK_SAT, 0.08)
