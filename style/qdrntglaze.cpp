/*
 * SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>
 *
 * SPDX-License-Identifier: LGPL-3.0-only OR LGPL-2.1-only OR LicenseRef-KDE-Accepted-LGPL
 */

#include "qdrntglaze.h"

#include "config-qdrnt.h"
#include "qdrntglazewidgets.h"
#if QDRNT_HAVE_QTQUICK
#include "qdrntglazequick.h"
#endif

#include <QCoreApplication>
#include <QPalette>
#include <QPointingDevice>
#include <QScreen>
#include <QSinglePointEvent>
#include <QStyleOption>
#include <QVarLengthArray>
#include <QWindow>

#include <algorithm>
#include <cmath>

namespace Qdrnt
{
//* ms. Light comes faster than it goes
static constexpr qreal Comes = 150;
static constexpr qreal Goes = 200;
static constexpr qreal Enters = 160;
//* how much of its light something has when the pointer is next to it
static constexpr qreal NearRim = 0.35;
static constexpr qreal NearFill = 0.09;
//* ms until the wave of a click is gone
static constexpr qreal Pulses = 480;

static QColor faded(QColor color, qreal alpha)
{
    color.setAlphaF(alpha);
    return color;
}

GlazeLook::GlazeLook(Glaze tone, const QColor &text, const QColor &accent)
{
    // the fill is less than Tokamak's: it is on top of what a hovered control is filled with anyway
    switch (tone) {
    case Glaze::None:
        break;
    case Glaze::Ink: {
        const bool dark = text.lightnessF() > 0.5;
        rim = faded(text, dark ? 0.36 : 0.28);
        fill = faded(text, dark ? 0.08 : 0.05);
        rimFar = 0.43;
        fillFar = 0.34;
        pulseRim = faded(text, dark ? 0.9 : 0.55);
        pulseFill = faded(text, dark ? 0.22 : 0.12);
        break;
    }
    case Glaze::Accent:
    case Glaze::AccentEven: {
        const bool even = tone == Glaze::AccentEven;
        const QColor glow = QColor::fromHslF(std::max(accent.hslHueF(), 0.0f), accent.hslSaturationF(), 0.57f);
        rim = faded(glow, 0.56);
        fill = faded(glow, 0.1);
        rimFar = even ? 0.75 : 0.43;
        fillFar = even ? 0.71 : 0.29;
        pulseRim = faded(glow, 0.9);
        pulseFill = faded(glow, 0.34);
        break;
    }
    case Glaze::White:
        rim = faded(Qt::white, 0.42);
        fill = faded(Qt::white, 0.1);
        rimFar = 0.2;
        fillFar = 0.29;
        pulseRim = faded(Qt::white, 0.9);
        pulseFill = faded(Qt::white, 0.34);
        break;
    }
}

GlazeLook::GlazeLook(Glaze tone, const QPalette &palette)
    : GlazeLook(tone, palette.color(QPalette::Active, QPalette::WindowText), palette.color(QPalette::Active, QPalette::Highlight))
{
}

qreal glazeFalloff(qreal distance, qreal reach)
{
    const qreal part = distance / reach;
    return part >= 1 ? 0 : (1 - part * part) * (1 - part * part);
}

//____________________________________________________________________
void GlazePulse::start(const QPointF &from, const QRectF &rect)
{
    // the pointer can be on the label beside it
    at = {std::clamp(from.x(), rect.left(), rect.right()), std::clamp(from.y(), rect.top(), rect.bottom())};
    reach = std::hypot(std::max(at.x() - rect.left(), rect.right() - at.x()), std::max(at.y() - rect.top(), rect.bottom() - at.y()));
    age = 0;
}

qreal GlazePulse::front() const
{
    // all of it passes the corner
    return (reach + band()) * (1 - std::pow(1 - age, 1.7));
}

qreal GlazePulse::band() const
{
    return std::clamp(reach * 0.55, 26.0, 90.0);
}

qreal GlazePulse::soft() const
{
    return std::clamp(reach * 0.2, 10.0, 30.0);
}

qreal GlazePulse::strength() const
{
    return 1 - age * age * age;
}

//____________________________________________________________________
static qreal eased(qreal t)
{
    return t * t * (3 - 2 * t);
}

static bool fade(qreal &value, bool up, qreal ms)
{
    value = up ? std::min(1.0, value + ms / Comes) : std::max(0.0, value - ms / Goes);
    return value != (up ? 1 : 0);
}

bool Glow::advance(const GlazePointer &pointer, const QPointF &at, qreal distance, Place place, qreal ms)
{
    if (pointer.inside) {
        this->at = at;
    }
    bool fading = fade(_hover, place == On && pointer.inside, ms);
    fading |= fade(_share, place != OnInner, ms);

    const qreal near = glazeFalloff(distance, GlazeNear) * eased(pointer.presence);
    rim = std::max(NearRim * near, eased(_hover)) * eased(_share);
    fill = std::max(NearFill * near, eased(_hover)) * eased(_share);

    if (!pulse.isOver()) {
        pulse.age = std::min(1.0, pulse.age + ms / Pulses);
        fading |= !pulse.isOver();
    }
    return fading;
}

QRectF Glow::changed(const Glow &before, const QRectF &rect, const GlazeLook &look) const
{
    if (!pulse.isOver() || !before.pulse.isOver()) {
        return rect;
    }
    // in steps that a screen can show
    const auto steps = [](const QColor &color, qreal much) {
        return qRound(color.alphaF() * much * 255);
    };
    if (steps(look.rim, rim) != steps(look.rim, before.rim) || steps(look.fill, fill) != steps(look.fill, before.fill)) {
        return rect;
    }
    if (at == before.at || steps(look.rim, rim) == 0) {
        return {};
    }
    // the rest of a faint fill looks the same everywhere
    const qreal reach = steps(look.fill, fill) > 3 ? GlazeFill : GlazeRim;
    const auto around = [reach](const QPointF &at) {
        return QRectF(at.x() - reach, at.y() - reach, 2 * reach, 2 * reach);
    };
    return (around(at) | around(before.at)) & rect;
}

//____________________________________________________________________
std::shared_ptr<GlazeLight> GlazeLight::instance()
{
    static std::weak_ptr<GlazeLight> shared;
    auto light = shared.lock();
    if (!light) {
        light.reset(new GlazeLight);
        shared = light;
    }
    return light;
}

GlazeLight::GlazeLight()
    : _widgets(std::make_unique<WidgetGlaze>(this))
{
    _clock.setTimerType(Qt::PreciseTimer);
    connect(&_clock, &QTimer::timeout, this, &GlazeLight::tick);
#if QDRNT_HAVE_QTQUICK
    _quick = new QuickGlaze(this);
#endif
}

GlazeLight::~GlazeLight()
{
    setup(false, 0);
}

void GlazeLight::setup(bool enabled, qreal speed)
{
    _speed = speed;
    if (enabled == _enabled) {
        return;
    }
    _enabled = enabled;
    if (!enabled) {
        clear();
    }
#if QDRNT_HAVE_QTQUICK
    _quick->setEnabled(enabled);
#endif
}

void GlazeLight::clear()
{
    _clock.stop();
    for (const auto &[window, state] : _windows) {
        window->removeEventFilter(this);
        disconnect(window, nullptr, this, nullptr);
    }
    _windows.clear();
    for (const auto child : std::as_const(_children)) {
        child->removeEventFilter(this);
        disconnect(child, nullptr, this, nullptr);
    }
    _children.clear();
    _widgets->clear();
}

void GlazeLight::paint(QPainter *painter, const QStyleOption *option, const QWidget *widget, const GlazeShape &shape)
{
    GlazeShape lit = shape;
    if (!(option->state & QStyle::State_Enabled)) {
        lit.tone = Glaze::None;
    }
#if QDRNT_HAVE_QTQUICK
    // also while it is off: nothing is painted again when it is switched on
    if (!widget && option->styleObject) {
        _quick->painted(option->styleObject, lit, option->palette);
        return;
    }
#endif
    if (_enabled) {
        _widgets->paint(painter, option, lit);
    }
}

void GlazeLight::watch(QWindow *window, GlazeScene *scene)
{
    const auto [it, isNew] = _windows.try_emplace(window);
    it->second.scene = scene;
    if (!isNew) {
        return;
    }
    window->installEventFilter(this);
    connect(window, &QObject::destroyed, this, [this, window] {
        _windows.erase(window);
    });
    if (window->type() == Qt::Popup) {
        leave(nullptr);
    }
}

void GlazeLight::follow(QWindow *child)
{
    if (_children.contains(child)) {
        return;
    }
    _children.insert(child);
    child->installEventFilter(this);
    connect(child, &QObject::destroyed, this, [this, child] {
        _children.remove(child);
    });
}

void GlazeLight::invalidate(QWindow *window)
{
    const auto it = _windows.find(window);
    if (it != _windows.end() && it->second.pointer.presence > 0) {
        it->second.moved = true;
        wake();
    }
}

const GlazePointer *GlazeLight::pointer(QWindow *window) const
{
    const auto it = _windows.find(window);
    return it == _windows.end() ? nullptr : &it->second.pointer;
}

static bool isTouch(const QEvent *event)
{
    const auto device = static_cast<const QPointerEvent *>(event)->pointingDevice();
    return device && device->type() == QInputDevice::DeviceType::TouchScreen;
}

bool GlazeLight::eventFilter(QObject *object, QEvent *event)
{
    const auto source = static_cast<QWindow *>(object);
    auto window = source;
    QPointF origin;
    while (window->parent() && !_windows.contains(window)) {
        origin += window->position();
        window = window->parent();
    }
    switch (event->type()) {
    case QEvent::TouchBegin:
        if (isTouch(event)) {
            _touch = true;
            leave(nullptr);
        }
        break;
    case QEvent::MouseMove:
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
        // also what Qt makes of touches
        if (isTouch(event) || static_cast<QMouseEvent *>(event)->source() != Qt::MouseEventNotSynthesized) {
            _touch = true;
            leave(nullptr);
            break;
        }
        _touch = false;
        [[fallthrough]];
    case QEvent::Enter:
        // a window can come up below a finger
        if (!_touch) {
            const auto pointer = static_cast<QSinglePointEvent *>(event);
            move(window, origin + pointer->position(), source);
            if (event->type() == QEvent::MouseButtonPress && pointer->button() == Qt::LeftButton) {
                press(window);
            }
        }
        break;
    case QEvent::Leave:
    case QEvent::Hide:
        leave(window, source);
        break;
    case QEvent::Show:
        // the others get no events while a popup is open, not even that the pointer has left
        if (window->type() == Qt::Popup) {
            leave(nullptr);
        }
        break;
    default:
        break;
    }
    return false;
}

void GlazeLight::move(QWindow *window, const QPointF &at, QWindow *source)
{
    // popups, and windows with a pressed button, also get what happens outside of them
    if (!QRectF(QPointF(), window->size()).contains(at)) {
        leave(window);
        return;
    }
    const auto it = _windows.find(window);
    if (it == _windows.end()) {
        return;
    }
    it->second.source = source;
    if (it->second.pointer.inside && it->second.pointer.at == at) {
        return;
    }
    it->second.pointer.at = at;
    it->second.pointer.inside = true;
    it->second.moved = true;
    wake();
}

void GlazeLight::leave(QWindow *window, QWindow *source)
{
    for (auto &[other, state] : _windows) {
        // the pointer can already be in another part of the same window
        if ((!window || other == window) && (!source || source == state.source) && state.pointer.inside) {
            state.pointer.inside = false;
            state.moved = true;
            wake();
        }
    }
}

void GlazeLight::press(QWindow *window)
{
    const auto it = _windows.find(window);
    if (it == _windows.end() || !it->second.scene || !it->second.pointer.inside || _speed <= 0) {
        return;
    }
    // at once: what is clicked can be selected, disabled or covered by the next frame, and keeps its wave
    Window &state = it->second;
    state.pointer.pressed = true;
    state.scene->update(state.pointer, 0);
    state.pointer.pressed = false;
    state.moved = true;
    wake();
}

void GlazeLight::wake()
{
    if (_clock.isActive()) {
        return;
    }
    qreal rate = 60;
    for (const auto &[window, state] : _windows) {
        if (state.moved && window->screen()) {
            rate = std::max(rate, window->screen()->refreshRate());
        }
    }
    _elapsed.start();
    _clock.start(std::clamp(int(1000 / rate), 4, 16));
    QMetaObject::invokeMethod(this, &GlazeLight::tick, Qt::QueuedConnection);
}

void GlazeLight::tick()
{
    // after a stall, go on from where it was instead of skipping ahead
    const qreal passed = std::min<qreal>(_elapsed.nsecsElapsed() / 1e6, 32);
    _elapsed.start();
    const qreal ms = _speed > 0 ? passed / _speed : 1e6;

    QVarLengthArray<QWindow *, 4> due;
    for (const auto &[window, state] : _windows) {
        if (state.moved || state.fading) {
            due.append(window);
        }
    }
    // one frame after the last one, so that there are never two in the same
    if (due.isEmpty()) {
        _clock.stop();
        return;
    }
    for (const auto window : due) {
        const auto it = _windows.find(window);
        if (it == _windows.end()) {
            continue;
        }
        Window &state = it->second;
        state.moved = false;
        GlazePointer &pointer = state.pointer;
        const qreal target = pointer.inside ? 1 : 0;
        const qreal step = ms / Enters;
        pointer.presence = target > pointer.presence ? std::min(target, pointer.presence + step) : std::max(target, pointer.presence - step);
        state.fading = pointer.presence != target;
        if (state.scene) {
            state.fading |= state.scene->update(pointer, ms);
        }
    }
}
}
