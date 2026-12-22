/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QHash>
#include <QObject>
#include <QPointer>
#include <QSet>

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
line of the SVG stays.
*/
class TaskIndicators : public QObject
{
    Q_OBJECT

public:
    explicit TaskIndicators(QObject *parent);

    bool eventFilter(QObject *object, QEvent *event) override;

private:
    void watch(QQuickWindow *window);
    void scan(QQuickItem *item);
    void attach(QQuickItem *frame);

    QSet<QObject *> _windows;
    //* task lists, with what follows the pointer over them
    QHash<QObject *, QObject *> _lists;
    QPointer<QQmlComponent> _indicator;
    QPointer<QQmlComponent> _pointer;
};
}
