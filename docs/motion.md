# Motion, glaze and the veil

The rules of [Tokamak](https://nicco.love/tokamak/design/#motion), with the
numbers measured from its 60 fps clips. Times are for an animation speed factor
of 1; System Settings' animation speed scales all of them, and *Instant* turns
them off.

## Springs and fades

Things that move or change size are critically damped springs: they never pass
their target. `s(t) = 1 - (1 + ωt)·e^(-ωt)`, and a time below is the time to
99 % of the way, so `ω = 6.638 / T`. A new target keeps the position and the
speed. The time belongs to the transition, not to what is left of the way.
Inside apps, a target that is suddenly nearer slows the spring down instead, so it
does not go past it.

| Transition | Out | Back |
|---|---|---|
| Popup, menu, tooltip | 240 ms | 160 ms |
| Window: open, restore from the panel, maximize | 300 ms | 240 ms |
| Anything that moves inside a window or popup | 240 ms | 240 ms |
| An item that leaves a list | | 160 ms |
| The whole screen: overview, virtual desktops | 350 ms | 350 ms |

Colour and opacity alone are linear fades: 120 ms for hover, focus and a surface
that appears in place, 50 ms for a press, 80 ms for a surface that goes in place.

## Arcs

When both axes change, one leads and takes 60 % of the time: the vertical one,
or the horizontal one for a surface that belongs to a panel at the left or right
edge. On the way back the other axis leads.

## Origin

- The start is a small copy of the surface, as wide as its origin, but at most half
  as wide as the surface, with the surface's proportions. A popup or tooltip starts
  with the edge that faces its origin already in place, centred on the origin. A
  window starts touching the visible panel, centred on its task, 28 px wide. Menus
  and submenus start at the corner next to the pointer or their item, 24 px wide.
- Opacity is `min(1, 2p)`, p being the vertical spring's progress, both ways, at
  side panels too.
- With `rx`, `ry` the current size over the final one, the content is squeezed to
  `sqrt(rx·ry)` on the narrower axis and the rest is cropped, pinned at the
  origin's centre. The other axis is only scaled. The cropped part is taken out
  20 px from the edges (12 px in a tooltip), so the corners and the hairline stay
  whole.
- A window that opens within 5 s of a press on a panel comes from there. When it
  closes, it goes back only if it came from a panel.
- A surface without an origin fades in place.
- A popup that is opened again while it closes goes on from where it is.

## A window that gets a new size

Tokamak lays the app out again in every frame, which an effect cannot do. A window
that is maximized, restored, tiled or made full screen shows a picture of its old size and the new
one instead, neither of them scaled, laid out for the size it has on the way:

- The ends of the title bar and of a 44 px toolbar (160 px), the scroll bar (14 px)
  and the outline go with the edges they belong to, the title stays centred. Below the
  title bar, whose height goes from the old one to the new one, both begin at the
  same place at the left, so a sidebar and a toolbar do not change at all.
- The old picture fades into the new one between 10 % and 75 % of the way. Where only
  one of them has something, that one is seen; it ends in 32 px, without its outline.
- The corners go from the old radius to the new one.

A tile of the same size only moves.

## Views and lists

- A new view comes from the right going deeper and from the left going back.
  Both move 72 px on one spring p. The old one's opacity is `1 - 1.5p`, the new
  one's `1.5p - 0.5`. What both views share stays still; titles, buttons and
  breadcrumbs that differ only fade. The selection and the hover of the old view leave
  with it.
- An item that leaves shrinks to 94 % and fades on its spring; the others start to
  close the gap 90 ms after it began.
- A folder that opens in a tree moves what is below it away on the spring. Its files
  stay where they belong and come into view above that, fading in with its progress.
  Closing is the same backwards. The arrow turns by a quarter meanwhile.
- An item that changes place travels above the others on an opaque surface with a
  1 px hairline and a `0 2px 8px` shadow at 14 %, not scaled; the others make room
  at the same time.

## Gestures

The content follows the fingers. In the overview the vertical progress is
`1 - (1 - x)^(5/3)`, x being the horizontal one: the arc again. When the fingers
lift, the springs go on at their speed; a flick too fast for the spring gets a
stiffer one, so it does not pass the target. The transition completes past 25 %,
whichever way the fingers move at the end, or at any distance if they would have
covered the whole way in one second. The grid of all desktops has no arc, only one
spring.

## Glaze

What can be clicked is lit by the pointer. Each thing has a rim, 1 px wide and inside its
outline, and a fill. Both are brightest at the pointer and fall with `(1 - x²)²`, x being
the distance over the reach, to a part that is left everywhere:

| | Rim | far away | Fill | far away |
|---|---|---|---|---|
| Reach | 88 px | | 160 px | |
| Actions: buttons, menus, combo boxes, in the colour of the text | 36 %, 28 % in light | 43 % of it | 8 %, 5 % in light | 34 % of it |
| What is selected: tabs, items, buttons that stay down, in the accent at 57 % lightness | 56 % | 43 % | 10 % | 29 % |
| Check boxes, radio buttons, switches, in the same colour | 56 % | 75 % | 10 % | 71 % |
| On something filled with a colour, in white | 42 % | 20 % | 10 % | 29 % |

- From 60 px on, a thing glows with `(1 - (d/60)²)²` of 35 % of its rim and 9 % of its
  fill, d being the distance to its outline. The one the pointer is on has all of it. When
  one lies in another, only the inner one is lit.
- Light comes in 150 ms and goes in 200 ms. When the pointer comes into the window or leaves
  it, all of it takes 160 ms.
- The dock's icons are lit in white on their own outline, 1.6 px wide and up to 85 %, and on
  the rest of them, up to 20 %. Both fall over the size of the icon, to 30 % and 25 %. An icon
  next to the pointer has up to 50 % of that rim and 20 % of the fill.
- A click with the left button sends a wave across the thing, from where it was clicked, in the
  same colours: 90 % on the rim and 34 % on the fill, in the colour of the text 90 % and 22 %,
  in light 55 % and 12 %. With r the distance to the furthest corner, it is bright at its front,
  fades over 0.55 r (26 to 90 px) behind it and 0.2 r (10 to 30 px) before it. The front goes
  `(r + 0.55 r) · (1 - (1 - t)^1.7)` far and loses t³ of its light, t being the part of 480 ms.
  It goes on over what is selected or disabled by that click. Without animations there is none.
- Outlines never touch: two things that lie side by side leave at least 2 px. Between the tiles
  of Plasma's launcher there are 16 px, for which its rows get higher and its tiles narrower.
- Disabled things, text fields, the current tab and lists that are only read stay dark.
  A finger leaves no light, not even where the last touch was.
- Tokamak's fills are half as strong again; here they are on top of the fill that a control
  has under the pointer anyway.

There is at most one update per frame, and none while the pointer rests and the window does
not draw anything else. Widgets paint
themselves again, but only those within 60 px, and only the part that looks different. Among
5000 buttons that is 9.5 paint events for each move of the pointer, with 1.2 without glaze,
and 1.6 ms of CPU time instead of 0.4. In Qt Quick the light is an item of its own between a
control's background and its contents, so the style paints nothing again.
When the window draws a frame for another reason, what is below the pointer is looked up again:
a list can have scrolled, or a dialog can have come up. Qt's software renderer has no light in
Qt Quick, as it can't run the shader.

## Veil

Around the active window, an open popup, KRunner (120 px) and a tooltip
(66 px), what lies behind is blurred by 0.7 px and desaturated to 94 % right next to
the surface, falling to nothing at the reach: with `a = (1 - d/R)²`, saturation
`0.94^a` and `σ(d) = 0.7·sqrt((a - 0.06)/0.94)` px, so the last quarter of the way is
not blurred. Tokamak's own veil is 2 px, 88 % and 200 px, which is distracting in
daily use. Menus and dialogs have no veil: a window keeps its own while it has one
open. Tokamak veils them too, a dialog its whole parent window; both can be turned on.
The panel, windows tiled beside
the active one, and what a menu or tooltip belongs to stay sharp; around a tooltip
only the item it describes does, not the rest of its panel. A notification stays sharp too, unless
the popup was opened from it.

The pane at the top of the overview changes its size on the spring of things inside
windows (240 ms): wider for the results, which take the place of the
desktops, and as long as they are, and wider for one more
desktop. A new desktop grows out of the plus, as green as that, while the plus makes a quarter
turn and moves on; the green fades in 320 ms and a ring goes 12 px out from it. The large one
comes in from the side on the spring of the whole screen, from 80 % of its size. The panel at the bottom and the dock of the overview take each other's place
within half the way, without moving.

The task switcher (`tabbox/`) comes out of its own middle, from 90 % of its size, with the times
of a popup but without the arc, and goes back there: a key opens it, not the pointer. Its ring goes to the selected window on the spring of things inside windows, and
across the pane from the last window to the first. A window that is closed there shrinks to
94 % and fades; after 90 ms the others and the pane start to close the gap.

In the overview only the active window has its veil. It stays around the window's
picture and goes with the horizontal progress, `1 - 2x`, as the panels do: gone
halfway, and on the way back it returns from there. When the desktop slides, the
window on top of every desktop has its full veil and takes it along; the panels do
not move and stay sharp. Under any other full-screen effect there is no veil, nor in
KWin's own overview, without `qdrnt_gestures`.

The three numbers are `Blur`, `Saturation` and `Reach`, and `Dialogs` and `Menus` turn on theirs, in the `[Effect-qdrnt_veil]`
group of `~/.config/kwinrc`.
