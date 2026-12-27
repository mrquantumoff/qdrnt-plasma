/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrntorigin.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QCursor>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QEvent>
#include <QMenu>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTabBar>

namespace Qdrnt
{
static void tell(const QRectF &rect)
{
    QDBusMessage message = QDBusMessage::createMethodCall(QStringLiteral("org.kde.KWin"), QStringLiteral("/org/qdrnt/Motion"), QStringLiteral("org.qdrnt.Motion"), QStringLiteral("setOrigin"));
    message.setArguments({int(QCoreApplication::applicationPid()), rect.x(), rect.y(), rect.width(), rect.height()});
    message.setAutoStartService(false);
    QDBusConnection::sessionBus().send(message);
}

Origin::Origin(QObject *parent)
    : QObject(parent)
{
    qApp->installEventFilter(this);
}

// The Show event comes before the window is on the screen, so the message is there first.
bool Origin::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() != QEvent::Show) {
        return false;
    }
    if (object->inherits("QTipLabel")) {
        tellToolTip();
    } else if (object->isWindowType() && object->metaObject()->indexOfProperty("visualParent") >= 0) {
        // the tooltip of the panel is a single window, which moves from item to item
        connect(object, SIGNAL(visualParentChanged()), this, SLOT(visualParentChanged()), Qt::UniqueConnection);
        tellPopup(object);
    }
    return false;
}

void Origin::visualParentChanged()
{
    if (static_cast<QWindow *>(sender())->isVisible()) {
        tellPopup(sender());
    }
}

void Origin::tellPopup(const QObject *popup)
{
    const auto item = popup->property("visualParent").value<QQuickItem *>();
    if (item && item->window()) {
        // Plasma places its windows itself, so it knows where they are
        tell(item->mapRectToScene(item->boundingRect()).translated(item->window()->position()));
    }
}

//* the part of a widget that its tooltip is about
static QRect described(QWidget *widget, const QPoint &at)
{
    if (const auto view = qobject_cast<QAbstractItemView *>(widget->parentWidget()); view && view->viewport() == widget) {
        return view->visualRect(view->indexAt(at));
    }
    if (const auto tabs = qobject_cast<QTabBar *>(widget)) {
        return tabs->tabRect(tabs->tabAt(at));
    }
    if (const auto menu = qobject_cast<QMenu *>(widget)) {
        return menu->actionGeometry(menu->actionAt(at));
    }
    return widget->rect();
}

void Origin::tellToolTip()
{
    // larger things have tooltips for a spot in them, which is where the pointer is
    static constexpr int LargestHeight = 64;

    QWidget *widget = QApplication::widgetAt(QCursor::pos());
    if (!widget) {
        return;
    }
    const QRect rect = described(widget, widget->mapFromGlobal(QCursor::pos()));
    if (!rect.isEmpty() && rect.height() <= LargestHeight) {
        tell(rect.translated(widget->mapTo(widget->window(), QPoint())));
    }
}
}
