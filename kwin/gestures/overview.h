/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "fingers.h"
#include "springs.h"

#include <effect/effecttogglablestate.h>

#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariant>

#include <array>
#include <optional>
#include <vector>

class QQuickItem;

namespace KWin
{
class EffectWindow;
class QuickSceneEffect;
class Window;
}

namespace Qdrnt
{
/**
 * Moves KWin's overview effect. The effect keeps its states (which view is open) and
 * its gestures; this decides where a gesture ends, and what is drawn on the way.
 */
class Overview : public QObject
{
    Q_OBJECT
    // for Overview.qml
    Q_PROPERTY(qreal horizontal READ horizontal NOTIFY moved)
    Q_PROPERTY(qreal vertical READ vertical NOTIFY moved)
    Q_PROPERTY(qreal grid READ grid NOTIFY moved)
    //* the apps are open or opening
    Q_PROPERTY(bool apps READ hasApps NOTIFY moved)
    Q_PROPERTY(bool open READ isOpen NOTIFY moved)

public:
    explicit Overview(const Fingers &fingers);
    ~Overview() override;

    //* finds the effect; it may be loaded after us, or again
    void attach();

    qreal horizontal() const;
    qreal vertical() const;
    qreal grid() const;
    bool hasApps() const;
    //* a view is open or opening
    bool isOpen() const;
    //* @p item is, or no longer is, the window on the desktop that opens and closes
    Q_INVOKABLE void draws(KWin::Window *window, QQuickItem *item, bool shown);

    /**
     * What the blur effect does behind @p window: where, in the window's coordinates, and
     * the radius of the corners. Null if it has no blur.
     */
    Q_INVOKABLE QVariant glass(KWin::Window *window) const;
    //* from the windows to the apps, and back
    Q_INVOKABLE void showApps(bool shown);
    //* the settings of the blur effect
    Q_INVOKABLE QVariantMap look() const;

    bool isRunning() const;
    //* whether its desktops go where EffectsHandler::desktopChanging says, at once
    bool followsDesktops() const
    {
        return m_ownView;
    }
    bool isActive() const
    {
        return m_moving;
    }
    void step(std::chrono::nanoseconds time);
    //* tells the veil where the windows are in this frame
    void publish();

Q_SIGNALS:
    void moved();
    void closed();

private:
    //* the effect's own states, in the order it creates them
    enum State {
        OverviewState,
        TransitionState, // from the overview to the grid
        GridState,
        StateCount
    };
    //* how much of the overview, by axis, and of the grid: KWin's third view, which shows the apps here
    struct View {
        double x = 0;
        double y = 0;
        double grid = 0;
    };
    //* a gesture in progress
    struct Grip {
        State state;
        bool opening;
        //* the way done along the state, now and as the fingers took it
        double progress;
        double from;
        //* what was drawn as the fingers took it
        View start;
    };

    static View along(State state, double progress);
    View held(double progress) const;
    View view() const
    {
        return {m_x.position, m_y.position, m_grid.position};
    }
    void useOwnView();
    void start();
    void follow(State state);
    void lift(State state, KWin::EffectTogglableState::Status gesture);
    void retarget();
    void settle();
    void reset();
    void show();
    double veil() const;

    Track m_track;
    QPointer<KWin::QuickSceneEffect> m_effect;
    std::array<KWin::EffectTogglableState *, StateCount> m_states{};
    //* the effect's timer that ends it after a fixed time
    QPointer<QTimer> m_shutdown;
    bool m_ownView = false;

    Motion::Spring m_x;
    Motion::Spring m_y;
    Motion::Spring m_grid;
    std::optional<Grip> m_grip;
    //* under the fingers or on the springs
    bool m_moving = false;
    FrameClock m_clock;
    //* the change on its way is ours
    bool m_ours = false;

    struct Drawn {
        QPointer<KWin::EffectWindow> window;
        QPointer<QQuickItem> item;
    };
    std::vector<Drawn> m_drawn;
};
}
