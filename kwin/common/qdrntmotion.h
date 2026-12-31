/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cmath>

//* what the qdrnt KWin effects share; the numbers are explained in docs/motion.md
namespace Qdrnt::Motion
{
//* times to 99 % of the way in ms, at an animation speed factor of 1
struct Time {
    double out;
    double back;
};
inline constexpr Time Popup{240, 160};
inline constexpr Time Window{300, 240};
inline constexpr Time Screen{350, 350};
//* the leading axis' share of the time
inline constexpr double Lead = 0.6;
//* linear fades in place
inline constexpr double FadeIn = 120;
inline constexpr double FadeOut = 80;

//* s(t) = 1 - (1 + x)·e^-x is 0.99 at this x
inline constexpr double Settled = 6.638;

//* a critically damped spring, solved exactly, so any time step is stable
struct Spring {
    double position = 0;
    double velocity = 0; // per ms
    double target = 0;
    double omega = 1; // per ms

    void setTime(double ms)
    {
        omega = Settled / ms;
    }

    void step(double ms)
    {
        // no time at all, with animations turned off
        if (!std::isfinite(omega)) {
            jump(target);
            return;
        }
        const double distance = position - target;
        const double b = velocity + omega * distance;
        const double decay = std::exp(-omega * ms);
        position = target + (distance + b * ms) * decay;
        velocity = (b - omega * (distance + b * ms)) * decay;
    }

    void jump(double to)
    {
        position = target = to;
        velocity = 0;
    }

    bool settled(double tolerance) const
    {
        return std::abs(position - target) < tolerance && std::abs(velocity) / omega < tolerance;
    }
};

/** EffectWindow::data() roles, for one effect to tell another. */
enum DataRole {
    //* QRectF, global logical: where qdrnt_motion draws the window's frame right now; unset at rest
    VisibleRectRole = 0x71640001,
    //* qreal: the opacity it draws it with; unset at rest
    VisibleOpacityRole,
    //* QRectF, global logical: what the surface came from (a menu's button, a tooltip's task); unset if unknown
    OriginRectRole,
    //* QRectF, global logical: where a full-screen effect's scene, not the window's own item, draws its frame now
    SceneRectRole,
};

/** Of a full-screen effect that sets SceneRectRole: a dynamic property, how much of the veil its scene keeps, 0 to 1. */
inline constexpr const char *SceneVeil = "qdrntSceneVeil";
}
