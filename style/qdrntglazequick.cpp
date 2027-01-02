/*
 * SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>
 *
 * SPDX-License-Identifier: LGPL-3.0-only OR LGPL-2.1-only OR LicenseRef-KDE-Accepted-LGPL
 */

#include "qdrntglazequick.h"

#include <QGuiApplication>
#include <QPalette>
#include <QQuickWidget>
#include <QQuickWindow>
#include <QSGGeometryNode>
#include <QSGMaterial>
#include <QSGRendererInterface>
#include <QVarLengthArray>

#include <private/qquickitem_p.h>
#include <private/qquickwindow_p.h>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace Qdrnt
{
//* the corners of the Plasma style's buttons and items, see build-desktoptheme.py
static constexpr qreal PlasmaRadius = 14;
//* its current tab is a pill that is lower than the tab
static constexpr qreal PlasmaTabRadius = 12;
static constexpr qreal PlasmaTabMargin = 5;

static qreal distanceTo(const QRectF &rect, const QPointF &at)
{
    const qreal x = std::max({rect.left() - at.x(), at.x() - rect.right(), 0.0});
    const qreal y = std::max({rect.top() - at.y(), at.y() - rect.bottom(), 0.0});
    return std::hypot(x, y);
}

//____________________________________________________________________
namespace
{
struct Light {
    float rim[4];
    float fill[4];
    float size[2];
    float at[2];
    float far[2];
    float reach[2];
    float corners[4];
    float pulse[4];
    float wave[4];
    float soft;
    float pulseFill;
    float pixel;
};

class LightShader : public QSGMaterialShader
{
public:
    LightShader()
    {
        setShaderFileName(VertexStage, QStringLiteral(":/qdrnt/shaders/glaze.vert.qsb"));
        setShaderFileName(FragmentStage, QStringLiteral(":/qdrnt/shaders/glaze.frag.qsb"));
    }

    bool updateUniformData(RenderState &state, QSGMaterial *material, QSGMaterial *) override;
};

class LightMaterial : public QSGMaterial
{
public:
    LightMaterial()
    {
        setFlag(Blending);
    }

    QSGMaterialType *type() const override
    {
        static QSGMaterialType type;
        return &type;
    }

    QSGMaterialShader *createShader(QSGRendererInterface::RenderMode) const override
    {
        return new LightShader;
    }

    int compare(const QSGMaterial *other) const override
    {
        return std::memcmp(&light, &static_cast<const LightMaterial *>(other)->light, sizeof(Light));
    }

    Light light = {};
};

bool LightShader::updateUniformData(RenderState &state, QSGMaterial *material, QSGMaterial *)
{
    Light light = static_cast<LightMaterial *>(material)->light;
    for (float &channel : light.rim) {
        channel *= state.opacity();
    }
    for (float &channel : light.fill) {
        channel *= state.opacity();
    }
    for (float &channel : light.pulse) {
        channel *= state.opacity();
    }
    auto data = state.uniformData()->data();
    std::memcpy(data, state.combinedMatrix().constData(), 64);
    std::memcpy(data + 64, &light, sizeof(Light));
    return true;
}

void setColor(float *to, const QColor &color, qreal opacity)
{
    const float alpha = color.alphaF() * opacity;
    to[0] = color.redF() * alpha;
    to[1] = color.greenF() * alpha;
    to[2] = color.blueF() * alpha;
    to[3] = alpha;
}
}

GlazeItem::GlazeItem(QQuickItem *control)
    : QQuickItem(control)
{
    setFlag(ItemHasContents);
}

void GlazeItem::setShape(const GlazeShape &shape, const GlazeLook &look)
{
    setPosition(shape.rect.topLeft());
    setSize(shape.rect.size());
    const qreal most = std::min(width(), height()) / 2;
    auto corners = shape.corners;
    for (float &corner : corners) {
        const qreal radius = corner < 0 ? shape.radius : corner;
        corner = radius < 0 ? most : std::min(radius, most);
    }
    if (corners != _corners || look.rim != _look.rim || look.rimFar != _look.rimFar) {
        _corners = corners;
        _look = look;
        update();
    }
}

QSGNode *GlazeItem::updatePaintNode(QSGNode *node, UpdatePaintNodeData *)
{
    if ((glow.rim <= 0 && glow.pulse.isOver()) || width() <= 0 || height() <= 0) {
        delete node;
        return nullptr;
    }
    auto light = static_cast<QSGGeometryNode *>(node);
    if (!light) {
        light = new QSGGeometryNode;
        light->setGeometry(new QSGGeometry(QSGGeometry::defaultAttributes_TexturedPoint2D(), 4));
        light->setMaterial(new LightMaterial);
        light->setFlags(QSGNode::OwnsGeometry | QSGNode::OwnsMaterial);
    }
    QSGGeometry::updateTexturedRectGeometry(light->geometry(), boundingRect(), boundingRect());
    light->markDirty(QSGNode::DirtyGeometry);

    Light &values = static_cast<LightMaterial *>(light->material())->light;
    setColor(values.rim, _look.rim, glow.rim);
    setColor(values.fill, _look.fill, glow.fill);
    values.size[0] = width();
    values.size[1] = height();
    values.at[0] = glow.at.x() - x();
    values.at[1] = glow.at.y() - y();
    values.far[0] = _look.rimFar;
    values.far[1] = _look.fillFar;
    values.reach[0] = GlazeRim;
    values.reach[1] = GlazeFill;
    std::copy(_corners.begin(), _corners.end(), values.corners);
    setColor(values.pulse, _look.pulseRim, glow.pulse.isOver() ? 0 : glow.pulse.strength());
    values.pulseFill = _look.pulseFill.alphaF() / _look.pulseRim.alphaF();
    values.wave[0] = glow.pulse.at.x() - x();
    values.wave[1] = glow.pulse.at.y() - y();
    values.wave[2] = glow.pulse.front();
    values.wave[3] = glow.pulse.band();
    values.soft = glow.pulse.soft();
    values.pixel = 1 / window()->effectiveDevicePixelRatio();
    light->markDirty(QSGNode::DirtyMaterial);
    return light;
}

//____________________________________________________________________
QuickScene::QuickScene(QQuickWindow *window, QuickGlaze *glaze)
    : GlazeScene(window)
    , _window(window)
    , _glaze(glaze)
{
}

QuickScene::~QuickScene()
{
    for (const auto &item : _lit) {
        delete item;
    }
}

//* private parts of Qt are only what this was built with in that very version
static bool knowsQt()
{
    static const bool known = qstrcmp(qVersion(), QT_VERSION_STR) == 0;
    return known;
}

//* whether the window is drawn again for nothing but the light
static bool isOnlyLight(QQuickWindow *window)
{
    if (!knowsQt()) {
        return false;
    }
    const auto d = QQuickWindowPrivate::get(window);
    if (!d->itemsToPolish.isEmpty()) {
        return false;
    }
    for (auto item = d->dirtyItemList; item; item = QQuickItemPrivate::get(item)->nextDirtyItem) {
        if (!qobject_cast<GlazeItem *>(item)) {
            return false;
        }
    }
    return true;
}

//* where a point of an item is in one of its children
static QPointF mapToChild(const QQuickItem *child, const QPointF &at)
{
    const bool simple = child->scale() == 1 && child->rotation() == 0 && knowsQt() && QQuickItemPrivate::get(child)->transforms.isEmpty();
    return simple ? at - child->position() : child->mapFromItem(child->parentItem(), at);
}

void QuickScene::find(QQuickItem *item, const QPointF &at, bool reachable, bool solid, std::vector<Found> &found) const
{
    if (item->clip()) {
        reachable &= item->clipRect().contains(at);
    }
    solid &= item->opacity() >= 1;
    if (reachable && !found.empty() && item->contains(at) && _glaze->covers(item, solid)) {
        for (Found &below : found) {
            below.contains &= below.control->isAncestorOf(item);
        }
    }
    if (item->isEnabled()) {
        if (const GlazeShape shape = _glaze->shapeOf(item); shape.tone != Glaze::None && !shape.rect.isEmpty()) {
            found.push_back({item, at, shape, reachable && shape.hit.contains(at)});
        }
    }

    struct Child {
        QQuickItem *item;
        QPointF at;
    };
    QVarLengthArray<Child, 16> children;
    // what scrolls can lie beside the item that moves it, like rows from right to left or from the bottom up
    const bool scrolls = _glaze->kindOf(item) == QuickGlaze::Kind::Flickable;
    const auto all = item->childItems();
    for (const auto child : all) {
        if (!child->isVisible() || child->opacity() <= 0) {
            continue;
        }
        const QPointF there = mapToChild(child, at);
        const QRectF rect(0, 0, child->width(), child->height());
        // one without a size is there for what it contains
        if (scrolls || rect.isEmpty() || distanceTo(rect, there) < GlazeNear) {
            children.append({child, there});
        }
    }
    const auto lower = [](const Child &a, const Child &b) {
        return a.item->z() < b.item->z();
    };
    if (!std::is_sorted(children.begin(), children.end(), lower)) {
        std::stable_sort(children.begin(), children.end(), lower);
    }
    for (const auto &child : std::as_const(children)) {
        find(child.item, child.at, reachable, solid, found);
    }
}

void QuickScene::findInWindow(const QPointF &at, std::vector<Found> &found) const
{
    // a popup is as separate from everything else as another window
    const auto layers = _window->contentItem()->childItems();
    for (const auto layer : layers) {
        if (!layer->isVisible() || _glaze->kindOf(layer) != QuickGlaze::Kind::Overlay) {
            continue;
        }
        QQuickItem *popup = nullptr;
        bool modal = false;
        const auto popups = layer->childItems();
        for (const auto item : popups) {
            if (!item->isVisible() || !item->parent() || !item->parent()->property("modal").isValid()) {
                continue;
            }
            modal |= item->parent()->property("modal").toBool();
            if (item->contains(mapToChild(item, at)) && (!popup || item->z() >= popup->z())) {
                popup = item;
            }
        }
        if (popup) {
            find(popup, mapToChild(popup, at), true, true, found);
        }
        if (popup || modal) {
            return;
        }
    }
    for (const auto layer : layers) {
        if (layer->isVisible() && _glaze->kindOf(layer) != QuickGlaze::Kind::Overlay) {
            find(layer, mapToChild(layer, at), true, true, found);
        }
    }
}

//* Kirigami's and Plasma's colours, which need not be the application's, hang on the items that set them
static QObject *themeOf(const QQuickItem *item)
{
    for (auto at = item; at; at = at->parentItem()) {
        for (const auto child : at->children()) {
            if (!child->isQuickItemType() && child->inherits("Kirigami::Platform::PlatformTheme")) {
                return child;
            }
        }
    }
    return nullptr;
}

static GlazeLook lookOf(const QObject *theme, Glaze tone)
{
    if (theme) {
        return {tone, theme->property("textColor").value<QColor>(), theme->property("highlightColor").value<QColor>()};
    }
    return {tone, QGuiApplication::palette()};
}

bool QuickScene::update(const GlazePointer &pointer, qreal ms)
{
    std::vector<Found> found;
    if (pointer.presence > 0 || pointer.pressed) {
        findInWindow(pointer.at, found);
    }

    // only the innermost one is lit, which is the last one
    const Found *top = nullptr;
    for (const auto &one : found) {
        if (one.contains && pointer.inside) {
            top = &one;
        }
    }

    const auto before = std::move(_lit);
    _lit.clear();
    bool fading = false;
    const auto advance = [&](GlazeItem *item, const QPointF &at, qreal distance, Glow::Place place) {
        const Glow old = item->glow;
        fading |= item->glow.advance(pointer, at, distance, place, ms);
        if (!old.pulse.isOver() || item->glow.rim != old.rim || item->glow.fill != old.fill || (item->glow.rim > 0 && item->glow.at != old.at)) {
            item->update();
        }
        if (item->glow.isDark()) {
            delete item;
        } else {
            _lit.emplace_back(item);
        }
    };

    for (const auto &one : found) {
        const auto known = std::find_if(before.begin(), before.end(), [&one](const QPointer<GlazeItem> &item) {
            return item && item->parentItem() == one.control;
        });
        const qreal distance = distanceTo(one.shape.rect, one.at);
        if (known == before.end() && distance >= GlazeNear && &one != top) {
            continue;
        }
        const bool clicked = pointer.pressed && &one == top;
        const auto place = &one == top ? Glow::On : one.contains && pointer.inside ? Glow::OnInner : Glow::Outside;
        GlazeItem *item = nullptr;
        if (known != before.end()) {
            item = known->data();
        } else {
            // an item that is made and gone again would cause another frame each time
            Glow glow(place);
            fading |= glow.advance(pointer, one.at, distance, place, ms);
            if (clicked) {
                glow.pulse.start(one.at, one.shape.rect);
            }
            if (glow.isDark()) {
                continue;
            }
            item = new GlazeItem(one.control);
            item->theme = themeOf(one.control);
            item->glow = glow;
        }
        const bool isMark = one.shape.hit != one.shape.rect;
        // a background is behind the contents, a mark beside them
        item->setZ(isMark ? 0.5 : -0.5);
        item->setShape(one.shape, lookOf(item->theme, one.shape.tone));
        if (known != before.end()) {
            if (clicked) {
                item->glow.pulse.start(one.at, one.shape.rect);
            }
            advance(item, one.at, distance, place);
        } else {
            _lit.emplace_back(item);
        }
    }
    // the pointer is far away from the others by now, or they are not to be lit anymore
    for (const auto &item : before) {
        const bool known = !item || std::any_of(_lit.begin(), _lit.end(), [&item](const QPointer<GlazeItem> &other) {
            return other == item;
        });
        if (!known) {
            advance(item, item->glow.at, GlazeNear, Glow::Outside);
        }
    }
    return fading;
}

//____________________________________________________________________
QuickGlaze::QuickGlaze(GlazeLight *light)
    : QObject(light)
    , _light(light)
    , _isPlasma(QCoreApplication::applicationName() == QLatin1String("plasmashell"))
{
}

void QuickGlaze::setEnabled(bool enabled)
{
    if (!enabled) {
        if (qApp) {
            qApp->removeEventFilter(this);
        }
        for (const auto &scene : std::as_const(_scenes)) {
            delete scene;
        }
        _scenes.clear();
        return;
    }
    // the effects of the compositor are not an application's windows
    if (qApp->inherits("KWin::Application")) {
        return;
    }
    qApp->installEventFilter(this);
    const auto windows = qApp->allWindows();
    for (const auto window : windows) {
        if (const auto quick = qobject_cast<QQuickWindow *>(window); quick && quick->isVisible()) {
            watch(quick);
        }
    }
}

bool QuickGlaze::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() == QEvent::Show) {
        if (object->isWindowType()) {
            if (const auto window = qobject_cast<QQuickWindow *>(object)) {
                watch(window);
            }
        } else if (object->isWidgetType()) {
            // draws from a window of its own that is never shown, but gets the events
            if (const auto widget = qobject_cast<QQuickWidget *>(object)) {
                watch(widget->quickWindow());
            }
        }
    } else if (event->type() == QEvent::MouseButtonPress && object->isWindowType() && _scenes.contains(static_cast<QQuickWindow *>(object))) {
        // while a tooltip or another popup is shown, Qt keeps this from the filters of the window. Where it does
        // not, the same press only begins the same wave again
        _light->eventFilter(object, event);
    }
    return false;
}

void QuickGlaze::watch(QQuickWindow *window)
{
    // Qt's software renderer has no shaders
    if (window->rendererInterface()->graphicsApi() == QSGRendererInterface::Software) {
        return;
    }
    auto &scene = _scenes[window];
    if (scene) {
        return;
    }
    scene = new QuickScene(window, this);
    connect(window, &QObject::destroyed, this, [this, window] {
        _scenes.remove(window);
    });
    _light->watch(window, scene);
    // what is below the pointer can scroll, be disabled or covered without it moving, but not without a frame
    connect(window, &QQuickWindow::afterAnimating, scene, [this, window] {
        if (!isOnlyLight(window)) {
            _light->invalidate(window);
        }
    });
}

void QuickGlaze::painted(QObject *item, const GlazeShape &shape, const QPalette &)
{
    if (!_painted.contains(item)) {
        connect(item, &QObject::destroyed, this, [this](QObject *item) {
            _painted.remove(item);
        });
    }
    _painted.insert(item, shape);
}

QuickGlaze::Kind QuickGlaze::kindOf(const QQuickItem *item)
{
    // types written in QML have a meta object each, some every instance
    const QMetaObject *meta = item->metaObject();
    while (std::strchr(meta->className(), '_')) {
        meta = meta->superClass();
    }
    const auto known = _kinds.constFind(meta);
    if (known != _kinds.cend()) {
        return *known;
    }
    Kind kind = Kind::Other;
    for (auto base = meta; base && kind == Kind::Other; base = base->superClass()) {
        const QByteArrayView name(base->className());
        if (name == "QQuickCheckBox" || name == "QQuickRadioButton" || name == "QQuickSwitch") {
            kind = Kind::Mark;
        } else if (name == "QQuickMenuItem" || name == "QQuickMenuBarItem") {
            kind = Kind::Menu;
        } else if (name == "QQuickTabButton") {
            kind = Kind::Tab;
        } else if (name == "QQuickItemDelegate") {
            kind = Kind::Delegate;
        } else if (name == "QQuickButton") {
            kind = Kind::Button;
        } else if (name == "QQuickComboBox") {
            kind = Kind::Combo;
        } else if (name == "QQuickOverlay") {
            kind = Kind::Overlay;
        } else if (name == "QQuickFlickable") {
            kind = Kind::Flickable;
        } else if (name == "QQuickRectangle" || name == "ShadowedRectangle") {
            kind = Kind::Surface;
        }
    }
    _kinds.insert(meta, kind);
    return kind;
}

bool QuickGlaze::covers(const QQuickItem *item, bool solid)
{
    // one with a handler, be it for the wheel, says that it takes all buttons, and mostly lets them through
    if (knowsQt() && item->isEnabled() && item->acceptedMouseButtons().testFlag(Qt::LeftButton)) {
        const auto &extra = QQuickItemPrivate::get(item)->extra;
        if (!extra.isAllocated() || extra->pointerHandlers.isEmpty()) {
            return true;
        }
    }
    return solid && kindOf(item) == Kind::Surface && item->property("color").value<QColor>().alpha() == 255;
}

//* whether there is anything to see of the background of a control, now or when it is hovered
static bool isDrawn(const QQuickItem *part, int depth = 4)
{
    if (!part->isVisible() || qobject_cast<const GlazeItem *>(part)) {
        return false;
    }
    if (part->flags() & QQuickItem::ItemHasContents) {
        return true;
    }
    const auto children = part->childItems();
    return depth > 0 && std::any_of(children.begin(), children.end(), [depth](const QQuickItem *child) {
        return isDrawn(child, depth - 1);
    });
}

GlazeShape QuickGlaze::shapeOf(QQuickItem *item)
{
    const Kind kind = kindOf(item);
    switch (kind) {
    case Kind::Other:
    case Kind::Overlay:
    case Kind::Flickable:
    case Kind::Surface:
        return {};
    default:
        break;
    }
    const auto is = [item](const char *name) {
        return item->property(name).toBool();
    };

    GlazeShape shape;
    switch (kind) {
    case Kind::Mark:
        shape.tone = is("checked") ? Glaze::White : Glaze::AccentEven;
        break;
    case Kind::Menu:
        shape.tone = Glaze::Ink;
        break;
    case Kind::Tab:
        // the current one is there already
        shape.tone = is("checked") ? Glaze::None : Glaze::Accent;
        break;
    case Kind::Delegate:
        // some are only there to be read. The application launcher's look for the pointer themselves
        shape.tone = !is("hoverEnabled") && !(_isPlasma && item->property("mouseArea").isValid()) ? Glaze::None : is("highlighted") ? Glaze::White : Glaze::Accent;
        break;
    case Kind::Combo:
        shape.tone = is("editable") ? Glaze::None : Glaze::Ink;
        break;
    default:
        shape.tone = is("checkable") ? Glaze::Accent : Glaze::Ink;
        break;
    }
    if (shape.tone == Glaze::None) {
        return {};
    }

    auto part = item->property(kind == Kind::Mark ? "indicator" : "background").value<QQuickItem *>();
    // one without a background has no shape to light, like Plasma's notifications, which are all of their window
    if (!part) {
        return {};
    }

    // Plasma hides the background of what lies on the highlight of a list, and the launcher's rows only have one
    // while they are the current one
    if (!isDrawn(part) && !part->inherits("KSvg::FrameSvgItem") && !(_isPlasma && kind == Kind::Delegate)) {
        return {};
    }

    // what the style has painted knows its shape best. It can be inside of an item that only holds it
    const auto known = [&](QQuickItem *painted) {
        const auto it = _painted.constFind(painted);
        if (it == _painted.cend()) {
            return false;
        }
        shape.rect = it->rect.translated(item->mapFromItem(painted, QPointF()));
        shape.radius = it->radius;
        // it also knows what is filled with a colour
        shape.tone = it->tone == Glaze::None || kind != Kind::Button ? shape.tone : it->tone == Glaze::White ? Glaze::White : shape.tone;
        return true;
    };
    bool found = known(part);
    const auto inner = part->childItems();
    for (auto it = inner.cbegin(); !found && it != inner.cend(); ++it) {
        found = known(*it);
    }
    if (!found) {
        // a rectangle, or an item that holds one
        auto shaped = part;
        QVariant radius = part->property("radius");
        for (auto it = inner.cbegin(); !radius.isValid() && it != inner.cend(); ++it) {
            if ((*it)->isVisible() && !qobject_cast<GlazeItem *>(*it)) {
                radius = (*it)->property("radius");
                if (radius.isValid() || (*it)->inherits("KSvg::FrameSvgItem")) {
                    shaped = *it;
                    break;
                }
            }
        }
        shape.rect = item->mapRectFromItem(shaped, QRectF(0, 0, shaped->width(), shaped->height()));
        shape.radius = radius.canConvert<qreal>() ? radius.toReal() : PlasmaRadius;
        if (radius.isValid()) {
            // Kirigami has them in a group
            const auto group = shaped->property("corners").value<QObject *>();
            const QObject *from = group ? group : shaped;
            constexpr const char *names[] = {"topLeftRadius", "topRightRadius", "bottomRightRadius", "bottomLeftRadius"};
            for (int i = 0; i < 4; ++i) {
                bool ok = false;
                const float corner = from->property(names[i]).toFloat(&ok);
                shape.corners[i] = ok ? corner : -1;
            }
        }
        if (!radius.isValid() && kind == Kind::Tab) {
            // and they lie right beside each other
            shape.rect.adjust(1, PlasmaTabMargin, -1, -PlasmaTabMargin);
            shape.radius = PlasmaTabRadius;
        }
    }
    // the pointer is on the label of a mark too
    shape.hit = kind == Kind::Mark ? QRectF(0, 0, item->width(), item->height()) : shape.rect;
    return shape;
}
}
