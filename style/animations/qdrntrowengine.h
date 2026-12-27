/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "qdrntanimationdata.h"
#include "qdrntbaseengine.h"
#include "qdrntdatamap.h"
#include "qdrntframeclock.h"
#include "qdrntseethrough.h"

#include <QAbstractItemView>
#include <QGraphicsEffect>
#include <QPersistentModelIndex>
#include <QPixmap>

#include <vector>

namespace Qdrnt
{
//* rows that leave a list or tree: they shrink and fade, then the others close the gap
/**
When a removal is announced the view has already let go of its layout, so where
the rows are is remembered every time they are painted.
*/
class RowData : public AnimationData
{
    Q_OBJECT

public:
    RowData(QObject *parent, QAbstractItemView *view, int duration);
    ~RowData() override;

    void setDuration(int duration) override
    {
        _duration = duration;
    }

    bool eventFilter(QObject *object, QEvent *event) override;

private:
    class Effect;

    struct Row {
        QPersistentModelIndex index;
        QRect rect;
        bool selected;
    };
    struct Picture {
        QPixmap pixmap;
        QPointF centre;
    };
    //* rows that left together
    struct Removal {
        std::vector<Picture> pictures;
        //* the others, first where they were, and after the next paint how far that is from where they are
        QHash<QPersistentModelIndex, qreal> places;
        bool laidOut = false;
        qreal age = 0;
    };

    QAbstractItemView *view() const
    {
        return static_cast<QAbstractItemView *>(target().data());
    }

    void followModel();
    void remember();
    void remove(const QModelIndex &parent, int first, int last);
    Picture picture(const Row &row) const;
    //* how far a row is from its place
    qreal offset(const QPersistentModelIndex &index) const;
    void paint(QPainter *painter, const QPixmap &rows, const QPoint &at);
    //* everything to its place, safe while painting; the next tick finishes
    void cancel();
    void finish();

    FrameClock _clock;
    int _duration;
    QPointer<QAbstractItemModel> _model;
    std::vector<Row> _rows;
    std::vector<Removal> _removals;
    QPointer<QGraphicsEffect> _effect;
    SeeThrough _seeThrough;
};

class RowEngine : public BaseEngine
{
    Q_OBJECT

public:
    using BaseEngine::BaseEngine;

    //* takes lists of rows and trees
    void registerWidget(QAbstractItemView *view);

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
    DataMap<RowData> _data;
};
}
