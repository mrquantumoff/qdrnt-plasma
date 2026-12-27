/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrntseethrough.h"

#include <private/qwidget_p.h>

namespace Qdrnt
{
//* what QWidgetPrivate::setOpaque() does. Calling it would tie the plugin to one patch release of Qt
static void setOpaque(QWidget *widget, bool opaque)
{
    QWidgetPrivate::get(widget)->isOpaque = opaque;
    for (; widget; widget = widget->isWindow() ? nullptr : widget->parentWidget()) {
        QWidgetPrivate::get(widget)->dirtyOpaqueChildren = true;
    }
}

void SeeThrough::begin(QWidget *widget)
{
    // the layout of private classes is only known for the Qt this was built with
    if (qstrcmp(qVersion(), QT_VERSION_STR) != 0) {
        return;
    }
    const auto children = widget->findChildren<QWidget *>();
    for (auto child : children) {
        if (QWidgetPrivate::get(child)->isOpaque) {
            setOpaque(child, false);
            _opaque.push_back(child);
        }
    }
}

void SeeThrough::end()
{
    for (const auto &widget : _opaque) {
        if (widget) {
            setOpaque(widget, true);
        }
    }
    _opaque.clear();
}
}
