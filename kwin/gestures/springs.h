/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "qdrntmotion.h"

#include <algorithm>
#include <chrono>
#include <optional>

namespace Qdrnt
{
//* sends the spring to a new target at its speed, without ever passing it
inline void springTo(Motion::Spring &spring, double target, double time)
{
    spring.target = target;
    spring.setTime(time);
    const double way = target - spring.position;
    if (way == 0) {
        spring.velocity = 0;
    } else if (spring.velocity / way > spring.omega) {
        // faster than the spring: a stiffer one keeps the speed of the flick, up to a point
        spring.omega = std::min(spring.velocity / way, 4 * spring.omega);
        spring.velocity = spring.omega * way;
    }
}

//* the time between two frames
class FrameClock
{
public:
    //* ms since the last frame; one that came late does not make things jump
    double tick(std::chrono::nanoseconds now)
    {
        const auto elapsed = m_last ? now - *m_last : std::chrono::nanoseconds::zero();
        if (elapsed < std::chrono::nanoseconds::zero()) {
            return 0; // another screen is ahead
        }
        m_last = now;
        return std::min(elapsed.count() / 1e6, 34.0);
    }
    void reset()
    {
        m_last.reset();
    }

private:
    std::optional<std::chrono::nanoseconds> m_last;
};
}
