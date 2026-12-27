/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <input_event.h>
#include <input_event_spy.h>

#include <deque>

namespace Qdrnt
{
//* the transition completes past this much of the way...
inline constexpr double Threshold = 0.25;
//* ...or if the fingers would have covered all of it in one second
inline constexpr double FlickSpeed = 1.0 / 1000; // ways per ms

//* watches the fingers: KWin's gesture recognizer tells how far they went, never how fast
class Fingers : public KWin::InputEventSpy
{
public:
    Fingers();

    bool down() const
    {
        return m_down;
    }

    void swipeGestureBegin(KWin::PointerSwipeGestureBeginEvent *event) override;
    void swipeGestureUpdate(KWin::PointerSwipeGestureUpdateEvent *event) override;
    void swipeGestureEnd(KWin::PointerSwipeGestureEndEvent *event) override;
    void swipeGestureCancelled(KWin::PointerSwipeGestureCancelEvent *event) override;
    void touchDown(KWin::TouchDownEvent *event) override;
    void touchMotion(KWin::TouchMotionEvent *event) override;
    void touchUp(KWin::TouchUpEvent *event) override;

private:
    friend class Track;

    void begin(std::chrono::microseconds time);
    void move(std::chrono::microseconds time);
    void lift(std::chrono::microseconds time);

    bool m_down = false;
    int m_touches = 0;
    //* counts the gestures
    int m_gesture = 0;
    // event times in ms
    double m_now = 0;
    double m_previous = 0;
    double m_lifted = 0;
};

//* the progress of the current gesture over time
class Track
{
public:
    explicit Track(const Fingers &fingers)
        : m_fingers(fingers)
    {
    }

    void clear()
    {
        m_samples.clear();
    }
    //* @p from is the progress before the gesture's first event
    void add(double progress, double from);
    //* ways per ms as the fingers lifted; 0 if they rested before, or are still down
    double speed() const;

private:
    void addAt(double time, double progress);

    struct Sample {
        double time;
        double progress;
    };
    const Fingers &m_fingers;
    std::deque<Sample> m_samples;
    int m_gesture = 0;
};
}
