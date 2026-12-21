#!/usr/bin/env python3
"""Generate the qdrnt Glass Plasma style (desktoptheme).

Every surface is a rounded frame filled with the colour scheme's
background, so the Plasma style follows the adaptive colour scheme that
qdrnt-adapt writes. Only the glass opacity is baked into the SVGs; pass
--glass to regenerate with another one (qdrnt-adapt does, into the user's
data folder).

    build-desktoptheme.py OUT_DIR [--glass 0.70]
"""

from __future__ import annotations

import argparse
import json
import pathlib

THEME_ID = "qdrnt-glass"

STYLE = """<style type="text/css" id="current-color-scheme">
  .ColorScheme-Text {{ color:#fcfcfc; stop-color:#fcfcfc; }}
  .ColorScheme-Background {{ color:#202326; stop-color:#202326; }}
  .ColorScheme-Highlight {{ color:#3daee9; stop-color:#3daee9; }}
</style>"""


def _tile(id_: str, x: float, y: float, w: float, h: float, body: str = "") -> str:
    # the invisible rect pins the element's bounds to its tile
    return (f'<g id="{id_}"><rect x="{x}" y="{y}" width="{w}" height="{h}" '
            f'fill="#000" fill-opacity="0"/>{body}</g>')


def _hint(id_: str, x: float, y: float, w: float, h: float) -> str:
    return f'<rect id="{id_}" x="{x}" y="{y}" width="{w}" height="{h}" fill="none"/>'


def frame(radius: float, alpha: float, margin: float, *, rim: float = 0.10,
          shadow: float = 0.0, shadow_alpha: float = 0.28, prefix: str = "",
          ox: float = 0.0, oy: float = 0.0) -> str:
    """The nine tiles of one rounded frame, plus margins and an optional shadow.

    Fill: the scheme background at `alpha`. Rim: a hairline in the text colour,
    brighter along the top, the way light catches the edge of glass."""
    r = radius
    c = 10.0  # centre/edge tile length
    x0, y0 = ox + max(shadow, 0) + 2, oy + max(shadow, 0) + 2
    fill = f'class="ColorScheme-Background" fill="currentColor" fill-opacity="{alpha:.3f}"'
    # rims are filled 1 px shapes, not strokes: strokes widen the element bounds
    rim_top = f'class="ColorScheme-Text" fill="currentColor" fill-opacity="{rim * 1.6:.3f}"'
    rim_side = f'class="ColorScheme-Text" fill="currentColor" fill-opacity="{rim:.3f}"'
    p = prefix
    out = []

    def corner(name: str, x: float, y: float, cx: float, cy: float, sx: int, sy: int, top: bool) -> str:
        # (cx, cy): the arc's centre; sx/sy: direction from the centre to the corner
        sweep = 0 if sx * sy < 0 else 1
        disc = (f'<path {fill} d="M{cx},{cy} L{cx + sx * r},{cy} '
                f'A{r},{r} 0 0 {sweep} {cx},{cy + sy * r} Z"/>')
        ri = r - 1
        ring = (f'<path {rim_top if top else rim_side} d="M{cx + sx * r},{cy} '
                f'A{r},{r} 0 0 {sweep} {cx},{cy + sy * r} L{cx},{cy + sy * ri} '
                f'A{ri},{ri} 0 0 {1 - sweep} {cx + sx * ri},{cy} Z"/>')
        return _tile(p + name, x, y, r, r, disc + (ring if rim else ""))

    X = (x0, x0 + r, x0 + r + c)       # column origins
    Y = (y0, y0 + r, y0 + r + c)       # row origins
    out.append(corner("topleft", X[0], Y[0], X[1], Y[1], -1, -1, True))
    out.append(corner("topright", X[2], Y[0], X[2], Y[1], +1, -1, True))
    out.append(corner("bottomleft", X[0], Y[2], X[1], Y[2], -1, +1, False))
    out.append(corner("bottomright", X[2], Y[2], X[2], Y[2], +1, +1, False))

    def edge(name: str, x: float, y: float, w: float, h: float, line: str | None) -> str:
        body = f'<rect {fill} x="{x}" y="{y}" width="{w}" height="{h}"/>'
        if line and rim:
            body += line
        return _tile(p + name, x, y, w, h, body)

    out.append(edge("top", X[1], Y[0], c, r, f'<rect {rim_top} x="{X[1]}" y="{Y[0]}" width="{c}" height="1"/>'))
    out.append(edge("bottom", X[1], Y[2], c, r, f'<rect {rim_side} x="{X[1]}" y="{Y[2] + r - 1}" width="{c}" height="1"/>'))
    out.append(edge("left", X[0], Y[1], r, c, f'<rect {rim_side} x="{X[0]}" y="{Y[1]}" width="1" height="{c}"/>'))
    out.append(edge("right", X[2], Y[1], r, c, f'<rect {rim_side} x="{X[2] + r - 1}" y="{Y[1]}" width="1" height="{c}"/>'))
    out.append(edge("center", X[1], Y[1], c, c, None))

    m = margin
    hx = x0 + 2 * r + c + 4
    # stretch edges instead of tiling them: tiled edges show seams
    out.append(_hint(p + "hint-stretch-borders", hx + 10, y0, 1, 1))
    out.append(_hint(p + "hint-top-margin", hx, y0, 1, m))
    out.append(_hint(p + "hint-bottom-margin", hx + 2, y0, 1, m))
    out.append(_hint(p + "hint-left-margin", hx, y0 + m + 2, m, 1))
    out.append(_hint(p + "hint-right-margin", hx, y0 + m + 4, m, 1))

    if shadow:
        out.extend(_shadow(shadow, shadow_alpha, r, ox, oy, prefix))
    return "\n".join(out)


def _shadow(s: float, alpha: float, r: float, ox: float, oy: float, prefix: str) -> list[str]:
    """A soft drop shadow: corner tiles are radial, edges linear, all fading out."""
    p = prefix + "shadow-"
    base = oy + 400
    grad = []
    out = []
    stops = (f'<stop offset="0" stop-color="#000" stop-opacity="{alpha:.3f}"/>'
             f'<stop offset="0.45" stop-color="#000" stop-opacity="{alpha * 0.35:.3f}"/>'
             f'<stop offset="1" stop-color="#000" stop-opacity="0"/>')
    k = 2 * s  # corner tile: the shadow plus an inset under the window
    for name, (cx, cy) in {"topleft": (k, k), "topright": (0, k), "bottomleft": (k, 0), "bottomright": (0, 0)}.items():
        x = ox + {"topleft": 0, "topright": 40, "bottomleft": 0, "bottomright": 40}[name] * 4
        y = base + {"topleft": 0, "topright": 0, "bottomleft": 1, "bottomright": 1}[name] * (k + 20)
        gid = f"{prefix}sg-{name}"
        grad.append(f'<radialGradient id="{gid}" gradientUnits="userSpaceOnUse" cx="{x + cx}" cy="{y + cy}" r="{k}">'
                    f'<stop offset="0" stop-color="#000" stop-opacity="{alpha:.3f}"/>'
                    f'<stop offset="0.5" stop-color="#000" stop-opacity="{alpha:.3f}"/>'
                    f'<stop offset="0.72" stop-color="#000" stop-opacity="{alpha * 0.35:.3f}"/>'
                    f'<stop offset="1" stop-color="#000" stop-opacity="0"/></radialGradient>')
        out.append(_tile(p + name, x, y, k, k, f'<rect x="{x}" y="{y}" width="{k}" height="{k}" fill="url(#{gid})"/>'))
    ex = ox + 400
    for name, (x1, y1, x2, y2, w, h) in {
        "top": (0, 1, 0, 0, 10, k), "bottom": (0, 0, 0, 1, 10, k),
        "left": (1, 0, 0, 0, k, 10), "right": (0, 0, 1, 0, k, 10),
    }.items():
        x, y = ex, base + {"top": 0, "bottom": 1, "left": 2, "right": 3}[name] * (k + 20)
        gid = f"{prefix}sg-{name}"
        # edges: opaque for the inset half, then the fade
        grad.append(f'<linearGradient id="{gid}" gradientUnits="objectBoundingBox" x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}">'
                    f'<stop offset="0" stop-color="#000" stop-opacity="{alpha:.3f}"/>'
                    f'<stop offset="0.5" stop-color="#000" stop-opacity="{alpha:.3f}"/>'
                    f'<stop offset="0.72" stop-color="#000" stop-opacity="{alpha * 0.35:.3f}"/>'
                    f'<stop offset="1" stop-color="#000" stop-opacity="0"/></linearGradient>')
        out.append(_tile(p + name, x, y, w, h, f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="url(#{gid})"/>'))
    out.append(_tile(p + "center", ex + 100, base, 10, 10, f'<rect x="{ex + 100}" y="{base}" width="10" height="10" fill="#000" fill-opacity="{alpha:.3f}"/>'))
    # the shadow extends `s` beyond the window and sits `s` underneath it
    hx = ex + 140
    for i, side in enumerate(("top", "bottom")):
        out.append(_hint(f"{p}hint-{side}-margin", hx + 2 * i, base, 1, s))
        out.append(_hint(f"{p}hint-{side}-inset", hx + 10 + 2 * i, base, 1, s))
    for i, side in enumerate(("left", "right")):
        out.append(_hint(f"{p}hint-{side}-margin", hx, base + 40 + 4 * i, s, 1))
        out.append(_hint(f"{p}hint-{side}-inset", hx, base + 60 + 4 * i, s, 1))
    return [f"<defs>{''.join(grad)}</defs>"] + out


def svg(*parts: str) -> str:
    return ('<svg xmlns="http://www.w3.org/2000/svg" width="900" height="900" viewBox="0 0 900 900">\n'
            f'<defs>{STYLE}</defs>\n' + "\n".join(parts) + "\n</svg>\n")


# radius, margin, shadow per surface (concept: menus 20, cards 16, controls pill)
SURFACES = {
    "dialogs/background": dict(radius=18, margin=10, shadow=14),
    "widgets/tooltip": dict(radius=12, margin=8, shadow=8),
    "widgets/background": dict(radius=18, margin=12, shadow=10),
}


def panel(alpha: float) -> str:
    # floating panels and the dock: one rounded frame for every edge; the
    # docked (non-floating) panel uses the same tiles, which Plasma squares off
    # at the screen edge by disabling those borders
    return svg(frame(16, alpha, 6, shadow=12, shadow_alpha=0.30),
               frame(16, alpha, 10, prefix="thick-", oy=200, rim=0.10))


def build(out: pathlib.Path, glass: float) -> None:
    out.mkdir(parents=True, exist_ok=True)
    meta = {
        "KPlugin": {
            "Authors": [{"Name": "qdrnt"}],
            "Category": "",
            "Description": "Adaptive glass that follows the wallpaper's colour scheme",
            "EnabledByDefault": True,
            "Id": THEME_ID,
            "License": "GPL-3.0-or-later",
            "Name": "qdrnt Glass",
            "Version": "1.0",
            "Website": "",
        },
        "X-Plasma-API": "5.0",
        "X-Plasma-API-Minimum-Version": "6.0",
    }
    (out / "metadata.json").write_text(json.dumps(meta, indent=4) + "\n")
    (out / "plasmarc").write_text(
        "[Settings]\nFallbackTheme=default\n\n"
        "[AdaptiveTransparency]\nenabled=true\n\n"
        # subtle: a touch of saturation, no contrast boost
        "[ContrastEffect]\nenabled=true\ncontrast=1.0\nintensity=1.0\nsaturation=1.1\n")

    # three variants: translucent (blur available), plain (compositing, no blur), opaque
    variants = {
        "translucent": glass,
        "": min(0.94, glass + 0.2),
        "opaque": 1.0,
    }
    for folder, alpha in variants.items():
        base = out / folder if folder else out
        for name, spec in SURFACES.items():
            path = base / f"{name}.svg"
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(svg(frame(alpha=alpha, **spec)))
        p = base / "widgets" / "panel-background.svg"
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(panel(alpha))
    # solid: used for "solid" background hints (e.g. some full-screen launchers)
    for name, spec in SURFACES.items():
        path = out / "solid" / f"{name}.svg"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(svg(frame(alpha=1.0, **spec)))
    (out / "solid" / "widgets" / "panel-background.svg").write_text(panel(1.0))


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=pathlib.Path)
    ap.add_argument("--glass", type=float, default=0.70, help="glass opacity, 0-1 (default 0.70)")
    a = ap.parse_args()
    build(a.out, max(0.3, min(1.0, a.glass)))


if __name__ == "__main__":
    main()
