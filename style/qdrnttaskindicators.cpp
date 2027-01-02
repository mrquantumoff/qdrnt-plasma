/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrnttaskindicators.h"

#include "qdrnt_logging.h"

#include <QCoreApplication>
#include <QEvent>
#include <QMouseEvent>
#include <QPointingDevice>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTimer>
#include <QtMath>

namespace Qdrnt
{
static constexpr int ToolTipGap = 14;
static constexpr int IconGap = 8;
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
            // one window for all, which moves from cell to cell
            if (_toolTip != object) {
                _toolTip = object;
                connect(object, SIGNAL(visualParentChanged()), this, SLOT(placeToolTip()));
            }
            placeToolTip();
        }
    } else if ((event->type() == QEvent::MouseMove || event->type() == QEvent::MouseButtonPress || event->type() == QEvent::Leave)
               && _windows.contains(object)) {
        point(object, event->type() == QEvent::Leave ? nullptr : static_cast<QMouseEvent *>(event));
    }
    return false;
}

void TaskIndicators::point(QObject *panel, const QMouseEvent *event)
{
    for (auto it = _lists.cbegin(); it != _lists.cend(); ++it) {
        const auto dock = it.value();
        if (dock->property("panel").value<QObject *>() != panel) {
            continue;
        }
        const auto list = qobject_cast<QQuickItem *>(it.key());
        const QPointF at = event ? list->mapFromScene(event->position()) : QPointF();
        // the whole height of the panel counts, also its edges around the list
        const bool over = event && at.x() >= 0 && at.x() < list->width();
        if (over) {
            dock->setProperty("at", at.x());
        }
        if (event) {
            dock->setProperty("across", at.y());
            dock->setProperty("spot", event->position());
        }
        dock->setProperty("lit", over && event->pointingDevice()->type() != QInputDevice::DeviceType::TouchScreen);
        dock->setProperty("hovered", over);
        if (over && event->type() == QEvent::MouseButtonPress && event->button() == Qt::LeftButton) {
            QMetaObject::invokeMethod(dock, "clicked");
        }
    }
}

void TaskIndicators::placeToolTip()
{
    if (!_toolTip) {
        return;
    }
    // previews and tooltips float clear of the dock and its largest icon
    int gap = ToolTipGap;
    if (const auto cell = _toolTip->property("visualParent").value<QQuickItem *>()) {
        if (const auto dock = _lists.value(cell->parentItem())) {
            if (dock->property("magnifies").toBool()) {
                gap = qMax(gap, qCeil(dock->property("rise").toReal()) + IconGap);
            }
        }
    }
    _toolTip->setProperty("margin", gap);
}

void TaskIndicators::setMagnification(int percent)
{
    _zoom = percent / 100.0;
    for (auto dock : std::as_const(_lists)) {
        dock->setProperty("zoom", _zoom);
    }
    placeToolTip();
}

void TaskIndicators::setGlaze(bool enabled)
{
    _glaze = enabled;
    for (auto dock : std::as_const(_lists)) {
        dock->setProperty("glaze", enabled);
    }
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
        delete _dock;
        _indicator = new QQmlComponent(engine, QUrl(QStringLiteral("qrc:/qdrnt/TaskIndicator.qml")), QQmlComponent::PreferSynchronous, this);
        _dock = new QQmlComponent(engine, QUrl(QStringLiteral("qrc:/qdrnt/Dock.qml")), QQmlComponent::PreferSynchronous, this);
    }

    if (!_lists.contains(list)) {
        // one for all cells, which magnify by their distance to it
        const auto dock = _dock->createWithInitialProperties({{QStringLiteral("list"), QVariant::fromValue(list)},
                                                              {QStringLiteral("panel"), QVariant::fromValue<QObject *>(frame->window())},
                                                              {QStringLiteral("zoom"), _zoom},
                                                              {QStringLiteral("glaze"), _glaze}},
                                                             qmlContext(list));
        if (!dock) {
            qCWarning(QDRNT) << "no dock:" << _dock->errorString();
            return;
        }
        dock->setParent(list);
        if (const auto stage = dock->property("stage").value<QQuickWindow *>()) {
            stage->setParent(frame->window());
        }
        _lists.insert(list, dock);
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
                                                                 {QStringLiteral("dock"), QVariant::fromValue(_lists.value(list))}},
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
