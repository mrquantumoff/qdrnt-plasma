/*
 * SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>
 *
 * SPDX-License-Identifier: LGPL-3.0-only OR LGPL-2.1-only OR LicenseRef-KDE-Accepted-LGPL
 */

#pragma once

#include "qdrntglaze.h"

#include <QPersistentModelIndex>
#include <QPointer>
#include <QTransform>

#include <vector>

class QPaintEvent;

namespace Qdrnt
{
//* the lights in one window of widgets
/**
A widget can paint many things that are lit, like the rows of a view. So what there is is
remembered as it is painted, and the widget paints again wherever its light changes.
*/
class WidgetScene : public GlazeScene
{
    Q_OBJECT

public:
    WidgetScene(QWidget *window, GlazeLight *light);

    void paint(QPainter *painter, QWidget *widget, const QStyleOption *option, const GlazeShape &shape);

    bool update(const GlazePointer &pointer, qreal ms) override;
    bool eventFilter(QObject *object, QEvent *event) override;

public Q_SLOTS:
    //* something moved below the pointer
    void invalidate();

private Q_SLOTS:
    void scrolled();

private:
    struct Box {
        //* in the widget
        QRectF rect;
        QRectF hit;
        GlazeLook look;
        Glaze tone;
        Glow glow;
        //* its place was painted over, so it is only there if it is painted again
        bool stale = false;
    };
    struct Widget {
        std::vector<Box> boxes;
        //* an item of a view and where it was painted, to tell how far the others were scrolled
        QPersistentModelIndex item;
        QPoint itemAt;
    };
    //* what the light changes in a widget, and where the pointer is for it
    struct Near {
        QWidget *widget;
        QPointF at;
    };

    Widget &known(QWidget *widget);
    void paintStarted(QWidget *widget, const QPaintEvent *event);
    void forget(QObject *widget);
    //* looks only at what is close to the pointer, however many widgets there are
    void find(QWidget *widget, const QPointF &at, std::vector<Near> &near) const;

    QWidget *_window;
    GlazeLight *_light;
    QPointer<QWindow> _watched;
    std::unordered_map<QObject *, Widget> _widgets;
    //* those with some light
    std::vector<QPointer<QWidget>> _lit;
};

class WidgetGlaze
{
public:
    explicit WidgetGlaze(GlazeLight *light)
        : _light(light)
    {
    }

    void paint(QPainter *painter, const QStyleOption *option, const GlazeShape &shape);
    void clear();

private:
    GlazeLight *_light;
    QHash<QWidget *, QPointer<WidgetScene>> _scenes;
};
}
