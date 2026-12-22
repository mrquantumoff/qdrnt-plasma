/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QEasingCurve>

#include <cmath>

namespace Qdrnt
{
//* damped springs as easing curves
/**
A spring released at 0 and pulled to 1. The curve covers the time until the
spring is within 0.1 % of rest, so the animation's duration is its settling time.
Values pass 1 on the way: use them for geometry as they are, clamp them for
colours and opacity.
*/
namespace Spring
{
//* settling times in ms, at an animation speed factor of 1
static constexpr int Duration = 320;
static constexpr int PopDuration = 450;

template<int DampingPercent>
qreal curve(qreal t)
{
    if (t <= 0.0) {
        return 0.0;
    }
    if (t >= 1.0) {
        return 1.0;
    }
    constexpr qreal zeta = DampingPercent / 100.0;
    constexpr qreal decay = 6.9; // ln(1000)
    const qreal damped = decay / zeta * std::sqrt(1.0 - zeta * zeta);
    return 1.0 - std::exp(-decay * t) * (std::cos(damped * t) + decay / damped * std::sin(damped * t));
}

inline QEasingCurve easing(QEasingCurve::EasingFunction function)
{
    QEasingCurve out;
    out.setCustomType(function);
    return out;
}

//* 1 % overshoot: things that travel between two places
inline QEasingCurve glide()
{
    return easing(curve<82>);
}

//* 5 % overshoot: hover, focus, press
inline QEasingCurve snappy()
{
    return easing(curve<70>);
}

//* 16 % overshoot: small marks that pop in
inline QEasingCurve pop()
{
    return easing(curve<50>);
}
}
}
