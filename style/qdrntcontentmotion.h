/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "qdrntmotion.h"

#include <QAbstractAnimation>
#include <QAbstractItemModel>
#include <QEasingCurve>
#include <QHash>
#include <QPointF>
#include <QPointer>
#include <QQuickItem>
#include <QSet>

#include <memory>
#include <unordered_map>
#include <vector>

class QQmlComponent;
class QQmlEngine;
class QQuickWindow;

namespace Qdrnt
{
//* moves items to where they already are
/**
Views put pages and rows into their place at once. A translation on top shows them
on the way there, so no layout, anchor or binding is in between, and whoever asks for
a position gets the real one. The springs are solved here and not by QML animations
because those forget their speed when the target changes.
*/
class ItemMover : public QAbstractAnimation
{
    Q_OBJECT
    //* ms until a page or a row counts as arrived, or gone
    Q_PROPERTY(int moveTime READ moveTime NOTIFY speedChanged)
    Q_PROPERTY(int leaveTime READ leaveTime NOTIFY speedChanged)
    Q_PROPERTY(int few READ few CONSTANT)

public:
    //* rows that leave or move by themselves. More are not items on their way but another list
    static constexpr int Few = 4;

    explicit ItemMover(QObject *parent);
    ~ItemMover() override;

    //* the animation duration factor; at 0 everything is at its end at once
    void setSpeed(qreal factor);
    qreal speed() const
    {
        return _speed;
    }
    int few() const
    {
        return Few;
    }
    int moveTime() const;
    int leaveTime() const;

    //* a page of a StackView comes from this far away, or goes there. Without a way it only fades
    Q_INVOKABLE void enter(QQuickItem *page, const QPointF &from);
    Q_INVOKABLE void exit(QQuickItem *page, const QPointF &to);
    //* the view is done with the page. If it was at once, so is the page
    Q_INVOKABLE void finish(QQuickItem *page);

    //* a row whose place changed; it waits for one that leaves first, and lies on the card if it is the one that was moved
    Q_INVOKABLE void travel(QQuickItem *item, const QPointF &from, const QPointF &to, bool waits, QQmlComponent *card);
    //* a row that was removed. The view may use it again, which `attached`, its ListView or GridView, tells
    Q_INVOKABLE void leave(QQuickItem *item, QObject *attached);
    //* rows that change places because a proxy model sorted anew
    Q_INVOKABLE void follow(QQuickItem *view, QQmlComponent *card);
    //* something that rows pass over, a section header
    void dip(QQuickItem *item);
    //* how far from its place a row is seen
    QPointF offset(QQuickItem *item) const;
    //* ends whatever the item is doing
    Q_INVOKABLE void restore(QQuickItem *item);

    int duration() const override
    {
        return -1;
    }

Q_SIGNALS:
    void speedChanged();

protected:
    void updateCurrentTime(int time) override;

private Q_SLOTS:
    //* a row that comes back must not be half faded
    void reused();

private:
    class Shift;
    struct Way {
        Way();
        ~Way();

        QPointer<QQuickItem> item;
        //* the item's own values, given back at the end
        qreal opacity = 1;
        qreal scale = 1;
        qreal z = 0;

        std::unique_ptr<Shift> shift;
        //* what is left of a row's way
        Motion::Spring x, y;
        double wait = 0;
        double length = 0;
        QPointer<QQuickItem> card;

        //* a page's place between -1, 0 (here) and 1, or how far a row has left or a header has dipped
        Motion::Spring presence;
        QPointF side;
        //* header and footer of a page
        std::vector<std::unique_ptr<Shift>> still;

        enum { Row, Page, Header } kind = Row;
        bool leaving = false;
        bool moved = false;
        double age = 0;
    };

    Way &way(QQuickItem *item);
    void turn(QQuickItem *page, const QPointF &side, bool leaving);
    void show(Way &way);
    //* false once there is nothing left to do
    bool step(Way &way, double ms);
    void land(Way &way);

    std::unordered_map<QQuickItem *, Way> _ways;
    qreal _speed = 1;
    int _time = 0;
};

//* Tokamak's motion for the views of Qt Quick applications and Plasma
/**
Applications and applets bring their own transitions compiled in, but their views are
plain Qt Quick ones that take others at run time. This finds the views as they enter a
window's scene and gives them docs/motion.md's: StackView, ListView, GridView and Kirigami's
page row. Behaviors keep what they animate and get its curves. What an application animates
itself on purpose is left alone: only transitions that come from a style are replaced.
A view that was given them needs this until it is gone, also when the application is told to
change its style. So there is one for the application, and not one for each style.
*/
class ContentMotion : public QObject
{
    Q_OBJECT

public:
    explicit ContentMotion(QObject *parent);

    //* the animation duration factor, 0 for no motion
    void setSpeed(qreal factor);

    bool eventFilter(QObject *object, QEvent *event) override;

private Q_SLOTS:
    //* a Behavior's duration was changed by whoever wrote it
    void retime();

private:
    enum Kind { None, Stack, List, Columns };

    void watch(QQuickWindow *window);
    //* looks at what entered the scene since the last frame
    void collect(QQuickWindow *window);
    void scan(QQuickItem *item);
    Kind kindOf(const QQuickItem *item);
    void consider(QQuickItem *item);
    void adopt(QQuickItem *item, Kind kind);
    void adoptBehaviors(QQuickItem *item);
    void setTime(QObject *animation) const;
    //* the file from qml/, for one view
    void create(const QString &file, QQuickItem *view, QVariantMap properties);

    ItemMover *_mover;
    QEasingCurve _spring;
    QSet<QQuickWindow *> _windows;
    QHash<const QMetaObject *, Kind> _kinds;
    QHash<std::pair<QQmlEngine *, QString>, QQmlComponent *> _components;
    bool _started = false;
};

//* rows of a list whose sort order changed
/**
A view does not move rows when a proxy model sorts anew, as the network list's does: it
fills the same delegates with other data. So this remembers where each row was.
*/
class SortFollower : public QObject
{
    Q_OBJECT

public:
    SortFollower(QQuickItem *view, ItemMover *mover, QQmlComponent *card);

private Q_SLOTS:
    void setModel();

private:
    void remember();
    void follow();
    QQuickItem *itemAt(int row) const;
    //* -1 for a section header and the like
    int rowOf(const QQuickItem *item) const;
    QList<QQuickItem *> shown() const;

    struct Place {
        QPersistentModelIndex index;
        QPointF seenAt;
        QQuickItem *item;
    };
    QQuickItem *_view;
    QPointer<ItemMover> _mover;
    QQmlComponent *_card;
    QPointer<QAbstractItemModel> _model;
    QList<Place> _places;
    QHash<QQuickItem *, QPointF> _others;
};
}
