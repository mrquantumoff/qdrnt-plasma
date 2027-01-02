/*
 * SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>
 *
 * SPDX-License-Identifier: LGPL-3.0-only OR LGPL-2.1-only OR LicenseRef-KDE-Accepted-LGPL
 */

#include "qdrntglazewidgets.h"

#include <QAbstractItemView>
#include <QAbstractScrollArea>
#include <QPaintEvent>
#include <QPainter>
#include <QRadialGradient>
#include <QScrollBar>
#include <QStyleOption>
#include <QWidget>
#include <QWindow>

#include <algorithm>
#include <cmath>

namespace Qdrnt
{
static qreal distanceTo(const QRectF &rect, const QPointF &at)
{
    const qreal x = std::max({rect.left() - at.x(), at.x() - rect.right(), 0.0});
    const qreal y = std::max({rect.top() - at.y(), at.y() - rect.bottom(), 0.0});
    return std::hypot(x, y);
}

static QBrush lightAt(const QPointF &at, qreal reach, QColor color, qreal far)
{
    QRadialGradient gradient(at, reach);
    const qreal peak = color.alphaF();
    constexpr int Stops = 8;
    for (int i = 0; i <= Stops; ++i) {
        color.setAlphaF(peak * (far + (1 - far) * glazeFalloff(i, Stops)));
        gradient.setColorAt(qreal(i) / Stops, color);
    }
    return gradient;
}

static QBrush waveOf(const GlazePulse &pulse, const QPointF &at, QColor color)
{
    const qreal front = pulse.front();
    const qreal end = front + pulse.soft();
    QRadialGradient gradient(at, end);
    const qreal peak = color.alphaF() * pulse.strength();
    const auto stop = [&](qreal distance, qreal light) {
        color.setAlphaF(peak * light);
        gradient.setColorAt(std::clamp(distance / end, 0.0, 1.0), color);
    };
    constexpr int Stops = 8;
    for (int i = Stops; i >= 0; --i) {
        const qreal behind = pulse.band() * i / Stops;
        if (behind <= front) {
            stop(front - behind, glazeFalloff(i, Stops));
        }
    }
    if (front < pulse.band()) {
        stop(0, glazeFalloff(front, pulse.band()));
    }
    for (int i = 1; i <= Stops; ++i) {
        stop(front + pulse.soft() * i / Stops, glazeFalloff(i, Stops));
    }
    return gradient;
}

WidgetScene::WidgetScene(QWidget *window, GlazeLight *light)
    : GlazeScene(window)
    , _window(window)
    , _light(light)
{
}

WidgetScene::Widget &WidgetScene::known(QWidget *widget)
{
    const auto [it, isNew] = _widgets.try_emplace(widget);
    if (isNew) {
        widget->installEventFilter(this);
        connect(widget, &QObject::destroyed, this, &WidgetScene::forget);
        // what scrolls takes its light along, but the pointer stays where it is
        for (auto parent = widget; parent && !parent->isWindow(); parent = parent->parentWidget()) {
            const auto area = qobject_cast<QAbstractScrollArea *>(parent->parentWidget());
            if (area && area->viewport() == parent) {
                connect(area->verticalScrollBar(), &QScrollBar::valueChanged, this, &WidgetScene::scrolled, Qt::UniqueConnection);
                connect(area->horizontalScrollBar(), &QScrollBar::valueChanged, this, &WidgetScene::scrolled, Qt::UniqueConnection);
            }
        }
    }
    return it->second;
}

void WidgetScene::forget(QObject *widget)
{
    _widgets.erase(widget);
}

void WidgetScene::paint(QPainter *painter, QWidget *widget, const QStyleOption *option, const GlazeShape &shape)
{
    if (const auto window = _window->windowHandle(); window && window != _watched) {
        _watched = window;
        _light->watch(window, this);
    }
    // a native widget gets the pointer in a window of its own
    for (auto native = widget; native && native != _window; native = native->parentWidget()) {
        if (native->internalWinId() && native->windowHandle()) {
            _light->follow(native->windowHandle());
        }
    }

    const QTransform transform = painter->worldTransform();
    const QRectF rect = transform.mapRect(shape.rect);
    const bool dark = shape.tone == Glaze::None;
    if (dark && !_widgets.contains(widget)) {
        return;
    }
    Widget &known = this->known(widget);
    auto &boxes = known.boxes;
    if (const auto item = qstyleoption_cast<const QStyleOptionViewItem *>(option); item && !known.item.isValid() && item->index.isValid()) {
        if (const auto view = qobject_cast<const QAbstractItemView *>(widget->parentWidget())) {
            known.item = item->index;
            known.itemAt = view->visualRect(item->index).topLeft();
        }
    }
    // a pressed button is a bit smaller, but still the same one
    auto box = std::find_if(boxes.begin(), boxes.end(), [&rect](const Box &box) {
        const QPointF moved = box.rect.center() - rect.center();
        return std::abs(moved.x()) + std::abs(moved.y()) < 3 && std::abs(box.rect.width() - rect.width()) + std::abs(box.rect.height() - rect.height()) < 12;
    });
    // what was clicked and is the current one since then still has its wave
    if (dark && (box == boxes.end() || box->glow.pulse.isOver())) {
        return;
    }
    const auto pointer = _light->pointer(_watched);
    if (box == boxes.end()) {
        boxes.emplace_back();
        box = boxes.end() - 1;
        if (pointer && pointer->presence > 0) {
            // it can be right where the pointer is, which may not move again
            const QPointF at = widget->mapFrom(_window, pointer->at);
            box->glow.at = at;
            box->glow.advance(*pointer, at, distanceTo(rect, at), Glow::Outside, 0);
            invalidate();
        }
    }
    box->rect = rect;
    box->hit = dark ? QRectF() : shape.hit.isNull() ? rect : transform.mapRect(shape.hit);
    if (!dark && (box->tone != shape.tone || box->stale)) {
        box->look = GlazeLook(shape.tone, option->palette);
    }
    box->tone = shape.tone;
    box->stale = false;

    const Glow &glow = box->glow;
    const bool isLit = glow.rim > 0 && !dark;
    if (!isLit && glow.pulse.isOver()) {
        return;
    }
    const QPointF at = transform.inverted().map(glow.at);
    const QRectF line = shape.rect.adjusted(0.5, 0.5, -0.5, -0.5);
    const auto rounded = [&](const QRectF &rect) {
        const qreal radius = std::min({shape.radius < 0 ? rect.height() : shape.radius, rect.width() / 2, rect.height() / 2});
        painter->drawRoundedRect(rect, radius, radius);
    };
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    const qreal opacity = painter->opacity();
    if (isLit) {
        painter->setPen(Qt::NoPen);
        painter->setOpacity(opacity * glow.fill);
        painter->setBrush(lightAt(at, GlazeFill, box->look.fill, box->look.fillFar));
        rounded(shape.rect);
        painter->setOpacity(opacity * glow.rim);
        painter->setPen(QPen(lightAt(at, GlazeRim, box->look.rim, box->look.rimFar), 1));
        painter->setBrush(Qt::NoBrush);
        rounded(line);
    }
    if (!glow.pulse.isOver()) {
        const QPointF from = transform.inverted().map(glow.pulse.at);
        painter->setOpacity(opacity);
        painter->setPen(Qt::NoPen);
        painter->setBrush(waveOf(glow.pulse, from, box->look.pulseFill));
        rounded(shape.rect);
        painter->setPen(QPen(waveOf(glow.pulse, from, box->look.pulseRim), 1));
        painter->setBrush(Qt::NoBrush);
        rounded(line);
    }
    painter->restore();
}

void WidgetScene::paintStarted(QWidget *widget, const QPaintEvent *event)
{
    const auto it = _widgets.find(widget);
    if (it == _widgets.end()) {
        return;
    }
    // what was not painted the last time is gone
    std::erase_if(it->second.boxes, [](const Box &box) {
        return box.stale;
    });
    it->second.item = QPersistentModelIndex();
    for (Box &box : it->second.boxes) {
        box.stale = event->region().intersects(box.rect.toAlignedRect());
    }
}

bool WidgetScene::eventFilter(QObject *object, QEvent *event)
{
    switch (event->type()) {
    case QEvent::Paint:
        paintStarted(static_cast<QWidget *>(object), static_cast<QPaintEvent *>(event));
        break;
    case QEvent::Move:
    case QEvent::Resize:
    case QEvent::Show:
    case QEvent::Hide:
        invalidate();
        break;
    default:
        break;
    }
    return false;
}

void WidgetScene::invalidate()
{
    _light->invalidate(_watched);
}

void WidgetScene::scrolled()
{
    // a view that fills its background moves its pixels instead of painting them again, the lit ones too
    const auto area = qobject_cast<QAbstractScrollArea *>(sender()->parent()->parent());
    const auto view = qobject_cast<QAbstractItemView *>(area);
    const auto it = view ? _widgets.find(view->viewport()) : _widgets.end();
    if (it != _widgets.end() && it->second.item.isValid()) {
        const QPoint now = view->visualRect(it->second.item).topLeft();
        const QPoint by = now - it->second.itemAt;
        it->second.itemAt = now;
        for (Box &box : it->second.boxes) {
            box.rect.translate(by);
            box.hit.translate(by);
            box.glow.at += by;
            box.glow.pulse.at += by;
        }
    }
    invalidate();
}

void WidgetScene::find(QWidget *widget, const QPointF &at, std::vector<Near> &near) const
{
    if (_widgets.contains(widget)) {
        near.push_back({widget, at});
    }
    for (const auto object : widget->children()) {
        if (!object->isWidgetType()) {
            continue;
        }
        const auto child = static_cast<QWidget *>(object);
        if (distanceTo(QRectF(child->geometry()), at) >= GlazeNear || !child->isVisible() || child->isWindow()) {
            continue;
        }
        find(child, at - child->pos(), near);
    }
}

bool WidgetScene::update(const GlazePointer &pointer, qreal ms)
{
    std::vector<Near> near;
    if (pointer.presence > 0 || pointer.pressed) {
        find(_window, pointer.at, near);
    }
    for (const auto &widget : std::as_const(_lit)) {
        const bool known = !widget || std::any_of(near.begin(), near.end(), [&widget](const Near &other) {
            return other.widget == widget;
        });
        if (!known && widget->window() == _window) {
            near.push_back({widget, widget->mapFrom(_window, pointer.at)});
        }
    }
    _lit.clear();
    if (near.empty()) {
        return false;
    }

    bool isOnAny = false;
    for (const auto &[widget, at] : near) {
        const auto it = _widgets.find(widget);
        if (it == _widgets.end()) {
            continue;
        }
        std::erase_if(it->second.boxes, [](const Box &box) {
            return box.stale;
        });
        isOnAny |= std::any_of(it->second.boxes.begin(), it->second.boxes.end(), [&at](const Box &box) {
            return box.hit.contains(at);
        });
    }
    // only the innermost thing is lit, which is not below another widget
    const auto child = pointer.inside && isOnAny ? _window->childAt(pointer.at.toPoint()) : nullptr;
    const auto isBelow = [&](const QWidget *widget) {
        return pointer.inside && (child ? widget == child || widget->isAncestorOf(child) : widget == _window);
    };
    const Box *top = nullptr;
    const QWidget *topWidget = nullptr;
    for (const auto &[widget, at] : near) {
        const auto it = _widgets.find(widget);
        if (!isOnAny || it == _widgets.end() || !isBelow(widget) || (topWidget && !topWidget->isAncestorOf(widget))) {
            continue;
        }
        for (const Box &box : it->second.boxes) {
            if (box.hit.contains(at)) {
                top = &box;
                topWidget = widget;
            }
        }
    }

    bool fading = false;
    for (const auto &[widget, at] : near) {
        const auto it = _widgets.find(widget);
        if (it == _widgets.end()) {
            continue;
        }
        const bool below = isBelow(widget);
        QRectF changed;
        bool lit = false;
        for (Box &box : it->second.boxes) {
            const qreal distance = distanceTo(box.rect, at);
            if (distance >= GlazeNear && box.glow.isDark() && &box != top) {
                continue;
            }
            const Glow before = box.glow;
            const auto place = &box == top ? Glow::On : below && box.hit.contains(at) ? Glow::OnInner : Glow::Outside;
            fading |= box.glow.advance(pointer, at, distance, place, ms);
            if (pointer.pressed && &box == top) {
                box.glow.pulse.start(at, box.rect);
            }
            lit |= !box.glow.isDark();
            changed |= box.glow.changed(before, box.rect, box.look);
        }
        if (lit) {
            _lit.emplace_back(widget);
        }
        if (!changed.isEmpty()) {
            widget->update(changed.toAlignedRect().adjusted(-1, -1, 1, 1));
        }
    }
    return fading;
}

//____________________________________________________________________
void WidgetGlaze::paint(QPainter *painter, const QStyleOption *option, const GlazeShape &shape)
{
    // not pictures of widgets, which others keep
    const auto device = painter->device();
    if (!device || device->devType() != QInternal::Widget) {
        return;
    }
    const auto widget = static_cast<QWidget *>(device);
    const auto window = widget->window();
    if (shape.tone == Glaze::None && !_scenes.contains(window)) {
        return;
    }
    auto &scene = _scenes[window];
    if (!scene) {
        scene = new WidgetScene(window, _light);
        QObject::connect(window, &QObject::destroyed, _light, [this, window] {
            _scenes.remove(window);
        });
    }
    scene->paint(painter, widget, option, shape);
}

void WidgetGlaze::clear()
{
    for (const auto &scene : std::as_const(_scenes)) {
        if (scene) {
            const auto window = static_cast<QWidget *>(scene->parent());
            delete scene;
            window->update();
        }
    }
    _scenes.clear();
}
}
