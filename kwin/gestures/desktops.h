/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "fingers.h"
#include "springs.h"

#include <QObject>
#include <QPointF>
#include <QPointer>

#include <map>

namespace KWin
{
class EffectWindow;
class LogicalOutput;
class VirtualDesktop;
}

namespace Qdrnt
{
class Overview;

/**
 * Switching virtual desktops. KWin's slide effect (or the overview) draws them wherever
 * EffectsHandler::desktopChanging says the fingers are, so the spring says it in their place.
 */
class Desktops : public QObject
{
    Q_OBJECT

public:
    Desktops(const Fingers &fingers, const Overview &overview);
    ~Desktops() override;

    bool isActive() const
    {
        return !m_screens.empty();
    }
    void step(KWin::LogicalOutput *output, std::chrono::nanoseconds time);

private:
    //* where a screen is on the grid of desktops
    struct Screen {
        Motion::Spring x;
        Motion::Spring y;
        //* the fingers hold it
        bool held = false;
        //* where it was relative to the current desktop when they took it
        QPointF base;
        QPointer<KWin::EffectWindow> with;
        FrameClock clock;

        QPointF position() const
        {
            return {x.position, y.position};
        }
        void moveTo(const QPointF &to)
        {
            x.position = to.x();
            y.position = to.y();
        }
    };

    bool drives() const;
    bool wraps() const;
    void follow(KWin::VirtualDesktop *current, const QPointF &offset, KWin::EffectWindow *with, KWin::LogicalOutput *output);
    void change(KWin::VirtualDesktop *old, KWin::VirtualDesktop *current, KWin::EffectWindow *with, KWin::LogicalOutput *output);
    void cancel();
    void spring(Screen &screen, KWin::VirtualDesktop *to);
    void finish();

    const Fingers &m_fingers;
    const Overview &m_overview;
    std::map<KWin::LogicalOutput *, Screen> m_screens;
    //* progress along the axis of the gesture
    Track m_track;
    QPointF m_offset;
    //* KWin gave up the gesture while fingers were down
    bool m_cancelled = false;
    //* the signal on its way is ours
    bool m_ours = false;
};
}
