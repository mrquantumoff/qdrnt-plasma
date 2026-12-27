/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrntframeclock.h"

#include <QScreen>
#include <QWidget>

#include <algorithm>

namespace Qdrnt
{
FrameClock::FrameClock(QObject *parent, std::function<void(qreal)> tick)
    : QObject(parent)
{
    _timer.setTimerType(Qt::PreciseTimer);
    connect(&_timer, &QTimer::timeout, this, [this, tick = std::move(tick)] {
        // after a stall, go on from where it was instead of skipping ahead
        const qreal ms = std::min<qreal>(_elapsed.nsecsElapsed() / 1e6, 32);
        _elapsed.start();
        tick(ms / _factor);
    });
}

void FrameClock::start(const QObject *target, qreal factor)
{
    _factor = factor;
    if (_timer.isActive()) {
        return;
    }
    const auto widget = qobject_cast<const QWidget *>(target);
    const qreal rate = widget && widget->screen() ? widget->screen()->refreshRate() : 60;
    _elapsed.start();
    _timer.start(std::clamp(int(1000 / std::max(rate, 1.0)), 4, 16));
}
}
