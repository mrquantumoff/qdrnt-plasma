# qdrnt-plasma

**qdrnt Glass**: a dark or light KDE Plasma 6 theme that takes its colours from your
wallpaper. It has Quadrant's pill shapes, its emerald for buttons that add
something, red for what deletes, and its emerald-to-orange gradient in progress
bars. All of that is on subtle frosted glass, with the materials and the motion of
[Tokamak](https://nicco.love/tokamak/design/). It runs on an unmodified KWin
and Plasma.

![Dolphin with an open context menu, over the Quadrant Effects page of System Settings, with the top bar and the dock](docs/screenshot.png)

*Version 0.9.3 with its own top bar and dock, and qdrnt Linux's settings: Better Blur DX
as [below](#frost), and a thin outline from KDE Rounded Corners. The wallpaper is Plasma's
Elarun, by Nuno Pinheiro (LGPLv3).*

The application style is a native C++ `QStyle` plugin, not a Kvantum theme.
Qt Widgets apps use it directly; Kirigami/QML apps use it through
`qqc2-desktop-style`.

## What's in it

| Directory | Component |
|---|---|
| `style/` | Application style (`QStyle` plugin, forked from Breeze 6.8.4): pill buttons, fields and tabs, round menus with a ring highlight, see-through cards, sidebars as inset cards, frosted main windows and dialogs with solid fields and editors; what can be clicked is lit by the pointer |
| `decoration/` | Window decoration (KDecoration3, forked from Breeze): Breeze-style buttons on the right, 22 px corners that the content follows |
| `kwin/veil/` | KWin effect: softens what lies around the surface you are using |
| `kwin/motion/` | KWin effect: windows, popups, menus and tooltips grow out of what opened them and return to it |
| `matte/` | KWin effect: draws glass solid in games and when there is no blur. A script, so it runs in every version of KWin |
| `peek/` | KWin effect, a script: while you look at the desktop, every window is in the corner next to it. Comes with `kwin/motion/`, in the place of KWin's *Window Aperture* |
| `logout/` | KWin effect, a script: the windows fade out while you log out |
| `kwin/gestures/` | KWin effect: desktops and the overview follow the fingers and keep their speed |
| `kwin-settings/` | *Quadrant Effects*, the page for these effects in System Settings |
| `desktoptheme/` | Plasma style, generated: glass panels, popups and tooltips; pill controls for every applet; running-app indicators in the task manager |
| `widgets/` | [Widgets](#widgets) for the desktop, the panel and the system tray |
| `lookandfeel/` | Global themes *qdrnt Glass* and *qdrnt Glass Light*, with [Inter](https://rsms.me/inter/) as the font, an optional top bar + dock layout and a Quadrant splash screen in the wallpaper's hue |
| `gtk/` | GTK theme, generated: Breeze's with the theme's pills, cards, menus and title buttons on top, for GTK 3 and for GTK 4 without libadwaita |
| `tabbox/` | Task switcher for Alt+Tab: live windows on one pane of the theme's glass |
| `adapt/` | `qdrnt-adapt`: derives a colour scheme, the Papirus folder colour, a Konsole colour scheme, a style sheet for libadwaita and themes for Zed, Quadrant, the apps [listed below](#apps) and [terminals, editors and command line tools](#terminals-editors-and-command-line-tools) from the current wallpaper, and re-applies them when it changes; also sets the frost opacity |
| `packaging/arch/` | `PKGBUILD` that builds this checkout; the one for the KWin effects is in `kwin/` |
| `docs/` | [The rules of motion, glaze and veil](docs/motion.md), the design concept and the generator for its mockup |
| `tools/` | Breeze importer, offscreen style gallery |

## How the colours adapt

`qdrnt-adapt --watch` runs as a systemd user service. When the wallpaper
changes (an image, a slideshow, or a waywallen / Wallpaper Engine scene), it:

1. picks the wallpaper's dominant hue from a chroma-weighted hue histogram;
2. writes a full KDE colour scheme: dark or [light](#light) neutrals of that hue, an accent
   at `hsl(h, 60–85 %, 48 %)`, fixed emerald/red semantic colours. On a green or red
   wallpaper the accent's hue moves aside, so that it can't be taken for *create* or
   *delete*;
3. sets the frost opacity, 75 %, for menus, popups, panels, title bars and windows.
   This also resets the *Menu* slider on the style's *Transparency* page; to keep your
   own value, put `Manual=true` in the `[Adaptive]` group of `~/.config/qdrntrc`;
4. points the `Papirus-qdrnt` icon theme's folders at the Papirus colour nearest to the
   accent, and its other icons at Papirus' dark or light ones;
5. writes a *qdrnt Glass* theme for [Zed](https://zed.dev), if Zed is installed;
6. writes a *qdrnt Glass* colour scheme for Konsole, if Konsole is installed;
7. writes a *qdrnt Glass* theme for [Quadrant](https://usequadrant.dev), if you have started it once;
8. writes a style sheet for libadwaita apps, and turns on the *qdrnt Glass* GTK theme for all
   other [GTK](#gtk) apps, once;
9. writes a *qdrnt Glass* theme for each [app below](#apps) that is installed.

The style, decoration and Plasma style all draw from the colour scheme, so
everything follows. In dark mode, a wallpaper package's dark picture counts. If you pick
another colour scheme, it is left alone until you pick a *qdrnt Glass* one again. Without a
wallpaper image, or with one that has almost no
colour, it falls back to Quadrant blue.

## Light

*qdrnt Glass Light* is the same theme with light glass. Choose it in System Settings →
Global Theme, or with

```sh
plasma-apply-lookandfeel -a org.qdrnt.glass.light.desktop
```

To have it by day and the dark one by night, turn on *Switch to Dark Mode at Night* on the
same page, with *qdrnt Glass Light* as the light theme and *qdrnt Glass* as the dark one.
`qdrnt-adapt` follows within about three seconds, with the colours of the wallpaper.
`Appearance=light` or `Appearance=dark` in the `[Adaptive]` group of `~/.config/qdrntrc`
overrules the global theme.

Zed's theme follows at once. Quadrant reads its themes when it starts or when you open its
settings, and Konsole windows that are already open keep their colours until you restart
Konsole.

The outline from KDE Rounded Corners ends in a dark grey, which would be a black line around
a light window. If its colours are the ones from qdrnt Linux's settings, `qdrnt-adapt` changes
them with the theme. It leaves your own colours alone.

## Frost

Popups, panels, title bars, toolbars and many windows are *frost*, after Tokamak's
material of that name: a 27 px blur, saturation 215 %, contrast 128 %,
brightness 96 %, and a 75 % tint of the wallpaper's hue on top. The style draws the
tint, KWin does the rest. For these numbers, turn on the Better Blur DX effect instead
of KWin's own Blur (it comes with `kwin-effects-qdrnt`), with this in the `[Effect-better-blur-dx]` group of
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

Whole windows are frosted in Qt Widgets apps, such as Dolphin and Kate, and in Zed, Konsole,
Kwi, kitty, Ghostty, foot and WezTerm. Kirigami, GTK and most Electron windows are solid, and only their title bar is
frosted, if KWin draws it. Zen and Cider are frosted by name, through `WindowClasses` of
Better Blur DX. Some apps that render video or GL, such as Krita, Kdenlive,
OBS and VLC, are excluded by name. The list is `FrostedWindowsExclude` in the `[Style]`
group of `~/.config/qdrntrc`; your own value replaces the whole list.

Panels are frosted when their opacity is *Translucent*, as in the theme's own layout.
Plasma's default, *Adaptive*, turns solid when a window touches the panel.

## Veil

What lies right around the active window, an open popup, KRunner or a
tooltip is very slightly blurred and loses some colour, and gets clear again further
away. Panels, windows tiled next to the active one, and the button a popup came
from stay sharp; around a panel's tooltip, only the item it describes does.
Menus and dialogs have no veil of their own unless you turn it on.

It is subtle on purpose. System Settings → Window Management → *Quadrant Effects*
has that, and sliders for the blur, the colour that is left and how far it reaches. Without
blur it only takes colour away. Tokamak's own values are 2 px, 88 % and 200 px.

## Reduce transparency

Glass needs blur, and blur needs the graphics card. *Reduce transparency*, at the top of
System Settings → *Quadrant Effects*, makes windows, panels, popups and menus solid, in the
colours they already have, and unloads the blur and the veil meanwhile.

- *In games and when blur is not available* (the default): while a game has a window that
  isn't minimised, and for five seconds after the last one is gone. Also after an update of
  KWin, until Better Blur DX is rebuilt for it. If KWin's own blur stands in, nothing changes.
- *Always*
- *Off*

Games are recognised by their window: Steam's Proton games, gamescope, Minecraft, the usual
names of Unreal, Source and Unity programs, and any Wine program in fullscreen. For others,
give *Reduce Transparency* a key under Shortcuts → KWin. It has none by default, and switches
to the opposite of what is on the screen.

A fullscreen game is left alone, and so is everything it covers. Of other programs in
fullscreen, only terminals, Dolphin, Kate and Zed become solid, so that videos lose nothing.
Previews in the overview and the task switcher still show glass.

## Motion

Things that move or change size are springs without overshoot, colours and
opacity are short fades. An animation that is interrupted turns round where it
is and keeps its speed.

- **Popups, menus and tooltips** grow out of the button, item or pointer they come
  from, and go back there. So do windows that you open from a panel, minimize or
  restore; others fade in and out in place. When both directions change, one leads, so
  they move in an arc.
- **A window that is maximized, restored or tiled** moves to its new size without being
  stretched: its buttons, scroll bar and outline go with the edges.
- **Inside apps and popups**, a new page comes from the right and going back
  brings it from the left. Lists close the gap when an item leaves, folders
  unfold in Dolphin's trees, and
  highlights, tab pills, slider knobs and progress bars travel to where they are
  going.
- **On the touchpad**, desktops and the overview stay under the fingers. Past a
  quarter of the way, or after a flick, they finish at the speed of the fingers.
  The windows in the overview keep their glass, with the settings of the blur effect
  (it shows the wallpaper, not the windows behind).
- **The overview** (Meta+W, or four fingers up) is made of the theme's glass over the
  blurred wallpaper. One pane on top holds the search field and, below it, the desktops, small, with
  a ring that goes with the fingers. A window can be dropped on a desktop there, on the
  plus for a new one, or past the last desktop at the right. A click on a desktop at
  the side goes there. Typing searches with KRunner,
  and the results take their place. At the bottom the dock stays where it is, with
  its magnification. An app dragged from it to a desktop, small or large, or to the plus
  opens a window there. The application launcher comes first in that dock, with the icon
  it has in the panel. A click on it closes the overview and opens the launcher's menu.
- **The task switcher** (Alt+Tab) is one pane of the theme's glass with every window on it,
  live, in its proportions and with the icon of its app. One ring goes to the selected
  window. The arrow keys and the wheel move it too, a click goes to a window, and a middle
  click or the button in its corner closes it. With many windows the rows get lower, and
  then they scroll.
- **In the dock**, icons grow towards the pointer (to twice their size, and only in a
  panel at the bottom of the screen; System Settings → Application Style → configure
  *Qdrnt* → *Dock* has a slider for it), and the dot under a running app stretches into
  a pill when the app gets focus. While an app downloads or copies, it is a small progress
  bar instead of Plasma's fill behind the icon.

**Glaze** is light from the pointer. Buttons, tabs, check boxes, menus and the items of
lists begin to glow with their whole outline when the pointer comes close. What it is on
is lit, brightest where the pointer is, and a click sends a wave of light across it. What does something when it is clicked is lit in
the colour of the text, what can be selected or switched on in the accent colour. Text
fields, the current tab and everything that is disabled stay as they are, and touch leaves
no light. This is in Qt and KDE apps and in Plasma's popups, and the icons of the dock are
lit on their own outline. It can be switched off in System Settings → Application Style →
configure *Qdrnt* → *General*.

[docs/motion.md](docs/motion.md) has all times and curves. The animation speed in
System Settings scales all of it, and *Instant* turns it off. Veil, the motion of
windows and popups, and the gestures can be switched off one by one in System Settings →
Window Management → *Quadrant Effects*.

## Widgets

Plasma's own widgets get the look of Tokamak's, in this theme's glass: a popup and a widget on the
desktop are one sheet of it, with a bold title, and today is an accent box in the calendar. This
comes with the Plasma style and the application style, so it reaches widgets from the store too.
Plasma's analog clock is a round card with a tick for each minute, and its media player shows the
cover on the glass instead of on a dark box.

The arrow in the system tray opens a control centre: tiles for networks, Bluetooth,
notifications and power, sliders for the volume and the brightness, and what is playing. Each
leads to the page that Plasma has for it, and a middle-click or the wheel on a tile does the same as
on its icon in the panel. Only what is in your system tray is there, and it isn't repeated
among the icons below. To take something out, disable it under *Configure System
Tray…* → *Entries*.

The package adds widgets of its own. Right-click the desktop or a panel → *Add or Manage
Widgets…* to find them. None is added for you, and Plasma's own stay as they are.

| Widget | What it does |
|---|---|
| *qdrnt Launcher* | An application launcher with a tab for favourites and for each kind of application, all on one page without scrolling. Typing searches |
| *Keyboard Shortcuts* | Every global shortcut, with a search for its name or its keys. A click runs it. **Meta+H** opens the same list in a window |
| *Trash Folder* | The files in the trash, to restore or delete for good with a right-click. Drop files on it to throw them away |
| *Markdown Note* | A sticky note. `# ` starts a title, `- ` a list, and `**bold**`, `*italic*`, `~~done~~` and `` `code` `` do what they say while you type. Under *Sync* it can be kept in a file that Nextcloud, Syncthing or another program shares between your computers; a `.md` file stays Markdown, and what you don't change in it stays as it was; other files only get the text. When two computers change the note at the same time, both versions are kept: the other one is in a file next to it, and the note says so. If the file can't be reached, the note keeps what you type and writes it later. It checks the spelling if System Settings → Spell Check does that by default and there is a dictionary |
| *Timer and Stopwatch* | One tab for each. Set the time with the wheel, the arrow keys, by typing or with a button. Both go on while the computer sleeps or you are logged out |
| *Weather and Alerts* | The weather for a place, or for where you are, in the next hours and days. Official alerts from Germany, the United States and Canada are shown, each once as a notification. If a service doesn't answer, the alerts from before stay |
| *Processor*, *Memory*, *Network*, *Disk Space*, *Top Processes* | System monitors. A value above a limit turns yellow, then red. The limits are 80 % and 95 %, and can be changed in the widget's settings; where there is no highest value, as for the network, nothing changes colour |
| *Now Playing* | The cover, the title and the controls of whatever plays. The cover opens the player |
| *Speakers and Microphone* | A slider for each of the two in use. In a panel, the wheel changes the volume and a middle-click mutes it. Needs `plasma-pa` |
| *Battery and Power* | The charge, the time left and the health of the battery, and the power profile. Needs `powerdevil` |
| *Photo Frame* | A picture, or the pictures of a folder one after the other. Drop them on it |
| *Picture Puzzle* | Fifteen pieces and a gap, with numbers or with a picture of yours. Click a piece or use the arrow keys |
| *Dot Clock* | The time in binary: a column of dots for each digit, 8, 4, 2 and 1 from the top |
| *Overview* | A button for KWin's overview |
| *Num Lock Status* | Whether Num Lock is on. On Wayland a widget can't switch it |

*Weather and Alerts* and *Num Lock Status* can go in the system tray: right-click it → *Configure System Tray…* →
*Entries*.

The forecast is from [Open-Meteo](https://open-meteo.com) (CC BY 4.0), which gets the place rounded
to about a kilometre, and so do the weather services that give the alerts. Your location is
only looked up if you turn that on. It needs `geoclue` and `qt6-positioning`.

If Meta+H is already taken by something of yours, that keeps it. Change either under System
Settings → Shortcuts.

## Zed

`qdrnt-adapt` keeps `~/.config/zed/themes/qdrnt-glass.json` up to date, and a
running Zed follows it. Pick *qdrnt Glass* in Zed's theme selector
(`Ctrl+K Ctrl+T`) once. If it isn't listed because you just installed Zed or
updated this package, run `systemctl --user restart qdrnt-adapt`. The whole
window is frosted, the editor and terminal included; menus and popups are matte.
Keywords take the wallpaper's hue.

## Quadrant

`qdrnt-adapt` keeps `qdrnt-glass.json` in Quadrant's `themes` folder up to date. Pick
*qdrnt Glass* once, under Settings → Color theme. If it isn't listed, run
`systemctl --user restart qdrnt-adapt` and open the settings again. Quadrant reads its
themes when it starts and when its settings open, so after a wallpaper change it
keeps its colours until then.

From Quadrant 27.1.1-preview.2 on, the window is frosted like the title bar, and its panels,
cards and menus are matte. An older Quadrant refuses a theme with an opacity, so it gets an
opaque one. After you update Quadrant, the frost comes with the next wallpaper change or login,
or with `systemctl --user restart qdrnt-adapt`. An AppImage always gets the opaque theme.

The version after that lets a theme colour cards, the rail and each kind of button on its own.
There, cards rise from their panel, and one bright button to a card stands among soft tints of
the wallpaper's hue.

## Konsole

`qdrnt-adapt` keeps `~/.local/share/konsole/QdrntGlass.colorscheme` up to date.
Pick *qdrnt Glass* once, under Settings → Edit Current Profile → Appearance.
The terminal is frosted like the title bar, and has the same 16
colours as Zed's. Konsole reads the file when it starts, so after a wallpaper
change, windows that are already open keep their colours.

## GTK

GTK apps have the same buttons, fields, lists, menus and title buttons as the rest of the
desktop, light or dark. Their windows are solid, in the colour that a title bar has without
its transparency, because GTK can't blur what is behind it. This needs `breeze-gtk` and
`kde-gtk-config`.

- **GTK 3, and GTK 4 without libadwaita**, use the GTK theme `qdrnt-glass`. `qdrnt-adapt`
  turns it on once, and only if the GTK theme was Breeze. To use another, pick it in System
  Settings → Colors & Themes → Application Style → *Configure GNOME/GTK Application Style*.
- **libadwaita** ignores themes. `qdrnt-adapt` writes `~/.config/gtk-4.0/qdrnt.css` for it and
  adds one line to `gtk.css` that imports it. Your own rules in `gtk.css` stay, and win.

Running GTK 3 apps follow the wallpaper at once. GTK 4 apps get the new colours when you start
them again; those with libadwaita do follow a change between light and dark.

Flatpak apps don't see these files. For those with GTK 4:

```sh
flatpak override --user --filesystem=xdg-config/gtk-4.0:ro
```

If you go back to another application style, `qdrnt-adapt` takes all of this away again. If you
disable `qdrnt-adapt` first, delete the line `@import 'qdrnt.css';` from
`~/.config/gtk-4.0/gtk.css` and pick the *Breeze* GTK theme.

## Apps

`qdrnt-adapt` also keeps a *qdrnt Glass* theme up to date for these apps, dark or light
with the desktop. It turns a theme on at most once, and only if you have not picked one
yourself. What you choose afterwards stays. If you install an app later, run
`systemctl --user restart qdrnt-adapt`, or wait for the next wallpaper change.

| App | What you do | New colours come |
|---|---|---|
| Firefox, Zen, LibreWolf, Waterfox, Floorp, Thunderbird | nothing, restart it once | at the next start |
| OBS Studio (30.2 and newer) | nothing | at the next start |
| Heroic Games Launcher | nothing | at the next start |
| VS Code, VSCodium, Code - OSS, Cursor | nothing | at once |
| Obsidian | nothing | at once |
| Vesktop, Vencord, Equicord, Equibop, BetterDiscord | nothing | at once |
| Telegram | open the file once, see below | at once |
| Cider 4 | pick it once, see below | at once, with the file watcher on |
| Spotify with [Spicetify](https://spicetify.app) | apply it, see below | after `spicetify refresh` |

If a theme that should come on by itself does not, the app was probably open, or you had
picked a theme in it before. Pick *qdrnt Glass* in the app's own theme settings then.

**Firefox and its relatives.** The theme is `chrome/qdrnt-glass.css` in each profile you have
used, imported at the top of `userChrome.css` and `userContent.css`, so your own rules win. It
sets colours and corners and leaves the layout alone. Zen is frosted, the others are solid. A
theme from the add-ons page, a Zen space with colours of its own and private windows keep their
look. If you have stylesheets of your own but they are switched off in `about:config`, nothing is
turned on. To remove the theme, delete the `@import "qdrnt-glass.css";` line from both files.

**Telegram.** Settings → Chat Settings → *Choose from file*, open
`~/.local/share/TelegramDesktop/qdrnt-glass.tdesktop-theme` and press *Keep changes*. In the
Flatpak the file is in `~/.var/app/org.telegram.desktop/data/TelegramDesktop`. Telegram watches
the file from then on, so leave it where it is.

**Cider 4.** Settings → Extensions, turn on *qdrnt Glass*, and turn on the theme file watcher
there for new colours without a restart. The window is frosted if Cider's window is
transparent and its vibrancy is not *None* (both in its visual settings).

**Spotify.** Spicetify copies a theme into Spotify's own files, so `qdrnt-adapt` never applies
it for you:

```sh
spicetify config current_theme qdrnt-glass color_scheme qdrnt
spicetify apply
```

**VS Code.** Both variants come as a small local extension, and the editor changes between them
with the desktop (`window.autoDetectColorScheme`). If you uninstall the extension, it stays gone.

**Obsidian.** Themes belong to a vault, so each vault gets it.

**Apps without a theme of ours:**

- qBittorrent, Prism Launcher and LibreOffice, installed as packages, draw with the Qt style and
  follow the desktop already. In Prism, leave the theme on *System*.
- Discord's own client loads no themes. The theme needs one of the clients in the table, and
  `qdrnt-adapt` does not install them.
- Steam can only be themed by patching it with a mod such as Millennium.
- JetBrains IDEs take themes only as plugins from an archive.
- Signal has no themes.

## Terminals, editors and command line tools

The same goes for these as for the [apps above](#apps): `qdrnt-adapt` writes a *qdrnt Glass* theme if the program is there, and turns it on once, with one line in its config, if you have no theme there. To go back, take the line out.

| App | What you do | New colours come |
|---|---|---|
| Kwi, kitty, Ghostty, WezTerm | nothing | at once |
| Alacritty | nothing | at once; it is solid, see below |
| foot | nothing | in new windows |
| btop, Helix, cava | nothing | at once |
| micro | nothing | at once, with the terminal's colours |
| Kate, KWrite, KDevelop | nothing | at the next start |
| Vim, Neovim | `:colorscheme qdrnt-glass`, with `termguicolors` | at once, in Vim with the next key |
| k9s | nothing | at the next start, or at once with `reactive: true` |
| mpv | nothing | at the next start |
| fuzzel, rofi | nothing | at the next start |
| qt5ct, qt6ct | nothing | at the next start of an app |

The terminals are frosted like the title bar and have the same 16 colours as Konsole's, dark or light. btop, Helix, micro, Vim and cava draw on the terminal's background. Inside Konsole, foot or tmux, an open btop, Helix or Vim keeps its colours, because the terminal around it does too.

**Alacritty** is solid. Version 0.17 asks for blur in a way that KWin 6.8 no longer knows, and without blur the text of the window behind would show through.

**Kate** picks the theme by itself while its colour theme is the automatic one. An open window changes between dark and light with the desktop, but after a new wallpaper it shows Breeze's colours until you start it again.

**WezTerm and Neovim** have programs as their config. If you have a `wezterm.lua`, add `require("qdrnt-glass").apply(config)` to it yourself. In Neovim or Vim, put `set termguicolors` and `colorscheme qdrnt-glass` in your config.

**mpv** has dark controls in a light theme too, because they lie on the video.

**No theme needed:** fzf, lazygit, yazi, tmux and starship use the terminal's colours. bat and delta choose a dark or a light theme by the terminal's background. For Zellij, set `theme "ansi"`, and in opencode pick the theme *system*; both then use the terminal's colours. MangoHud has nowhere to put a theme but your own config, so it is left alone.

## Install (Arch / CachyOS)

```sh
(cd kwin && makepkg -si)
(cd packaging/arch && makepkg -si)
systemctl --user enable --now qdrnt-adapt.service
plasma-apply-lookandfeel -a org.qdrnt.glass.desktop
```

This keeps your panels. For the top bar and dock in the screenshot, add `--resetLayout`
to the last command. It replaces your whole desktop layout, widgets included. The dock starts with the
application launcher.

The global theme brings the task switcher with it. If you had qdrnt Glass before 0.15, run
the last command again, or pick *qdrnt Glass* in System Settings → Window Management →
Task Switcher.

The first package, `kwin-effects-qdrnt`, has the theme's KWin effects, which are on by
default; the theme depends on it. It also has
[Better Blur DX](https://github.com/xarblu/kwin-effects-better-blur-dx) and
[Rounded Corners](https://github.com/matinlotfali/KDE-Rounded-Corners), which are off until
you turn them on in System Settings → *Desktop Effects*, and replaces their own packages. Log out and in to load them. While they run, they keep KWin's own
animations of the same windows and *Dialog Parent* unloaded, so there is nothing to
turn off. They are back when you turn ours off (*Dialog Parent* after the next
login). Do turn off effects from the store that animate windows or popups.

[qdrnt Linux](https://github.com/mrquantumoff/qdrnt-linux) does all of this, and
the rebuilds below, on its own.

Other distributions: build with CMake (Qt 6.11 or newer with its private headers,
KF6 6.30 or newer, KDecoration3, extra-cmake-modules and Python 3; for the effects also
KWin's and Vulkan's headers, for the widgets libplasma's, or `-DWITH_WIDGETS=OFF`, and Better Blur DX and Rounded Corners from their own
repositories if you want them; at runtime Python 3, `vips`,
the Papirus icon theme and the Inter font).

```sh
for dir in . kwin; do
    cmake -S $dir -B $dir/build -DCMAKE_INSTALL_PREFIX=/usr -DCMAKE_BUILD_TYPE=Release
    cmake --build $dir/build
    sudo cmake --install $dir/build
done
```

## Updates

- **KWin:** it only loads effects built for exactly its version, so
  `kwin-effects-qdrnt` has a release for each. `[qdrnt]`, the package repo of qdrnt
  Linux, builds it within a day of a new KWin. Without the repo, build `kwin/` again
  after every KWin update. Log in again afterwards; until then you see KWin's own animations. The theme
  package has the source too, in `/usr/share/qdrnt/kwin-effects`: copy it and run
  `makepkg -si` in the copy. On a system with `qdrnt-settings`,
  `qdrnt-kwin-effects.service` does that in the background when the repo is behind;
  `journalctl -u qdrnt-kwin-effects` shows how it went.
- **Qt:** the style keeps working after a Qt update. Until the theme is built again,
  new pages and lists in Qt Quick apps move Qt's way for up to a second, and text
  views can leave a hole while a page moves. The `[qdrnt]` repo builds it for a new
  Qt within a day.

## Targets

Plasma 6.8, KF6 6.33, Qt 6.12.

## License

GPL-3.0. The project's own code is GPL-3.0-or-later (`LICENSE`). The style and
decoration are forked from KDE Breeze, and the overview (`kwin/gestures/Overview.qml`)
from KWin. Of the widgets, the launcher, the shortcuts, the trash and parts of others come from Tokamak
by Niccolò Venerandi, and the note and the model of the shortcuts from Plasma. They keep their original copyright notices and SPDX headers (GPL-2.0-or-later, LGPL-2.0-or-later, LGPL-2.1-or-later, BSD-3-Clause, MIT, or
GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL); their texts are
in `LICENSES/`. Glaze (`style/qdrntglaze*` and its shaders) follows Tokamak's, from Niccolò
Venerandi's patches to Union, and is under their license (LGPL-2.1-only OR LGPL-3.0-only OR
LicenseRef-KDE-Accepted-LGPL). Better Blur DX (GPL-3.0-or-later) and Rounded Corners (GPL-3.0-only) are
only packaged with the effects, not part of this source. The logo on the splash screen is from
[Quadrant](https://github.com/QuadrantMC/quadrant) (MPL-2.0). All of these are
compatible with distributing the whole under GPL-3.0.
