/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QSet>

class QMouseEvent;
class QQmlComponent;
class QQuickItem;
class QQuickWindow;

namespace Qdrnt
{
//* springy running indicators and magnified icons in Plasma's task manager
/**
A Plasma style is made of still SVGs and the task manager is compiled into
Plasma, so neither can animate the line under a running app or the icon above it. This style is
loaded into plasmashell for its menus anyway: here it finds the task manager's
cells in the panels and puts a live indicator into each. Where it finds none, the
line of the SVG stays. The magnified icons are on a window inside the panel's, see Dock.qml.
*/
class TaskIndicators : public QObject
{
    Q_OBJECT

public:
    explicit TaskIndicators(QObject *parent);

    //* size of the icon under the pointer, in percent; 100 turns magnification off
    void setMagnification(int percent);

    //* whether the pointer lights the icons
    void setGlaze(bool enabled);

    bool eventFilter(QObject *object, QEvent *event) override;

private Q_SLOTS:
    //* keeps the shown tooltip clear of what it belongs to
    void placeToolTip();

private:
    //* tells a panel's docks where the pointer is, or that it left
    void point(QObject *panel, const QMouseEvent *event);
    void watch(QQuickWindow *window);
    void scan(QQuickItem *item);
    void attach(QQuickItem *frame);

    QSet<QObject *> _windows;
    //* task lists, each with its Dock
    QHash<QObject *, QObject *> _lists;
    QPointer<QObject> _toolTip;
    qreal _zoom = 1;
    bool _glaze = false;
    QPointer<QQmlComponent> _indicator;
    QPointer<QQmlComponent> _dock;
};
}
