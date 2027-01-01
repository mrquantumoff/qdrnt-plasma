/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrntfolders.h"

#include "qdrnt_logging.h"

#include <QCoreApplication>
#include <QEvent>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTimer>
#include <QVarLengthArray>

#include <private/qquickitem_p.h>
#include <private/qquickwindow_p.h>

#include <algorithm>
#include <cstring>

namespace Qdrnt
{
static const char adoptedProperty[] = "_qdrnt_folder";
static const char overviewProperty[] = "_qdrnt_overview";

//* space that a heading may have below its tabs. They end where the body begins, so it goes
static constexpr qreal Slack = 16;

Folders::Folders(QObject *parent)
    : QObject(parent)
{
    qApp->installEventFilter(this);
}

bool Folders::eventFilter(QObject *object, QEvent *event)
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

void Folders::watch(QQuickWindow *window)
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
        place(window);
    });
}

void Folders::collect(QQuickWindow *window)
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

void Folders::scan(QQuickItem *item)
{
    consider(item);
    const auto children = item->childItems();
    for (const auto child : children) {
        scan(child);
    }
}

void Folders::consider(QQuickItem *item)
{
    if (const QString name = item->objectName(); name.startsWith(QLatin1String("calendarCell-"))) {
        dress(item->parentItem(), QStringLiteral("Calendar"), QStringLiteral("grid"));
        return;
    }
    if (item->inherits("QQuickText") && item->property("level").isValid() && titles(item)) {
        dress(item, QStringLiteral("Title"), QStringLiteral("title"));
        return;
    }
    if (!qstrncmp(item->metaObject()->className(), "PlasmoidPopupsContainer", 23)) {
        overlook(item);
        return;
    }
    const bool tabBar = item->inherits("QQuickTabBar");
    if (!tabBar && !(item->inherits("QQuickToolBar") && item->property("enabledBorders").isValid())) {
        return;
    }
    // not while a frame is put together
    QMetaObject::invokeMethod(
        this,
        [this, item = QPointer(item), tabBar] {
            if (item) {
                add(item, tabBar);
            }
        },
        Qt::QueuedConnection);
}

bool Folders::titles(QQuickItem *item) const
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

void Folders::dress(QQuickItem *item, const QString &file, const QString &property)
{
    if (!item || item->property(adoptedProperty).toBool()) {
        return;
    }
    item->setProperty(adoptedProperty, true);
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

void Folders::overlook(QQuickItem *container)
{
    if (container->property(adoptedProperty).toBool()) {
        return;
    }
    container->setProperty(adoptedProperty, true);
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
                container->setProperty(overviewProperty, QVariant::fromValue(overview));
            }
        },
        Qt::QueuedConnection);
}

QQuickItem *Folders::surfaceOf(QQuickItem *item) const
{
    for (auto parent = item->parentItem(); parent; parent = parent->parentItem()) {
        if (parent->inherits("AppletContainer")) {
            return parent->property("background").value<QQuickItem *>();
        }
    }
    if (const auto window = item->window(); window && window->inherits("PlasmaQuick::AppletPopup")) {
        const auto children = window->contentItem()->childItems();
        for (const auto child : children) {
            if (child->inherits("PlasmaQuick::DialogBackground")) {
                return child;
            }
        }
    }
    return nullptr;
}

void Folders::add(QQuickItem *item, bool tabBar)
{
    const auto background = surfaceOf(item);
    if (!background) {
        return;
    }
    // a widget on the desktop that gets larger shows what was in its popup until then, and the other way around
    auto it = _surfaces.find(background);
    if (it != _surfaces.end() && (tabBar ? it->tabBars : it->headings).contains(item)) {
        return;
    }
    for (auto &surface : _surfaces) {
        const auto moved = [item](const QPointer<QQuickItem> &other) {
            return !other || other == item;
        };
        surface.headings.removeIf(moved);
        surface.tabBars.removeIf(moved);
    }

    if (it == _surfaces.end()) {
        it = _surfaces.insert(background, {});
        connect(background, &QObject::destroyed, this, [this, background] {
            _surfaces.remove(background);
        });
        it->body = create(QStringLiteral("Body"), background, item, {{QStringLiteral("surface"), QVariant::fromValue(background)}});
    }
    (tabBar ? it->tabBars : it->headings).append(item);

    // the SVG of a tab has no say in its text
    if (tabBar && !item->property(adoptedProperty).toBool()) {
        item->setProperty(adoptedProperty, true);
        create(QStringLiteral("Tabs"), item, item, {{QStringLiteral("bar"), QVariant::fromValue(item)}});
    }
    if (const auto window = item->window()) {
        window->update();
    }
}

void Folders::place(QQuickWindow *window)
{
    for (auto it = _surfaces.begin(); it != _surfaces.end(); ++it) {
        if (it.key()->window() == window) {
            place(it.key(), *it);
        }
    }
}

void Folders::place(QQuickItem *background, Surface &surface)
{
    if (!surface.body) {
        return;
    }
    struct Band {
        qreal top;
        qreal bottom;
        bool footer;
    };
    const auto band = [background](QQuickItem *item) {
        const QRectF rect = item->mapRectToItem(background, QRectF(0, 0, item->width(), item->height()));
        return Band{rect.top(), rect.bottom(), item->property("position").toInt() == 1};
    };
    const auto seen = [background](const QPointer<QQuickItem> &item) {
        return item && item->window() == background->window() && item->isVisible() && item->height() > 0;
    };

    QVarLengthArray<Band, 8> headings;
    bool any = false;
    for (const auto &item : std::as_const(surface.headings)) {
        if (seen(item)) {
            any = true;
            // the system tray's own grid of icons is no text, and stays frost. What is above it is solid
            const auto owner = item->parentItem();
            const auto applets = owner ? owner->property("plasmoidContainer").value<QQuickItem *>() : nullptr;
            if (applets && !applets->isVisible()) {
                const auto overview = applets->property(overviewProperty).value<QQuickItem *>();
                const bool shown = overview && overview->isVisible() && overview->height() > 0;
                surface.body->setProperty("eased", shown);
                if (shown && item->property("position").toInt() != 1) {
                    surface.body->setProperty("from", qRound(band(item).bottom));
                    surface.body->setProperty("to", qRound(band(overview).bottom));
                }
                surface.body->setProperty("shown", shown);
                return;
            }
            headings.append(band(item));
        }
    }
    std::sort(headings.begin(), headings.end(), [](const Band &a, const Band &b) {
        return a.top < b.top;
    });

    const qreal height = background->height();
    qreal top = 0;
    qreal bottom = height;
    for (const auto &heading : headings) {
        if (!heading.footer && heading.top <= top + Slack) {
            top = std::max(top, heading.bottom);
        } else if (heading.footer && heading.bottom >= height - Slack) {
            bottom = std::min(bottom, heading.top);
        }
    }
    for (const auto &item : std::as_const(surface.tabBars)) {
        if (!seen(item)) {
            continue;
        }
        Band tabs = band(item);
        // Kickoff's current tab is larger than the bar
        const auto list = item->property("contentItem").value<QQuickItem *>();
        if (const auto current = list ? list->property("highlightItem").value<QQuickItem *>() : nullptr) {
            const QRectF rect = current->mapRectToItem(background, QRectF(0, 0, current->width(), current->height()));
            tabs.top = tabs.footer ? rect.top() : tabs.top;
            tabs.bottom = tabs.footer ? tabs.bottom : rect.bottom();
        }
        // the line around the body is the last one of the tabs
        if (!tabs.footer && (qAbs(top - tabs.bottom) <= Slack || (top == 0 && tabs.top < height / 3))) {
            top = tabs.bottom - 1;
            any = true;
        } else if (tabs.footer && (qAbs(tabs.top - bottom) <= Slack || (bottom == height && tabs.bottom > height * 2 / 3))) {
            bottom = tabs.top + 1;
            any = true;
        }
    }
    surface.body->setProperty("from", qRound(top));
    surface.body->setProperty("to", qRound(bottom));
    surface.body->setProperty("shown", any && bottom - top > 1);
}

QObject *Folders::create(const QString &file, QQuickItem *parent, QQuickItem *from, const QVariantMap &properties)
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
