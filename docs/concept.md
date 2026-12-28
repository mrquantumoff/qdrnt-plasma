# Concept: qdrnt Glass

Quadrant's bold pill buttons and colour rules, laid out as frosted glass in
the style of macOS 27. The theme has no fixed background colour: every
surface is tinted from the wallpaper, so the desktop takes on the wallpaper's
colour. Text still sits on glass that is blurred and dimmed enough to stay
readable.

![Concept mockup](concept.png)

The mockup is [concept.html](concept.html), built from `concept.template.html`
by `build-concept.py`, which inlines the Papirus-Dark icons and fills in a
palette from [`adapt/qdrnt_palette.py`](../adapt/qdrnt_palette.py).
`build-concept.py --wallpaper <image> --out <file>` renders the same mockup
over a real wallpaper, with the palette derived from it.

## Where each half comes from

Window buttons stay KDE: Breeze's layout and glyphs, on the right.

| From Quadrant | From macOS 27 |
|---|---|
| Pills everywhere, `font-extrabold` on buttons | Lightly blurred glass for the panel, dock and menus |
| Emerald for create/confirm (`#10b981`), red only for destructive actions on hover or confirm | Accent colour drives selection, focus and the default action |
| The brand gradient (emerald → amber → orange) for progress and the logo | A thin bright rim on the top edge of glass, like light catching it |
| Inter | Large, matching corner radii: window → card → control step down evenly. Sidebars as an inset card |
| The website's haze and block grid, as the fallback wallpaper | Floating sidebar and toolbar. A transparency slider (macOS 27) |

## Principles

1. **Three materials.**
   - *Frost*: the desktop shell and short-lived popups (panel, dock, menus,
     combo popups, tooltips, OSDs), and window chrome (titlebar, toolbar,
     sidebar, window background). A strong, vivid blur under a 75 % tint.
   - *Cards*: lists and settings groups. A 45 % layer over the frosted window,
     so they are darker than it but still let its colour through.
   - *Matte*: what you type in (editors, text fields). Opaque.
2. **The wallpaper sets the colour.** One hue is taken from the wallpaper.
   Every neutral is a very dark, low-saturation shade of it, and the accent is
   the same hue made vivid. Raised surfaces and controls are translucent white,
   so they pick up whatever is behind them.
3. **Semantic colours stay fixed.** Emerald means create/confirm and red means
   destructive, whatever the wallpaper. Only the accent moves.
4. **Pills and concentric corners.** Controls are fully rounded. Containers use
   radius = child radius + padding, so their corners line up.
5. **Readability wins over prettiness.** The frost tint is the same on every wallpaper, and most of what you see.
   Text on the accent is white unless it would fall under 4.5:1 contrast.
6. **Things move like objects.** A highlight, knob or pill travels to its new
   place on a spring that never passes it, and does not fade out here and in
   there. [motion.md](motion.md) has the rules.

## The palette algorithm

[`adapt/qdrnt_palette.py`](../adapt/qdrnt_palette.py) is the reference. The style will implement the
same steps.

1. **Find the wallpaper's hue.** Shrink the wallpaper to about 64 px wide.
   Each pixel votes for its hue with a weight equal to its chroma, so greys,
   blacks and whites don't count, and a small bright sunset outweighs a large
   dark wall. The peak of the 36-bin hue histogram, refined by a circular mean
   of the pixels near it, is the hue. If the wallpaper has almost no colour,
   Quadrant blue (hue 221°) is used.
2. **Measure brightness:** the mean relative luminance of the wallpaper.
3. **Derive the tokens** from hue *h*, saturation *s* and brightness *Y*:

| Token | Value | Used for |
|---|---|---|
| `base` | hsl(*h*, 0.55·min(*s*, 0.5), 10 %) | Darkest neutral |
| `glass` | hsl(*h*, same, 14 %) at 75 % | Panel, dock, menus, tooltips, OSDs |
| `window` | hsl(*h*, same, 14 %) at 75 % | Frosted: window background, titlebar, toolbar, sidebar |
| `group` | hsl(*h*, same, 10.5 %), 45 % over a frosted window | Cards and settings groups |
| `matte-control` | hsl(*h*, 0.8 × same, 20 %), opaque | Matte: text fields, search, breadcrumbs |
| `surface` | hsl(*h*, same, 10 %), 45 % over a frosted window, opaque in editors | Lists, editors |
| `raised` / `control` | white at 8 % / 13 % | Buttons. Segmented controls are flat: a `raised` track with the selected segment in `control`, no shadow or rim |
| `text` / `muted` | hsl(*h*, 20 %, 97 %) / hsl(*h*, 14 %, 72 %) | Text |
| `accent` | hsl(*h*, clamp(*s*, 60 %, 85 %), 48 %) | Selection, default button, checkboxes, slider fill |
| `focus` | Accent at 72 % lightness, 2 px ring, 2 px offset | Focus rings on fields, run indicators |
| `accent-faint` | Accent at 12 % | Fill inside the hover/focus ring of menu and list items: a 1.5 px accent ring, not a solid fill |
| `on-accent` | White, or `#0b0d12` if white is under 4.5:1 | Text on accent |
| Papirus folders | The nearest `papirus-folders` colour to *h* | Folder icons |

Fixed tokens:

| Token | Value |
|---|---|
| `positive` | `#10b981`, button fill `#059669` |
| `destructive` | `#dc2626`, only on hover or confirm |
| `brand` | `#10b981` → `#fbbf24` → `#ea580c`: progress bars and the logo only |
| `glass.rim` | white at 11 % all round |
| `glass.blur` | 27 px radius, saturation 2.15×, contrast 1.28×, brightness 0.96×. Behind `glass` and `window` only |
| Radii | window 22, card 16, menu 20, control and menu item: full pill |
| Spacing | 4 px grid. Controls 32 px tall, 36 px in touch mode |
| Font | Inter: 13 px body, 800 weight on buttons, 600 on headings |

## How it adapts on a real desktop

Plasma already does the first half. With *Accent colour from wallpaper* on
(System Settings → Colours), the wallpaper plugin reports a colour and Plasma
writes it to `kdeglobals` as the accent. Every app is then notified that the
palette changed.

- **The style and decoration** read only that accent colour, and derive every
  other token from its hue as above. A wallpaper change repaints every app
  with no restart.
- **The colour scheme** turns on Plasma's *tint all colours with accent*
  option, so GTK apps and Plasma itself follow too.
- **Live wallpapers** (your waywallen setup) may not report a colour to
  Plasma. If not, a small helper, `qdrnt-accent`, samples the current frame
  with this same algorithm and sets it with
  `plasma-apply-colorscheme --accent-color`.
- **Papirus folders** follow with `papirus-folders -C <colour>`, which the
  same helper can run. This needs `papirus-folders` from the AUR.

## Parts

| Part | What it looks like | How it's built |
|---|---|---|
| **Application style** (`style/`) | Pill buttons. Translucent pill text fields. Glass menus, combo popups and tooltips with a rim. Frosted window chrome and cards with matte fields and editors. Thin overlay scrollbars. Sidebars (`QListView` in a dock/side panel) as an inset card, slightly lighter than the window | Breeze fork. Breeze already supports translucent menus with KWin blur. Frosted windows need the style to mark the window as translucent and request blur behind it, as the Lightly and Darkly forks of Breeze do, while painting editors and fields opaque |
| **Window decoration** (`decoration/`) | Frosted like the window, no visible edge between titlebar and toolbar. Breeze-style buttons on the right: plain minimise (chevron down), maximise (chevron up) and close (×) glyphs. A circle appears on hover, red for close | KDecoration3 fork of Breeze's decoration |
| **Colour schemes** (`colors/`) | `qdrnt Glass Dark` (main) and `qdrnt Glass Light`, both with accent tinting on | `.colors` files. GTK follows through kde-gtk-config |
| **GTK** (`gtk/`, `adapt/qdrnt_apps/gtk.py`) | Pills, cards of 16 px, menus of 20 px with a rim, windows of 22 px (square when maximized or tiled, where Rounded Corners does the rest), emerald for `suggested-action`, red for `destructive-action` only under the pointer, progress in the brand gradient, sidebars as inset cards. Solid, in the title bar's tint over the base. In libadwaita a radius is 17 px and not a full pill, because the user's CSS overrules an app's own and a large picture button must not become an ellipse | A theme over Breeze's that names only the colours of `colors.css`, so it is right with any scheme; for libadwaita named colours for light and dark in one file, imported from `gtk.css` |
| **Plasma style** (`desktoptheme/`) | Floating panel and a separate dock, both glass with a rim. Pill-shaped task indicators. Applets in glass cards | SVGs + `metadata.json`, blur on via `contrast`/`blur` hints. Colours come from the scheme, so it follows the accent |
| **Global theme** (`look-and-feel/`) | Ties the parts together and sets Papirus-Dark icons, Inter, accent-from-wallpaper, and the fallback wallpaper | Look-and-feel package |
| **Task switcher** (`tabbox/`) | One pane of frost in the middle of the screen, live windows in rows, one ring in the accent that travels | KWin window switcher package, QML only, so it needs no rebuild for a new KWin. The Plasma style draws the pane: the blur, the tint, the rim and the shadow |
| **Reduce transparency** (`matte/`) | Glass becomes solid in its own colour; shadows and round corners stay | Scripted KWin effect, so it needs no rebuild for a new KWin. The shader divides a pixel by its alpha, which gives the tint without what is behind it, so it follows light, dark and adapted colours without a setting. It works on a picture of the window, retaken when the window draws, at most once a frame. Blur, Better Blur DX and the veil are unloaded through KWin and loaded again; the switches in kwinrc stay as they are |
| **Fallback wallpaper** | Dark base with the website's green and orange haze, dither noise, and the faint block grid | Generated SVG/PNG at standard sizes |
| **Zed theme** (`adapt/qdrnt_zed.py`) | The whole window frosted, the editor and terminal too, unlike editors elsewhere in the theme. Matte menus and popups. Keywords in the wallpaper's hue; functions sky, strings emerald, types amber and constants pink, with violet replacing whichever is nearest to that hue, unless violet is nearer still | Theme file written by `qdrnt-adapt`; Zed asks KWin for the blur |
| **Konsole colour scheme** (`adapt/qdrnt-adapt`) | The terminal frosted like the title bar, with the same 16 colours as Zed's terminal | Colour scheme file written by `qdrnt-adapt`; Konsole asks KWin for the blur |
| **Themes for other apps** (`adapt/qdrnt_apps/`) | The tokens under each app's own names, its layout left alone. Zen and Cider are frosted, the others solid, in the tokens as they look over the window. Fills are `accent` with `on-accent`; text, links and icons are `focus`, because a dark `accent` can't be read. Pill buttons, menus of 16 px and dialogs of 20 px where the app allows it | One module for each app, writing files only. A theme is turned on at most once and only without a choice of the user's (`first_time()`), and not while an app runs that would write its settings over ours (`running()`). An app that goes from dark to light by itself gets both palettes (`variants()`) |
| **Themes for terminals and their programs** (`adapt/qdrnt_apps/`) | Terminals are the window's frost with `ansi()`'s 16 colours: bright black, in which programs write comments, and the dim colours keep 3:1. Programs in them have no background of their own, or none at all but the terminal's 16 colours if they can't load a theme again (micro). Matte where there is no blur to ask for: Alacritty, fuzzel, rofi. mpv is always dark, because it lies on a video. Code is coloured as in Zed (`syntax()`) | A theme file and one line that turns it on (`turn_on()`). Running ones follow by watching the file or by the signal they document (`reload()`), sent only to a process whose `/proc/PID/exe` is that program and that handles the signal. Programs on the terminal's background only get it inside a terminal that follows too, or they would end up dark on dark |
| **Helper** (`accent/`) | Nothing visible: keeps the accent and folder colour in step with live wallpapers | Small daemon, only if the wallpaper plugin doesn't report a colour |

## The liquid glass effect on KDE

- **Blur and tint:** KWin's blur effect does this already. A style or Plasma
  theme only has to mark a region as translucent and request blur. This works
  today.
- **Refraction (bent light at the edges):** not possible from a `QStyle`. Better Blur DX 2.6.0
  has it on 6.8, with one strength for all windows. At 100 % and 175 % scaling its maximum (30)
  changes a pixel by at most 8 to 18 of 255, because the 27 px blur and the 75 % tint hide it.
  It stays off: it would only show with a much weaker blur, which would make text harder to
  read.
- **Transparency slider:** the style scales the `glass` alpha by a setting in
  its KCM, like macOS 27's slider. 0 % makes menus and popups solid too, which
  is also what happens when blur is off.

Blur is currently disabled in your KWin config (`blurEnabled=false`). The
theme will need it on, or Better Blur DX.

## To install

- `papirus-folders` (AUR), for folder colours that follow the wallpaper.

## Open questions

1. **Green and red wallpapers.** Answered: the accent's hue is pushed away. It stays 24 degrees
   from hue 157 (emerald) and 22 from hue 358 (red), and the push fades out at 1.6 times that
   distance. The OKLab distance to those fills is now at least 0.07; it was 0.034 to green and
   0.039 to red. In the exact middle of each range the accent jumps from one side to the other.
2. Should the panel be a **top bar + bottom dock** (macOS), or a single
   floating bottom panel?
3. **Light variant.** Answered: a second global theme. Its lightness, in the wallpaper's hue:
   base 90 %; window and glass 95 % at 75 % opacity; surface 98.5 %; group 97.5 %; matte
   control 88 %; text 11 %; secondary text 25 %; focus and links are the accent, darkened to
   5.5:1. Green and cyan status colours are darker than in dark.
