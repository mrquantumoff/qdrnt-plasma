/*
 * SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>
 *
 * SPDX-License-Identifier: LGPL-3.0-only OR LGPL-2.1-only OR LicenseRef-KDE-Accepted-LGPL
 */

#pragma once

#include "qdrntglaze.h"

#include <QPointer>
#include <QQuickItem>

#include <vector>

class QQuickWindow;

namespace Qdrnt
{
//* the light on one control, which lies between its background and its contents
/**
Only this is drawn again when the pointer moves, by setting a few numbers of a shader. What the
style has painted for the control stays as it is.
*/
class GlazeItem : public QQuickItem
{
    Q_OBJECT

public:
    explicit GlazeItem(QQuickItem *control);

    Glow glow;

    //* in the control
    void setShape(const GlazeShape &shape, const GlazeLook &look);

    //* what the control's colours come from, if it is not the application's palette
    QPointer<QObject> theme;

protected:
    QSGNode *updatePaintNode(QSGNode *node, UpdatePaintNodeData *) override;

private:
    GlazeLook _look;
    std::array<float, 4> _corners = {};
};

//* the lights in one window of Qt Quick
class QuickScene : public GlazeScene
{
    Q_OBJECT

public:
    QuickScene(QQuickWindow *window, QuickGlaze *glaze);
    ~QuickScene() override;

    bool update(const GlazePointer &pointer, qreal ms) override;

private:
    struct Found {
        QQuickItem *control;
        QPointF at;
        GlazeShape shape;
        bool contains;
    };

    //* looks only at what is close to the pointer
    /**
    `reachable` is false where something cuts the item off, `solid` where what it is in is see-through
    */
    void find(QQuickItem *item, const QPointF &at, bool reachable, bool solid, std::vector<Found> &found) const;
    void findInWindow(const QPointF &at, std::vector<Found> &found) const;

    QQuickWindow *_window;
    QuickGlaze *_glaze;
    std::vector<QPointer<GlazeItem>> _lit;
};

class QuickGlaze : public QObject
{
    Q_OBJECT

public:
    explicit QuickGlaze(GlazeLight *light);

    void setEnabled(bool enabled);

    //* the style has painted this, which says where the shape of a control is and how it is lit
    void painted(QObject *item, const GlazeShape &shape, const QPalette &palette);

    //* whether the item is a control that is lit, and where
    GlazeShape shapeOf(QQuickItem *item);

    //* whether what is below the item can't be seen or clicked there
    bool covers(const QQuickItem *item, bool solid);

    bool eventFilter(QObject *object, QEvent *event) override;

private:
    enum class Kind {
        Other,
        Button,
        Combo,
        Delegate,
        Mark,
        Menu,
        Tab,
        Overlay,
        Flickable,
        Surface,
    };
    friend class QuickScene;

    Kind kindOf(const QQuickItem *item);
    void watch(QQuickWindow *window);

    GlazeLight *_light;
    QHash<const QMetaObject *, Kind> _kinds;
    QHash<QObject *, GlazeShape> _painted;
    QHash<QQuickWindow *, QPointer<QuickScene>> _scenes;
    bool _isPlasma;
};
}
