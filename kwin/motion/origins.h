/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "effect/effectwindow.h"

#include <QHash>
#include <QPointer>

#include <chrono>
#include <optional>

namespace KWin
{
class SurfaceInterface;
class XdgPopupInterface;

/**
 * Finds what a surface that appears came from. Popups say it themselves in their
 * xdg_positioner; the qdrnt style tells it for Plasma's popups and for tooltips
 * (style/qdrntorigin.cpp); otherwise it is where the pointer pressed a panel.
 */
class Origins : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.qdrnt.Motion")

public:
    Origins();
    ~Origins() override;

    //* global logical; for a surface that appears now. A point is its own middle.
    std::optional<RectF> find(EffectWindow *w);
    //* what the style said last about a surface of this process; only once
    std::optional<RectF> told(EffectWindow *w);

    static EffectWindow *panelAt(const QPointF &point);

public Q_SLOTS:
    //* called by the style right before a popup shows; relative to the parent for a tooltip of a widget
    Q_SCRIPTABLE void setOrigin(int pid, double x, double y, double width, double height);

private:
    using Clock = std::chrono::steady_clock;
    std::optional<RectF> anchor(EffectWindow *w) const;
    std::optional<RectF> pressed(std::chrono::milliseconds within);

    struct Told {
        RectF rect;
        Clock::time_point time;
    };
    QHash<pid_t, Told> m_told;
    QHash<SurfaceInterface *, QPointer<XdgPopupInterface>> m_popups;
    QPointF m_press;
    Clock::time_point m_pressTime;
};
}
