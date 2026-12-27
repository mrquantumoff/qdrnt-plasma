/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "qdrnt.h"
#include "qdrntspring.h"

#include <QPropertyAnimation>
#include <QVariant>

namespace Qdrnt
{
class Animation : public QPropertyAnimation
{
    Q_OBJECT

public:
    //* convenience
    using Pointer = WeakPointer<Animation>;

    //* constructor
    Animation(int duration, QObject *parent)
        : QPropertyAnimation(parent)
    {
        setDuration(duration);
    }

    //* true if running
    [[nodiscard]] bool isRunning() const
    {
        return state() == Animation::Running;
    }

    //* qdrnt: run from wherever the value is now, so an interrupted fade turns around without a jump
    virtual void runTo(qreal from, qreal to)
    {
        stop();
        setStartValue(from);
        setEndValue(to);
        start();
    }

    //* restart
    void restart()
    {
        if (isRunning()) {
            stop();
        }
        start();
    }
};

//* qdrnt: for a value that is a size: a critically damped spring, which keeps its speed when it is sent elsewhere
class SpringAnimation : public Animation
{
    Q_OBJECT

public:
    using Animation::Animation;

    void runTo(qreal from, qreal to) override
    {
        _speed = isRunning() ? at(startValue().toReal() - endValue().toReal(), currentTime()).speed : 0;
        Animation::runTo(from, to);
    }

protected:
    QVariant interpolated(const QVariant &from, const QVariant &to, qreal progress) const override
    {
        return to.toReal() + at(from.toReal() - to.toReal(), progress * duration()).offset;
    }

private:
    Spring::Motion at(qreal offset, qreal ms) const
    {
        Spring::Motion motion{offset, _speed};
        motion.advance(ms, duration() / Spring::Span);
        return motion;
    }

    qreal _speed = 0;
};

}
