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
//* the body of Plasma's popups and widgets, and the tabs that are cut out of it
/**
The heading of a popup is frost, what is read below it stands on a solid body, and
the current tab is a part of that body, as in a folder. A Plasma style has pictures for the tab and the heading,
but none for the body: a popup has one background for all of it. So this finds the headings and the
tab bars of Plasma's components and puts a body between them and the background, from the last
heading at the top to the first footer. Applets need nothing for it. See qml/Body.qml.
*/
class Folders : public QObject
{
    Q_OBJECT

public:
    explicit Folders(QObject *parent);

    bool eventFilter(QObject *object, QEvent *event) override;

private:
    struct Surface {
        QPointer<QObject> body;
        QList<QPointer<QQuickItem>> headings;
        QList<QPointer<QQuickItem>> tabBars;
    };

    void watch(QQuickWindow *window);
    void collect(QQuickWindow *window);
    void scan(QQuickItem *item);
    void consider(QQuickItem *item);
    //* the background of the popup or widget that an item is in
    QQuickItem *surfaceOf(QQuickItem *item) const;
    bool titles(QQuickItem *item) const;
    void dress(QQuickItem *item, const QString &file, const QString &property);
    //* tiles and sliders above the grid of the system tray, see qml/TrayOverview.qml
    void overlook(QQuickItem *container);
    void add(QQuickItem *item, bool tabBar);
    void place(QQuickWindow *window);
    void place(QQuickItem *background, Surface &surface);
    //* the file from qml/, in the engine of `from`: a popup's background is C++ and has none
    QObject *create(const QString &file, QQuickItem *parent, QQuickItem *from, const QVariantMap &properties);

    QSet<QQuickWindow *> _windows;
    QHash<QQuickItem *, Surface> _surfaces;
    QHash<QString, QPointer<QQmlComponent>> _components;
};
}
