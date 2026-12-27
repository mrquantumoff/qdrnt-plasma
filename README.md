# qdrnt-plasma

**qdrnt Glass**: a KDE Plasma 6 theme that takes its colours from your
wallpaper. Quadrant's pill shapes and emerald/orange accents, on subtle
frosted glass, with the materials and the motion of
[Tokamak](https://nicco.love/tokamak/design/). It runs on an unmodified KWin
and Plasma.

![Concept mockup](docs/concept.png)

The application style is a native C++ `QStyle` plugin, not a Kvantum theme.
Qt Widgets apps use it directly; Kirigami/QML apps use it through
`qqc2-desktop-style`.

## What's in it

| Directory | Component |
|---|---|
| `style/` | Application style (`QStyle` plugin, forked from Breeze 6.8.4): pill buttons, fields and tabs, round menus with a ring highlight, see-through cards, sidebars as inset cards, frosted main windows and dialogs with solid fields and editors |
| `decoration/` | Window decoration (KDecoration3, forked from Breeze): Breeze-style buttons on the right, 22 px corners that the content follows |
| `kwin/veil/` | KWin effect: softens what lies around the surface you are using |
| `kwin/motion/` | KWin effect: windows, popups, menus and tooltips grow out of what opened them and return to it |
| `kwin/gestures/` | KWin effect: desktops and the overview follow the fingers and keep their speed |
| `kwin-settings/` | *Quadrant Effects*, the page for these effects in System Settings |
| `desktoptheme/` | Plasma style, generated: glass panels, popups and tooltips; pill controls for every applet; running-app indicators in the task manager |
| `lookandfeel/` | Global theme *qdrnt Glass*, with an optional top bar + dock layout and a Quadrant splash screen in the wallpaper's hue |
| `adapt/` | `qdrnt-adapt`: derives a colour scheme, frost opacity, Papirus folder colour, a Zed theme and a Konsole colour scheme from the current wallpaper, and re-applies them when it changes |
| `packaging/arch/` | `PKGBUILD` that builds this checkout; the one for the KWin effects is in `kwin/` |
| `docs/` | [The rules of motion and veil](docs/motion.md), the design concept and the generator for its mockup |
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

## Frost

Popups, panels, title bars, toolbars and windows are *frost*, after Tokamak's
material of that name: a 27 px blur, saturation 215 %, contrast 128 %,
brightness 96 %, and a 75 % tint of the wallpaper's hue on top. The style draws the
tint, KWin does the rest. For these numbers, use the Better Blur DX effect instead
of KWin's own Blur, with this in the `[Effect-better-blur-dx]` group of
`~/.config/kwinrc` (strength 9 is 27 px on a screen at 100 %; use 10 from 150 %):

```ini
BlurStrength=9
Saturation=215
Contrast=128
Brightness=96
ForceContrastParams=true
NoiseStrength=0
RefractionStrength=0
```

Apps that render video, games or GL are excluded (`FrostedWindowsExclude` in
`~/.config/qdrntrc`).

## Veil

What lies right around the active window, an open popup, KRunner or a
tooltip is very slightly blurred and loses some colour, and gets clear again further
away. Panels, windows tiled next to the active one, and the button a popup came
from stay sharp. Menus and dialogs have no veil of their own unless you turn it on.

It is subtle on purpose. System Settings → Window Management → *Quadrant Effects*
has that, and sliders for the blur, the colour that is left and how far it reaches. Without
blur it only takes colour away. Tokamak's own values are 2 px, 88 % and 200 px.

## Motion

Things that move or change size are springs without overshoot, colours and
opacity are short fades. An animation that is interrupted turns round where it
is and keeps its speed.

- **Windows and popups** grow out of the task, button or pointer they come from,
  and go back there. When both directions change, the vertical one leads, so they
  move in an arc.
- **Inside apps and popups**, a new page comes from the right and going back
  brings it from the left. Lists close the gap when an item leaves, folders
  unfold in Dolphin's trees, and
  highlights, tab pills, slider knobs and progress bars travel to where they are
  going.
- **On the touchpad**, desktops and the overview stay under the fingers. Past a
  quarter of the way, or after a flick, they finish at the speed of the fingers.
- **In the dock**, icons grow towards the pointer (to twice their size; System
  Settings → Application Style → configure *Qdrnt* → *Dock* has a slider for
  it), and the dot under a running app stretches into a pill when the app gets
  focus.

[docs/motion.md](docs/motion.md) has all times and curves. The animation speed in
System Settings scales all of it, and *Instant* turns it off. Veil, motion and
gestures can be switched off one by one in System Settings → Window Management →
*Quadrant Effects*.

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
(cd kwin && makepkg -si)
(cd packaging/arch && makepkg -si)
systemctl --user enable --now qdrnt-adapt.service
plasma-apply-lookandfeel -a org.qdrnt.glass.desktop
```

The first package, `kwin-effects-qdrnt`, has the KWin effects, which are on by
default; the theme depends on it. Log out and in to load them. While they run, they keep KWin's own
animations of the same windows and *Dialog Parent* unloaded, so there is nothing to
turn off. They are back when you turn ours off (*Dialog Parent* after the next
login). Do turn off effects from the store that animate windows or popups.

[qdrnt Linux](https://github.com/mrquantumoff/qdrnt-linux) does all of this, and
the rebuilds below, on its own.

Other distributions: build with CMake (Qt 6, KF6, KDecoration3,
extra-cmake-modules, KWin's headers for the effects; at runtime Python 3, `vips`
and the Papirus icon theme).

```sh
for dir in . kwin; do
    cmake -S $dir -B $dir/build -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE=Release
    cmake --build $dir/build
    sudo cmake --install $dir/build
done
```

## Updates

- **KWin:** it only loads effects built for exactly its version, so
  `kwin-effects-qdrnt` has a release for each. The `[qdrnt]` repo builds it within a
  day of a new KWin. Without the repo, build `kwin/` again after every KWin update.
  Log in again afterwards; until then you see KWin's own animations. The theme
  package has the source too, in `/usr/share/qdrnt/kwin-effects`: copy it and run
  `makepkg -si` in the copy. On a system with `qdrnt-settings`,
  `qdrnt-kwin-effects.service` does that in the background when the repo is behind;
  `journalctl -u qdrnt-kwin-effects` shows how it went.
- **Qt:** the style keeps working after a Qt update. Until the theme is built again,
  new pages and lists in Qt Quick apps move Qt's way for up to a second, and text
  views can leave a hole while a page moves. The `[qdrnt]` repo builds it for a new
  Qt within a week.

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
