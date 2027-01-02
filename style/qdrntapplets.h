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
//* what a Plasma style has no picture for, in Plasma's popups and widgets
/**
Finds the titles of headings, the pages of the calendar, the cover in the media player and the system
tray's grid of icons when they come into a window, and adds to them from qml/: Title, Calendar, Cover
and TrayOverview. The launcher's tiles get some space between them. Applets need nothing
for it, and where the QML is not what is expected, nothing is added.
*/
class Applets : public QObject
{
    Q_OBJECT

public:
    explicit Applets(QObject *parent);

    bool eventFilter(QObject *object, QEvent *event) override;

private:
    void watch(QQuickWindow *window);
    void collect(QQuickWindow *window);
    void scan(QQuickItem *item);
    void consider(QQuickItem *item);
    bool titles(QQuickItem *item) const;
    void dress(QQuickItem *item, const QString &file, const QString &property);
    //* tiles and sliders above the grid of the system tray, see qml/TrayOverview.qml
    void overlook(QQuickItem *container);
    //* keeps the highlights of the launcher's tiles apart
    void separate(QQuickItem *tile);
    //* the file from qml/, in the engine of `from`
    QObject *create(const QString &file, QQuickItem *parent, QQuickItem *from, const QVariantMap &properties);

    QSet<QQuickWindow *> _windows;
    QHash<QString, QPointer<QQmlComponent>> _components;
};
}
