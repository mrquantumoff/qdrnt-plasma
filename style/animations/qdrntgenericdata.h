/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "qdrntanimation.h"
#include "qdrntanimationdata.h"

#include <QObject>
#include <QTextStream>

namespace Qdrnt
{
//* generic data
class GenericData : public AnimationData
{
    Q_OBJECT

    //* declare opacity property
    Q_PROPERTY(qreal opacity READ opacity WRITE setOpacity)

public:
    //* constructor
    GenericData(QObject *parent, QObject *target, int duration);

    //* qdrnt: with an animation of its own
    GenericData(QObject *parent, QObject *target, Animation *animation);

    //* return animation object
    const Animation::Pointer &animation() const
    {
        return _animation;
    }

    //* duration
    void setDuration(int duration) override
    {
        _animation.data()->setDuration(duration);
    }

    //* opacity
    qreal opacity() const
    {
        return _opacity;
    }

    //* opacity
    void setOpacity(qreal value)
    {
        value = digitize(value);
        if (_opacity == value) {
            return;
        }

        _opacity = value;
        setDirty();
    }

protected:
    //* qdrnt: set the resting value without asking for a repaint
    void initializeOpacity(qreal value)
    {
        _opacity = value;
    }

private:
    //* animation handling
    Animation::Pointer _animation;

    //* opacity variable
    qreal _opacity = 0;
};

}
