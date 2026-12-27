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
    // Nothing painted yet. On Wayland the device is then a bad pointer, near null: its buffer comes with
    // the first paint. Not to be asked for with beginPaint(), which takes a buffer that is still empty
    if (!store || store->size().isEmpty()) {
        return QPixmap();
    }
    const auto device = store->paintDevice();
    if (quintptr(device) < 4096 || device->devType() != QInternal::Image) {
        return QPixmap();
    }
    const auto &window = static_cast<const QImage &>(*device);
    const qreal ratio = widget->devicePixelRatio();
    const QPoint at = (QPointF(widget->mapTo(widget->window(), part.topLeft())) * ratio).toPoint();
    const QRect pixels(at, (QSizeF(part.size()) * ratio).toSize());
    if (pixels.isEmpty() || !window.rect().contains(pixels)) {
        return QPixmap();
    }
    auto out = QPixmap::fromImage(window.copy(pixels));
    out.setDevicePixelRatio(ratio);
    return out;
}
}
