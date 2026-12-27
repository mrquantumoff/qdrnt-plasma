/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "qdrntspring.h"

#include <QtGlobal>

#include <algorithm>

namespace Qdrnt
{
//* one view gives way to another: both move 72 px on one spring, and fade on its progress
class ViewChange
{
public:
    //* `direction` is 1 for a new view from the right, -1 for one from the left. What was on its way goes on as the old view
    void begin(int direction)
    {
        _left.offset = 1;
        _left.speed *= direction * _direction;
        _direction = direction;
    }

    //* the view that was leaving comes back from where it is
    void turnBack()
    {
        _left.offset = 1 - _left.offset;
        _left.speed = -_left.speed;
        _direction = -_direction;
    }

    void advance(qreal ms)
    {
        _left.advance(ms, Spring::Move);
    }

    void end()
    {
        _left = {};
    }

    bool isDone() const
    {
        return _left.resting(0.001);
    }

    qreal oldPosition() const
    {
        return -_direction * Distance * (1 - _left.offset);
    }

    qreal oldOpacity() const
    {
        return std::clamp(1 - 1.5 * (1 - _left.offset), 0.0, 1.0);
    }

    qreal newPosition() const
    {
        return _direction * Distance * _left.offset;
    }

    qreal newOpacity() const
    {
        return std::clamp(1.5 * (1 - _left.offset) - 0.5, 0.0, 1.0);
    }

private:
    static constexpr qreal Distance = 72;

    //* from 1 to 0
    Spring::Motion _left;
    int _direction = 1;
};
}
