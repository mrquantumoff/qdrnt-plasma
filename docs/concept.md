# Concept: qdrnt Glass

Quadrant's dark slate palette and bold pill buttons, laid out as frosted glass
in the style of macOS 27. The wallpaper's colour reaches every surface, but
text sits on glass that has been blurred and dimmed enough to stay readable.

![Concept mockup](concept.png)

The mockup is [concept.html](concept.html), built from `concept.template.html` by `build-concept.py`, which inlines the Papirus-Dark icons. `build-concept.py --wallpaper <image> --out <file>` renders the same mockup over a real wallpaper.

## Where each half comes from

| From Quadrant | From macOS 27 |
|---|---|
| Slate base (`#0f172a` → `#334155`) and slate text | Windows, sidebars, menus and panels made of blurred, translucent glass |
| Blue primary (`#2563eb`), emerald for positive (`#10b981`), orange and amber as brand warmth (`#ea580c`, `#fbbf24`), sky for focus (`#38bdf8`) | A thin bright rim on the top edge of glass, like light catching it |
| Pills everywhere, `font-extrabold` on buttons | Large, matching corner radii: window → card → control step down evenly |
| Inter | Floating sidebar and toolbar that sit *on* the window instead of dividing it |
| The website's soft green-to-orange haze with dither noise, and the faint block grid | A transparency slider (macOS 27) that trades glass for solid surfaces |

## Principles

1. **Glass is a layer, not decoration.** Only things that float get glass: the
   panel, the dock, menus, popups, the sidebar, tooltips, the titlebar. Content
   areas (lists, editors, text) are solid slate, so text never sits on raw
   wallpaper.
2. **Colour comes from behind.** The slate is toned down: a desaturated base, and raised surfaces and controls are translucent white rather than slate fills, so they pick up the wallpaper's colour. The colour comes
   from the wallpaper and the haze showing through the blur, not from painting
   the surfaces themselves.
3. **One accent per action.** Blue is the default action, emerald confirms or
   creates, red is only for destructive actions that are hovered or confirmed.
   This is the same rule Quadrant uses.
4. **Pills and concentric corners.** Controls are fully rounded. Containers use
   radius = child radius + padding, so their corners line up.
5. **Readability wins over prettiness.** Glass gets heavy blur plus a dimming
   tint. macOS 27 had to make the same correction after Tahoe.

## Tokens (first draft)

| Token | Value |
|---|---|
| `bg.base` | `#151922` (slate-900 at about half its saturation) |
| `bg.raised` | white at 8 % over whatever is behind it |
| `bg.control` | white at 13 % over whatever is behind it |
| `glass.tint` | `rgba(21, 25, 34, 0.42)`, adjustable 0.25 to 0.9 with the transparency setting |
| `surface` | `rgba(21, 25, 34, 0.86)`: content areas (lists, editors) |
| `glass.rim` | `rgba(255, 255, 255, 0.14)` top edge, `0.04` elsewhere |
| `glass.blur` | 32 px radius, saturation boosted 1.4× |
| `text` / `text.muted` | `#f8fafc` / `#a3abb8` |
| `accent` | `#2563eb`, hover `#1d4ed8` |
| `positive` | `#10b981`, button fill `#059669` |
| `warm` | `#ea580c` → `#fbbf24` (brand gradient, used for highlights and the selection glow only) |
| `focus` | `#38bdf8`, 2 px ring, 2 px offset |
| `destructive` | `#dc2626`, only on hover or confirm |
| Radii | window 22, card 16, control: full pill, menu 14, menu item 8 |
| Spacing | 4 px grid. Controls 32 px tall, 36 px in touch mode |
| Font | Inter: 13 px body, 800 weight on buttons, 600 on headings |

## Parts

| Part | What it looks like | How it's built |
|---|---|---|
| **Application style** (`style/`) | Pill buttons in Quadrant's colours. Slate pill text fields. Glass menus, combo popups and tooltips with a rim. Thin overlay scrollbars. Sidebars (`QListView` in a dock/side panel) as a floating, inset glass card | Breeze fork. Breeze already supports translucent menus with KWin blur, which is extended here to sidebars and toolbars |
| **Window decoration** (`decoration/`) | No visible titlebar edge: the titlebar is the same glass as the toolbar. Round traffic-light-sized buttons drawn as slate circles, which show their colour on hover (close red, max emerald, min amber) | KDecoration3 fork of Breeze's decoration |
| **Colour schemes** (`colors/`) | `qdrnt Glass Dark` (main) and `qdrnt Glass Light` (slate-50 base, same accents) | `.colors` files. GTK follows through breeze-gtk |
| **Plasma style** (`desktoptheme/`) | Floating panel and a separate dock, both glass with a rim. Pill-shaped task indicators. Applets in glass cards | SVGs + `metadata.json`, blur on via `contrast`/`blur` hints |
| **Global theme** (`look-and-feel/`) | Ties the parts together and sets Papirus-Dark icons, Inter, and the wallpaper | Look-and-feel package |
| **Wallpaper** | Slate-900 base with the website's green and orange haze, dither noise, and the faint block grid | Generated SVG/PNG at standard sizes |
| **Icons** | Papirus-Dark, with blue folders to match `accent` | `papirus-icon-theme` (installed) plus `papirus-folders -C blue` |

## The liquid glass effect on KDE

- **Blur and tint:** KWin's blur effect does this already. A style or Plasma
  theme only has to mark a region as translucent and request blur. This works
  today.
- **Refraction (bent light at the edges):** not possible from a `QStyle`. It
  needs a KWin effect. Better Blur DX (`kwin-effects-better-blur-dx`, already
  installed) is the candidate. Whether it can do refraction on 6.8 needs to be
  checked. Without it, the rim highlight and a soft inner shadow give most of
  the impression.
- **Transparency slider:** the style reads `glass.tint` opacity from its
  config, with a setting in its KCM, like macOS 27's slider. 0 % gives solid
  slate for anyone who wants it, including when blur is off.

Blur is currently disabled in your KWin config (`blurEnabled=false`). The
theme will need it on, or Better Blur DX.

## To install

- Inter (`inter-font`) isn't installed. Papirus already is.

## Open questions

1. Should apps get **glass sidebars** (like Dolphin's places panel)? This looks
   most like macOS but takes the most work in the style.
2. Should the panel be a **top bar + bottom dock** (macOS), or a single
   floating bottom panel?
3. **Light variant** now, or dark only for the first version? (Quadrant is dark only.)
