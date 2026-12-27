/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "qdrntanimationdata.h"
#include "qdrntbaseengine.h"
#include "qdrntdatamap.h"
#include "qdrntframeclock.h"

#include <QRectF>
#include <QVariant>

#include <array>

namespace Qdrnt
{
//* one thing that travels inside a widget, such as the selected tab's pill
/**
A spring with a memory: sent somewhere else on its way, it keeps its speed and
bends towards the new place. When both axes change, the vertical one leads.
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
        return _clock.isActive() ? current() : QRectF();
    }

    //* a widget that was hidden starts afresh
    bool eventFilter(QObject *object, QEvent *event) override;

    //* the same, also right before moveTo(stop) sends it away
    QRectF leaving(const QVariant &stop) const
    {
        return _stop.isValid() && stop != _stop ? current() : position();
    }

    //* forget the place: the next move starts there instead of travelling to it
    void reset();

private:
    //* left, top, right, bottom
    using Edges = std::array<qreal, 4>;

    static Edges edges(const QRectF &rect)
    {
        return {rect.left(), rect.top(), rect.right(), rect.bottom()};
    }

    void advance(qreal ms);
    QRectF current() const;

    FrameClock _clock;
    int _duration;
    QVariant _stop;
    QRectF _to;

    //* the edges on their way to _to
    std::array<Spring::Motion, 4> _edges;
    bool _arc = false;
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

    //* the same, also right before moveTo(stop) sends it away: for what is painted below the place
    QRectF leaving(const QObject *target, const QVariant &stop);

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
