/*
 * SPDX-FileCopyrightText: 2014 Hugo Pereira Da Costa <hugo.pereira@free.fr>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#pragma once

#include "qdrntgenericdata.h"

namespace Qdrnt
{
//* handle widget state (hover/focus/enable) changes
class WidgetStateData : public GenericData
{
    Q_OBJECT

public:
    //* constructor
    WidgetStateData(QObject *parent, QObject *target, int duration, bool state = false)
        : GenericData(parent, target, duration)
        , _initialized(false)
        , _state(state)
    {
    }

    //* qdrnt: with an animation of its own
    WidgetStateData(QObject *parent, QObject *target, Animation *animation)
        : GenericData(parent, target, animation)
        , _initialized(false)
        , _state(false)
    {
    }

    //* destructor
    virtual ~WidgetStateData()
    {
    }

    /**
    returns true if hover has Changed
    and starts timer accordingly
    */
    virtual bool updateState(bool value);

private:
    bool _initialized;
    bool _state;
};

//* qdrnt: a press shows at once, and goes like any other fade
class PressData : public WidgetStateData
{
    Q_OBJECT

public:
    using WidgetStateData::WidgetStateData;

    void setDuration(int duration) override
    {
        _duration = duration;
    }

    bool updateState(bool value) override;

private:
    int _duration = 0;
};

}
