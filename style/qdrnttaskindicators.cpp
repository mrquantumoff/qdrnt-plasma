/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrnttaskindicators.h"

#include "qdrnt_logging.h"

#include <QCoreApplication>
#include <QEvent>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTimer>

namespace Qdrnt
{
static constexpr int ToolTipGap = 14;
static const char attachedProperty[] = "_qdrnt_indicator";

TaskIndicators::TaskIndicators(QObject *parent)
    : QObject(parent)
{
    qApp->installEventFilter(this);
}

bool TaskIndicators::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() == QEvent::Show && object->isWindowType()) {
        if (object->inherits("PanelView")) {
            if (auto window = qobject_cast<QQuickWindow *>(object)) {
                watch(window);
            }
        } else if (object->inherits("ToolTipDialog")) {
            // previews and tooltips float clear of the dock
            object->setProperty("margin", ToolTipGap);
        }
    }
    return false;
}

void TaskIndicators::watch(QQuickWindow *window)
{
    if (_windows.contains(window)) {
        return;
    }
    _windows.insert(window);
    connect(window, &QObject::destroyed, this, [this](QObject *object) {
        _windows.remove(object);
    });

    // applets load after the panel shows, and can be added any time. A panel that
    // changed draws a frame, so an idle one costs nothing
    auto timer = new QTimer(window);
    timer->setSingleShot(true);
    timer->setInterval(1000);
    connect(timer, &QTimer::timeout, this, [this, window] {
        scan(window->contentItem());
    });
    connect(window, &QQuickWindow::afterAnimating, timer, [timer] {
        if (!timer->isActive()) {
            timer->start();
        }
    });
}

void TaskIndicators::scan(QQuickItem *item)
{
    if (item->inherits("KSvg::FrameSvgItem")) {
        // the cell's frame; the task manager's other frames have no basePrefix
        if (item->property("basePrefix").isValid() && item->property("imagePath").toString() == QLatin1String("widgets/tasks")) {
            attach(item);
        }
        return;
    }
    const auto children = item->childItems();
    for (auto child : children) {
        scan(child);
    }
}

void TaskIndicators::attach(QQuickItem *frame)
{
    if (frame->property(attachedProperty).toBool()) {
        return;
    }
    const auto engine = qmlEngine(frame);
    if (!engine) {
        return;
    }
    frame->setProperty(attachedProperty, true);

    const auto cell = frame->parentItem();
    const auto list = cell ? cell->parentItem() : nullptr;
    if (!list) {
        return;
    }

    if (!_indicator || _indicator->engine() != engine) {
        delete _indicator;
        delete _pointer;
        _indicator = new QQmlComponent(engine, QUrl(QStringLiteral("qrc:/qdrnt/TaskIndicator.qml")), QQmlComponent::PreferSynchronous, this);
        _pointer = new QQmlComponent(engine, QUrl(QStringLiteral("qrc:/qdrnt/DockPointer.qml")), QQmlComponent::PreferSynchronous, this);
    }

    if (!_lists.contains(list)) {
        // one for all cells, which magnify by their distance to it
        const auto pointer = _pointer->createWithInitialProperties({{QStringLiteral("parent"), QVariant::fromValue(list)}}, qmlContext(list));
        if (!pointer) {
            qCWarning(QDRNT) << "no dock pointer:" << _pointer->errorString();
            return;
        }
        pointer->setParent(list);
        _lists.insert(list, pointer);
        connect(list, &QObject::destroyed, this, [this](QObject *gone) {
            _lists.remove(gone);
        });
        // new apps get theirs at once, not at the next scan
        connect(
            list,
            &QQuickItem::childrenChanged,
            this,
            [this, list] {
                scan(list);
            },
            Qt::QueuedConnection);
    }

    const auto object = _indicator->createWithInitialProperties({{QStringLiteral("frame"), QVariant::fromValue(frame)},
                                                                 {QStringLiteral("pointer"), QVariant::fromValue(_lists.value(list))}},
                                                                qmlContext(frame));
    const auto indicator = qobject_cast<QQuickItem *>(object);
    if (!indicator) {
        qCWarning(QDRNT) << "no task indicator:" << _indicator->errorString();
        delete object;
        return;
    }
    indicator->setParent(frame);
    indicator->setParentItem(frame);
}
}
