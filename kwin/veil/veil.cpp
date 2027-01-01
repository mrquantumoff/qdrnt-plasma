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
#include "effect/quickeffect.h"
#include "opengl/glshadermanager.h"
#include "opengl/glvertexbuffer.h"
#include "scene/scene.h"
#include "scene/surfaceitem.h"
#include "scene/windowitem.h"
#include "scene/workspacescene.h"
#include "wayland/surface.h"
#include "wayland/xdgshell.h"
#include "wayland_server.h"
#include "window.h"
#include "workspace.h"

#include <KConfigGroup>
#include <KSharedConfig>

#include <QMatrix4x4>
#include <QSharedData>

#include <ranges>
#include <span>
#include <vector>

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
//* a window's outline, around its frame; in a scene the veil begins beyond it
static constexpr qreal Rim = 1.5;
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
uniform vec4 boxes[24]; // centre and half size: the surface, its parents, the menus before it, what stays sharp, what covers it
uniform vec4 radii[24];
uniform int around; // the ends of these
uniform int beneath;
uniform int sharp;
uniform int count;
uniform float reach;
uniform float menuReach;
uniform vec2 edge;
uniform float sigma;
uniform float saturation;
uniform float strength;
uniform vec3 luma;
uniform bool finished; // the surface is there already
uniform float rim; // and the outline around it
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
    for (; i < sharp; ++i) mask *= smoothstep(edge.x, edge.y, distanceTo(i, at));
    for (; i < count; ++i) mask *= clamp(distanceTo(i, at) - rim + 0.5, 0.0, 1.0);
    return strength * mask * max(vec2(blurred(here) - blurred(already), here - already), 0.0);
}

vec4 texel(ivec2 p)
{
    return texelFetch(backdrop, ivec2(p.x, textureSize(backdrop, 0).y - 1 - p.y), 0);
}

void main()
{
    float inside = distanceTo(0, at);
    if (inside < (finished ? rim : -1.0)) {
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
            // not the surface; and what is under an opaque one may not have been painted
            if (i == 0 || (inside < float(k) + 1.0 && distanceTo(0, origin + vec2(p) + 0.5) < (finished ? rim : 0.0))) {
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

//* the same when that desktop is the current one
static bool isShownOn(const EffectWindow *w, VirtualDesktop *desktop)
{
    return !w->isDeleted() && !w->isMinimized() && !w->isHidden() && w->isOnCurrentActivity() && w->isOnDesktop(desktop) && !w->isHiddenByShowDesktop();
}

//* the desktop to look at for what is around it
static VirtualDesktop *desktopOf(const EffectWindow *w)
{
    return w->isOnCurrentDesktop() || w->desktops().isEmpty() ? effects->currentDesktop(w->screen()) : w->desktops().first();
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

//* of an application, or of Plasma: a context menu, a menu of a menu bar, the list of a combo box
static bool isMenu(const EffectWindow *w)
{
    return w->isPopupWindow() && !w->isAppletPopup() && !isKRunner(w) && !isTooltip(w);
}

static bool coversScreen(const EffectWindow *w)
{
    return w->isFullScreen() || w->window()->maximizeMode() == MaximizeFull;
}

//* once it is shown
static bool canCarry(const EffectWindow *w)
{
    return !isPopup(w) && (w->isNormalWindow() || w->isDialog() || w->isUtility()) && !w->isLockScreen();
}

//* where it is drawn in this frame
static RectF visibleRect(const EffectWindow *w)
{
    const QVariant moving = w->data(Motion::VisibleRectRole);
    return moving.isValid() ? RectF(moving.toRectF()) : w->frameGeometry();
}

static bool isInScene(const EffectWindow *w)
{
    return w->data(Motion::SceneRectRole).isValid();
}

static RectF sceneRect(const EffectWindow *w)
{
    return w->data(Motion::SceneRectRole).toRectF();
}

static Veil::Shape shapeOf(const EffectWindow *w, const RectF &rect)
{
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
    const RectF frame = w->frameGeometry();
    const qreal scale = isInScene(w) && frame.width() > 0 ? rect.width() / frame.width() : 1;
    return {rect, radius.toVector() * scale};
}

//* KWin puts windows on whole pixels, a scene does not
static Veil::Shape scaled(const Veil::Shape &shape, qreal scale, bool exact = false)
{
    const RectF rect = exact ? shape.rect.scaled(scale) : RectF(shape.rect.scaled(scale).rounded());
    const float largest = std::min(rect.width(), rect.height()) / 2;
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

//* the visible part of a panel that floats in its window
static RectF glassOf(const EffectWindow *panel)
{
    const RectF frame = panel->frameGeometry();
    const RectF glass = panel->surface() ? RectF(panel->surface()->blurRegion().boundingRect()).translated(panel->contentsRect().topLeft() + panel->pos()) & frame : RectF();
    return glass.isEmpty() ? frame : glass;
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
    m_pass.sharp = m_pass.shader->uniformLocation("sharp");
    m_pass.count = m_pass.shader->uniformLocation("count");
    m_pass.reach = m_pass.shader->uniformLocation("reach");
    m_pass.menuReach = m_pass.shader->uniformLocation("menuReach");
    m_pass.edge = m_pass.shader->uniformLocation("edge");
    m_pass.sigma = m_pass.shader->uniformLocation("sigma");
    m_pass.saturation = m_pass.shader->uniformLocation("saturation");
    m_pass.strength = m_pass.shader->uniformLocation("strength");
    m_pass.luma = m_pass.shader->uniformLocation("luma");
    m_pass.finished = m_pass.shader->uniformLocation("finished");
    m_pass.rim = m_pass.shader->uniformLocation("rim");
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
    connect(effects, &EffectsHandler::activeFullScreenEffectChanged, this, &VeilEffect::update);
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
    m_dialogs = group.readEntry("Dialogs", false);
    m_menus = group.readEntry("Menus", false);
    for (auto &[w, veil] : m_veils) {
        veil.reach = reachOf(w);
    }
    update();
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

//* what a window has opened belongs to it
EffectWindow *VeilEffect::carrierOf(EffectWindow *w) const
{
    while (w && (w->isPopupWindow() || (!m_dialogs && w->transientFor() && canCarry(w->transientFor())))) {
        w = w->transientFor();
    }
    return w;
}

//* which windows carry a veil: where it is, place() finds out in every frame
void VeilEffect::update()
{
    if (!m_pass.shader) {
        return;
    }
    const bool slides = mode() == Slide && m_mode != Slide;
    m_mode = mode();
    if (m_mode != Scene) {
        m_composed.reset();
    } else if (!m_composed) {
        m_composed = std::make_unique<Item>(effects->scene()->overlayItem());
        m_composed->setZ(0.5); // the scene is at 0, the pointer at 1
        m_composed->addEffect();
        m_composed->setGeometry(RectF(effects->virtualScreenGeometry()));
    }

    QSet<EffectWindow *> shown;
    if (m_mode != Other) {
        if (EffectWindow *w = carrierOf(effects->activeWindow()); w && isShown(w) && canCarry(w) && !coversScreen(w)) {
            shown.insert(w);
        }
        const auto windows = effects->stackingOrder();
        for (EffectWindow *w : windows) {
            if (isShown(w) && isPopup(w) && (m_menus || !isMenu(w))) {
                shown.insert(w);
            }
        }
    }
    if (m_mode == Slide) {
        addOtherDesktops(shown);
    }

    // It darkens the parents of a dialog; whether that is to be is up to the veil. Not from here: the caller may be an effect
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
        if (slides && !isPopup(w) && it->second.fade == 0) {
            it->second.fade = 1; // it comes with its desktop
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

VeilEffect::Mode VeilEffect::mode() const
{
    const Effect *fullScreen = effects->activeFullScreenEffect();
    if (!fullScreen) {
        return Desktop;
    }
    if (fullScreen->property(Motion::SceneVeil).isValid()) {
        return Scene;
    }
    return fullScreen == effects->findEffect(QStringLiteral("slide")) ? Slide : Other;
}

double VeilEffect::sceneVeil() const
{
    const Effect *fullScreen = effects->activeFullScreenEffect();
    return fullScreen ? fullScreen->property(Motion::SceneVeil).toDouble() : 0;
}

//* its view comes some frames after the effect starts
bool VeilEffect::isScene(LogicalOutput *screen) const
{
    const auto *scene = m_mode == Scene ? qobject_cast<QuickSceneEffect *>(effects->activeFullScreenEffect()) : nullptr;
    return scene && scene->viewForScreen(screen);
}

//* The other desktops come into view with the window that will be active there, or that was.
void VeilEffect::addOtherDesktops(QSet<EffectWindow *> &shown) const
{
    const auto windows = effects->stackingOrder();
    const auto desktops = effects->desktops();
    for (VirtualDesktop *desktop : desktops) {
        EffectWindow *carrier = nullptr;
        double most = 0;
        for (EffectWindow *window : windows | std::views::reverse) {
            if (!isShownOn(window, desktop) || !canCarry(window)) {
                continue;
            }
            EffectWindow *w = carrierOf(window);
            if (!w || desktop == effects->currentDesktop(w->screen()) || !isShownOn(w, desktop) || !canCarry(w)) {
                continue;
            }
            const auto it = m_veils.find(w);
            const double fade = it == m_veils.end() ? 0 : it->second.fade;
            if (!carrier || fade > most) {
                carrier = w;
                most = fade;
            }
        }
        if (carrier && !coversScreen(carrier)) {
            shown.insert(carrier);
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
    m_inScene = isScene(data.screen);
    for (auto &[w, veil] : m_veils) {
        step(w, veil, ms);
        if (!m_inScene) {
            place(w, veil);
        }
    }
    if (m_composed) {
        m_composed->setVisible(sceneVeil() > 0);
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

//* what is around it, on the desktop or in the scene
void VeilEffect::arrange(EffectWindow *w, Veil::Layout &layout, qreal reach, bool scene) const
{
    const auto rectOf = [scene](const EffectWindow *w) {
        return scene ? sceneRect(w) : visibleRect(w);
    };
    VirtualDesktop *desktop = desktopOf(w);
    const auto isThere = [scene, desktop](const EffectWindow *w) {
        return isShownOn(w, desktop) && (!scene || isInScene(w));
    };

    layout.surface = shapeOf(w, rectOf(w));
    if (!w->isDeleted()) { // else what it was open on is all that is known
        const Veil::Shape shape = layout.surface;
        const RectF surface = shape.rect;
        layout = {};
        layout.surface = shape;
        layout.finished = scene;

        const bool popup = isPopup(w);
        EffectWindow *first = w; // what the chain of popups and dialogs begins at
        while (first->transientFor()) {
            first = first->transientFor();
        }
        for (EffectWindow *parent = w->transientFor(); parent && isThere(parent); parent = parent->transientFor()) {
            if (popup && parent->isPopupWindow()) {
                if (m_menus && !isTooltip(w)) { // a tooltip is about one item: the menu gives way too
                    layout.menus.append(shapeOf(parent, rectOf(parent)));
                }
            } else if (!popup && !w->isUtility() && canCarry(parent)) {
                layout.parents.append(shapeOf(parent, rectOf(parent)));
            } else {
                break;
            }
        }

        RectF origin = popup ? originOf(w) : RectF();
        if (origin.width() < SmallestOrigin || origin.height() < SmallestOrigin) {
            origin = RectF();
        }

        const auto windows = effects->stackingOrder();
        const qsizetype index = std::max<qsizetype>(0, windows.indexOf(w));
        const auto below = std::span(windows).first(index);
        for (auto it = below.begin(); it != below.end(); ++it) {
            const RectF rect = (*it)->frameGeometry();
            if ((*it)->isDock() && isShownOn(*it, desktop)) {
                const RectF panel = panelRect(*it, surface);
                layout.panels.append(isTooltip(w) && !origin.isEmpty() && rect.contains(origin.center()) ? itemOf(panel, origin) : panel);
                continue;
            }
            // it came to be read, unless this was opened from it
            if (((*it)->isNotification() || (*it)->isCriticalNotification()) && *it != first && !scene && isThere(*it)) {
                layout.sharp.append(visibleRect(*it));
                continue;
            }
            // tiled beside it, and not under a window that floats over both
            const bool beside = !popup && isThere(*it) && w->window()->tile() && (*it)->window()->tile() && (*it)->screen() == w->screen()
                && std::none_of(it + 1, below.end(), [&](const EffectWindow *other) {
                       return isShownOn(other, desktop) && canCarry(other) && !other->window()->tile() && other->frameGeometry().intersects(rect);
                   });
            if (beside) {
                layout.sharp.append(scene ? sceneRect(*it) : rect);
            }
        }
        if (!origin.isEmpty()) {
            layout.sharp.append(origin);
        }
        if (scene) {
            for (const EffectWindow *other : std::span(windows).subspan(index)) {
                if (other != w && other->isDock() && isShownOn(other, desktop)) {
                    layout.above.append(shapeOf(other, glassOf(other)));
                } else if (other != w && isThere(other)) {
                    layout.above.append(shapeOf(other, sceneRect(other)));
                }
            }
        }
    }

    // on the outputs that these are on, not over to the next
    const QMarginsF margins(reach, reach, reach, reach);
    RectF shapes = layout.surface.rect;
    for (const Veil::Shape &parent : std::as_const(layout.parents)) {
        shapes |= parent.rect;
    }
    layout.bounds = RectF();
    const auto screens = effects->screens();
    for (const LogicalOutput *screen : screens) {
        if (shapes.intersects(screen->geometryF())) {
            layout.bounds |= shapes.marginsAdded(margins) & screen->geometryF();
        }
    }
}

void VeilEffect::place(EffectWindow *w, Veil &veil)
{
    arrange(w, veil.layout, veil.reach, false);

    // The scene repaints all of an item when something changes under it, hence one per side. Those above and below
    // reach over the ends of the other two by the kernel, so that a change in one of them that shows in the other
    // repaints both.
    const RectF &out = veil.layout.bounds;
    const RectF in = veil.layout.surface.rect & out;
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
    balance(w, veil);

    // Effects that draw the window offscreen keep the picture of all this until its size changes, but where the veil
    // ends at the edges of the screen or around a dialog's parent, the window moves in it without that. Thumbnails
    // keep the picture at any size, and stretch it to the new one.
    const RectF extent = w->expandedGeometry().translated(-w->pos());
    if (veil.extent != extent) {
        Q_EMIT w->window()->damaged(w->window());
    }
    veil.extent = extent;
}

/**
 * KWin tells a window that a frame was shown only on the output where the middle of all its items is. A veil around a
 * parent on another output can move that there, and the window would wait forever. An item that is not shown, on the
 * other side, keeps the middle on the window's own output. It is as small as it can be: effects that draw the window
 * offscreen need a texture for all of it.
 */
void VeilEffect::balance(EffectWindow *w, Veil &veil) const
{
    const Item *window = w->windowItem()->windowContainer();
    const RectF alone = window->boundingRect().translated(window->position());
    RectF all = alone;
    for (const auto &item : veil.items) {
        all |= item->rect().translated(item->position());
    }
    const auto outputOf = [w](const RectF &rect) {
        return workspace()->outputAt(w->windowItem()->mapToScene(rect).center());
    };
    const LogicalOutput *home = outputOf(alone);
    const QPointF way = alone.center() - all.center();

    static constexpr int Steps = 8;
    int step = 0;
    while (step < Steps && outputOf(all.translated(way * step / Steps)) != home) {
        ++step;
    }
    if (!veil.balance) {
        if (step == 0) {
            return;
        }
        veil.balance = std::make_unique<Item>(w->windowItem());
        veil.balance->setVisible(false);
    }
    // together with this one the middle is that far on the way
    veil.balance->setGeometry(step == 0 ? RectF() : all.translated(way * 2 * step / Steps));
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
    if (ok && m_inScene) {
        paintScene(renderTarget, viewport, screen);
    }
    return ok;
}

//* The scene is one picture with all windows in it, so the veil goes over that.
void VeilEffect::paintScene(const RenderTarget &renderTarget, const RenderViewport &viewport, LogicalOutput *screen)
{
    for (auto &[w, veil] : m_veils) {
        veil.backdrops[m_view].rect = Rect();
    }
    const double left = sceneVeil();
    if (left <= 0) {
        return;
    }
    const auto windows = effects->stackingOrder();
    for (EffectWindow *w : windows) {
        const auto it = m_veils.find(w);
        if (it == m_veils.end() || it->second.strength <= 0 || !isInScene(w) || w->screen() != screen) {
            continue;
        }
        Veil::Layout layout;
        arrange(w, layout, it->second.reach, true);
        if (Item *pointer = effects->scene()->cursorItem(); pointer->isVisible() && m_view->shouldRenderItem(pointer)) {
            layout.above.append({pointer->mapToScene(pointer->boundingRect()), {}});
        }
        if (layout.bounds.intersects(screen->geometryF())) {
            draw(renderTarget, viewport, Region::infinite(), layout, left * it->second.strength * w->opacity(), it->second);
        }
    }
}

void VeilEffect::postPaintScreen()
{
    m_view = nullptr;
    std::vector<Window *> bare;
    std::erase_if(m_veils, [&bare](const auto &it) {
        const bool gone = it.second.state != Veil::Shown && it.second.fade == 0;
        if (gone) {
            bare.push_back(it.first->window());
        }
        return gone;
    });
    for (Window *window : bare) {
        Q_EMIT window->damaged(window); // see place()
    }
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
    if (m_screen && !m_inScene && renderTarget.framebuffer() == m_screen) {
        if (const auto it = m_veils.find(w); it != m_veils.end()) {
            paintVeil(renderTarget, viewport, w, deviceRegion, data, it->second);
        }
    }
    return effects->drawWindow(renderTarget, viewport, w, mask, deviceRegion, data);
}

void VeilEffect::paintVeil(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, const Region &deviceRegion, const WindowPaintData &data, Veil &veil)
{
    // without qdrnt_motion, another effect may move it or fade it
    Veil::Layout layout = veil.layout;
    if (!w->data(Motion::VisibleRectRole).isValid()) {
        const RectF &rect = veil.layout.surface.rect;
        layout.surface.rect = RectF(rect.x() + data.xTranslation(), rect.y() + data.yTranslation(), rect.width() * data.xScale(), rect.height() * data.yScale());
    }
    if (m_mode == Slide) {
        // the whole desktop moves
        const QPointF offset(data.xTranslation(), data.yTranslation());
        for (QList<Veil::Shape> *shapes : {&layout.parents, &layout.menus}) {
            for (Veil::Shape &shape : *shapes) {
                shape.rect.translate(offset);
            }
        }
        for (RectF &rect : layout.sharp) {
            rect.translate(offset);
        }
        layout.bounds.translate(offset);
    }
    const double strength = veil.strength * w->opacity() * (w->data(Motion::VisibleOpacityRole).isValid() ? 1 : data.opacity());
    draw(renderTarget, viewport, deviceRegion, layout, strength, veil);
}

void VeilEffect::draw(const RenderTarget &renderTarget, const RenderViewport &viewport, const Region &deviceRegion, const Veil::Layout &layout, double strength, Veil &veil)
{
    // Everything here is in global device px, as viewport.projectionMatrix() takes them; deviceRegion starts at the
    // corner of the target
    const qreal scale = viewport.scale();
    const Rect output = viewport.scaledRenderRect();
    Rect bounds = layout.bounds.scaled(scale).rounded() & output;
    const Veil::Shape surface = scaled(layout.surface, scale, layout.finished);

    Region region = bounds;
    if (deviceRegion != Region::infinite()) {
        region &= deviceRegion.translated(output.topLeft() - viewport.renderOffset());
    }
    const bool whole = m_mode == Slide || m_mode == Scene; // every frame is new
    if (whole) {
        bounds = region.boundingRect();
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
    if (whole) {
        backdrop.rect = Rect();
    } else if (backdrop.rect != bounds || backdrop.texture.get() != old) {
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
    for (const Veil::Shape &parent : std::as_const(layout.parents)) {
        add(scaled(parent, scale));
    }
    shader->setUniform(m_pass.around, shapes);
    for (const Veil::Shape &menu : std::as_const(layout.menus)) {
        add(scaled(menu, scale));
    }
    shader->setUniform(m_pass.beneath, shapes);
    for (const QList<RectF> &rects : {layout.panels, layout.sharp}) {
        for (const RectF &rect : rects) {
            add(scaled({rect, {}}, scale));
        }
    }
    shader->setUniform(m_pass.sharp, shapes);
    for (const Veil::Shape &shape : std::as_const(layout.above)) {
        add(scaled(shape, scale, true));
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
    shader->setUniform(m_pass.finished, int(layout.finished));
    shader->setUniform(m_pass.rim, float(Rim * scale));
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
