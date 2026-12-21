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


def hsl(h, s, l, a=1.0) -> str:
    r, g, b = colorsys.hls_to_rgb(h, l, s)
    if a >= 1:
        return "#%02x%02x%02x" % (round(r * 255), round(g * 255), round(b * 255))
    return "rgba(%d, %d, %d, %.2f)" % (round(r * 255), round(g * 255), round(b * 255), a)


def derive(hue: float, sat: float, mean_lum: float) -> dict[str, str]:
    tint_sat = min(sat, 0.5) * 0.55          # neutrals lean toward the hue, never loud
    # Brighter wallpapers get denser glass, so text on it stays readable.
    # The blur is light (6 px), so the tint carries most of the readability.
    glass_a = min(max(0.55 + 0.6 * mean_lum, 0.55), 0.85)
    accent_sat = min(max(sat, 0.6), 0.85)
    accent_rgb = colorsys.hls_to_rgb(hue, ACCENT_L, accent_sat)
    # White text like macOS, unless it falls under 4.5:1 on a light accent.
    lum = luminance(accent_rgb)
    on_accent = "#ffffff" if 1.05 / (lum + 0.05) >= 4.5 else "#0b0d12"
    return {
        "base": hsl(hue, tint_sat, 0.10),
        "glass": hsl(hue, tint_sat, 0.12, glass_a),
        # Window chrome: mostly opaque over a light blur, denser on bright wallpapers.
        "window": hsl(hue, tint_sat, 0.13, min(0.8 + 0.3 * mean_lum, 0.92)),
        "surface": hsl(hue, tint_sat, 0.10),
        # Matte: what you read or type in.
        "group": hsl(hue, tint_sat, 0.105),
        "matte-control": hsl(hue, tint_sat * 0.8, 0.2),
        "raised": "rgba(255, 255, 255, 0.08)",
        "control": "rgba(255, 255, 255, 0.13)",
        "text": hsl(hue, 0.2, 0.97),
        "muted": hsl(hue, 0.14, 0.72),
        "accent": hsl(hue, accent_sat, ACCENT_L),
        "accent-soft": hsl(hue, accent_sat, ACCENT_L, 0.25),
        "accent-faint": hsl(hue, accent_sat, ACCENT_L, 0.12),
        "focus": hsl(hue, accent_sat, 0.72),
        "on-accent": on_accent,
    }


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
