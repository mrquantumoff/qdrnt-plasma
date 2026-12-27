/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "qdrntgenericdata.h"

namespace Qdrnt
{
//______________________________________________
GenericData::GenericData(QObject *parent, QObject *target, int duration)
    : GenericData(parent, target, new Animation(duration, nullptr))
{
}

//______________________________________________
GenericData::GenericData(QObject *parent, QObject *target, Animation *animation)
    : AnimationData(parent, target)
    , _animation(animation)
    , _opacity(0)
{
    animation->setParent(this);
    setupAnimation(_animation, "opacity");
}

}
