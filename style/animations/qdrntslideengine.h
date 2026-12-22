/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "qdrntanimationdata.h"
#include "qdrntbaseengine.h"
#include "qdrntdatamap.h"

#include <QElapsedTimer>
#include <QRectF>
#include <QTimer>
#include <QVariant>

#include <array>

namespace Qdrnt
{
//* one thing that travels inside a widget, such as the selected tab's pill
/**
A spring with a memory: sent somewhere else on its way, it keeps its speed and
bends towards the new place. It ticks at the screen's refresh rate, which Qt's
own animation clock (about 60 Hz) does not.
*/
class SlideData : public AnimationData
{
    Q_OBJECT

public:
    SlideData(QObject *parent, QObject *target, int duration);

    void setDuration(int duration) override
    {
        _duration = duration;
    }

    //* where the thing is now, on its way to `rect`
    QRectF moveTo(const QVariant &stop, const QRectF &rect);

    //* where it is while it travels; null when it rests, as its place paints it then
    QRectF position() const
    {
        return _timer.isActive() ? current() : QRectF();
    }

    //* a widget that was hidden starts afresh
    bool eventFilter(QObject *object, QEvent *event) override;

    //* forget the place: the next move starts there instead of travelling to it
    void reset();

private:
    //* left, top, right, bottom
    using Edges = std::array<qreal, 4>;

    static Edges edges(const QRectF &rect)
    {
        return {rect.left(), rect.top(), rect.right(), rect.bottom()};
    }

    void tick();
    void advance(qreal seconds);
    int frameInterval() const;
    QRectF current() const;

    QTimer _timer;
    QElapsedTimer _clock;
    int _duration;
    QVariant _stop;
    QRectF _to;

    //* distance from _to, and speed in pixels per second
    Edges _offset{};
    Edges _speed{};
};

class SlideEngine : public BaseEngine
{
    Q_OBJECT

public:
    explicit SlideEngine(QObject *parent)
        : BaseEngine(parent)
    {
    }

    /**
    Call while painting, with where the thing belongs. `stop` names that place (a
    tab index, say): a new stop makes it travel, the same stop with another rect
    (the widget was resized) makes it jump.
    */
    QRectF moveTo(const QObject *target, const QVariant &stop, const QRectF &rect);

    //* where the thing is while it travels, for the parts of a widget it only passes over
    QRectF position(const QObject *target);

    void reset(const QObject *target);

    void setEnabled(bool value) override
    {
        BaseEngine::setEnabled(value);
        _data.setEnabled(value);
    }

    void setDuration(int value) override
    {
        BaseEngine::setDuration(value);
        _data.setDuration(value);
    }

public Q_SLOTS:
    bool unregisterWidget(QObject *object) override
    {
        return _data.unregisterWidget(object);
    }

private:
    DataMap<SlideData> _data;
};
}
