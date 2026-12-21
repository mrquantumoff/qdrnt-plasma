#!/usr/bin/env python3
"""Build concept.html from concept.template.html by inlining Papirus-Dark icons.

{{icon:<context>/<name>}} becomes a data: URI of
/usr/share/icons/Papirus-Dark/64x64/<context>/<name>.svg.

    build-concept.py                                   # docs/concept.html, generated wallpaper
    build-concept.py --wallpaper img.jpg --out x.html  # same mockup over a real wallpaper
"""
import argparse
import base64
import mimetypes
import pathlib
import re

HERE = pathlib.Path(__file__).parent
PAPIRUS = pathlib.Path("/usr/share/icons/Papirus-Dark/64x64")


def data_uri(path: pathlib.Path, mime: str) -> str:
    return f"data:{mime};base64," + base64.b64encode(path.read_bytes()).decode()


parser = argparse.ArgumentParser()
parser.add_argument("--wallpaper", type=pathlib.Path)
parser.add_argument("--out", type=pathlib.Path, default=HERE / "concept.html")
args = parser.parse_args()

html = (HERE / "concept.template.html").read_text()
html = re.sub(
    r"\{\{icon:([\w./-]+)\}\}",
    lambda m: data_uri((PAPIRUS / f"{m[1]}.svg").resolve(), "image/svg+xml"),
    html,
)
if args.wallpaper:
    mime = mimetypes.guess_type(args.wallpaper)[0] or "image/jpeg"
    html = html.replace("{{wallpaper}}", data_uri(args.wallpaper, mime))
    html = html.replace("{{desktop-class}}", "photo")
else:
    html = html.replace("{{wallpaper}}", "").replace("{{desktop-class}}", "")
args.out.write_text(html)
