/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrntslideengine.h"

#include <QEvent>
#include <QMenu>
#include <QMenuBar>
#include <QScreen>

#include <algorithm>
#include <cmath>

namespace Qdrnt
{
SlideData::SlideData(QObject *parent, QObject *target, int duration)
    : AnimationData(parent, target)
    , _duration(duration)
{
    _timer.setTimerType(Qt::PreciseTimer);
    connect(&_timer, &QTimer::timeout, this, &SlideData::tick);
    target->installEventFilter(this);
}

bool SlideData::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() == QEvent::Hide) {
        reset();
    }
    return AnimationData::eventFilter(object, event);
}

int SlideData::frameInterval() const
{
    const auto widget = qobject_cast<const QWidget *>(target().data());
    const qreal rate = widget && widget->screen() ? widget->screen()->refreshRate() : 60;
    return std::clamp(int(1000 / std::max(rate, 1.0)), 4, 16);
}

void SlideData::advance(qreal seconds)
{
    // a highlight that follows the pointer has to keep up with it
    const bool chases = qobject_cast<const QMenu *>(target().data()) || qobject_cast<const QMenuBar *>(target().data());
    const qreal settle = std::max(_duration, 1) / 1000.0 * (chases ? 0.6 : 1.0);

    // damped spring, solved exactly; same damping as Spring::glide()
    constexpr qreal zeta = 0.82;
    const qreal decay = 6.9 / settle;
    const qreal damped = decay / zeta * std::sqrt(1 - zeta * zeta);
    const qreal fade = std::exp(-decay * seconds);
    const qreal c = std::cos(damped * seconds);
    const qreal s = std::sin(damped * seconds);

    bool resting = true;
    for (size_t i = 0; i < _offset.size(); ++i) {
        const qreal a = _offset[i];
        const qreal b = (_speed[i] + decay * a) / damped;
        _offset[i] = fade * (a * c + b * s);
        _speed[i] = fade * ((b * damped - decay * a) * c - (a * damped + decay * b) * s);
        resting = resting && std::abs(_offset[i]) < 0.1 && std::abs(_speed[i]) < 10;
    }
    if (resting) {
        _offset = {};
        _speed = {};
        _timer.stop();
    }
}

void SlideData::tick()
{
    // after a stall, go on from where it was instead of skipping ahead
    advance(std::min<qreal>(_clock.nsecsElapsed() / 1e9, 0.032));
    _clock.start();
    setDirty();
}

QRectF SlideData::current() const
{
    return _to.adjusted(_offset[0], _offset[1], _offset[2], _offset[3]);
}

QRectF SlideData::moveTo(const QVariant &stop, const QRectF &rect)
{
    if (!_stop.isValid() || !enabled() || _duration <= 0) {
        reset();
    } else if (stop != _stop) {
        const Edges from = edges(current());
        const Edges to = edges(rect);
        for (size_t i = 0; i < _offset.size(); ++i) {
            _offset[i] = from[i] - to[i];
        }
        if (!_timer.isActive()) {
            _clock.start();
            _timer.start(frameInterval());
        }
    }
    _stop = stop;
    _to = rect;
    return current();
}

void SlideData::reset()
{
    if (_timer.isActive()) {
        _timer.stop();
        // the paint this may be called from can be limited to a part of the widget
        setDirty();
    }
    _offset = {};
    _speed = {};
    _stop = QVariant();
}

QRectF SlideEngine::moveTo(const QObject *target, const QVariant &stop, const QRectF &rect)
{
    if (!target || !enabled()) {
        return rect;
    }
    auto data = _data.find(target);
    if (!data) {
        auto object = const_cast<QObject *>(target);
        _data.insert(target, new SlideData(this, object, duration()), enabled());
        connect(object, &QObject::destroyed, this, &SlideEngine::unregisterWidget, Qt::UniqueConnection);
        data = _data.find(target);
    }
    return data.data()->moveTo(stop, rect);
}

QRectF SlideEngine::position(const QObject *target)
{
    const auto data = _data.find(target);
    return data ? data.data()->position() : QRectF();
}

void SlideEngine::reset(const QObject *target)
{
    if (auto data = _data.find(target)) {
        data.data()->reset();
    }
}
}
