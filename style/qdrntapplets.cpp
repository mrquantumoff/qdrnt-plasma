/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrntapplets.h"

#include "qdrnt_logging.h"

#include <QCoreApplication>
#include <QEvent>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlProperty>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTimer>
#include <QVarLengthArray>

#include <private/qquickitem_p.h>
#include <private/qquickwindow_p.h>

namespace Qdrnt
{
static const char dressedProperty[] = "_qdrnt_dressed";

//* px between two tiles of the launcher. With more, names of one word do not fit
static constexpr qreal TileGap = 16;

Applets::Applets(QObject *parent)
    : QObject(parent)
{
    qApp->installEventFilter(this);
}

bool Applets::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() == QEvent::Show && object->isWindowType()
        && (object->inherits("PlasmaQuick::AppletPopup") || object->inherits("PlasmaQuick::ContainmentView"))
        && !object->inherits("PanelView")) {
        if (const auto window = qobject_cast<QQuickWindow *>(object)) {
            watch(window);
        }
    }
    return false;
}

void Applets::watch(QQuickWindow *window)
{
    if (_windows.contains(window)) {
        return;
    }
    _windows.insert(window);
    connect(window, &QObject::destroyed, this, [this, window] {
        _windows.remove(window);
    });
    scan(window->contentItem());

    // the list of new items is private to Qt, so this needs the very Qt it was built with
    const bool same = qstrcmp(qVersion(), QT_VERSION_STR) == 0;
    QTimer *timer = nullptr;
    if (!same) {
        timer = new QTimer(window);
        timer->setSingleShot(true);
        timer->setInterval(500);
        connect(timer, &QTimer::timeout, this, [this, window] {
            scan(window->contentItem());
        });
    }
    connect(window, &QQuickWindow::afterAnimating, this, [this, window, timer] {
        if (!timer) {
            collect(window);
        } else if (!timer->isActive()) {
            timer->start();
        }
    });
}

void Applets::collect(QQuickWindow *window)
{
    QVarLengthArray<QQuickItem *, 32> entered;
    for (auto item = QQuickWindowPrivate::get(window)->dirtyItemList; item; item = QQuickItemPrivate::get(item)->nextDirtyItem) {
        if (QQuickItemPrivate::get(item)->dirtyAttributes & QQuickItemPrivate::Window) {
            entered.append(item);
        }
    }
    for (const auto item : entered) {
        consider(item);
    }
}

void Applets::scan(QQuickItem *item)
{
    consider(item);
    const auto children = item->childItems();
    for (const auto child : children) {
        scan(child);
    }
}

void Applets::consider(QQuickItem *item)
{
    if (const QString name = item->objectName(); name.startsWith(QLatin1String("calendarCell-"))) {
        dress(item->parentItem(), QStringLiteral("Calendar"), QStringLiteral("grid"));
        return;
    }
    if (item->inherits("QQuickText") && item->property("level").isValid() && titles(item)) {
        dress(item, QStringLiteral("Title"), QStringLiteral("title"));
        return;
    }
    if (item->inherits("QQuickShaderEffect") && item->property("scaleFactor").isValid()) {
        dress(item, QStringLiteral("Cover"), QStringLiteral("wash"));
        return;
    }
    if (!qstrncmp(item->metaObject()->className(), "PlasmoidPopupsContainer", 23)) {
        overlook(item);
        return;
    }
    if (item->inherits("QQuickItemDelegate") && item->property("dragIconItem").value<QQuickItem *>()) {
        separate(item);
    }
}

void Applets::separate(QQuickItem *tile)
{
    const auto content = tile->parentItem();
    const auto view = content ? content->parentItem() : nullptr;
    if (!view || !view->inherits("QQuickGridView") || tile->property(dressedProperty).toBool()) {
        return;
    }
    tile->setProperty(dressedProperty, true);
    // its rows make room for that, but not its columns, or there would be fewer
    if (!view->property(dressedProperty).toBool()) {
        view->setProperty(dressedProperty, true);
        QQmlProperty::write(view, QStringLiteral("cellHeight"), view->property("cellHeight").toReal() + TileGap);
    }
    for (const auto side : {"left", "right", "top", "bottom"}) {
        const QByteArray padding = QByteArray(side) + "Padding";
        QQmlProperty::write(tile, QLatin1String(side) + QLatin1String("Inset"), TileGap / 2);
        QQmlProperty::write(tile, QString::fromLatin1(padding), tile->property(padding.constData()).toReal() + TileGap / 2);
    }
}

bool Applets::titles(QQuickItem *item) const
{
    if (item->objectName() == QLatin1String("monthHeader")) {
        return true;
    }
    for (auto parent = item->parentItem(); parent; parent = parent->parentItem()) {
        if (parent->inherits("QQuickToolBar") && parent->property("enabledBorders").isValid()) {
            return true;
        }
        // the system tray has the name of the open applet next to its heading instead of in it
        if (!qstrncmp(parent->metaObject()->className(), "PlasmoidPopupsContainer", 23)) {
            return false;
        }
        if (parent->property("plasmoidContainer").isValid()) {
            return true;
        }
    }
    return false;
}

void Applets::dress(QQuickItem *item, const QString &file, const QString &property)
{
    if (!item || item->property(dressedProperty).toBool()) {
        return;
    }
    item->setProperty(dressedProperty, true);
    QMetaObject::invokeMethod(
        this,
        [this, item = QPointer(item), file, property] {
            if (item) {
                // next to it: a Grid would give it a place of its own
                create(file, item->parentItem(), item, {{property, QVariant::fromValue(item.data())}});
            }
        },
        Qt::QueuedConnection);
}

void Applets::overlook(QQuickItem *container)
{
    if (container->property(dressedProperty).toBool()) {
        return;
    }
    container->setProperty(dressedProperty, true);
    QMetaObject::invokeMethod(
        this,
        [this, container = QPointer(container)] {
            const auto column = container ? container->parentItem() : nullptr;
            if (!column || !column->inherits("QQuickColumnLayout")) {
                return;
            }
            // the heading, the grid of icons, and the applets
            QQuickItem *grid = nullptr;
            const auto children = column->childItems();
            for (const auto child : children) {
                const auto view = child->property("layout").value<QQuickItem *>();
                if (view && view->property("itemCount").isValid()) {
                    grid = child;
                }
            }
            if (!grid) {
                return;
            }
            const auto overview = qobject_cast<QQuickItem *>(create(QStringLiteral("TrayOverview"),
                                                                    column,
                                                                    container,
                                                                    {{QStringLiteral("view"), QVariant::fromValue(container.data())}, {QStringLiteral("grid"), QVariant::fromValue(grid)}}));
            if (overview) {
                overview->stackBefore(grid);
            }
        },
        Qt::QueuedConnection);
}

QObject *Applets::create(const QString &file, QQuickItem *parent, QQuickItem *from, const QVariantMap &properties)
{
    const auto engine = qmlEngine(from);
    if (!engine) {
        return nullptr;
    }
    auto &component = _components[file];
    if (!component || component->engine() != engine) {
        delete component;
        component = new QQmlComponent(engine, QUrl(QStringLiteral("qrc:/qdrnt/%1.qml").arg(file)), QQmlComponent::PreferSynchronous, this);
    }
    const auto object = component->createWithInitialProperties(properties);
    if (!object) {
        qCWarning(QDRNT) << "no" << file << component->errorString();
        return nullptr;
    }
    object->setParent(parent);
    if (const auto item = qobject_cast<QQuickItem *>(object)) {
        item->setParentItem(parent);
    }
    return object;
}
}
