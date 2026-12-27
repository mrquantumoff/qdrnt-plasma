# qdrnt-plasma

**qdrnt Glass**: a KDE Plasma 6 theme that takes its colours from your
wallpaper. Quadrant's pill shapes and emerald/orange accents, on subtle
frosted glass.

![Concept mockup](docs/concept.png)

The application style is a native C++ `QStyle` plugin, not a Kvantum theme.
Qt Widgets apps use it directly; Kirigami/QML apps use it through
`qqc2-desktop-style`.

## What's in it

| Directory | Component |
|---|---|
| `style/` | Application style (`QStyle` plugin, forked from Breeze 6.8.4): pill buttons, fields and tabs, round menus with a ring highlight, see-through cards, sidebars as inset cards, frosted main windows and dialogs with solid fields and editors |
| `decoration/` | Window decoration (KDecoration3, forked from Breeze): Breeze-style buttons on the right, 22 px corners that the content follows |
| `kwin/qdrnt-spring/` | KWin effect: windows and popups spring open, windows shrink away when closed |
| `desktoptheme/` | Plasma style, generated: glass panels, popups and tooltips; pill controls for every applet; running-app indicators in the task manager |
| `lookandfeel/` | Global theme *qdrnt Glass*, with an optional top bar + dock layout and a Quadrant splash screen in the wallpaper's hue |
| `adapt/` | `qdrnt-adapt`: derives a colour scheme, frost opacity, Papirus folder colour, a Zed theme and a Konsole colour scheme from the current wallpaper, and re-applies them when it changes |
| `packaging/arch/` | `PKGBUILD` that builds this checkout |
| `docs/` | Design concept and the generator for its mockup |
| `tools/` | Breeze importer, offscreen style gallery |

## How the colours adapt

`qdrnt-adapt --watch` runs as a systemd user service. When the wallpaper
changes (an image, a slideshow, or a waywallen / Wallpaper Engine scene), it:

1. picks the wallpaper's dominant hue from a chroma-weighted hue histogram;
2. writes a full KDE colour scheme: dark neutrals of that hue, an accent at
   `hsl(h, 60–85 %, 48 %)`, fixed emerald/red semantic colours;
3. writes the frost opacity for menus, popups, title bars and windows;
4. points the `Papirus-qdrnt` icon theme's folders at the nearest Papirus
   colour;
5. writes a *qdrnt Glass* theme for [Zed](https://zed.dev), if Zed is installed;
6. writes a *qdrnt Glass* colour scheme for Konsole, if Konsole is installed.

The style, decoration and Plasma style all draw from the colour scheme, so
everything follows. Without a wallpaper image it falls back to Quadrant blue.

## Motion

Things that move are damped springs, not fades: they pass their target by a
few percent and settle in 320 to 450 ms. Selections, tab pills, menu
highlights, slider knobs and progress bars travel from where they are to where
they are going. An animation that is interrupted turns round from its current
position and keeps its speed. Dock icons grow towards
the pointer (to twice their size; System Settings → Application Style → configure
*Qdrnt* → *Dock* has a slider for it), and the dot under a running app stretches into a pill when the app
gets focus. Colours follow the same springs without the overshoot.

The global animation speed in System Settings scales all of it, and *Instant*
turns it off. *qdrnt Spring* is on by default. Change it under
System Settings → Window Management → Desktop Effects → Window Open/Close
Animation.

## Zed

`qdrnt-adapt` keeps `~/.config/zed/themes/qdrnt-glass.json` up to date, and a
running Zed follows it. Pick *qdrnt Glass* in Zed's theme selector
(`Ctrl+K Ctrl+T`) once. If it isn't listed because you just installed Zed or
updated this package, run `systemctl --user restart qdrnt-adapt`. The whole
window is frosted, the editor and terminal included; menus and popups are matte.
Keywords take the wallpaper's hue.

## Konsole

`qdrnt-adapt` keeps `~/.local/share/konsole/QdrntGlass.colorscheme` up to date.
Pick *qdrnt Glass* once, under Settings → Edit Current Profile → Appearance.
The terminal is frosted like the title bar, and has the same 16
colours as Zed's. Konsole reads the file when it starts, so after a wallpaper
change, windows that are already open keep their colours.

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

Popups, panels, title bars, toolbars and windows are *frost*, after
[Tokamak](https://nicco.love/tokamak/design/)'s material of that name: a 27 px
blur, saturation 215 %, contrast 128 %, brightness 96 %, and a 75 % tint of the
wallpaper's hue on top. KWin does the first four. With Better Blur DX, set this
in the `[Effect-better-blur-dx]` group of `~/.config/kwinrc` (strength 9 is
27 px on a screen at 100 %; use 10 from 150 %):

```ini
BlurStrength=9
Saturation=215
Contrast=128
Brightness=96
ForceContrastParams=true
NoiseStrength=0
RefractionStrength=0
```

Apps that render video, games
or GL are excluded (`FrostedWindowsExclude` in `~/.config/qdrntrc`).

## Targets

Plasma 6.8, KF6 6.33, Qt 6.12.

## License

GPL-3.0. The project's own code is GPL-3.0-or-later (`LICENSE`). The style and
decoration are forked from KDE Breeze and keep their original copyright
notices and SPDX headers (GPL-2.0-or-later, MIT, or
GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL); their texts are
in `LICENSES/`. The logo on the splash screen is from
[Quadrant](https://github.com/QuadrantMC/quadrant) (MPL-2.0). All of these are
compatible with distributing the whole under GPL-3.0.
