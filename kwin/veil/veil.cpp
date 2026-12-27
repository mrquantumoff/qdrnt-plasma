/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "veil.h"
#include "qdrntmotion.h"

#include "core/colorspace.h"
#include "core/output.h"
#include "core/rendertarget.h"
#include "core/renderviewport.h"
#include "effect/effecthandler.h"
#include "opengl/glshadermanager.h"
#include "opengl/glvertexbuffer.h"
#include "scene/scene.h"
#include "scene/surfaceitem.h"
#include "scene/windowitem.h"
#include "wayland/xdgshell.h"
#include "wayland_server.h"
#include "window.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QMatrix4x4>
#include <QSet>
#include <QSharedData>

namespace KWin
{
using namespace Qdrnt;

// logical px, and percent; Tokamak's are 2, 200 and 88
static constexpr double DefaultSigma = 0.7;
static constexpr double DefaultReach = 120;
static constexpr int DefaultSaturation = 94;
//* a tooltip's reach, of the others'
static constexpr qreal TooltipReach = 0.55;
//* around what stays sharp the veil comes in from here to there
static constexpr QVector2D SharpEdge(2, 10);
//* an anchor smaller than this is only a point: where a context menu was asked for, or the pointer
static constexpr qreal SmallestOrigin = 8;
//* room in the shader's arrays
static constexpr int MaxShapes = 24;

// Tokamak stacks veils of the same small blur, less and less of them away from the surface. Variances add up, so
// what is left is one blur whose variance (and power of the saturation) goes with `amount`. In its clips the last
// ones, far away, only desaturate: text three quarters of the reach away is as sharp as without a veil.
static const QByteArray s_vertex = QByteArrayLiteral(R"(
uniform mat4 mvp;
in vec2 position;
out vec2 at; // global device px, however the output is turned
void main()
{
    gl_Position = mvp * vec4(position, 0.0, 1.0);
    at = position;
}
)");

static const QByteArray s_fragment = QByteArrayLiteral(R"(
#include "sdf.glsl"

uniform sampler2D backdrop;
uniform vec2 origin; // of the texture
uniform vec2 extent; // of what is used of it
uniform vec4 boxes[24]; // centre and half size: the surface, its parents, the menus before it, what stays sharp
uniform vec4 radii[24];
uniform int around; // the ends of these
uniform int beneath;
uniform int count;
uniform float reach;
uniform float menuReach;
uniform vec2 edge;
uniform float sigma;
uniform float saturation;
uniform float strength;
uniform vec3 luma;
uniform bool vertical;
in vec2 at;
out vec4 fragColor;

float distanceTo(int i, vec2 p)
{
    return sdfRoundedBox(p, boxes[i].xy, boxes[i].zw, radii[i]);
}

float falloff(float d, float reach)
{
    float t = clamp(1.0 - max(d, 0.0) / reach, 0.0, 1.0);
    return t * t;
}

float blurred(float a)
{
    return max(a - 0.06, 0.0) / 0.94;
}

// of the blur and of the saturation
vec2 amount()
{
    int i = 0;
    float here = 0.0, already = 0.0, mask = 1.0;
    for (; i < around; ++i) here = max(here, falloff(distanceTo(i, at), reach));
    for (; i < beneath; ++i) already = max(already, falloff(distanceTo(i, at), menuReach));
    for (; i < count; ++i) mask *= smoothstep(edge.x, edge.y, distanceTo(i, at));
    return strength * mask * max(vec2(blurred(here) - blurred(already), here - already), 0.0);
}

vec4 texel(ivec2 p)
{
    return texelFetch(backdrop, ivec2(p.x, textureSize(backdrop, 0).y - 1 - p.y), 0);
}

void main()
{
    float inside = distanceTo(0, at);
    if (inside < -1.0) {
        discard;
    }
    vec2 a = amount();
    float s = sigma * sqrt(a.x);
    ivec2 centre = ivec2(at - origin);
    vec4 sum = texel(centre);
    if (s > 0.1) {
        ivec2 axis = vertical ? ivec2(0, 1) : ivec2(1, 0);
        float total = 1.0;
        int k = int(ceil(2.5 * s));
        for (int i = -k; i <= k; ++i) {
            ivec2 p = centre + axis * i;
            // what is under an opaque surface may not have been painted
            if (i == 0 || (inside < float(k) + 1.0 && distanceTo(0, origin + vec2(p) + 0.5) < 0.0)) {
                continue;
            }
            float g = exp(-0.5 * float(i * i) / (s * s));
            sum += g * texel(clamp(p, ivec2(0), ivec2(extent) - 1));
            total += g;
        }
        sum /= total;
    }
    if (vertical) {
        sum.rgb = mix(vec3(dot(sum.rgb, luma)), sum.rgb, pow(saturation, a.y));
    }
    fragColor = sum;
}
)");

// the layout of XdgPositionerData (wayland/xdgshell_p.h); plugins only load in the KWin they were built for
struct PositionerData : QSharedData {
    Qt::Orientations slide, flip, resize;
    Qt::Edges anchorEdges, gravityEdges;
    QPoint offset;
    QSize size;
    Rect anchorRect;
};

static bool isShown(const EffectWindow *w)
{
    return !w->isDeleted() && w->isVisible() && !w->isHiddenByShowDesktop();
}

static bool isKRunner(const EffectWindow *w)
{
    return w->window()->resourceClass() == QLatin1StringView("krunner") || w->window()->resourceClass() == QLatin1StringView("org.kde.krunner");
}

static bool isPopup(const EffectWindow *w)
{
    return (w->isPopupWindow() || w->isAppletPopup() || isKRunner(w)) && !w->isNotification() && !w->isCriticalNotification() && !w->isOnScreenDisplay();
}

//* Qt's tooltips are plain xdg popups, and only menus grab; Plasma's say what they are
static bool isTooltip(const EffectWindow *w)
{
    return w->isTooltip() || (w->isPopupWindow() && w->isWaylandClient() && !w->window()->hasPopupGrab());
}

static bool coversScreen(const EffectWindow *w)
{
    return w->isFullScreen() || w->window()->maximizeMode() == MaximizeFull;
}

static bool canCarry(const EffectWindow *w)
{
    return isShown(w) && !isPopup(w) && (w->isNormalWindow() || w->isDialog() || w->isUtility()) && !w->isLockScreen();
}

//* where it is drawn in this frame
static RectF visibleRect(const EffectWindow *w)
{
    const QVariant moving = w->data(Motion::VisibleRectRole);
    return moving.isValid() ? RectF(moving.toRectF()) : w->frameGeometry();
}

static Veil::Shape shapeOf(const EffectWindow *w)
{
    const RectF rect = visibleRect(w);
    BorderRadius radius = w->window()->borderRadius();
    if (radius.isNull()) {
        // it rounds itself, unless it says that its corner is opaque
        const SurfaceItem *surface = w->windowItem()->surfaceItem();
        const bool square = surface && surface->opaque().contains(RectF(surface->rect().topLeft(), QSizeF(1, 1)));
        radius = BorderRadius(square ? 0 : isTooltip(w) ? 12 : 20);
    } else {
        // KWin only knows the lower corners, the decoration draws the upper ones itself
        radius = BorderRadius(std::max(radius.topLeft(), radius.bottomLeft()), std::max(radius.topRight(), radius.bottomRight()), radius.bottomRight(), radius.bottomLeft());
    }
    return {rect, radius.toVector()};
}

static Veil::Shape scaled(const Veil::Shape &shape, qreal scale)
{
    const Rect rect = shape.rect.scaled(scale).rounded();
    const float largest = std::min(rect.width(), rect.height()) / 2.0f;
    QVector4D radius = shape.radius * scale;
    for (int i = 0; i < 4; ++i) {
        radius[i] = std::min(radius[i], largest);
    }
    return {rect, radius};
}

//* With what sticks out of it towards the popup: the dock draws its magnified icons on a subsurface.
static RectF panelRect(const EffectWindow *panel, const RectF &popup)
{
    const RectF frame = panel->frameGeometry();
    const SurfaceItem *surface = panel->windowItem()->surfaceItem();
    if (!surface) {
        return frame;
    }
    RectF all = frame | surface->mapToScene(surface->boundingRect());
    if (popup.bottom() <= frame.top()) {
        all.setTop(std::max(all.top(), popup.bottom()));
    } else if (popup.top() >= frame.bottom()) {
        all.setBottom(std::min(all.bottom(), popup.top()));
    } else if (popup.right() <= frame.left()) {
        all.setLeft(std::max(all.left(), popup.right()));
    } else if (popup.left() >= frame.right()) {
        all.setRight(std::min(all.right(), popup.left()));
    } else {
        return frame;
    }
    return all;
}

//* what a tooltip leaves sharp of the panel it belongs to: the item it is about, from edge to edge
static RectF itemOf(const RectF &panel, const RectF &origin)
{
    if (panel.width() > panel.height()) {
        return RectF(QPointF(origin.left(), panel.top()), QPointF(origin.right(), panel.bottom()));
    }
    return RectF(QPointF(panel.left(), origin.top()), QPointF(panel.right(), origin.bottom()));
}

//* a new one is a bit larger, so that a surface that grows doesn't need one per frame
bool Veil::Buffer::ensure(GLenum format, const QSize &size)
{
    if (texture && texture->internalFormat() == format && texture->width() >= size.width() && texture->height() >= size.height()) {
        return true;
    }
    framebuffer.reset();
    texture = GLTexture::allocate(format, QSize((size.width() + 255) & ~255, (size.height() + 255) & ~255));
    if (!texture) {
        return false;
    }
    texture->setFilter(GL_NEAREST);
    texture->setWrapMode(GL_CLAMP_TO_EDGE);
    framebuffer = std::make_unique<GLFramebuffer>(texture.get());
    if (!framebuffer->valid()) {
        *this = {};
        return false;
    }
    return true;
}

VeilEffect::VeilEffect()
{
    m_pass.shader = ShaderManager::instance()->generateCustomShader(ShaderTrait::MapTexture, s_vertex, s_fragment);
    if (!m_pass.shader) {
        qWarning("qdrnt_veil: the shader does not compile");
        return;
    }
    m_pass.mvp = m_pass.shader->uniformLocation("mvp");
    m_pass.origin = m_pass.shader->uniformLocation("origin");
    m_pass.extent = m_pass.shader->uniformLocation("extent");
    m_pass.boxes = m_pass.shader->uniformLocation("boxes[0]");
    m_pass.radii = m_pass.shader->uniformLocation("radii[0]");
    m_pass.around = m_pass.shader->uniformLocation("around");
    m_pass.beneath = m_pass.shader->uniformLocation("beneath");
    m_pass.count = m_pass.shader->uniformLocation("count");
    m_pass.reach = m_pass.shader->uniformLocation("reach");
    m_pass.menuReach = m_pass.shader->uniformLocation("menuReach");
    m_pass.edge = m_pass.shader->uniformLocation("edge");
    m_pass.sigma = m_pass.shader->uniformLocation("sigma");
    m_pass.saturation = m_pass.shader->uniformLocation("saturation");
    m_pass.strength = m_pass.shader->uniformLocation("strength");
    m_pass.luma = m_pass.shader->uniformLocation("luma");
    m_pass.vertical = m_pass.shader->uniformLocation("vertical");
    reconfigure(ReconfigureAll);

    connect(effects, &EffectsHandler::windowAdded, this, [this](EffectWindow *w) {
        watch(w);
        update();
    });
    connect(effects, &EffectsHandler::windowClosed, this, &VeilEffect::update);
    connect(effects, &EffectsHandler::windowDeleted, this, [this](EffectWindow *w) {
        effects->makeOpenGLContextCurrent();
        // Without its veil the window is smaller. KWin crashes when it tells that to an effect that is just being
        // unloaded and was the last to hold the window.
        disconnect(w, &EffectWindow::windowExpandedGeometryChanged, nullptr, nullptr);
        m_veils.erase(w);
    });
    connect(effects, &EffectsHandler::windowActivated, this, &VeilEffect::update);
    connect(effects, &EffectsHandler::showingDesktopChanged, this, &VeilEffect::update);
    connect(effects, &EffectsHandler::desktopChanged, this, &VeilEffect::update);
    connect(effects, &EffectsHandler::currentActivityChanged, this, &VeilEffect::update);
    connect(effects, &EffectsHandler::hasActiveFullScreenEffectChanged, this, &VeilEffect::update);
    connect(effects, &EffectsHandler::windowDataChanged, this, [this](EffectWindow *w, int role) {
        // the end of a motion, after this frame's place()
        if (!m_view && (role == Motion::VisibleRectRole || role == Motion::VisibleOpacityRole) && m_veils.contains(w)) {
            w->windowItem()->windowContainer()->scheduleFrame();
        }
    });
    connect(effects, &EffectsHandler::viewRemoved, this, [this](RenderView *view) {
        effects->makeOpenGLContextCurrent();
        for (auto &[w, veil] : m_veils) {
            veil.backdrops.erase(view);
        }
    });
    connect(waylandServer()->findChild<XdgShellInterface *>(), &XdgShellInterface::popupCreated, this, [this](XdgPopupInterface *popup) {
        m_popups.removeIf([](const auto &it) {
            return !it.value();
        });
        m_popups[popup->xdgSurface()->surface()] = popup;
    });

    const auto windows = effects->stackingOrder();
    for (EffectWindow *w : windows) {
        watch(w);
    }
    update();
}

VeilEffect::~VeilEffect()
{
    effects->makeOpenGLContextCurrent();
    m_veils.clear();
    m_scratch = {};
    m_pass.shader.reset();
}

void VeilEffect::reconfigure(ReconfigureFlags)
{
    const KConfigGroup group = effects->config()->group(QStringLiteral("Effect-qdrnt_veil"));
    m_sigma = std::clamp(group.readEntry("Blur", DefaultSigma), 0.0, 8.0);
    m_reach = std::clamp(group.readEntry("Reach", DefaultReach), 1.0, 1000.0);
    m_saturation = std::clamp(group.readEntry("Saturation", DefaultSaturation), 0, 100) / 100.0f;
    for (auto &[w, veil] : m_veils) {
        veil.reach = reachOf(w);
    }
    effects->addRepaintFull();
}

//* how far the blur looks: 2.5 sigmas
qreal VeilEffect::kernel() const
{
    return 2.5 * m_sigma;
}

qreal VeilEffect::reachOf(const EffectWindow *w) const
{
    return isPopup(w) && isTooltip(w) ? TooltipReach * m_reach : m_reach;
}

bool VeilEffect::supported()
{
    return effects->isOpenGLCompositing();
}

bool VeilEffect::isActive() const
{
    return !m_veils.empty() && !effects->isScreenLocked();
}

bool VeilEffect::blocksDirectScanout() const
{
    return false;
}

int VeilEffect::requestedEffectChainPosition() const
{
    return 15; // before blur, which is to see the veil, and before every effect that draws the window offscreen
}

void VeilEffect::watch(EffectWindow *w)
{
    connect(w, &EffectWindow::minimizedChanged, this, &VeilEffect::update);
    connect(w, &EffectWindow::windowHiddenChanged, this, &VeilEffect::update);
    connect(w, &EffectWindow::windowDesktopsChanged, this, &VeilEffect::update);
    connect(w, &EffectWindow::windowFullScreenChanged, this, &VeilEffect::update);
    connect(w, &EffectWindow::windowMaximizedStateChanged, this, &VeilEffect::update);
}

//* which windows carry a veil: where it is, place() finds out in every frame
void VeilEffect::update()
{
    QSet<EffectWindow *> shown;
    if (!effects->hasActiveFullScreenEffect()) {
        EffectWindow *active = effects->activeWindow();
        while (active && active->isPopupWindow()) {
            active = active->transientFor();
        }
        if (active && canCarry(active) && !coversScreen(active)) {
            shown.insert(active);
        }
        const auto windows = effects->stackingOrder();
        for (EffectWindow *w : windows) {
            if (isShown(w) && isPopup(w)) {
                shown.insert(w);
            }
        }
    }

    // It darkens the parents of a dialog, which is what the veil is for. Not from here: the caller may be an effect
    // or their loader.
    if (effects->isEffectLoaded(QStringLiteral("dialogparent"))) {
        QMetaObject::invokeMethod(effects, [] {
            effects->unloadEffect(QStringLiteral("dialogparent"));
        }, Qt::QueuedConnection);
    }

    for (EffectWindow *w : std::as_const(shown)) {
        const auto [it, added] = m_veils.try_emplace(w);
        if (added) {
            it->second.reach = reachOf(w);
            w->windowItem()->windowContainer()->scheduleFrame();
        }
    }
    for (auto &[w, veil] : m_veils) {
        const Veil::State state = shown.contains(w) ? Veil::Shown : isShown(w) && !coversScreen(w) ? Veil::Unfocused : Veil::Gone;
        if (veil.state != state) {
            veil.state = state;
            w->windowItem()->windowContainer()->scheduleFrame();
        }
    }
}

void VeilEffect::prePaintScreen(ScreenPrePaintData &data)
{
    m_view = data.view;
    effects->prePaintScreen(data); // qdrnt_motion says where it draws what

    const auto now = data.view->nextPresentationTimestamp();
    const double ms = m_fading ? std::max(0.0, std::chrono::duration<double, std::milli>(now - m_time).count()) : 0;
    m_time = m_fading ? std::max(m_time, now) : now;
    m_fading = false;
    for (auto &[w, veil] : m_veils) {
        step(w, veil, ms);
        place(w, veil);
    }
}

void VeilEffect::step(EffectWindow *w, Veil &veil, double ms)
{
    const QVariant opacity = w->data(Motion::VisibleOpacityRole);
    const bool moving = opacity.isValid() || w->data(Motion::VisibleRectRole).isValid();
    if (veil.state == Veil::Shown && opacity.isValid() && opacity.toDouble() < 1) {
        veil.fade = 1; // it comes with the surface
    } else if (veil.state == Veil::Gone && moving) {
        // it goes with the surface
    } else if (veil.state == Veil::Gone && !w->windowItem()->isVisible()) {
        veil.fade = 0;
    } else {
        const double target = veil.state == Veil::Shown;
        const double time = (veil.state == Veil::Gone ? Motion::FadeOut : Motion::FadeIn) * effects->animationTimeFactor();
        const double change = time > 0 ? ms / time : 1;
        veil.fade = std::clamp(target, veil.fade - change, veil.fade + change);
        m_fading |= veil.fade != target;
    }

    const double strength = veil.fade * (opacity.isValid() ? opacity.toDouble() : 1);
    if (veil.strength != strength) {
        veil.strength = strength;
        for (const auto &item : veil.items) {
            if (item) {
                item->scheduleRepaint(item->rect());
            }
        }
    }
}

void VeilEffect::place(EffectWindow *w, Veil &veil)
{
    veil.surface = shapeOf(w);
    if (!w->isDeleted()) { // else what it was open on is all that is known
        veil.parents.clear();
        veil.menus.clear();
        veil.sharp.clear();

        const bool popup = isPopup(w);
        for (EffectWindow *parent = w->transientFor(); parent && isShown(parent); parent = parent->transientFor()) {
            if (popup && parent->isPopupWindow()) {
                veil.menus.append(shapeOf(parent));
            } else if (!popup && !w->isUtility() && canCarry(parent)) {
                veil.parents.append(shapeOf(parent));
            } else {
                break;
            }
        }

        RectF origin = popup ? originOf(w) : RectF();
        if (origin.width() < SmallestOrigin || origin.height() < SmallestOrigin) {
            origin = RectF();
        }

        const auto windows = effects->stackingOrder();
        const auto below = std::span(windows).first(std::max<qsizetype>(0, windows.indexOf(w)));
        for (auto it = below.begin(); it != below.end(); ++it) {
            if (!isShown(*it)) {
                continue;
            }
            const RectF rect = (*it)->frameGeometry();
            // tiled beside it, and not under a window that floats over both
            const bool beside = !popup && w->window()->tile() && (*it)->window()->tile() && (*it)->screen() == w->screen()
                && std::none_of(it + 1, below.end(), [&](const EffectWindow *other) {
                       return canCarry(other) && !other->window()->tile() && other->frameGeometry().intersects(rect);
                   });
            if ((*it)->isDock()) {
                const RectF panel = panelRect(*it, veil.surface.rect);
                veil.sharp.append(isTooltip(w) && !origin.isEmpty() && rect.contains(origin.center()) ? itemOf(panel, origin) : panel);
            } else if (beside) {
                veil.sharp.append(rect);
            }
        }
        if (!origin.isEmpty()) {
            veil.sharp.append(origin);
        }
    }

    // on the outputs that these are on, not over to the next
    const QMarginsF reach(veil.reach, veil.reach, veil.reach, veil.reach);
    RectF shapes = veil.surface.rect;
    for (const Veil::Shape &parent : std::as_const(veil.parents)) {
        shapes |= parent.rect;
    }
    veil.bounds = RectF();
    const auto screens = effects->screens();
    for (const LogicalOutput *screen : screens) {
        if (shapes.intersects(screen->geometryF())) {
            veil.bounds |= shapes.marginsAdded(reach) & screen->geometryF();
        }
    }

    // The scene repaints all of an item when something changes under it, hence one per side. Those above and below
    // reach over the ends of the other two by the kernel, so that a change in one of them that shows in the other
    // repaints both.
    const RectF &out = veil.bounds;
    const RectF in = veil.surface.rect & out;
    const std::array<RectF, 4> sides{
        RectF(QPointF(out.left(), out.top()), QPointF(out.right(), in.top() + kernel())),
        RectF(QPointF(out.left(), in.bottom() - kernel()), QPointF(out.right(), out.bottom())),
        RectF(QPointF(out.left(), in.top()), QPointF(in.left(), in.bottom())),
        RectF(QPointF(in.right(), in.top()), QPointF(out.right(), in.bottom())),
    };
    for (size_t i = 0; i < sides.size(); ++i) {
        std::unique_ptr<BackgroundEffectItem> &item = veil.items[i];
        if (!item) {
            item = std::make_unique<BackgroundEffectItem>(w->windowItem());
            // it would follow the window's rect
            disconnect(w->windowItem()->windowContainer(), nullptr, item.get(), nullptr);
            // After blur's: a change beside the surface is no reason to blur what is behind it again
            item->setZ(item->z() + 1);
        }
        item->setPixelsToExpandRepaintsBelowOpaqueRegions(std::ceil(kernel() * w->screen()->scale()) + 1); // device px
        item->setGeometry(sides[i].isValid() ? sides[i].translated(-w->pos()) : RectF());
    }
}

//* what it was opened from, in global logical px
RectF VeilEffect::originOf(EffectWindow *w) const
{
    if (const QVariant origin = w->data(Motion::OriginRectRole); origin.isValid()) {
        return origin.toRectF();
    }
    const auto popup = m_popups.value(w->surface());
    const EffectWindow *parent = w->transientFor();
    if (!popup || !parent) {
        return {};
    }
    const XdgPositioner positioner = popup->positioner();
    const PositionerData *data = nullptr; // the first member
    memcpy(&data, &positioner, sizeof data);
    if (!data || QSizeF(data->size) != positioner.size()) {
        return {};
    }
    return RectF(data->anchorRect).translated(parent->window()->nextFramePosToClientPos(parent->pos()));
}

bool VeilEffect::paintScreen(const RenderTarget &renderTarget, const RenderViewport &viewport, int mask, const Region &deviceRegion, LogicalOutput *screen)
{
    m_screen = renderTarget.framebuffer();
    const bool ok = effects->paintScreen(renderTarget, viewport, mask, deviceRegion, screen);
    m_screen = nullptr;
    return ok;
}

void VeilEffect::postPaintScreen()
{
    m_view = nullptr;
    std::erase_if(m_veils, [](const auto &it) {
        return it.second.state != Veil::Shown && it.second.fade == 0;
    });
    if (m_fading) {
        for (auto &[w, veil] : m_veils) {
            w->windowItem()->windowContainer()->scheduleFrame();
        }
    }
    if (m_veils.empty()) {
        m_scratch = {};
    }
    effects->postPaintScreen();
}

bool VeilEffect::drawWindow(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, int mask, const Region &deviceRegion, WindowPaintData &data)
{
    // thumbnails and snapshots of the window are drawn with this too
    if (m_screen && renderTarget.framebuffer() == m_screen) {
        if (const auto it = m_veils.find(w); it != m_veils.end()) {
            paintVeil(renderTarget, viewport, w, deviceRegion, data, it->second);
        }
    }
    return effects->drawWindow(renderTarget, viewport, w, mask, deviceRegion, data);
}

void VeilEffect::paintVeil(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, const Region &deviceRegion, const WindowPaintData &data, Veil &veil)
{
    // without qdrnt_motion, another effect may move it or fade it
    Veil::Shape surface = veil.surface;
    if (!w->data(Motion::VisibleRectRole).isValid()) {
        surface.rect = RectF(surface.rect.x() + data.xTranslation(), surface.rect.y() + data.yTranslation(), surface.rect.width() * data.xScale(), surface.rect.height() * data.yScale());
    }
    const double strength = veil.strength * w->opacity() * (w->data(Motion::VisibleOpacityRole).isValid() ? 1 : data.opacity());

    // Everything here is in global device px, as viewport.projectionMatrix() takes them; deviceRegion starts at the
    // corner of the target
    const qreal scale = viewport.scale();
    const Rect output = viewport.scaledRenderRect();
    const Rect bounds = veil.bounds.scaled(scale).rounded() & output;
    surface = scaled(surface, scale);

    Region region = bounds;
    if (deviceRegion != Region::infinite()) {
        region &= deviceRegion.translated(output.topLeft() - viewport.renderOffset());
    }
    // the largest rect that clears the round corners
    const float radius = std::max({surface.radius[0], surface.radius[1], surface.radius[2], surface.radius[3]});
    const int inset = std::ceil(0.3 * radius) + 2;
    const Rect inner = surface.rect.rounded().adjusted(inset, inset, -inset, -inset);
    if (!inner.isEmpty()) {
        region -= inner;
    }

    Veil::Backdrop &backdrop = veil.backdrops[m_view];
    if (strength <= 0) {
        backdrop.rect = Rect();
        return;
    }
    if (region.isEmpty()) {
        return;
    }
    const GLenum format = renderTarget.texture() ? renderTarget.texture()->internalFormat() : GL_RGBA8;
    const GLTexture *old = backdrop.texture.get();
    if (!backdrop.ensure(format, bounds.size()) || !m_scratch.ensure(format, bounds.size())) {
        return;
    }
    if (backdrop.rect != bounds || backdrop.texture.get() != old) {
        backdrop.rect = bounds;
        const Region all = Region(bounds) - surface.rect.rounded();
        if (!(all - region).isEmpty()) {
            for (const auto &item : veil.items) {
                item->scheduleRepaint(m_view, item->rect());
            }
        }
    }
    // with the viewport's own scale, the blit would round to logical px
    const RenderViewport device(RectF(output), 1.0, renderTarget, viewport.renderOffset());
    for (const Rect &rect : region.rects()) {
        backdrop.framebuffer->blitFromRenderTarget(renderTarget, device, rect, rect.translated(-bounds.topLeft()));
    }

    const int margin = std::ceil(kernel() * scale) + 1;
    const Region first = region.grownBy(QMargins(0, margin, 0, margin)) & bounds;
    const int firstCount = first.rects().size() * 6;
    const int count = region.rects().size() * 6;
    GLVertexBuffer *vbo = GLVertexBuffer::streamingBuffer();
    vbo->reset();
    vbo->setAttribLayout(std::span(GLVertexBuffer::GLVertex2DLayout), sizeof(GLVertex2D));
    const auto vertices = vbo->map<GLVertex2D>(firstCount + count);
    if (!vertices) {
        return;
    }
    size_t v = 0;
    for (const Region &part : {first, region}) {
        for (const Rect &rect : part.rects()) {
            const QVector2D a(rect.topLeft()), b(rect.topRight()), c(rect.bottomRight()), d(rect.bottomLeft());
            for (const QVector2D &p : {a, c, d, a, b, c}) {
                (*vertices)[v++] = GLVertex2D{.position = p, .texcoord = QVector2D()};
            }
        }
    }
    vbo->unmap();
    vbo->bindArrays();

    GLShader *shader = m_pass.shader.get();
    ShaderBinder binder(shader);
    int shapes = 0;
    const auto add = [&](const Veil::Shape &shape) {
        if (shapes < MaxShapes) {
            const RectF &r = shape.rect;
            shader->setUniform(m_pass.boxes + shapes, QVector4D(r.x() + r.width() / 2, r.y() + r.height() / 2, r.width() / 2, r.height() / 2));
            shader->setUniform(m_pass.radii + shapes, shape.radius);
            ++shapes;
        }
    };
    add(surface);
    for (const Veil::Shape &parent : std::as_const(veil.parents)) {
        add(scaled(parent, scale));
    }
    shader->setUniform(m_pass.around, shapes);
    for (const Veil::Shape &menu : std::as_const(veil.menus)) {
        add(scaled(menu, scale));
    }
    shader->setUniform(m_pass.beneath, shapes);
    for (const RectF &rect : std::as_const(veil.sharp)) {
        add(scaled({rect, {}}, scale));
    }
    shader->setUniform(m_pass.count, shapes);
    shader->setUniform(m_pass.origin, QVector2D(bounds.topLeft()));
    shader->setUniform(m_pass.extent, QVector2D(bounds.width(), bounds.height()));
    shader->setUniform(m_pass.reach, float(veil.reach * scale));
    shader->setUniform(m_pass.menuReach, float(m_reach * scale));
    shader->setUniform(m_pass.edge, SharpEdge * scale);
    shader->setUniform(m_pass.sigma, float(m_sigma * scale));
    shader->setUniform(m_pass.saturation, m_saturation);
    shader->setUniform(m_pass.strength, float(strength));
    const auto toXYZ = renderTarget.colorDescription()->containerColorimetry().toXYZ();
    shader->setUniform(m_pass.luma, QVector3D(toXYZ(1, 0), toXYZ(1, 1), toXYZ(1, 2)));

    QMatrix4x4 mvp;
    mvp.ortho(QRectF(bounds.topLeft(), m_scratch.texture->size()));
    shader->setUniform(m_pass.mvp, mvp);
    shader->setUniform(m_pass.vertical, 0);
    backdrop.texture->bind();
    GLFramebuffer::pushFramebuffer(m_scratch.framebuffer.get());
    vbo->draw(GL_TRIANGLES, 0, firstCount);
    GLFramebuffer::popFramebuffer();

    // not blended: these are the pixels that were there, only softer
    shader->setUniform(m_pass.mvp, viewport.projectionMatrix());
    shader->setUniform(m_pass.vertical, 1);
    m_scratch.texture->bind();
    vbo->draw(GL_TRIANGLES, firstCount, count);
    vbo->unbindArrays();
}

KWIN_EFFECT_FACTORY_SUPPORTED(VeilEffect, "metadata.json", return VeilEffect::supported();)
}

#include "moc_veil.cpp"
#include "veil.moc"
