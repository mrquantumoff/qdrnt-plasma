/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QElapsedTimer>
#include <QTimer>

#include <functional>

namespace Qdrnt
{
//* ticks once per frame of the screen, which Qt's own animation clock (about 60 Hz) does not
class FrameClock : public QObject
{
    Q_OBJECT

public:
    //* `tick` gets the ms since the last one, as if the animation speed factor were 1
    FrameClock(QObject *parent, std::function<void(qreal)> tick);

    //* `target` is the widget on that screen, `factor` the animation speed factor
    void start(const QObject *target, qreal factor);

    void stop()
    {
        _timer.stop();
    }

    bool isActive() const
    {
        return _timer.isActive();
    }

private:
    QTimer _timer;
    QElapsedTimer _elapsed;
    qreal _factor = 1;
};
}
