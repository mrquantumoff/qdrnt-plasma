#!/usr/bin/env python3
"""Copy Breeze's style, decoration and shared library into this repo, renamed.

    tools/import-breeze.py <breeze checkout>

Breeze -> Qdrnt everywhere (identifiers, file names, plugin ids, config files),
so the result installs next to Breeze without clashing. Run once to start the
fork; after that the code here is ours and is edited directly.
"""
import json
import pathlib
import re
import shutil
import sys

SRC = pathlib.Path(sys.argv[1])
DST = pathlib.Path(__file__).resolve().parent.parent

PARTS = {"kstyle": "style", "kdecoration": "decoration", "libbreezecommon": "common"}
TEXT = {".cpp", ".h", ".txt", ".json", ".kcfg", ".kcfgc", ".cmake", ".in", ".ui", ".qml", ".themerc", ".sh", ".desktop"}

# Names that refer to things outside the fork and must keep "breeze".
KEEP: list[str] = []


def rename(text: str) -> str:
    for i, k in enumerate(KEEP):
        text = text.replace(k, f"\0{i}\0")
    text = text.replace("BREEZE", "QDRNT").replace("Breeze", "Qdrnt").replace("breeze", "qdrnt")
    text = text.replace("libqdrntcommon", "common")  # the directory is renamed
    text = text.replace("/kdecoration", "/decoration").replace("../kdecoration/", "../decoration/")
    for i, k in enumerate(KEEP):
        text = text.replace(f"\0{i}\0", k)
    return text


def strip_translations(path: pathlib.Path) -> None:
    """Plugin metadata: drop Breeze's translated names, they'd be wrong now."""
    data = json.loads(path.read_text())

    def clean(node):
        if isinstance(node, dict):
            for key in [k for k in node if re.match(r"(Name|Description)\[", k)]:
                del node[key]
            for v in node.values():
                clean(v)
        elif isinstance(node, list):
            for v in node:
                clean(v)

    clean(data)
    path.write_text(json.dumps(data, indent=4, ensure_ascii=False) + "\n")


for src_dir, dst_name in PARTS.items():
    out = DST / dst_name
    if out.exists():
        shutil.rmtree(out)
    for f in (SRC / src_dir).rglob("*"):
        if f.is_dir() or f.name == "Messages.sh":
            continue
        rel = pathlib.Path(rename(str(f.relative_to(SRC / src_dir))))
        target = out / rel
        target.parent.mkdir(parents=True, exist_ok=True)
        if f.suffix in TEXT or f.name == "CMakeLists.txt":
            target.write_text(rename(f.read_text()))
            if f.suffix == ".json":
                strip_translations(target)
        else:
            shutil.copy2(f, target)
            if target.suffix == ".themerc":
                target.write_text(re.sub(r"^Name\[.*\n", "", target.read_text(), flags=re.M))

(DST / "LICENSES").mkdir(exist_ok=True)
for lic in (SRC / "LICENSES").iterdir():
    shutil.copy2(lic, DST / "LICENSES" / lic.name)
print("imported", ", ".join(PARTS.values()))
