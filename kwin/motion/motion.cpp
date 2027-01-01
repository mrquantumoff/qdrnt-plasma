/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "motion.h"

#include "core/pixelgrid.h"
#include "core/rendertarget.h"
#include "core/renderviewport.h"
#include "effect/effecthandler.h"
#include "opengl/glframebuffer.h"
#include "opengl/glshader.h"
#include "opengl/glshadermanager.h"
#include "opengl/gltexture.h"
#include "scene/scene.h"
#include "scene/windowitem.h"
#include "window.h"

#include <QVarLengthArray>

#include <algorithm>
#include <cmath>
#include <utility>

#include <epoxy/gl.h>

using namespace std::chrono_literals;
using namespace Qdrnt::Motion;

namespace KWin
{
//* start widths, logical px
static constexpr double MenuWidth = 24;
static constexpr double WindowWidth = 28;
//* a surface barely wider than its origin still has to look like it grows
static constexpr double LargestStart = 0.5;
//* the size a surface that comes out of its own middle starts at
static constexpr double MiddleStart = 0.9;

//* logical px at the edges that stay whole while a surface is cropped: the corners of the style
static constexpr double Corner = 20;
static constexpr double ToolTipCorner = 12;
//* and between the corners: the hairline
static constexpr double Hairline = 2;

//* logical px that stay at an edge while a window gets a new size: the buttons at the ends of the title bar and
//* the toolbar, and below them the scroll bar and the outline
static constexpr float BarEnd = 160;
static constexpr float Edge = 14;
static constexpr float ToolBar = 44;
//* a picture that ends inside of the window has no edge there
static constexpr float SoftEnd = 32;
//* the part of the way in which the content changes, short, so that it is not seen twice
static constexpr double FadeFrom = 0.1, FadeTo = 0.75;

//* clear of the units a window's own planes are bound to
static constexpr int SnapshotUnit = 7;

static const QByteArray s_vertex = R"(
in vec4 position;
in vec4 texcoord;
out vec2 texcoord0;
out vec2 at;
uniform mat4 modelViewProjectionMatrix;
void main()
{
    texcoord0 = texcoord.st;
    at = position.xy;
    gl_Position = modelViewProjectionMatrix * position;
}
)";

// For a window that gets a new size, in pixels of the two pictures. "at" is the
// place in the window before it is scaled; the shadow lies outside of its frame.
static const QByteArray s_fragment = R"(
#include "sdf.glsl"
#include "saturation.glsl"
#include "colormanagement.glsl"
uniform sampler2D sampler;
uniform sampler2D before;
uniform vec4 modulation;
uniform vec2 scale;
uniform float density; // 1, but on another screen with another scale
uniform vec4 nowFrame;
uniform vec4 beforeFrame;
uniform vec4 nowRadii;
uniform vec4 beforeRadii;
uniform vec4 title; // the height of the title bar: now, before and on the screen; the outline
uniform vec4 pinned; // how much stays at an edge: the ends of the bars, below them, the height of a toolbar, the soft end of a picture
uniform float fade;
in vec2 texcoord0;
in vec2 at;
out vec4 fragColor;

float covers(vec2 px, vec2 box, vec4 radii)
{
    return clamp(0.5 - sdfRoundedBox(px, box * 0.5, box * 0.5, radii), 0.0, 1.0);
}

vec4 pixel(sampler2D picture, vec2 px)
{
    vec2 place = px / vec2(textureSize(picture, 0));
    return texture(picture, vec2(place.x, 1.0 - place.y));
}

// 1 on a picture and 0 past its end, which is left px away; it is short of the box by gap
float upTo(float left, float gap)
{
    return gap <= 0.0 ? 1.0 : clamp(left / min(gap, pinned.w), 0.0, 1.0);
}

// The picture of a window laid out for a box of another size, unscaled. The ends of
// the title bar and the toolbar, the title, the scroll bar and the outline go with
// the edges they belong to, the rest starts below the title bar at the left.
// covered is 0 where the picture has nothing.
vec4 layOut(sampler2D picture, vec4 frame, float bar, vec2 px, vec2 box, out float covered)
{
    vec2 more = frame.zw - box;
    vec2 place = px;
    float side = min(pinned.x, min(box.x, frame.z) / 3.0);
    float right = px.y < title.z + pinned.z ? side : pinned.y;
    float bottom = min(px.x, box.x - px.x) < pinned.y ? pinned.y : title.w; // the corners are whole
    covered = 1.0;

    if (px.x > box.x - right) {
        place.x += more.x;
    } else if (px.y < title.z && px.x > side) {
        place.x += more.x * 0.5;
        covered = upTo(min(place.x - side, frame.z - right - place.x), -more.x * 0.5);
    } else {
        covered = upTo(frame.z - right - place.x, -more.x);
    }

    if (px.y < title.z) {
        place.y = clamp(px.y + (bar - title.z) * 0.5, min(px.y, 2.5), max(bar - 0.5, 0.0));
    } else if (px.y > box.y - bottom) {
        place.y += more.y;
    } else {
        place.y += bar - title.z;
        covered *= upTo(frame.w - bottom - place.y, title.z - bar - more.y);
    }
    return pixel(picture, frame.xy + clamp(place, vec2(0.0), frame.zw - 0.5));
}

void main()
{
    vec4 result;
    vec2 box = nowFrame.zw * scale;
    vec2 px = at * scale * density;
    if (all(greaterThanEqual(px, vec2(0.0))) && all(lessThanEqual(px, box))) {
        // One fades into the other where both have something, otherwise it is the one that has.
        float hasNow, hasOld;
        vec4 now = layOut(sampler, nowFrame, title.x, px, box, hasNow);
        vec4 old = layOut(before, beforeFrame, title.y, px, box, hasOld);
        result = mix(now, old, hasOld * (1.0 - fade * hasNow));
        // the shadow goes on around the corners, at the same distance from the edges
        vec2 near = mix(px, nowFrame.zw - (box - px), step(box * 0.5, px));
        vec4 shadow = nowRadii.x > 0.0 ? pixel(sampler, nowFrame.xy + near) : vec4(0.0);
        result = mix(shadow, result, covers(px, box, mix(beforeRadii, nowRadii, fade)));
    } else {
        result = texture(sampler, texcoord0);
    }
    result = encodingToNits(result, sourceNamedTransferFunction, sourceTransferFunctionParams.x, sourceTransferFunctionParams.y);
    result.rgb = (colorimetryTransform * vec4(result.rgb, 1.0)).rgb;
    result = adjustSaturation(result);
    result *= modulation;
    result.rgb = doTonemapping(result.rgb);
    fragColor = nitsToDestinationEncoding(result);
}
)";

Snapshot::~Snapshot()
{
    effects->makeOpenGLContextCurrent(); // to free the texture: they also go between two frames
}

double Animation::opacity() const
{
    switch (kind) {
    case Grow:
        return std::clamp(2 * shown.position, 0.0, 1.0);
    case Fade:
        return shown.position;
    default:
        return 1;
    }
}

void Animation::jump(const RectF &to)
{
    left.jump(to.left());
    right.jump(to.right());
    top.jump(to.top());
    bottom.jump(to.bottom());
}

void Animation::step(double ms)
{
    for (Spring *edge : {&left, &right, &top, &bottom}) {
        edge->step(ms);
    }
    if (kind == Fade) {
        const double way = ms / ((back ? FadeOut : FadeIn) * effects->animationTimeFactor());
        shown.position = back ? std::max(shown.position - way, 0.0) : std::min(shown.position + way, 1.0);
    } else {
        shown.step(ms);
    }
}

bool Animation::done() const
{
    // less than a pixel is left of the way, or of the opacity
    if (kind == Fade) {
        return shown.position == shown.target;
    }
    if (kind == Grow && back) {
        return shown.position < 0.01;
    }
    return left.settled(0.5) && right.settled(0.5) && top.settled(0.5) && bottom.settled(0.5) && (kind == Slide || shown.settled(0.005));
}

//* panels and the on-screen keyboard, which only ever leave over their edge
static bool isEdgeSurface(const EffectWindow *w)
{
    return w->isDock() || (w->isInputMethod() && !effects->isInputPanelOverlay());
}

//* KWin crashes when a closed window of its own is asked for its grab
static bool hasGrab(const EffectWindow *w)
{
    return w->isWaylandClient() ? w->window()->hasPopupGrab() : !w->isX11Client() && w->isPopupWindow();
}

static bool isTopLevel(const EffectWindow *w)
{
    return w->isNormalWindow() && !w->isPopupWindow();
}

static bool isAnimated(const EffectWindow *w)
{
    if (effects->animationTimeFactor() <= 0 || effects->hasActiveFullScreenEffect() || effects->isScreenLocked()) {
        return false;
    }
    // slidingnotifications has these
    if (w->isNotification() || w->isCriticalNotification()) {
        return false;
    }
    if (w->isLockScreen() || w->isDesktop() || w->isOutline() || w->isSplash() || w->isDNDIcon() || w->frameGeometry().isEmpty()) {
        return false;
    }
    const QString name = w->windowClass();
    // the login, logout and region screens have their own
    return !name.startsWith(QLatin1String("ksmserver")) && !name.startsWith(QLatin1String("ksplash")) && !name.startsWith(QLatin1String("kscreenlocker"))
        && !(name.contains(QLatin1String("spectacle")) && w->tag() == QLatin1String("region-editor"));
}

static bool onSidePanel(const RectF &origin)
{
    const EffectWindow *panel = Origins::panelAt(origin.center());
    return panel && panel->height() > panel->width();
}

//* the task switcher, whose origin is a point: a popup's anchor may be empty as well
static bool fromMiddle(const EffectWindow *w, const RectF &origin)
{
    return origin.isEmpty() && !w->isWaylandClient() && !w->isX11Client();
}

//* the small copy of the surface at its origin
static RectF startOf(const EffectWindow *w, const RectF &origin)
{
    const RectF home = w->frameGeometry();
    if (fromMiddle(w, origin)) {
        const double x = home.width() * (1 - MiddleStart) / 2, y = home.height() * (1 - MiddleStart) / 2;
        return home.adjusted(x, y, -x, -y);
    }
    const auto copy = [&home](double width) {
        width = std::min(width, home.width() * LargestStart);
        return QSizeF(width, width * home.height() / home.width());
    };

    if (isTopLevel(w)) {
        // touches the panel in the middle of the task
        const QSizeF size = copy(WindowWidth);
        const RectF screen = w->screen()->geometryF();
        QPointF at = origin.center() - QPointF(size.width() / 2, size.height() / 2);
        if (onSidePanel(origin)) {
            at.setX(origin.center().x() > screen.center().x() ? origin.left() - size.width() : origin.right());
        } else {
            at.setY(origin.center().y() > screen.center().y() ? origin.top() - size.height() : origin.bottom());
        }
        return RectF(at, size);
    }

    // how far the origin is beside or above or below
    const double beside = std::max(home.left() - origin.right(), origin.left() - home.right());
    const double along = std::max(home.top() - origin.bottom(), origin.top() - home.bottom());
    const bool atLeft = std::abs(home.left() - origin.center().x()) <= std::abs(home.right() - origin.center().x());
    const bool atTop = std::abs(home.top() - origin.center().y()) <= std::abs(home.bottom() - origin.center().y());

    if (origin.width() < 4 || (beside > along && hasGrab(w))) {
        // a context menu or a submenu: from its corner
        const QSizeF size = copy(MenuWidth);
        return RectF(QPointF(atLeft ? home.left() : home.right() - size.width(), atTop ? home.top() : home.bottom() - size.height()), size);
    }
    // the edge that faces the origin is already in place
    const QSizeF size = copy(std::max(origin.width(), MenuWidth));
    if (beside > along) {
        return RectF(QPointF(atLeft ? home.left() : home.right() - size.width(), origin.center().y() - size.height() / 2), size);
    }
    return RectF(QPointF(origin.center().x() - size.width() / 2, atTop ? home.top() : home.bottom() - size.height()), size);
}

//* in device pixels; KWin only knows the lower ones, the decoration draws the upper ones itself
static QVector4D cornerRadii(const EffectWindow *w)
{
    const BorderRadius radius = w->window()->borderRadius();
    const float all = std::max(radius.bottomLeft(), radius.bottomRight()) * w->screen()->scale();
    return QVector4D(all, all, all, all);
}

//* the height of the title bar in device pixels, 0 if the window draws its own
static float titleBar(const EffectWindow *w)
{
    return w->window()->frameMargins().top() * w->screen()->scale();
}

bool MotionEffect::supported()
{
    return OffscreenEffect::supported() && effects->animationsSupported();
}

MotionEffect::MotionEffect()
{
    setVertexSnappingMode(RenderGeometry::VertexSnappingMode::None);
    m_shader = ShaderManager::instance()->generateCustomShader(ShaderTrait::MapTexture | ShaderTrait::Modulate | ShaderTrait::AdjustSaturation | ShaderTrait::TransformColorspace, s_vertex, s_fragment);
    if (m_shader) {
        m_uniform = {
            .scale = m_shader->uniformLocation("scale"),
            .density = m_shader->uniformLocation("density"),
            .now = m_shader->uniformLocation("nowFrame"),
            .nowRadii = m_shader->uniformLocation("nowRadii"),
            .before = m_shader->uniformLocation("beforeFrame"),
            .beforeRadii = m_shader->uniformLocation("beforeRadii"),
            .title = m_shader->uniformLocation("title"),
            .pinned = m_shader->uniformLocation("pinned"),
            .fade = m_shader->uniformLocation("fade"),
        };
        ShaderBinder binder(m_shader.get());
        m_shader->setUniform("before", SnapshotUnit);
    } else {
        qWarning("qdrnt_motion: the shader does not compile, windows get a new size at once");
    }

    m_dropResizing.setSingleShot(true);
    m_dropResizing.setInterval(1s);
    connect(&m_dropResizing, &QTimer::timeout, this, [this] {
        effects->makeOpenGLContextCurrent();
        m_resizing.clear();
    });

    connect(effects, &EffectsHandler::windowAdded, this, &MotionEffect::added);
    connect(effects, &EffectsHandler::windowClosed, this, &MotionEffect::closed);
    connect(effects, &EffectsHandler::windowDeleted, this, [this](EffectWindow *w) {
        effects->makeOpenGLContextCurrent();
        m_animations.erase(w);
        m_resizing.erase(w);
        m_origins.erase(w);
    });
    connect(effects, &EffectsHandler::desktopChanged, this, &MotionEffect::finishAll);
    connect(effects, &EffectsHandler::activeFullScreenEffectChanged, this, &MotionEffect::finishAll);
    connect(effects, &EffectsHandler::screenLockingChanged, this, &MotionEffect::finishAll);

    const auto windows = effects->stackingOrder();
    for (EffectWindow *w : windows) {
        watch(w);
    }
}

MotionEffect::~MotionEffect()
{
    finishAll();
}

void MotionEffect::watch(EffectWindow *w)
{
    connect(w, &EffectWindow::minimizedChanged, this, &MotionEffect::minimizedChanged);
    connect(w, &EffectWindow::windowHiddenChanged, this, &MotionEffect::hiddenChanged);
    connect(w, &EffectWindow::windowFrameGeometryChanged, this, &MotionEffect::geometryChanged);
    connect(w, &EffectWindow::windowStartUserMovedResized, this, &MotionEffect::finish);

    // The client draws the new size only later: this is the last chance for a picture of the old one.
    const auto resizing = [this, w] {
        if (m_shader && isAnimated(w) && w->isVisible() && !w->isUserMove() && !w->isUserResize()) {
            m_resizing[w] = capture(w);
            m_dropResizing.start();
        }
    };
    connect(w, &EffectWindow::windowMaximizedStateAboutToChange, this, resizing);
    // requestedTileChanged is too late for X11 and for a tile of the same size: they have moved by then
    connect(w->window(), &Window::frameGeometryAboutToChange, this, [w, resizing, fullScreen = w->isFullScreen()]() mutable {
        // on X11 a window is full screen before it gets the new geometry, on Wayland only after it
        const bool requested = w->window()->isRequestedFullScreen();
        const bool toggled = std::exchange(fullScreen, requested) != requested || w->isFullScreen() != requested;
        if (w->window()->requestedTile() != w->window()->tile() || toggled) {
            resizing();
        }
    });
}

void MotionEffect::added(EffectWindow *w)
{
    watch(w);
    if (isEdgeSurface(w)) {
        if (!w->isHidden() && isAnimated(w)) {
            slide(w, false);
        }
        return;
    }
    const auto origin = m_sources.find(w);
    if (origin) {
        setOrigin(w, *origin);
    }
    if (isAnimated(w) && w->isVisible()) {
        w->setData(WindowAddedGrabRole, QVariant::fromValue(static_cast<void *>(this)));
        show(w, origin, false);
    }
}

void MotionEffect::closed(EffectWindow *w)
{
    if (!isAnimated(w) || w->skipsCloseAnimation() || (!w->isVisible() && !m_animations.contains(w))) {
        finish(w);
        return;
    }
    w->setData(WindowClosedGrabRole, QVariant::fromValue(static_cast<void *>(this)));
    if (isEdgeSurface(w)) {
        slide(w, true).deleted = EffectWindowDeletedRef(w);
        return;
    }
    std::optional<RectF> origin;
    if (const auto it = m_origins.find(w); it != m_origins.end()) {
        // a window's task has been sorted in since
        const RectF task = w->iconGeometry();
        origin = isTopLevel(w) && !task.isEmpty() ? task : it->second;
    }
    show(w, origin, true).deleted = EffectWindowDeletedRef(w);
}

void MotionEffect::minimizedChanged(EffectWindow *w)
{
    if (!isAnimated(w) || !w->isOnCurrentDesktop() || !w->isOnCurrentActivity()) {
        finish(w);
        return;
    }
    const RectF task = w->iconGeometry();
    Animation &animation = show(w, task.isEmpty() ? std::nullopt : std::optional(task), w->isMinimized());
    animation.visible = w->isMinimized() ? EffectWindowVisibleRef(w, EffectWindow::PAINT_DISABLED_BY_MINIMIZE) : EffectWindowVisibleRef();
}

void MotionEffect::hiddenChanged(EffectWindow *w)
{
    if (isEdgeSurface(w) && !w->isDeleted() && w->isOnCurrentDesktop() && isAnimated(w)) {
        slide(w, w->isHidden()).visible = w->isHidden() ? EffectWindowVisibleRef(w, EffectWindow::PAINT_DISABLED) : EffectWindowVisibleRef();
    }
}

void MotionEffect::geometryChanged(EffectWindow *w, const RectF &old)
{
    const RectF home = w->frameGeometry();
    const auto it = m_animations.find(w);
    if (it != m_animations.end() && it->second.back && it->second.kind != Animation::Resize) {
        if (it->second.kind == Animation::Fade) {
            it->second.jump(home);
        }
        return; // on its way out
    }
    if (w->isUserMove() || w->isUserResize() || !isAnimated(w) || !w->isVisible()) {
        finish(w);
        return;
    }
    const auto resizing = m_resizing.extract(w);

    if (it != m_animations.end() && it->second.kind != Animation::Resize) {
        Animation &animation = it->second;
        const bool atStart = animation.shown.position == 0 && animation.shown.velocity == 0;
        if (animation.kind == Animation::Fade) {
            animation.jump(home);
        } else if (animation.kind == Animation::Grow && atStart) {
            // popups find their place right after they are mapped
            animation.jump(startOf(w, *animation.origin));
            aim(w, animation, home);
        } else {
            aim(w, animation, home);
        }
        return;
    }
    if (!resizing.empty() && old != home) {
        const bool back = home.width() * home.height() < old.width() * old.height();
        Animation &animation = animate(w, Animation::Resize, back, old, home);
        animation.before = resizing.mapped();
        setShader(w, animation.before ? m_shader.get() : nullptr);
        animation.shown.jump(0);
        animation.shown.target = 1;
        return;
    }
    if (it != m_animations.end()) {
        aim(w, it->second, home);
        return;
    }
    if (w->isTooltip()) {
        // one tooltip for all tasks, which moves on
        if (const auto origin = m_sources.told(w)) {
            setOrigin(w, *origin);
        }
        const auto origin = m_origins.find(w);
        Animation &animation = animate(w, Animation::Grow, false, old, home);
        animation.origin = origin != m_origins.end() ? origin->second : home;
        animation.shown.jump(1);
    }
}

void MotionEffect::setOrigin(EffectWindow *w, const RectF &origin)
{
    m_origins[w] = origin;
    w->setData(OriginRectRole, QVariant::fromValue(QRectF(origin)));
}

Animation &MotionEffect::show(EffectWindow *w, std::optional<RectF> origin, bool back)
{
    const RectF home = w->frameGeometry();
    if (const auto it = m_animations.find(w); !origin && it != m_animations.end() && it->second.kind == Animation::Grow) {
        origin = it->second.origin; // closed while it was on its way
    }
    if (!origin) {
        return animate(w, Animation::Fade, back, home, home);
    }
    // a popup opened again while the last one still closes is a new window: it goes on from there
    const auto last = back ? m_animations.end() : std::ranges::find_if(m_animations, [&](const auto &other) {
        return other.first->isDeleted() && other.first->pid() == w->pid() && other.second.kind == Animation::Grow && other.second.origin == origin;
    });
    const RectF start = startOf(w, *origin);
    const bool sideways = onSidePanel(*origin);
    Animation &animation = animate(w, Animation::Grow, back, back ? home : start, back ? start : home);
    animation.origin = origin;
    animation.sideways = sideways;
    if (last != m_animations.end()) {
        animation.left = last->second.left;
        animation.right = last->second.right;
        animation.top = last->second.top;
        animation.bottom = last->second.bottom;
        animation.shown = last->second.shown;
        animation.shown.target = 1;
        finish(last->first);
    }
    aim(w, animation, back ? start : home);
    return animation;
}

Animation &MotionEffect::slide(EffectWindow *w, bool back)
{
    const RectF home = w->frameGeometry(), screen = w->screen()->geometryF();
    RectF away = home;
    if (home.width() >= home.height()) {
        away.moveTop(home.center().y() > screen.center().y() ? screen.bottom() : screen.top() - home.height());
    } else {
        away.moveLeft(home.center().x() > screen.center().x() ? screen.right() : screen.left() - home.width());
    }
    return animate(w, Animation::Slide, back, back ? home : away, back ? away : home);
}

Animation &MotionEffect::animate(EffectWindow *w, Animation::Kind kind, bool back, const RectF &from, const RectF &to)
{
    if (m_animations.empty()) {
        m_last = std::chrono::steady_clock::now().time_since_epoch();
    }
    const auto [it, fresh] = m_animations.try_emplace(w);
    Animation &animation = it->second;
    const bool scaled = kind == Animation::Grow || kind == Animation::Resize;
    if (fresh) {
        animation.effect = ItemEffect(w->windowItem());
        animation.jump(from);
        animation.drawn = from;
        animation.shown.jump(back ? 1 : 0);
        // the blur follows a window that is transformed only when it is told to
        w->setData(WindowForceBlurRole, true);
        w->setData(WindowForceBackgroundContrastRole, true);
    } else if (animation.kind != kind) {
        const double opacity = animation.opacity();
        if (kind == Animation::Fade) {
            animation.jump(to);
        }
        animation.shown.jump(kind == Animation::Grow && opacity < 1 ? opacity / 2 : opacity);
    }
    if (scaled) {
        redirect(w);
    } else {
        unredirect(w);
    }
    animation.kind = kind;
    animation.back = back;
    animation.shown.target = back ? 0 : 1;
    animation.before.reset();
    setShader(w, nullptr);
    aim(w, animation, to);
    return animation;
}

void MotionEffect::aim(EffectWindow *w, Animation &animation, const RectF &to)
{
    const RectF rect = animation.rect();
    const Time time = isTopLevel(w) ? Qdrnt::Motion::Window : Popup;
    const double slow = (animation.back ? time.back : time.out) * effects->animationTimeFactor();
    double x = slow, y = slow;
    const bool movesX = std::abs(rect.left() - to.left()) + std::abs(rect.right() - to.right()) > 1;
    const bool movesY = std::abs(rect.top() - to.top()) + std::abs(rect.bottom() - to.bottom()) > 1;
    if (movesX && movesY && !(animation.origin && fromMiddle(w, *animation.origin))) {
        // the other axis leads on the way back: the same arc
        (animation.sideways != animation.back ? x : y) *= Lead;
    }
    animation.left.setTime(x);
    animation.right.setTime(x);
    animation.top.setTime(y);
    animation.bottom.setTime(y);
    animation.shown.setTime(y);
    animation.left.target = to.left();
    animation.right.target = to.right();
    animation.top.target = to.top();
    animation.bottom.target = to.bottom();
    effects->addRepaint(rect);
}

//* what a window covers with its shadow when its frame is drawn at rect
static RectF withShadow(const EffectWindow *w, const RectF &rect)
{
    const RectF frame = w->frameGeometry(), all = w->expandedGeometry();
    return rect.adjusted(all.left() - frame.left() - 1, all.top() - frame.top() - 1, all.right() - frame.right() + 1, all.bottom() - frame.bottom() + 1);
}

void MotionEffect::finish(EffectWindow *w)
{
    const auto it = m_animations.find(w);
    if (it == m_animations.end()) {
        return;
    }
    effects->makeOpenGLContextCurrent();
    effects->addRepaint(withShadow(w, it->second.drawn));
    // Letting go of the last reference deletes the window and comes back here through windowDeleted.
    const auto last = m_animations.extract(it);
    unredirect(w);
    for (int role : {int(WindowForceBlurRole), int(WindowForceBackgroundContrastRole), int(WindowAddedGrabRole), int(VisibleRectRole), int(VisibleOpacityRole)}) {
        w->setData(role, QVariant());
    }
}

void MotionEffect::finishAll()
{
    while (!m_animations.empty()) {
        finish(m_animations.begin()->first);
    }
}

std::shared_ptr<Snapshot> MotionEffect::capture(EffectWindow *w)
{
    const double scale = w->screen()->scale();
    const RectF all = snapToPixels(w->expandedGeometry(), scale);
    const RectF frame = snapToPixels(w->frameGeometry(), scale);

    effects->makeOpenGLContextCurrent();
    auto snapshot = std::make_shared<Snapshot>();
    snapshot->texture = GLTexture::allocate(GL_RGBA8, (all.size() * scale).toSize());
    if (!snapshot->texture) {
        return nullptr;
    }
    snapshot->texture->setContentTransform(OutputTransform::Normal);
    snapshot->texture->setFilter(GL_LINEAR);
    snapshot->texture->setWrapMode(GL_CLAMP_TO_EDGE);
    snapshot->frame = frame.translated(-all.topLeft()).scaled(scale);
    snapshot->radii = cornerRadii(w);
    snapshot->title = titleBar(w);

    GLFramebuffer framebuffer(snapshot->texture.get());
    if (!framebuffer.valid()) {
        return nullptr;
    }
    // only the window: without the roles there is no blur
    const QVariant blur = w->data(WindowForceBlurRole), contrast = w->data(WindowForceBackgroundContrastRole);
    w->setData(WindowForceBlurRole, QVariant());
    w->setData(WindowForceBackgroundContrastRole, QVariant());
    const ItemEffect effect(w->windowItem());
    m_capturing = true;

    const RenderTarget target(&framebuffer);
    const RenderViewport viewport(all, scale, target, QPoint());
    GLFramebuffer::pushFramebuffer(&framebuffer);
    glClearColor(0, 0, 0, 0);
    glClear(GL_COLOR_BUFFER_BIT);
    WindowPaintData data;
    const bool drawn = effects->drawWindow(target, viewport, w, PAINT_WINDOW_TRANSFORMED | PAINT_WINDOW_TRANSLUCENT, Region::infinite(), data);
    GLFramebuffer::popFramebuffer();

    m_capturing = false;
    w->setData(WindowForceBlurRole, blur);
    w->setData(WindowForceBackgroundContrastRole, contrast);
    return drawn ? snapshot : nullptr;
}

void MotionEffect::prePaintScreen(ScreenPrePaintData &data)
{
    m_painting = true;
    // one clock for all outputs: the second one to paint the same moment steps by nothing
    const auto now = data.view->nextPresentationTimestamp();
    if (now > m_last) {
        // a frame that took long to draw delays the motion instead of cutting it short
        const double ms = std::min(std::chrono::duration<double, std::milli>(now - m_last).count(), 34.0);
        m_last = now;
        for (auto &[w, animation] : m_animations) {
            animation.step(ms);
            const RectF rect = animation.rect();
            if (!animation.gone) {
                effects->addRepaint(withShadow(w, rect).united(withShadow(w, animation.drawn)));
            }
            animation.drawn = rect;
            w->setData(VisibleRectRole, QVariant::fromValue(QRectF(rect)));
            w->setData(VisibleOpacityRole, animation.opacity());
        }
    }
    effects->prePaintScreen(data);
}

void MotionEffect::prePaintWindow(RenderView *view, EffectWindow *w, WindowPrePaintData &data)
{
    if (const auto it = m_animations.find(w); it != m_animations.end()) {
        data.setTranslucent();
        if (it->second.kind != Animation::Fade) {
            data.setTransformed();
        }
    }
    effects->prePaintWindow(view, w, data);
}

bool MotionEffect::paintWindow(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, int mask, const Region &deviceRegion, WindowPaintData &data)
{
    const auto it = m_animations.find(w);
    if (it == m_animations.end()) {
        return effects->paintWindow(renderTarget, viewport, w, mask, deviceRegion, data);
    }
    const Animation &animation = it->second;
    const RectF frame = w->frameGeometry();
    RectF rect = animation.rect();
    if (animation.kind == Animation::Resize) {
        rect = snapToPixels(rect, viewport.scale()); // text stays sharp
    }
    // The frame lands exactly on the rect. A scale and a translation are all that the blur understands.
    if (animation.kind == Animation::Grow || animation.kind == Animation::Resize) {
        data *= QVector2D(std::max(rect.width(), 1.0) / frame.width(), std::max(rect.height(), 1.0) / frame.height());
    }
    data += rect.topLeft() - frame.topLeft();
    // The blur fades with the square of the opacity it finds here. The window gets the other root in drawWindow(), after the blur.
    data.multiplyOpacity(std::sqrt(animation.opacity()));

    if (animation.kind == Animation::Slide) {
        // not onto the next screen
        const Region clip = deviceRegion & viewport.mapToDeviceCoordinatesAligned(w->screen()->geometryF());
        return effects->paintWindow(renderTarget, viewport, w, mask, clip, data);
    }
    return effects->paintWindow(renderTarget, viewport, w, mask, deviceRegion, data);
}

bool MotionEffect::drawWindow(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, int mask, const Region &deviceRegion, WindowPaintData &data)
{
    // Outside of a frame, somebody takes a picture of the window: as it is, not where it is on its way.
    if (m_capturing || !m_painting) {
        return effects->drawWindow(renderTarget, viewport, w, mask, deviceRegion, data);
    }
    if (const auto it = m_animations.find(w); it != m_animations.end()) {
        const Animation &animation = it->second;
        if (animation.before) {
            ShaderBinder binder(m_shader.get());
            m_shader->setUniform(m_uniform.density, float(w->screen()->scale() / viewport.scale()));
        } else if (animation.kind == Animation::Fade) {
            data.multiplyOpacity(std::sqrt(animation.opacity()));
        }
    }
    return OffscreenEffect::drawWindow(renderTarget, viewport, w, mask, deviceRegion, data);
}

//* one direction of the grid a window is cut into
struct Cuts {
    QVarLengthArray<double, 8> at; // window coordinates, before the scale
    QVarLengthArray<double, 8> from, to; // of the window with its shadow, logical
    void add(double length, double textureFrom, double textureTo)
    {
        at.append(at.last() + length);
        from.append(textureFrom);
        to.append(textureTo);
    }
};

/**
 * The shadows before and after the frame, whose size on the screen is shadowScale,
 * and in between a part of the frame as long as visible. What doesn't fit is taken
 * out next to the edges and not at them, so that these keep their outline and
 * corners; pin says how much of it on the near side, 0 to 1.
 */
static Cuts cut(double before, double frame, double after, double scale, double shadowScale, double visible, double pin, double corner)
{
    const double cropped = std::max(frame - visible, 0.0);
    const double edge = std::min(corner, visible / 3);
    const double stretch = frame / visible;
    const double left = cropped * pin;

    Cuts cuts;
    cuts.at.append(-before * shadowScale / scale);
    cuts.add(before * shadowScale / scale, 0, before);
    cuts.add(edge * stretch, before, before + edge);
    cuts.add((visible - 2 * edge) * stretch, before + left + edge, before + left + visible - edge);
    cuts.add(edge * stretch, before + frame - edge, before + frame);
    cuts.add(after * shadowScale / scale, before + frame, before + frame + after);
    return cuts;
}

void MotionEffect::apply(EffectWindow *w, int, WindowPaintData &data, WindowQuadList &quads)
{
    const auto it = m_animations.find(w);
    if (it == m_animations.end()) {
        return;
    }
    const Animation &animation = it->second;
    data.multiplyOpacity(std::sqrt(animation.opacity()));

    const RectF frame = w->frameGeometry(), all = w->expandedGeometry();
    const double sx = data.xScale(), sy = data.yScale();
    double visibleX = frame.width(), visibleY = frame.height(), pinX = 0, pinY = 0;
    if (animation.kind == Animation::Grow) {
        // The narrower axis is squeezed half of the way to the frame, sqrt(sx * sy), and the other half is cropped.
        visibleX *= std::min(1.0, std::sqrt(sx / sy));
        visibleY *= std::min(1.0, std::sqrt(sy / sx));
        const QPointF pin = animation.origin->center() - frame.topLeft();
        pinX = std::clamp(pin.x() / frame.width(), 0.0, 1.0);
        pinY = std::clamp(pin.y() / frame.height(), 0.0, 1.0);
    }
    const double shadow = std::min(1.0, std::sqrt(sx * sy));
    const double corner = w->isTooltip() || (w->isPopupWindow() && !hasGrab(w)) ? ToolTipCorner : Corner;
    const auto cutX = [&](double edge) {
        return cut(frame.left() - all.left(), frame.width(), all.right() - frame.right(), sx, shadow, visibleX, pinX, edge);
    };
    const auto cutY = [&](double edge) {
        return cut(frame.top() - all.top(), frame.height(), all.bottom() - frame.bottom(), sy, shadow, visibleY, pinY, edge);
    };
    // Between the corners the crop is right at the edge. Only one axis is cropped, so
    // only the cuts along that one differ.
    const Cuts cornersX = cutX(corner), cornersY = cutY(corner);
    const Cuts betweenX = visibleX < frame.width() ? cutX(Hairline) : cornersX;
    const Cuts betweenY = visibleY < frame.height() ? cutY(Hairline) : cornersY;
    quads.clear();
    for (int row = 0; row < 5; row++) {
        for (int column = 0; column < 5; column++) {
            const Cuts &x = row == 2 ? betweenX : cornersX;
            const Cuts &y = column == 2 ? betweenY : cornersY;
            const double left = x.at[column], right = x.at[column + 1], top = y.at[row], bottom = y.at[row + 1];
            if (left == right || top == bottom) {
                continue;
            }
            const double u0 = x.from[column] / all.width(), u1 = x.to[column] / all.width();
            const double v0 = y.from[row] / all.height(), v1 = y.to[row] / all.height();
            WindowQuad quad;
            quad[0] = WindowVertex(left, top, u0, v0);
            quad[1] = WindowVertex(right, top, u1, v0);
            quad[2] = WindowVertex(right, bottom, u1, v1);
            quad[3] = WindowVertex(left, bottom, u0, v1);
            quads.append(quad);
        }
    }

    if (animation.before) {
        const double scale = w->screen()->scale();
        const Snapshot &before = *animation.before;
        ShaderBinder binder(m_shader.get());
        m_shader->setUniform(m_uniform.scale, QVector2D(sx, sy));
        m_shader->setUniform(m_uniform.now, QVector4D((frame.left() - all.left()) * scale, (frame.top() - all.top()) * scale, frame.width() * scale, frame.height() * scale));
        m_shader->setUniform(m_uniform.nowRadii, cornerRadii(w));
        m_shader->setUniform(m_uniform.before, QVector4D(before.frame.x(), before.frame.y(), before.frame.width(), before.frame.height()));
        m_shader->setUniform(m_uniform.beforeRadii, before.radii);
        const float title = titleBar(w), way = std::clamp(animation.shown.position, 0.0, 1.0);
        m_shader->setUniform(m_uniform.title, QVector4D(title, before.title, std::lerp(before.title, title, way), Hairline * scale));
        m_shader->setUniform(m_uniform.pinned, QVector4D(BarEnd, Edge, ToolBar, SoftEnd) * scale);
        const double fade = std::clamp((way - FadeFrom) / (FadeTo - FadeFrom), 0.0, 1.0);
        m_shader->setUniform(m_uniform.fade, float(fade * fade * (3 - 2 * fade)));
        glActiveTexture(GL_TEXTURE0 + SnapshotUnit);
        before.texture->bind();
        glActiveTexture(GL_TEXTURE0);
    }
}

void MotionEffect::postPaintScreen()
{
    m_painting = false;
    QList<EffectWindow *> done;
    for (const auto &[w, animation] : m_animations) {
        if (animation.gone) {
            continue;
        }
        effects->addRepaint(withShadow(w, animation.drawn));
        if (animation.done()) {
            done << w;
        }
    }
    for (EffectWindow *w : std::as_const(done)) {
        if (!w->isDeleted()) {
            finish(w);
            continue;
        }
        // KWin's full screen effect may still hold the window, which must not come back until then
        Animation &animation = m_animations.at(w);
        animation.gone = true;
        animation.shown.jump(0);
        // letting go of the last reference comes back here through windowDeleted
        const auto last = std::exchange(animation.deleted, EffectWindowDeletedRef());
    }
    effects->postPaintScreen();
}

bool MotionEffect::isActive() const
{
    return !m_animations.empty();
}
}

#include "moc_motion.cpp"
