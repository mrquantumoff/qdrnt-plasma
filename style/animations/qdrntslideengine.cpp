/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrntslideengine.h"

#include "qdrntspring.h"

#include <QEvent>

namespace Qdrnt
{
SlideData::SlideData(QObject *parent, QObject *target, int duration)
    : AnimationData(parent, target)
    , _animation(new Animation(duration, this))
{
    setupAnimation(_animation, "progress");
    _animation.data()->setEasingCurve(Spring::glide());
    target->installEventFilter(this);
}

bool SlideData::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() == QEvent::Hide) {
        reset();
    }
    return AnimationData::eventFilter(object, event);
}

QRectF SlideData::current() const
{
    const auto mix = [this](qreal from, qreal to) {
        return from + (to - from) * _progress;
    };
    return QRectF(QPointF(mix(_from.left(), _to.left()), mix(_from.top(), _to.top())),
                  QPointF(mix(_from.right(), _to.right()), mix(_from.bottom(), _to.bottom())));
}

QRectF SlideData::moveTo(const QVariant &stop, const QRectF &rect)
{
    if (!_stop.isValid() || !enabled()) {
        _animation.data()->stop();
        _progress = 1;
        _from = rect;
    } else if (stop != _stop) {
        _from = current();
        _progress = 0;
        _animation.data()->restart();
    }
    _stop = stop;
    _to = rect;
    return current();
}

void SlideData::reset()
{
    _animation.data()->stop();
    _progress = 1;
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
