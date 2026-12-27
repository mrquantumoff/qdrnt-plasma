/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrntlastframe.h"

#include <QBackingStore>

namespace Qdrnt
{
QPixmap lastFrame(const QWidget *widget, const QRect &part)
{
    const auto store = widget->backingStore();
    // nothing painted yet
    if (!store || store->size().isEmpty()) {
        return QPixmap();
    }
    const qreal ratio = widget->devicePixelRatio();
    const QPoint at = (QPointF(widget->mapTo(widget->window(), part.topLeft())) * ratio).toPoint();
    const QRect pixels(at, (QSizeF(part.size()) * ratio).toSize());

    QPixmap out;
    // the device is only there while the store is painted, and this paints nothing
    store->beginPaint(QRegion());
    const auto device = store->paintDevice();
    if (device && device->devType() == QInternal::Image) {
        const auto &window = static_cast<const QImage &>(*device);
        if (!pixels.isEmpty() && window.rect().contains(pixels)) {
            out = QPixmap::fromImage(window.copy(pixels));
        }
    }
    store->endPaint();
    out.setDevicePixelRatio(ratio);
    return out;
}
}
