#!/usr/bin/env python3
"""Render the qdrnt style offscreen, over a wallpaper, to PNG.

    tools/gallery.py [--wallpaper IMG] [--style qdrnt|breeze] [--out DIR]

Runs itself in a clean environment: a temporary XDG_CONFIG_HOME whose
kdeglobals holds the colour scheme qdrnt-adapt derives from the wallpaper,
the style plugin from build/bin, the KDE platform theme, offscreen QPA.
KWin's blur is simulated: the wallpaper behind each window is blurred by the
same radius before the window is drawn over it.
"""
import argparse
import os
import pathlib
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent


def launch(args) -> None:
    sys.path.insert(0, str(ROOT / "adapt"))
    import importlib.machinery
    import importlib.util
    loader = importlib.machinery.SourceFileLoader("qdrnt_adapt", str(ROOT / "adapt" / "qdrnt-adapt"))
    spec = importlib.util.spec_from_loader("qdrnt_adapt", loader)
    adapt = importlib.util.module_from_spec(spec)
    loader.exec_module(adapt)
    image = pathlib.Path(args.wallpaper) if args.wallpaper else None
    t, _ = adapt.palette_for(image)
    with tempfile.TemporaryDirectory() as cfg:
        pathlib.Path(cfg, "kdeglobals").write_text(
            adapt.scheme(t, "QdrntGlass")
            + f"\n[KDE]\nwidgetStyle={args.style}\n\n[Icons]\nTheme=Papirus-Dark\n"
            + "\n[General]\nfont=Inter,10,-1,5,400,0,0,0,0,0,0,0,0,0,0,1\n")
        pathlib.Path(cfg, "qdrntrc").write_text(
            f"[Adaptive]\nGlassOpacity={t['glass'][3]:.3f}\nWindowOpacity={t['window'][3]:.3f}\n"
            f"[Style]\nMenuOpacity={t['glass'][3] * 100:.0f}\nWindowOpacity={t['window'][3] * 100:.0f}\n")
        # the build puts the plugin straight into bin/; Qt wants it under styles/
        plugins = pathlib.Path(cfg, "plugins")
        (plugins / "styles").mkdir(parents=True)
        plugin = ROOT / "build/bin/qdrnt6.so"
        if not plugin.exists():
            sys.exit(f"{plugin} is missing: build first, or this would show the installed style")
        (plugins / "styles" / plugin.name).symlink_to(plugin)
        env = dict(os.environ, XDG_CONFIG_HOME=cfg, QT_QPA_PLATFORM="offscreen", QT_QPA_PLATFORMTHEME="",
                   QT_PLUGIN_PATH=str(plugins), QDRNT_GALLERY_CHILD="1",
                   QDRNT_WINDOW_OPACITY=f"{t['window'][3]:.3f}", QDRNT_GLASS_OPACITY=f"{t['glass'][3]:.3f}")
        env.pop("WAYLAND_DISPLAY", None)
        env.pop("DISPLAY", None)
        cmd = [sys.executable, "-I", "-X", "faulthandler", __file__, *sys.argv[1:]]
        sys.exit(subprocess.run(cmd, env=env).returncode)


def scheme_palette(path: pathlib.Path):
    from PyQt6.QtGui import QColor, QPalette
    groups, cur = {}, None
    for line in path.read_text().splitlines():
        if line.startswith("["):
            cur = groups.setdefault(line.strip("[]"), {})
        elif cur is not None and "=" in line:
            k, v = line.split("=", 1)
            cur[k] = v

    def c(group, key):
        return QColor(*map(int, groups[f"Colors:{group}"][key].split(",")))

    R = QPalette.ColorRole
    pal = QPalette()
    for state in (QPalette.ColorGroup.Active, QPalette.ColorGroup.Inactive, QPalette.ColorGroup.Disabled):
        dim = state == QPalette.ColorGroup.Disabled

        def fg(group, key="ForegroundNormal"):
            col = c(group, key)
            if dim:
                bg = c(group, "BackgroundNormal")
                col = QColor((col.red() + bg.red()) // 2, (col.green() + bg.green()) // 2, (col.blue() + bg.blue()) // 2)
            return col

        for role, col in {
            R.Window: c("Window", "BackgroundNormal"), R.WindowText: fg("Window"),
            R.Base: c("View", "BackgroundNormal"), R.AlternateBase: c("View", "BackgroundAlternate"),
            R.Text: fg("View"), R.PlaceholderText: c("View", "ForegroundInactive"),
            R.Button: c("Button", "BackgroundNormal"), R.ButtonText: fg("Button"),
            R.Highlight: c("Selection", "BackgroundNormal"), R.HighlightedText: c("Selection", "ForegroundNormal"),
            R.ToolTipBase: c("Tooltip", "BackgroundNormal"), R.ToolTipText: fg("Tooltip"),
            R.Link: c("View", "ForegroundLink"), R.LinkVisited: c("View", "ForegroundVisited"),
            R.BrightText: c("View", "ForegroundNegative"), R.Accent: c("Selection", "BackgroundNormal"),
            R.Light: c("Window", "BackgroundNormal").lighter(160), R.Midlight: c("Window", "BackgroundNormal").lighter(130),
            R.Mid: c("Window", "BackgroundNormal").lighter(110), R.Dark: c("Window", "BackgroundNormal").darker(130),
            R.Shadow: QColor(0, 0, 0),
        }.items():
            pal.setColor(state, role, col)
    return pal


def hover(widget) -> None:
    """Put the pointer on a widget, as far as the style can tell."""
    from PyQt6.QtCore import QEvent, QPointF, Qt
    from PyQt6.QtGui import QEnterEvent, QHoverEvent
    from PyQt6.QtWidgets import QApplication
    at = QPointF(widget.rect().center())
    widget.setAttribute(Qt.WidgetAttribute.WA_UnderMouse)
    QApplication.sendEvent(widget, QEnterEvent(at, at, at))
    QApplication.sendEvent(widget, QHoverEvent(QEvent.Type.HoverEnter, at, at, QPointF(-1, -1)))


def settle(ms: int = 700) -> None:
    """Run the event loop until the springs are at rest."""
    from PyQt6.QtTest import QTest
    QTest.qWait(ms)


def render(args) -> None:
    from PyQt6.QtCore import QPoint, QRect, QSize, Qt
    from PyQt6.QtGui import QAction, QColor, QIcon, QImage, QPainter, QPixmap
    from PyQt6.QtWidgets import (QApplication, QCheckBox, QComboBox, QDialog, QFrame, QGroupBox, QHBoxLayout, QLabel,
                                 QLineEdit, QListView, QListWidget, QListWidgetItem, QMainWindow, QMenu,
                                 QProgressBar, QPushButton, QRadioButton, QSlider, QSpinBox, QTabBar, QTextEdit, QToolBar,
                                 QToolButton, QVBoxLayout, QWidget)

    # The KDE platform theme crashes under the offscreen QPA, so the palette
    # is built here from the same kdeglobals, the way KColorScheme maps it.
    app = QApplication([sys.argv[0], "-style", args.style])
    app.setPalette(scheme_palette(pathlib.Path(os.environ["XDG_CONFIG_HOME"]) / "kdeglobals"))
    from PyQt6.QtGui import QFont
    app.setFont(QFont("Inter", 10))
    QIcon.setThemeName("Papirus-Dark")
    out = pathlib.Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    print("style:", app.style().name(), file=sys.stderr)

    # ---- Dolphin-like window
    win = QMainWindow()
    win.ensurePolished()  # frosted windows get their alpha before the native window exists
    win.setWindowTitle("Documents — Dolphin")
    tb = QToolBar()
    tb.setMovable(False)
    tb.addAction(QIcon.fromTheme("go-previous"), "Back")
    tb.addAction(QIcon.fromTheme("go-next"), "Forward")
    crumb = QLineEdit("Home › Documents")
    tb.addWidget(crumb)
    location = QComboBox()
    location.setEditable(True)
    location.addItem(QIcon.fromTheme("folder"), "/home/user/")
    location.lineEdit().setClearButtonEnabled(True)
    location.setSizePolicy(crumb.sizePolicy())
    tb.addWidget(location)
    search = QLineEdit()
    search.setPlaceholderText("Search")
    search.setFixedWidth(180)
    tb.addWidget(search)
    win.addToolBar(tb)
    body = QWidget()
    lay = QHBoxLayout(body)
    side = QListWidget()
    side.setFixedWidth(200)
    for icon, name in [("user-home", "Home"), ("folder-documents", "Documents"), ("folder-download", "Downloads"),
                       ("folder-pictures", "Pictures"), ("folder-music", "Music"), ("folder", "git"),
                       ("user-trash", "Trash")]:
        QListWidgetItem(QIcon.fromTheme(icon), name, side)
    side.setCurrentRow(1)
    side.setFrameShape(QFrame.Shape.NoFrame)
    files = QListWidget()
    files.setViewMode(QListView.ViewMode.IconMode)
    files.setIconSize(QSize(56, 56))
    files.setGridSize(QSize(110, 96))
    for name in ["Projects", "qdrnt-plasma", "Screenshots", "Stems", "Inbox", "Notes", "Modpacks", "Archive"]:
        QListWidgetItem(QIcon.fromTheme("folder"), name, files)
    files.setCurrentRow(1)
    lay.addWidget(side)
    lay.addWidget(files, 1)
    win.setCentralWidget(body)
    win.resize(860, 520)

    # ---- controls
    ctl = QDialog()
    ctl.ensurePolished()
    ctl.setWindowTitle("Controls")
    v = QVBoxLayout(ctl)
    g1 = QGroupBox("Buttons")
    r = QHBoxLayout(g1)
    upd = QPushButton("Update")
    upd.setDefault(True)
    r.addWidget(upd)
    r.addWidget(QPushButton(QIcon.fromTheme("list-add"), "Create"))
    r.addWidget(QPushButton("Export"))
    dis = QPushButton("Disabled")
    dis.setEnabled(False)
    r.addWidget(dis)
    tbtn = QToolButton()
    tbtn.setIcon(QIcon.fromTheme("configure"))
    r.addWidget(tbtn)
    r2 = QHBoxLayout()
    delete = QPushButton(QIcon.fromTheme("edit-delete"), "Delete")
    hovered = QPushButton(QIcon.fromTheme("edit-delete"), "Delete (hover)")
    for b in (delete, hovered):
        r2.addWidget(b)
    r2.addStretch()
    v.addWidget(g1)
    v.addLayout(r2)
    g2 = QGroupBox("Inputs")
    v2 = QVBoxLayout(g2)
    e1 = QLineEdit()
    e1.setPlaceholderText("Search for modpacks…")
    v2.addWidget(e1)
    e2 = QLineEdit("qdrnt Glass")
    v2.addWidget(e2)
    combo = QComboBox()
    combo.addItems(["Dark", "Light", "Auto"])
    spin = QSpinBox()
    spin.setValue(42)
    row = QHBoxLayout()
    row.addWidget(combo, 1)
    row.addWidget(spin)
    v2.addLayout(row)
    notes = QTextEdit("Notes")
    notes.setFixedHeight(64)
    v2.addWidget(notes)
    seg = QTabBar()
    seg.setDocumentMode(True)
    seg.setExpanding(True)
    for t in ["Light", "Dark", "Auto"]:
        seg.addTab(t)
    seg.setCurrentIndex(1)
    v2.addWidget(seg)
    v.addWidget(g2)
    g3 = QGroupBox("Options")
    v3 = QVBoxLayout(g3)
    sl = QSlider(Qt.Orientation.Horizontal)
    sl.setValue(60)
    v3.addWidget(sl)
    c1 = QCheckBox("Blur behind menus")
    c1.setChecked(True)
    v3.addWidget(c1)
    v3.addWidget(QCheckBox("Reduce motion"))
    rb = QRadioButton("Use Papirus folder colours")
    rb.setChecked(True)
    v3.addWidget(rb)
    pb = QProgressBar()
    pb.setValue(68)
    v3.addWidget(pb)
    v.addWidget(g3)
    ctl.resize(400, 700)

    # ---- menu
    menu = QMenu()
    for text, key in [("Open", "Enter"), ("Open in Terminal", "Shift+F4"), ("Copy Location", "Ctrl+Alt+C")]:
        a = QAction(QIcon.fromTheme("document-open") if text == "Open" else QIcon(), text, menu)
        a.setShortcut(key)
        menu.addAction(a)
    menu.addSeparator()
    menu.addAction("Rename…").setShortcut("F2")
    menu.addAction(QIcon.fromTheme("user-trash"), "Move to Trash").setShortcut("Del")
    checked = menu.addAction("Show Hidden Files")
    checked.setCheckable(True)
    checked.setChecked(True)

    for w in (win, ctl):
        w.setAttribute(Qt.WidgetAttribute.WA_DontShowOnScreen)
        w.show()
    e2.setFocus()
    app.processEvents()
    hover(hovered)
    settle()
    menu.popup(QPoint(0, 0))
    menu.setActiveAction(menu.actions()[0])
    settle()

    def grab_widget(w) -> QImage:
        pm = w.grab()
        return pm.toImage().convertToFormat(QImage.Format.Format_ARGB32_Premultiplied)

    shots = {"window": grab_widget(win), "controls": grab_widget(ctl), "menu": grab_widget(menu)}
    for name, img in shots.items():
        img.save(str(out / f"{name}.png"))

    # ---- composite over the wallpaper, with simulated blur behind
    W, H = 1376, 860
    canvas = QImage(W, H, QImage.Format.Format_ARGB32_Premultiplied)
    canvas.fill(QColor("#0f172a"))
    p = QPainter(canvas)
    p.setRenderHint(QPainter.RenderHint.SmoothPixmapTransform)
    if args.wallpaper:
        wp = QImage(args.wallpaper).scaled(W, H, Qt.AspectRatioMode.KeepAspectRatioByExpanding,
                                          Qt.TransformationMode.SmoothTransformation)
        p.drawImage(QPoint((W - wp.width()) // 2, (H - wp.height()) // 2), wp)
    p.end()

    def blurred(rect: QRect, radius: int) -> QImage:
        part = canvas.copy(rect)
        f = max(1, radius // 2)
        small = part.scaled(max(1, part.width() // f), max(1, part.height() // f),
                            Qt.AspectRatioMode.IgnoreAspectRatio, Qt.TransformationMode.SmoothTransformation)
        # frost: saturation 215 %, contrast 128 %, brightness 96 %
        for y in range(small.height()):
            for x in range(small.width()):
                c = small.pixelColor(x, y).getRgbF()
                grey = 0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2]
                c = [min(1.0, max(0.0, 0.96 * (0.5 + 1.28 * (grey + 2.15 * (v - grey) - 0.5)))) for v in c[:3]]
                small.setPixelColor(x, y, QColor.fromRgbF(*c))
        return small.scaled(part.size(), Qt.AspectRatioMode.IgnoreAspectRatio,
                            Qt.TransformationMode.SmoothTransformation)

    p = QPainter(canvas)
    for img, pos in [(shots["window"], QPoint(80, 70)), (shots["controls"], QPoint(950, 90)),
                     (shots["menu"], QPoint(640, 330))]:
        rect = QRect(pos, img.size())
        p.drawImage(pos, blurred(rect, 27))
        p.drawImage(pos, img)
    p.end()
    canvas.save(str(out / "desktop.png"))
    print(out / "desktop.png")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--wallpaper")
    parser.add_argument("--style", default="qdrnt")
    parser.add_argument("--out", default=str(ROOT / "build" / "shots"))
    a = parser.parse_args()
    if os.environ.get("QDRNT_GALLERY_CHILD"):
        render(a)
    else:
        launch(a)
