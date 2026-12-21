#!/usr/bin/env python3
"""Build concept.html from concept.template.html.

Inlines Papirus-Dark icons ({{icon:<context>/<name>}} becomes a data: URI of
/usr/share/icons/Papirus-Dark/64x64/<context>/<name>.svg) and fills in the
palette, which palette.py derives from the wallpaper.

    build-concept.py                                   # docs/concept.html, generated wallpaper
    build-concept.py --wallpaper img.jpg --out x.html  # same mockup over a real wallpaper
"""
import argparse
import base64
import mimetypes
import pathlib
import re
import sys

HERE = pathlib.Path(__file__).parent
sys.path.insert(0, str(HERE.parent / "adapt"))
import qdrnt_palette as palette  # noqa: E402

PAPIRUS = pathlib.Path("/usr/share/icons/Papirus-Dark/64x64")
SWATCHES = ["base", "glass", "surface", "muted", "accent", "focus"]


def data_uri(path: pathlib.Path, mime: str) -> str:
    return f"data:{mime};base64," + base64.b64encode(path.read_bytes()).decode()


parser = argparse.ArgumentParser()
parser.add_argument("--wallpaper", type=pathlib.Path)
parser.add_argument("--out", type=pathlib.Path, default=HERE / "concept.html")
args = parser.parse_args()

if args.wallpaper:
    colors, (hue, sat, lum) = palette.from_wallpaper(args.wallpaper)
    folder = palette.folder_color(hue, sat)
    note = f"Wallpaper hue {hue * 360:.0f}°, saturation {sat:.0%}, brightness {lum:.0%}. Papirus folders: {folder}."
else:
    colors = palette.fallback()
    folder = "blue"
    note = "No wallpaper image: Quadrant blue is the fallback hue."

html = (HERE / "concept.template.html").read_text().replace("{{folder}}", folder)
html = re.sub(
    r"\{\{icon:([\w./-]+)\}\}",
    lambda m: data_uri((PAPIRUS / f"{m[1]}.svg").resolve(), "image/svg+xml"),
    html,
)
html = html.replace("{{palette}}", "\n".join(f"  --{k}: {v};" for k, v in colors.items()))
html = html.replace("{{palette-note}}", note)
html = html.replace("{{swatches}}", "\n".join(
    f'  <div class="sw"><div style="background:var(--{k})"></div><p><b>{k}</b>{colors[k]}</p></div>'
    for k in SWATCHES
))
if args.wallpaper:
    mime = mimetypes.guess_type(args.wallpaper)[0] or "image/jpeg"
    html = html.replace("{{wallpaper}}", data_uri(args.wallpaper, mime))
    html = html.replace("{{desktop-class}}", "photo")
else:
    html = html.replace("{{wallpaper}}", "").replace("{{desktop-class}}", "")
args.out.write_text(html)
print(note)
