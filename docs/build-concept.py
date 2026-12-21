#!/usr/bin/env python3
"""Build concept.html from concept.template.html by inlining Papirus-Dark icons.

{{icon:<context>/<name>}} becomes a data: URI of
/usr/share/icons/Papirus-Dark/64x64/<context>/<name>.svg.
"""
import base64
import pathlib
import re

HERE = pathlib.Path(__file__).parent
PAPIRUS = pathlib.Path("/usr/share/icons/Papirus-Dark/64x64")


def inline(match: re.Match) -> str:
    svg = (PAPIRUS / f"{match[1]}.svg").resolve().read_bytes()
    return "data:image/svg+xml;base64," + base64.b64encode(svg).decode()


template = (HERE / "concept.template.html").read_text()
(HERE / "concept.html").write_text(re.sub(r"\{\{icon:([\w./-]+)\}\}", inline, template))
