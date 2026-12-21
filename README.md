# qdrnt-plasma

The KDE Plasma 6 theme for qdrnt: an application style, a window decoration,
a color scheme, a Plasma style and a global theme that ties them together.

The application style is a native C++ `QStyle` plugin, not a Kvantum theme.
Qt Widgets apps use it directly, and Kirigami/QML apps use it through
`qqc2-desktop-style`.

## Layout

| Directory | Component | Built with |
|---|---|---|
| `style/` | Application style (`QStyle` plugin), forked from Breeze | C++, CMake |
| `decoration/` | Window decoration (KDecoration3 plugin) | C++, CMake |
| `colors/` | Color schemes (`.colors`) | – |
| `desktoptheme/` | Plasma style (panel, widget and dialog SVGs) | – |
| `look-and-feel/` | Global theme, splash screen, lock screen | QML |
| `packaging/` | Arch `PKGBUILD` | – |

## Targets

- Plasma 6.8, KF6, Qt 6.12
- CachyOS / Arch

## License

GPL-3.0-or-later. Code forked from Breeze keeps its original copyright
notices and is GPL-2.0-or-later, which is compatible.
