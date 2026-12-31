/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "fingers.h"

#include <input.h>
#include <touch_input.h>

#include <limits>

namespace Qdrnt
{
// the speed is the mean over this last stretch, ms
constexpr double Stretch = 80;
// fingers that did not move for this long before they lifted have no speed, ms
constexpr double Rest = 50;

static double milliseconds(std::chrono::microseconds time)
{
    return time.count() / 1000.0;
}

Fingers::Fingers()
{
    KWin::input()->installInputEventSpy(this);
}

void Fingers::begin(std::chrono::microseconds time)
{
    m_down = true;
    ++m_gesture;
    m_previous = m_now = milliseconds(time);
}

void Fingers::move(std::chrono::microseconds time)
{
    // the touches of one frame share their time
    if (const double now = milliseconds(time); now > m_now) {
        m_previous = m_now;
        m_now = now;
    }
}

void Fingers::lift(std::chrono::microseconds time)
{
    if (m_down) {
        m_down = false;
        m_lifted = milliseconds(time);
    }
}

void Fingers::swipeGestureBegin(KWin::PointerSwipeGestureBeginEvent *event)
{
    begin(event->time);
}

void Fingers::swipeGestureUpdate(KWin::PointerSwipeGestureUpdateEvent *event)
{
    move(event->time);
}

void Fingers::swipeGestureEnd(KWin::PointerSwipeGestureEndEvent *event)
{
    lift(event->time);
}

void Fingers::swipeGestureCancelled(KWin::PointerSwipeGestureCancelEvent *)
{
    // one finger more or less is no flick
    m_down = false;
    m_lifted = std::numeric_limits<double>::infinity();
}

void Fingers::touchDown(KWin::TouchDownEvent *event)
{
    // this finger is in already. No counting here: a cancelled touch is never lifted
    if (KWin::input()->touch()->touchPointCount() == 1) {
        begin(event->time);
    }
}

void Fingers::touchMotion(KWin::TouchMotionEvent *event)
{
    move(event->time);
}

void Fingers::touchUp(KWin::TouchUpEvent *event)
{
    lift(event->time);
}

void Track::add(double progress, double from)
{
    if (m_samples.empty() || m_gesture != m_fingers.m_gesture) {
        m_gesture = m_fingers.m_gesture;
        m_samples.clear();
        addAt(m_fingers.m_previous, from);
    }
    addAt(m_fingers.m_now, progress);
}

void Track::addAt(double time, double progress)
{
    if (!m_samples.empty() && m_samples.back().time == time) {
        m_samples.back().progress = progress;
        return;
    }
    m_samples.push_back({time, progress});
    while (m_samples.size() > 2 && m_samples.front().time < time - Stretch) {
        m_samples.pop_front();
    }
}

double Track::speed() const
{
    if (m_samples.size() < 2 || m_gesture != m_fingers.m_gesture || m_fingers.m_down) {
        return 0;
    }
    const Sample &first = m_samples.front();
    const Sample &last = m_samples.back();
    return m_fingers.m_lifted - last.time > Rest ? 0 : (last.progress - first.progress) / (last.time - first.time);
}
}
