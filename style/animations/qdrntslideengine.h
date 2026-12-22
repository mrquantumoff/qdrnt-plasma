/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "qdrntanimationdata.h"
#include "qdrntbaseengine.h"
#include "qdrntdatamap.h"

#include <QRectF>

namespace Qdrnt
{
//* one thing that travels inside a widget, such as the selected tab's pill
class SlideData : public AnimationData
{
    Q_OBJECT
    Q_PROPERTY(qreal progress READ progress WRITE setProgress)

public:
    SlideData(QObject *parent, QObject *target, int duration);

    void setDuration(int duration) override
    {
        _animation.data()->setDuration(duration);
    }

    qreal progress() const
    {
        return _progress;
    }

    void setProgress(qreal value)
    {
        _progress = value;
        setDirty();
    }

    //* where the thing is now, on its way to `rect`
    QRectF moveTo(const QVariant &stop, const QRectF &rect);

    //* where it is, without sending it anywhere; null if it has no place yet
    QRectF position() const
    {
        return _stop.isValid() ? current() : QRectF();
    }

    //* a widget that was hidden starts afresh
    bool eventFilter(QObject *object, QEvent *event) override;

    //* forget the place: the next move starts there instead of travelling to it
    void reset();

private:
    QRectF current() const;

    Animation::Pointer _animation;
    QVariant _stop;
    QRectF _from;
    QRectF _to;
    qreal _progress = 1;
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

    //* where the thing is now, for the parts of a widget it only passes over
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
