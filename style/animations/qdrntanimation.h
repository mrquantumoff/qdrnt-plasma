/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "qdrnt.h"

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

    //* qdrnt: run from wherever the value is now, so an interrupted spring turns around without a jump
    void runTo(qreal from, qreal to)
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

}
