/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cmath>

//* the motion of everything inside a window; docs/motion.md explains the numbers
namespace Qdrnt::Spring
{
//* times in ms, at an animation speed factor of 1. A spring's is the time to 99 % of the way
inline constexpr double Move = 240;
inline constexpr double Leave = 160;
//* linear fades of colour and opacity
inline constexpr double Fade = 120;
inline constexpr double Press = 50;

//* where both axes change, the vertical one leads and takes this share of the time
inline constexpr double Lead = 0.6;

//* what is around an item that leaves waits this long, in ms, before it closes the gap
inline constexpr double GapDelay = 90;
inline constexpr double LeaveScale = 0.94;

//* s(t) = 1 - (1 + x)·e^-x is 0.99 at this x
inline constexpr double Settled = 6.638;
//* an animation with an end runs this many times longer, to 99.9 %
inline constexpr double Span = 1.39;

//* how far a spring that starts at rest is after `t` of its time
inline double progress(double t)
{
    return t <= 0 ? 0 : 1 - (1 + Settled * t) * std::exp(-Settled * t);
}

//* one coordinate on a critically damped spring, solved exactly, so any time step is stable
struct Motion {
    double offset = 0; // from the target
    double speed = 0; // per ms

    //* `time` is the spring's, to 99 %
    void advance(double ms, double time)
    {
        const double omega = Settled / time;
        double b = speed + omega * offset;
        if (b * offset <= 0) {
            // sent somewhere nearer than its speed would take it: slow down instead of going past
            b = 0;
        }
        const double decay = std::exp(-omega * ms);
        offset = (offset + b * ms) * decay;
        speed = b * decay - omega * offset;
    }

    bool resting(double tolerance) const
    {
        return std::abs(offset) < tolerance && std::abs(speed) * 10 < tolerance;
    }
};
}
