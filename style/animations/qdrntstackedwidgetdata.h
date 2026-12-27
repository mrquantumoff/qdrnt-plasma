/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "qdrntanimationdata.h"
#include "qdrntframeclock.h"
#include "qdrntseethrough.h"
#include "qdrntviewchange.h"

#include <QGraphicsEffect>
#include <QPixmap>
#include <QStackedWidget>

namespace Qdrnt
{
//* the pages of a stacked widget: the new one pushes the old one out, in the direction of its index
/**
Drawn by a graphics effect on the new page instead of a cover on top of it: the
window behind may be glass, and stays as it is.
*/
class StackedWidgetData : public AnimationData
{
    Q_OBJECT

public:
    StackedWidgetData(QObject *parent, QStackedWidget *target, int duration);
    ~StackedWidgetData() override;

    void setDuration(int duration) override
    {
        _duration = duration;
    }

    //* false for what an effect can't draw: GPU views, native windows, widgets with an effect of their own
    static bool isDrawable(const QWidget *widget);

private:
    class Effect;

    void changePage();
    //* the change as it is now
    void paint(QPainter *painter, const QPixmap &page);
    //* the see-through terminals in a picture of a page, and the background each of them has
    static QList<std::pair<QRect, QColor>> glassTerminals(const QWidget *page, const QPixmap &picture);
    void setEffect(bool on);
    void finish();

    FrameClock _clock;
    ViewChange _change;
    int _duration;

    QPointer<QWidget> _page;
    QPointer<QGraphicsEffect> _effect;
    SeeThrough _seeThrough;

    //* what the page takes the place of, and the page that shows, if it is all of one
    QPixmap _old;
    bool _oldHasBackground = false;
    //* the page as it was painted last
    QPixmap _shown;
    QPointer<QWidget> _oldPage;
};
}
