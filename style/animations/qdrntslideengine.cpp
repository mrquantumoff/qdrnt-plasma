/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrntslideengine.h"

#include <QEvent>

#include <algorithm>

namespace Qdrnt
{
SlideData::SlideData(QObject *parent, QObject *target, int duration)
    : AnimationData(parent, target)
    , _clock(nullptr, [this](qreal ms) {
        advance(ms);
        setDirty();
    })
    , _duration(duration)
{
    target->installEventFilter(this);
}

bool SlideData::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() == QEvent::Hide) {
        reset();
    }
    return AnimationData::eventFilter(object, event);
}

void SlideData::advance(qreal ms)
{
    for (size_t i = 0; i < _edges.size(); ++i) {
        const bool vertical = i % 2;
        _edges[i].advance(ms, _arc && vertical ? Spring::Move * Spring::Lead : Spring::Move);
    }
    if (std::ranges::all_of(_edges, [](const Spring::Motion &edge) {
            return edge.resting(0.1);
        })) {
        _edges = {};
        _clock.stop();
    }
}

QRectF SlideData::current() const
{
    return _to.adjusted(_edges[0].offset, _edges[1].offset, _edges[2].offset, _edges[3].offset);
}

QRectF SlideData::moveTo(const QVariant &stop, const QRectF &rect)
{
    if (!_stop.isValid() || !enabled() || _duration <= 0) {
        reset();
    } else if (stop != _stop) {
        const Edges from = edges(current());
        const Edges to = edges(rect);
        for (size_t i = 0; i < _edges.size(); ++i) {
            _edges[i].offset = from[i] - to[i];
        }
        const auto moves = [this](size_t i) {
            return std::abs(_edges[i].offset) > 0.5;
        };
        _arc = (moves(0) || moves(2)) && (moves(1) || moves(3));
        _clock.start(target().data(), _duration / Spring::Move);
    }
    _stop = stop;
    _to = rect;
    return current();
}

void SlideData::reset()
{
    if (_clock.isActive()) {
        _clock.stop();
        // the paint this may be called from can be limited to a part of the widget
        setDirty();
    }
    _edges = {};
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

QRectF SlideEngine::leaving(const QObject *target, const QVariant &stop)
{
    const auto data = _data.find(target);
    return data ? data.data()->leaving(stop) : QRectF();
}

void SlideEngine::reset(const QObject *target)
{
    if (auto data = _data.find(target)) {
        data.data()->reset();
    }
}
}
