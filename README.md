# qdrnt-plasma

**qdrnt Glass**: a KDE Plasma 6 theme that takes its colours from your
wallpaper. Quadrant's pill shapes and emerald/orange accents, on subtle
macOS-style frosted glass.

![Concept mockup](docs/concept.png)

The application style is a native C++ `QStyle` plugin, not a Kvantum theme.
Qt Widgets apps use it directly; Kirigami/QML apps use it through
`qqc2-desktop-style`.

## What's in it

| Directory | Component |
|---|---|
| `style/` | Application style (`QStyle` plugin, forked from Breeze 6.8.4): pill buttons and fields, round menus with a ring highlight, flat segmented tabs, frosted main windows and dialogs with solid content |
| `decoration/` | Window decoration (KDecoration3, forked from Breeze): Breeze-style buttons on the right, rounder corners |
| `desktoptheme/` | Plasma style, generated: glass panels, popups and tooltips; pill controls for every applet; running-app indicators in the task manager |
| `lookandfeel/` | Global theme *qdrnt Glass*, with an optional top bar + dock layout |
| `adapt/` | `qdrnt-adapt`: derives a colour scheme, glass opacity and Papirus folder colour from the current wallpaper, and re-applies them when it changes |
| `packaging/arch/` | `PKGBUILD` that builds this checkout |
| `docs/` | Design concept and the generator for its mockup |
| `tools/` | Breeze importer, offscreen style gallery |

## How the colours adapt

`qdrnt-adapt --watch` runs as a systemd user service. When the wallpaper
changes (an image, a slideshow, or a waywallen / Wallpaper Engine scene), it:

1. picks the wallpaper's dominant hue from a chroma-weighted hue histogram;
2. writes a full KDE colour scheme: dark neutrals of that hue, an accent at
   `hsl(h, 60–85 %, 48 %)`, fixed emerald/red semantic colours;
3. sets how see-through menus, popups and windows are from the wallpaper's
   brightness;
4. points the `Papirus-qdrnt` icon theme's folders at the nearest Papirus
   colour.

The style, decoration and Plasma style all draw from the colour scheme, so
everything follows. Without a wallpaper image it falls back to Quadrant blue.

## Install (Arch / CachyOS)

```sh
cd packaging/arch
makepkg -si
systemctl --user enable --now qdrnt-adapt.service
plasma-apply-lookandfeel -a org.qdrnt.glass.desktop
```

Other distributions: build with CMake (Qt 6, KF6, KDecoration3,
extra-cmake-modules; at runtime Python 3, `vips` and the Papirus icon theme).

```sh
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE=Release
cmake --build build
sudo cmake --install build
```

Frosted windows need a compositor with blur. Apps that render video, games
or GL are excluded (`FrostedWindowsExclude` in `~/.config/qdrntrc`).

## Targets

Plasma 6.8, KF6 6.33, Qt 6.12.

## License

GPL-3.0. The project's own code is GPL-3.0-or-later (`LICENSE`). The style and
decoration are forked from KDE Breeze and keep their original copyright
notices and SPDX headers (GPL-2.0-or-later, MIT, or
GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL); their texts are
in `LICENSES/`. All of these are compatible with distributing the whole under
GPL-3.0.
