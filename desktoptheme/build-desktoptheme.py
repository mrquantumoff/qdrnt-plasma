#!/usr/bin/env python3
"""Generate the qdrnt Glass Plasma style (desktoptheme).

Every surface is a rounded frame filled with the colour scheme's
background, so the Plasma style follows the adaptive colour scheme that
qdrnt-adapt writes. Only the glass opacity is baked into the SVGs; pass
--glass to regenerate with another one (qdrnt-adapt does, into the user's
data folder).

    build-desktoptheme.py OUT_DIR [--glass 0.75]
"""

from __future__ import annotations

import argparse
import json
import pathlib

THEME_ID = "qdrnt-glass"

STYLE = """<style type="text/css" id="current-color-scheme">
  .ColorScheme-Text {{ color:#fcfcfc; stop-color:#fcfcfc; }}
  .ColorScheme-Background {{ color:#202326; stop-color:#202326; }}
  .ColorScheme-ViewBackground {{ color:#1b1e20; stop-color:#1b1e20; }}
  .ColorScheme-ViewText {{ color:#fcfcfc; stop-color:#fcfcfc; }}
  .ColorScheme-Highlight {{ color:#3daee9; stop-color:#3daee9; }}
  .ColorScheme-NegativeText {{ color:#da4453; stop-color:#da4453; }}
  .ColorScheme-ViewFocus {{ color:#7ca2f3; stop-color:#7ca2f3; }}
  .ColorScheme-PositiveText {{ color:#27ae60; stop-color:#27ae60; }}
</style>"""


def _tile(id_: str, x: float, y: float, w: float, h: float, body: str = "") -> str:
    # the invisible rect pins the element's bounds to its tile
    return (f'<g id="{id_}"><rect x="{x}" y="{y}" width="{w}" height="{h}" '
            f'fill="#000" fill-opacity="0"/>{body}</g>')


def _hint(id_: str, x: float, y: float, w: float, h: float) -> str:
    return f'<rect id="{id_}" x="{x}" y="{y}" width="{w}" height="{h}" fill="none"/>'


def frame(radius: float, alpha: float, margin: float, *, rim: float = 0.11, rim_light: float = 0.11,
          shadow: float = 0.0, shadow_alpha: float = 0.28, prefix: str = "",
          ox: float = 0.0, oy: float = 0.0) -> str:
    """The nine tiles of one rounded frame, plus margins and an optional shadow.

    Fill: the scheme background at `alpha`. Rim: an even hairline in the text colour."""
    r = radius
    c = 10.0  # centre/edge tile length
    x0, y0 = ox + max(shadow, 0) + 2, oy + max(shadow, 0) + 2
    fill = f'class="ColorScheme-Background" fill="currentColor" fill-opacity="{alpha:.3f}"'
    # rims are filled 1 px shapes, not strokes: strokes widen the element bounds
    rim_top = f'class="ColorScheme-Text" fill="currentColor" fill-opacity="{rim_light:.3f}"'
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
    """A soft drop shadow: corner tiles are radial, edges linear, all fading out.

    KWin draws the shadow underneath the window too, and glass lets it show as a
    dark band along the edge. So the tiles reach `r` under the window, enough to
    follow its rounded corners, but stay empty there."""
    p = prefix + "shadow-"
    base = oy + 400
    grad = []
    out = []
    k = s + r  # tile size: the shadow plus the empty part under the window
    cut = r - 0.5  # half a pixel under the rim, so no light seam shows

    def stops(start: float) -> str:
        # full strength at the window's edge (`start`), gone at the tile's end
        return "".join(f'<stop offset="{start + (1 - start) * t:.4f}" stop-color="#000" stop-opacity="{alpha * o:.3f}"/>'
                       for t, o in ((0, 1), (0.44, 0.35), (1, 0)))

    for name, (sx, sy) in {"topleft": (-1, -1), "topright": (1, -1), "bottomleft": (-1, 1), "bottomright": (1, 1)}.items():
        x = ox + (0 if sx < 0 else k + 20)
        y = base + (0 if sy < 0 else k + 20)
        # the arc's centre: the tile corner that lies under the window
        cx, cy = x + (k if sx < 0 else 0), y + (k if sy < 0 else 0)
        gid = f"{prefix}sg-{name}"
        grad.append(f'<radialGradient id="{gid}" gradientUnits="userSpaceOnUse" cx="{cx}" cy="{cy}" r="{k}">'
                    f'{stops(r / k)}</radialGradient>')
        sweep = 1 if sx * sy < 0 else 0
        out.append(_tile(p + name, x, y, k, k,
                         f'<path fill="url(#{gid})" d="M{cx + sx * cut},{cy} H{cx + sx * k} V{cy + sy * k} H{cx} '
                         f'V{cy + sy * cut} A{cut},{cut} 0 0 {sweep} {cx + sx * cut},{cy} Z"/>'))
    ex = ox + 400
    w = k - cut  # the visible part of an edge tile
    for i, (name, (x1, y1, x2, y2)) in enumerate({
        "top": (0, 1, 0, 0), "bottom": (0, 0, 0, 1), "left": (1, 0, 0, 0), "right": (0, 0, 1, 0),
    }.items()):
        x, y = ex, base + i * (k + 20)
        gid = f"{prefix}sg-{name}"
        grad.append(f'<linearGradient id="{gid}" gradientUnits="objectBoundingBox" x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}">'
                    f'{stops((r - cut) / w)}</linearGradient>')
        tw, th, bx, by, bw, bh = {
            "top": (10, k, x, y, 10, w), "bottom": (10, k, x, y + cut, 10, w),
            "left": (k, 10, x, y, w, 10), "right": (k, 10, x + cut, y, w, 10),
        }[name]
        out.append(_tile(p + name, x, y, tw, th, f'<rect x="{bx}" y="{by}" width="{bw}" height="{bh}" fill="url(#{gid})"/>'))
    out.append(_tile(p + "center", ex + 100, base, 10, 10))
    # the shadow extends `s` beyond the window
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
    "dialogs/background": dict(radius=20, margin=10, shadow=14),
    "widgets/tooltip": dict(radius=12, margin=8, shadow=8),
    "widgets/background": dict(radius=20, margin=12, shadow=10),
}


def panel(alpha: float) -> str:
    # floating panels and the dock: one rounded frame for every edge; the
    # docked (non-floating) panel uses the same tiles, which Plasma squares off
    # at the screen edge by disabling those borders
    return svg(frame(16, alpha, 6, shadow=12, shadow_alpha=0.30),
               frame(16, alpha, 10, prefix="thick-", oy=200))



# ---------------------------------------------------------------- controls
# The pieces Plasma's components (PlasmaComponents 3) draw every applet with:
# buttons, fields, switches, sliders, tabs, list items, headings, task cells.
# Same language as the application style: pills, an accent ring on hover and
# focus, faint fills, no outlines at rest.

Paint = tuple[str, float]  # (ColorScheme class suffix, opacity)

# ACCENT fills and hover rings; FOCUS (the accent, lightened) keyboard focus
# rings and running indicators; CONFIRM is the fixed emerald of "on" switches
TEXT, ACCENT, FOCUS = "Text", "Highlight", "ViewFocus"
CONFIRM = "#059669"


def shape(prefix: str, r: float, ox: float, oy: float, *, fill: Paint | None = None,
          ring: Paint | None = None, ring_w: float = 1.5, margin: float | None = None, side: float | None = None,
          pad: float = 0.0, topline: Paint | None = None, c: float = 10.0) -> str:
    """One FrameSvg frame: rounded corners of radius r, a fill and an inner ring.

    `pad` leaves that much empty space above and below the shape, inside the
    frame. `side` overrides the left and right margins. `topline` is a hairline straight across the frame's top."""
    def paint(p: Paint) -> str:
        return f'class="ColorScheme-{p[0]}" fill="currentColor" fill-opacity="{p[1]:.3f}"'
    pre = f"{prefix}-" if prefix else ""
    X = (ox, ox + r, ox + r + c)
    Y = (oy + pad, oy + pad + r, oy + pad + r + c)

    def tile(name, x, y, w, h, body):
        # the padding belongs to the top and bottom rows
        if name.startswith("top"):
            y, h = y - pad, h + pad
            if topline:
                body += f'<rect {paint(topline)} x="{x}" y="{y}" width="{w}" height="1"/>'
        elif name.startswith("bottom"):
            h += pad
        return _tile(pre + name, x, y, w, h, body)

    out = []

    def corner(name, x, y, cx, cy, sx, sy):
        sweep = 0 if sx * sy < 0 else 1
        body = ""
        if fill:
            body += (f'<path {paint(fill)} d="M{cx},{cy} L{cx + sx * r},{cy} '
                     f'A{r},{r} 0 0 {sweep} {cx},{cy + sy * r} Z"/>')
        if ring:
            ri = max(r - ring_w, 0.01)
            body += (f'<path {paint(ring)} d="M{cx + sx * r},{cy} A{r},{r} 0 0 {sweep} {cx},{cy + sy * r} '
                     f'L{cx},{cy + sy * ri} A{ri},{ri} 0 0 {1 - sweep} {cx + sx * ri},{cy} Z"/>')
        return tile(name, x, y, r, r, body)

    out += [corner("topleft", X[0], Y[0], X[1], Y[1], -1, -1),
            corner("topright", X[2], Y[0], X[2], Y[1], +1, -1),
            corner("bottomleft", X[0], Y[2], X[1], Y[2], -1, +1),
            corner("bottomright", X[2], Y[2], X[2], Y[2], +1, +1)]

    def edge(name, x, y, w, h, band):
        body = f'<rect {paint(fill)} x="{x}" y="{y}" width="{w}" height="{h}"/>' if fill else ""
        if ring and band:
            bx, by, bw, bh = band
            body += f'<rect {paint(ring)} x="{bx}" y="{by}" width="{bw}" height="{bh}"/>'
        return tile(name, x, y, w, h, body)

    w = ring_w
    out += [edge("top", X[1], Y[0], c, r, (X[1], Y[0], c, w)),
            edge("bottom", X[1], Y[2], c, r, (X[1], Y[2] + r - w, c, w)),
            edge("left", X[0], Y[1], r, c, (X[0], Y[1], w, c)),
            edge("right", X[2], Y[1], r, c, (X[2] + r - w, Y[1], w, c)),
            edge("center", X[1], Y[1], c, c, None)]
    # an empty hint can count as missing, and then the border width is the margin
    m = max(r * 0.6 if margin is None else margin, 0.001)
    mx = m - pad if side is None else side
    hx = ox + 2 * r + c + 2
    out += [_hint(pre + "hint-top-margin", hx, oy, 1, m), _hint(pre + "hint-bottom-margin", hx + 2, oy, 1, m),
            _hint(pre + "hint-left-margin", hx, oy + m + 2, mx, 1), _hint(pre + "hint-right-margin", hx, oy + m + 4, mx, 1)]
    return "\n".join(out)


def grid(*frames: tuple) -> str:
    """Lay frames out one under another so their tiles never overlap."""
    out, y = [], 2.0
    for prefix, r, kw in frames:
        out.append(shape(prefix, r, 2, y, **kw))
        y += 2 * r + 2 * kw.get("pad", 0) + 10 + 2 * max(r, kw.get("margin") or 0) + 8
    return "\n".join(out)


def disc(id_: str, cx: float, cy: float, d: float, *, fill: Paint | str | None = None,
         ring: Paint | None = None, ring_w: float = 2, size: float | None = None) -> str:
    """A round handle; `size` pads the element so differently styled states line up."""
    size = size or d
    x0, y0 = cx - size / 2, cy - size / 2
    body = ""
    if isinstance(fill, str):  # a literal colour: the white knob
        body += f'<circle cx="{cx}" cy="{cy}" r="{d / 2}" fill="{fill}"/>'
    elif fill:
        body += f'<circle class="ColorScheme-{fill[0]}" fill="currentColor" fill-opacity="{fill[1]:.3f}" cx="{cx}" cy="{cy}" r="{d / 2}"/>'
    if ring:
        body += (f'<circle class="ColorScheme-{ring[0]}" fill="none" stroke="currentColor" stroke-opacity="{ring[1]:.3f}" '
                 f'stroke-width="{ring_w}" cx="{cx}" cy="{cy}" r="{d / 2 - ring_w / 2}"/>')
    return _tile(id_, x0, y0, size, size, body)


def soft_shadow(id_: str, cx: float, cy: float, size: float, alpha: float = 0.35) -> str:
    gid = id_ + "-g"
    return (f'<defs><radialGradient id="{gid}" cx="{cx}" cy="{cy + 1}" r="{size / 2}" gradientUnits="userSpaceOnUse">'
            f'<stop offset="0.6" stop-color="#000" stop-opacity="{alpha}"/><stop offset="1" stop-color="#000" stop-opacity="0"/>'
            f'</radialGradient></defs>' + _tile(id_, cx - size / 2, cy - size / 2, size, size,
                                               f'<circle cx="{cx}" cy="{cy + 1}" r="{size / 2}" fill="url(#{gid})"/>'))



def task_cell(prefix: str, ox: float, oy: float, *, edge: str = "bottom", corner: float = 16,
              radius: float = 10, fill: Paint | None = None, ring: Paint | None = None,
              line: Paint | None = None, line_h: float = 3, margin: float = 4) -> str:
    """A task manager cell: an optional rounded fill, and a short running
    indicator on the panel's screen edge. The indicator spans the cell minus
    the two corner tiles, so `corner` sets how short it is."""
    W, c, r = corner, 10.0, min(radius, corner)
    def paint(q: Paint) -> str:
        return f'class="ColorScheme-{q[0]}" fill="currentColor" fill-opacity="{q[1]:.3f}"'
    pre = f"{prefix}-" if prefix else ""
    top = edge == "top"
    X = (ox, ox + W, ox + W + c)
    Y = (oy, oy + W, oy + W + c)
    # the indicator's centre line, measured inside the edge row
    def line_y(row_y: float) -> float:
        return row_y + 2 + line_h / 2 if top else row_y + W - 2 - line_h / 2
    out = []

    def corner_tile(name, x, y, flip_x, flip_y, cap):
        # drawn as the top-left corner, then mirrored into place
        body = ""
        if fill:
            body += f'<path {paint(fill)} d="M{x},{y + r} A{r},{r} 0 0 1 {x + r},{y} H{x + W} V{y + W} H{x} Z"/>'
        if ring:
            ri = r - 1
            body += (f'<path {paint(ring)} d="M{x},{y + r} A{r},{r} 0 0 1 {x + r},{y} H{x + W} V{y + 1} H{x + r} '
                     f'A{ri},{ri} 0 0 0 {x + 1},{y + r} V{y + W} H{x} Z"/>')
        t = []
        if flip_x:
            t.append(f"translate({2 * x + W},0) scale(-1,1)")
        if flip_y:
            t.append(f"translate(0,{2 * y + W}) scale(1,-1)")
        g = f'<g transform="{" ".join(t)}">{body}</g>' if t and body else body
        if line and cap:
            # a half disc closing the indicator, at the tile's inner edge
            yc = line_y(y)
            h = line_h / 2
            cx = x if flip_x else x + W
            sweep = 1 if flip_x else 0
            g += f'<path {paint(line)} d="M{cx},{yc - h} A{h},{h} 0 0 {sweep} {cx},{yc + h} Z"/>'
        return _tile(pre + name, x, y, W, W, g)

    out += [corner_tile("topleft", X[0], Y[0], False, False, top),
            corner_tile("topright", X[2], Y[0], True, False, top),
            corner_tile("bottomleft", X[0], Y[2], False, True, not top),
            corner_tile("bottomright", X[2], Y[2], True, True, not top)]

    def edge_tile(name, x, y, w, h, indicator):
        body = f'<rect {paint(fill)} x="{x}" y="{y}" width="{w}" height="{h}"/>' if fill else ""
        if ring and name in ("top", "bottom", "left", "right"):
            bx, by, bw, bh = {"top": (x, y, w, 1), "bottom": (x, y + h - 1, w, 1),
                              "left": (x, y, 1, h), "right": (x + w - 1, y, 1, h)}[name]
            body += f'<rect {paint(ring)} x="{bx}" y="{by}" width="{bw}" height="{bh}"/>'
        if line and indicator:
            body += f'<rect {paint(line)} x="{x}" y="{line_y(y) - line_h / 2}" width="{w}" height="{line_h}"/>'
        return _tile(pre + name, x, y, w, h, body)

    out += [edge_tile("top", X[1], Y[0], c, W, top), edge_tile("bottom", X[1], Y[2], c, W, not top),
            edge_tile("left", X[0], Y[1], W, c, False), edge_tile("right", X[2], Y[1], W, c, False),
            edge_tile("center", X[1], Y[1], c, c, False)]
    hx = ox + 2 * W + c + 2
    m = margin
    out += [_hint(pre + "hint-top-margin", hx, oy, 1, m), _hint(pre + "hint-bottom-margin", hx + 2, oy, 1, m),
            _hint(pre + "hint-left-margin", hx, oy + m + 2, m, 1), _hint(pre + "hint-right-margin", hx, oy + m + 4, m, 1)]
    return "\n".join(out)


def folder_tab(prefix: str, ox: float, oy: float, *, top: bool, radius: float = 11, foot: float = 9,
               line: float = 0.13, margin: float = 10, side: float = 20) -> str:
    """The current tab, as it is cut out of the solid body next to it: the body's colour, round
    where it reaches into the frost, and with feet that curve into the body's edge. The feet are
    inside the tab. The body's own line (style/qml/Body.qml) is covered by the tab's last pixel."""
    W, c, r, f = radius + foot, 10.0, radius, foot
    fill = 'class="ColorScheme-ViewBackground" fill="currentColor"'
    rim = f'class="ColorScheme-ViewText" fill="currentColor" fill-opacity="{line:.3f}"'
    X = (ox, ox + W, ox + W + c)
    # drawn standing on a body below it, from the left. The others are mirrored
    Y = (oy, oy + W, oy + W + c)

    def put(name: str, x: float, y: float, w: float, h: float, body: str, flip_x: bool) -> str:
        t = []
        if not top:
            t.append(f"translate(0,{2 * y + h}) scale(1,-1)")
            name = name.replace("top", "@").replace("bottom", "top").replace("@", "bottom")
        if flip_x:
            t.append(f"translate({2 * x + w},0) scale(-1,1)")
        return _tile(f"{prefix}-{name}", x, y, w, h, f'<g transform="{" ".join(t)}">{body}</g>' if t else body)

    def head(x: float, y: float) -> str:
        i = r - 1
        return (f'<path {fill} d="M{x + f},{y + W} V{y + r} A{r},{r} 0 0 1 {x + W},{y} V{y + W} Z"/>'
                f'<path {rim} d="M{x + f},{y + W} V{y + r} A{r},{r} 0 0 1 {x + W},{y} v1 '
                f'A{i},{i} 0 0 0 {x + f + 1},{y + r} V{y + W} Z"/>')

    def flank(x: float, y: float, h: float) -> str:
        return (f'<rect {fill} x="{x + f}" y="{y}" width="{r}" height="{h}"/>'
                f'<rect {rim} x="{x + f}" y="{y}" width="1" height="{h}"/>')

    def feet(x: float, y: float) -> str:
        b, o = y + W, y + W - 1 - f
        return (f'<path {fill} d="M{x + W},{y} H{x + f} V{o} A{f},{f} 0 0 1 {x},{b - 1} V{b} H{x + W} Z"/>'
                f'<path {rim} d="M{x + f},{y} V{o} A{f},{f} 0 0 1 {x},{b - 1} V{b} '
                f'A{f + 1},{f + 1} 0 0 0 {x + f + 1},{o} V{y} Z"/>')

    # where the two rows are when the tab hangs from a body above it
    first, last = (Y[0], Y[2]) if top else (Y[2], Y[0])
    out = [put("topleft", X[0], first, W, W, head(X[0], first), False),
           put("topright", X[2], first, W, W, head(X[2], first), True),
           put("bottomleft", X[0], last, W, W, feet(X[0], last), False),
           put("bottomright", X[2], last, W, W, feet(X[2], last), True),
           put("left", X[0], Y[1], W, c, flank(X[0], Y[1], c), False),
           put("right", X[2], Y[1], W, c, flank(X[2], Y[1], c), True),
           put("top", X[1], first, c, W, f'<rect {fill} x="{X[1]}" y="{first}" width="{c}" height="{W}"/>'
                                         f'<rect {rim} x="{X[1]}" y="{first}" width="{c}" height="1"/>', False),
           put("bottom", X[1], last, c, W, f'<rect {fill} x="{X[1]}" y="{last}" width="{c}" height="{W}"/>', False),
           put("center", X[1], Y[1], c, c, f'<rect {fill} x="{X[1]}" y="{Y[1]}" width="{c}" height="{c}"/>', False)]
    hx = ox + 2 * W + c + 2
    out += [_hint(f"{prefix}-hint-stretch-borders", hx + 30, oy, 1, 1),
            _hint(f"{prefix}-hint-top-margin", hx, oy, 1, margin), _hint(f"{prefix}-hint-bottom-margin", hx + 2, oy, 1, margin),
            _hint(f"{prefix}-hint-left-margin", hx, oy + margin + 2, side, 1),
            _hint(f"{prefix}-hint-right-margin", hx, oy + margin + 4, side, 1)]
    return "\n".join(out)


def tasks_svg(lines: bool = True) -> str:
    """Running apps get a short pill on the screen edge, the active one a
    longer, brighter pill; launchers have no frame at all. Only hover and
    attention tint the cell, so the dock stays one sheet of glass."""
    states = {
        "normal": dict(line=(TEXT, 0.55)),
        "minimized": dict(line=(TEXT, 0.30)),
        "hover": dict(fill=(TEXT, 0.10), line=(TEXT, 0.55)),
        "focus": dict(line=(FOCUS, 1.0), corner=11),
        "attention": dict(fill=("NegativeText", 0.20), line=("NegativeText", 1.0)),
        "progress": dict(fill=("PositiveText", 0.22)),
    }
    if not lines:
        # the style draws a live indicator there, with the progress in it, and magnifies
        # the icon under the pointer (style/qml/TaskIndicator.qml), so the cell itself
        # stays clear
        states = {state: {k: v for k, v in kw.items() if k == "corner"} for state, kw in states.items() if state != "progress"}
    parts, y = [], 2.0
    for loc, edge in (("", "bottom"), ("south", "bottom"), ("north", "top"), ("east", "bottom"), ("west", "bottom")):
        for state, kw in states.items():
            name = f"{loc}-{state}" if loc else state
            parts.append(task_cell(name, 2, y, edge=edge, **kw))
            y += 2 * kw.get("corner", 16) + 24
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="900" height="{int(y) + 10}" viewBox="0 0 900 {int(y) + 10}">\n'
            f'<defs>{STYLE}</defs>\n' + "\n".join(parts) + "\n</svg>\n")


KNOB = "#fafafa"
KNOB_DOWN = "#e4e4e7"


def controls() -> dict[str, str]:
    files: dict[str, str] = {}
    pill = 14  # pill radius for controls ~28-36 px tall

    # Plasma grows these overlays outwards by their own margins, so a non-zero
    # margin detaches the ring from the control it belongs to
    overlay = dict(margin=0)

    files["widgets/button"] = svg(grid(
        ("normal", pill, dict(fill=(TEXT, 0.10), margin=6, side=12)),
        ("pressed", pill, dict(fill=(ACCENT, 0.32), margin=6, side=12)),
        ("hover", pill, dict(fill=(ACCENT, 0.12), ring=(ACCENT, 1.0), **overlay)),
        ("focus", pill, dict(ring=(FOCUS, 1.0), ring_w=2, **overlay)),
        ("toolbutton-hover", pill, dict(fill=(TEXT, 0.10), margin=6)),
        ("toolbutton-pressed", pill, dict(fill=(ACCENT, 0.28), margin=6)),
        ("toolbutton-focus", pill, dict(ring=(FOCUS, 1.0), ring_w=2, **overlay)),
    ))
    files["widgets/lineedit"] = svg(_hint("hint-focus-over-base", 880, 0, 1, 1) + grid(
        ("base", pill, dict(fill=(TEXT, 0.08), margin=8, side=12)),
        ("hover", pill, dict(ring=(TEXT, 0.20), ring_w=1, **overlay)),
        ("focus", pill, dict(ring=(FOCUS, 1.0), ring_w=2, **overlay)),
        ("focusframe", pill, dict(ring=(FOCUS, 1.0), ring_w=2, **overlay)),
    ))
    item = dict(margin=6)
    files["widgets/viewitem"] = svg(grid(
        ("normal", 12, dict(fill=(TEXT, 0.0), **item)),
        ("hover", 12, dict(fill=(ACCENT, 0.12), ring=(ACCENT, 1.0), **item)),
        ("selected", 12, dict(fill=(ACCENT, 0.26), **item)),
        ("selected+hover", 12, dict(fill=(ACCENT, 0.32), ring=(ACCENT, 1.0), **item)),
    ))
    files["widgets/listitem"] = svg(
        f'<rect id="separator" class="ColorScheme-Text" fill="currentColor" fill-opacity="0.10" x="880" y="0" width="10" height="1"/>'
        + grid(
            ("normal", 12, dict(fill=(TEXT, 0.0), **item)),
            ("hover", 12, dict(fill=(ACCENT, 0.12), ring=(ACCENT, 1.0), **item)),
            ("pressed", 12, dict(fill=(ACCENT, 0.26), **item)),
            ("section", 12, dict(fill=(TEXT, 0.0), **item)),
        ))
    # headings sit flush in the popup's glass, no band. The footer has a hairline
    # on top, so content scrolling under it ends at an edge
    files["widgets/plasmoidheading"] = svg(_hint("hint-stretch-borders", 880, 0, 1, 1) + grid(
        ("header", 10, dict(fill=(TEXT, 0.0), margin=6)),
        ("footer", 10, dict(fill=(TEXT, 0.0), topline=(TEXT, 0.10), margin=6)),
    ) + _hint("hint-top-margin", 870, 0, 1, 6) + _hint("hint-bottom-margin", 872, 0, 1, 6)
      + _hint("hint-left-margin", 870, 10, 6, 1) + _hint("hint-right-margin", 870, 14, 6, 1))
    # Two things draw with this file. Tabs ask for "north-active-tab" and get the unprefixed frame,
    # a faint pill. The style plugin gives the tabs of popups and desktop widgets "folder-north" and
    # "folder-south" instead (style/qml/Tabs.qml), next to the body that it draws there. The names
    # can't be Plasma's own, because an applet in the panel whose popup is open asks for them too.
    # It falls back to "active-tab", an underline: its frame is exactly as wide as the applet, so a
    # filled pill would run into the clock's first and last digit.
    files["widgets/tabbar"] = svg(
        shape("", 12, 2, 2, fill=(TEXT, 0.13), pad=5, margin=11, side=20),
        folder_tab("folder-north", 2, 120, top=True),
        folder_tab("folder-south", 2, 200, top=False),
        task_cell("active-tab", 2, 320, corner=8, line=(FOCUS, 1.0), margin=4))
    files["widgets/tasks"] = tasks_svg()
    files["widgets/qdrnt-tasks"] = tasks_svg(lines=False)
    files["widgets/menubaritem"] = svg(grid(
        ("normal", 10, dict(fill=(TEXT, 0.0), margin=4)),
        ("hover", 10, dict(fill=(TEXT, 0.10), margin=4)),
        ("pressed", 12, dict(fill=(ACCENT, 0.26), margin=4)),
    ))

    # switch: a 40x24 track, emerald when on; the knob is white
    sw = [_hint("hint-stretch-borders", 880, 0, 1, 1), _hint("hint-bar-size", 400, 0, 40, 24)]
    for i, (name, f) in enumerate((
            ("inactive", 'class="ColorScheme-Text" fill="currentColor" fill-opacity="0.22"'),
            ("active", f'fill="{CONFIRM}"'))):
        y = 30 + i * 30
        sw.append(_tile(f"{name}-left", 10, y, 12, 24, f'<path {f} d="M22,{y} A12,12 0 0 0 22,{y + 24} Z"/>'))
        sw.append(_tile(f"{name}-center", 22, y, 10, 24, f'<rect {f} x="22" y="{y}" width="10" height="24"/>'))
        sw.append(_tile(f"{name}-right", 32, y, 12, 24, f'<path {f} d="M32,{y} A12,12 0 0 1 32,{y + 24} Z"/>'))
    # the handle element is as tall as the track: 3 px of it is empty rim
    sw += [disc("handle", 120, 44, 18, fill=KNOB, size=24),
           disc("handle-hover", 150, 44, 18, fill=KNOB, size=24),
           disc("handle-pressed", 180, 44, 18, fill=KNOB_DOWN, size=24),
           disc("handle-focus", 220, 44, 24, ring=(FOCUS, 1.0), ring_w=2, size=24),
           soft_shadow("handle-shadow", 260, 44, 24)]
    files["widgets/switch"] = svg("\n".join(sw))

    # slider: a thin groove, accent fill, white knob
    sl = [_hint("hint-handle-size", 600, 0, 20, 20)]
    # Plasma makes the groove as thick as its two margins together
    sl.append(shape("groove", 3, 10, 10, fill=(TEXT, 0.18), margin=3, c=4))
    sl.append(shape("groove-highlight", 3, 10, 40, fill=(ACCENT, 1.0), margin=3, c=4))
    for o, y in (("horizontal", 120), ("vertical", 170)):
        sl += [disc(f"{o}-slider-handle", 120, y, 18, fill=KNOB, size=20),
               disc(f"{o}-slider-hover", 160, y, 18, fill=KNOB, ring=(ACCENT, 0.7), ring_w=1.5, size=20),
               disc(f"{o}-slider-focus", 200, y, 24, ring=(FOCUS, 1.0), ring_w=2, size=24),
               soft_shadow(f"{o}-slider-shadow", 240, y, 26)]
    files["widgets/slider"] = svg("\n".join(sl))
    return files


# the same as in widgets/notes/qml/NotePaper.qml
PAPER = {
    "white": ("#fbfafb", 1), "yellow": ("#f9e59f", 1), "orange": ("#fbd9b0", 1), "red": ("#f7c5c0", 1),
    "pink": ("#f9d0e4", 1), "blue": ("#cbe3fb", 1), "green": ("#d3efc6", 1), "black": ("#2b2c33", 1),
    "translucent": ("#fff", 0.36), "translucent-light": ("#000", 0.36),
}


def notes() -> str:
    """Plasma's sticky notes: a flat card of paper. Plasma stretches the picture over the whole note."""
    out = []
    for i, (name, (color, alpha)) in enumerate(PAPER.items()):
        x = i * 260
        out.append(_tile(f"{name}-notes", x, 0, 250, 250,
                         f'<rect x="{x + 1}" y="1" width="248" height="248" rx="18" fill="{color}" fill-opacity="{alpha}" '
                         f'stroke="#000" stroke-opacity="0.08"/>'))
    return svg(*out)


# outlines of Inter at weight 500, 1000 to the em: (width, path)
DIGITS = {
    "1": (372, "M305 -728V0H200V-621H200L22 -505V-609L203 -728Z"),
    "2": (574, "M41 0V-86L302 -319Q344 -357 372 -387Q399 -417 413 -446Q427 -476 427 -512Q427 -554 410 -584Q394 -614 363 -631"
               "Q332 -647 289 -647Q243 -647 210 -628Q177 -608 160 -572Q142 -537 142 -487H42Q42 -562 72 -619Q103 -676 158 -707"
               "Q214 -739 289 -739Q359 -739 413 -711Q467 -683 498 -633Q529 -583 529 -517Q529 -469 511 -427Q494 -386 458 -345"
               "Q423 -304 370 -257L188 -93V-92H533V0Z"),
    "3": (605, "M306 12Q225 12 166 -20Q107 -52 75 -107Q43 -162 43 -232H150Q150 -184 168 -150Q186 -115 221 -97Q256 -79 304 -79"
               "Q350 -79 385 -95Q420 -111 440 -140Q459 -169 459 -208Q459 -244 438 -271Q417 -298 380 -313Q342 -328 292 -328H231"
               "V-417H292Q336 -417 370 -430Q403 -444 421 -469Q440 -494 440 -527Q440 -565 422 -592Q405 -620 374 -635"
               "Q343 -650 301 -650Q258 -650 227 -633Q196 -617 179 -586Q162 -556 162 -514H58Q58 -580 89 -631Q119 -682 174 -710"
               "Q229 -739 302 -739Q371 -739 426 -713Q481 -687 512 -641Q544 -595 544 -536Q544 -478 508 -436Q471 -394 410 -377"
               "V-376Q458 -368 493 -344Q528 -320 547 -284Q566 -248 566 -205Q566 -142 532 -93Q499 -44 440 -16Q381 12 306 12Z"),
    "6": (595, "M304 12Q241 12 192 -12Q143 -35 109 -80Q75 -124 57 -189Q40 -254 40 -337Q40 -428 56 -502Q73 -576 107 -629"
               "Q141 -682 193 -711Q244 -739 314 -739Q380 -739 430 -714Q481 -689 512 -644Q542 -599 549 -540H445Q435 -590 402 -619"
               "Q369 -648 317 -648Q257 -648 219 -615Q180 -581 161 -522Q142 -463 142 -386H143Q160 -414 187 -434Q214 -454 249 -465"
               "Q284 -476 322 -476Q389 -476 442 -445Q495 -413 525 -359Q556 -304 556 -234Q556 -162 523 -106Q491 -51 435 -19"
               "Q378 12 304 12ZM303 -80Q345 -80 378 -100Q412 -121 432 -156Q451 -191 451 -234Q451 -277 432 -312Q413 -346 380 -366"
               "Q347 -387 306 -387Q275 -387 247 -375Q220 -363 200 -342Q179 -321 168 -293Q156 -266 156 -234Q156 -191 176 -156"
               "Q196 -121 229 -100Q263 -80 303 -80Z"),
    "9": (595, "M280 12Q214 12 163 -14Q112 -39 81 -84Q50 -129 43 -187H147Q157 -138 190 -108Q224 -79 276 -79Q336 -79 375 -113"
               "Q413 -146 433 -206Q452 -265 452 -342H451Q434 -314 407 -294Q380 -275 346 -265Q312 -254 273 -254Q206 -254 153 -286"
               "Q100 -317 70 -371Q40 -426 40 -495Q40 -567 72 -623Q104 -678 161 -708Q218 -739 291 -739Q354 -739 403 -716"
               "Q452 -693 486 -648Q520 -603 538 -539Q556 -474 556 -390Q556 -299 538 -225Q521 -151 487 -98Q453 -45 401 -17"
               "Q349 12 280 12ZM289 -344Q320 -344 348 -356Q375 -367 395 -388Q416 -409 427 -436Q439 -464 439 -496Q439 -539 419 -573"
               "Q399 -607 366 -628Q333 -648 292 -648Q250 -648 217 -628Q183 -607 163 -573Q144 -538 144 -495Q144 -452 163 -418"
               "Q182 -384 215 -364Q248 -344 289 -344Z"),
}


def clock(alpha: float) -> str:
    """The analog clock: a round card with the accent in the hours, the hand for seconds and the centre.

    The hands point down, and turn around the middle of their hint."""
    R = 128.0
    line = 'class="ColorScheme-{}" fill="currentColor" fill-opacity="{:.3f}"'.format
    face = (f'<circle class="ColorScheme-Background" fill="currentColor" fill-opacity="{alpha:.3f}" cx="{R}" cy="{R}" r="{R}"/>'
            f'<circle class="ColorScheme-Text" fill="none" stroke="currentColor" stroke-opacity="0.13" cx="{R}" cy="{R}" r="{R - 0.5}"/>')
    for i in range(60):
        hour = i % 5 == 0
        w, h = (2.4, 11) if hour else (1.6, 6.5)
        face += (f'<rect {line(FOCUS, 1) if hour else line(TEXT, 0.3)} x="{R - w / 2}" y="11" width="{w}" height="{h}" rx="{w / 2}" '
                 f'transform="rotate({i * 6} {R} {R})"/>')
    size = 23.0
    for text, x, y in (("12", 0, -1), ("3", 1, 0), ("6", 0, 1), ("9", -1, 0)):
        k = size / 1000
        left = R + x * 0.66 * R - sum(DIGITS[d][0] for d in text) * k / 2
        base = R + y * 0.66 * R + 0.3637 * size
        for d in text:
            face += f'<path {line(TEXT, 1)} transform="translate({left:.2f} {base:.2f}) scale({k})" d="{DIGITS[d][1]}"/>'
            left += DIGITS[d][0] * k
    out = [_tile("ClockFace", 0, 0, 2 * R, 2 * R, face)]

    def hand(name: str, x: float, width: float, length: float, tail: float, paint: str) -> None:
        y = 300.0
        out.append(_tile(name, x, y, width, length + tail,
                         f'<rect {paint} x="{x}" y="{y}" width="{width}" height="{length + tail}" rx="{width / 2}"/>'))
        out.append(_hint(f"hint-{name.lower()}-rotation-center-offset", x, y + tail - width / 2, width, width))

    hand("HourHand", 20, 6, 0.48 * R, 3, line(TEXT, 1))
    hand("MinuteHand", 40, 4, 0.74 * R, 2, line(TEXT, 1))
    hand("SecondHand", 60, 2, 0.8 * R, 0.15 * R, line(FOCUS, 1))
    # Plasma asks for these, and a flat face needs none of them
    for i, name in enumerate(("HourHandShadow", "MinuteHandShadow", "SecondHandShadow", "Glass")):
        out.append(_tile(name, 80 + i * 12, 300, 2, 2))
    out.append(_tile("HandCenterScrew", 150, 300, 10, 10, f'<circle {line(FOCUS, 1)} cx="155" cy="305" r="5"/>'))
    return svg(*out)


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
        # frost: vivid and a little dimmed under the tint
        "[ContrastEffect]\nenabled=true\ncontrast=1.28\nintensity=0.96\nsaturation=2.15\n")

    # three variants: translucent (blur available), plain (compositing, no blur), opaque
    variants = {
        "translucent": glass,
        "": max(0.95, glass),  # nothing is blurred behind: denser
        "opaque": 1.0,
    }
    for folder, alpha in variants.items():
        base = out / folder if folder else out
        for name, spec in SURFACES.items():
            path = base / f"{name}.svg"
            path.parent.mkdir(parents=True, exist_ok=True)
            parts = [frame(alpha=alpha, **spec)]
            if name == "widgets/background":
                # no window, so no blur from KWin: with these Plasma blurs the wallpaper behind a
                # widget on the desktop itself, and the frame over that is frost like a popup
                r = spec["radius"]
                parts += [frame(r, glass, spec["margin"], prefix="blurred-", oy=200),
                          shape("blurred-mask", r, 300, 200, fill=("Text", 1.0))]
            path.write_text(svg(*parts))
        p = base / "widgets" / "panel-background.svg"
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(panel(alpha))
    # solid: used for "solid" background hints (e.g. some full-screen launchers)
    for name, spec in SURFACES.items():
        path = out / "solid" / f"{name}.svg"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(svg(frame(alpha=1.0, **spec)))
    (out / "solid" / "widgets" / "panel-background.svg").write_text(panel(1.0))

    for name, text in {**controls(), "widgets/notes": notes(), "widgets/clock": clock(max(0.88, glass))}.items():
        path = out / f"{name}.svg"
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)


def main() -> None:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("out", type=pathlib.Path)
    ap.add_argument("--glass", type=float, default=0.75, help="frost opacity, 0-1 (default 0.75)")
    a = ap.parse_args()
    build(a.out, max(0.3, min(1.0, a.glass)))


if __name__ == "__main__":
    main()
