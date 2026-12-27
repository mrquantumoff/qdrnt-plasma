/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "qdrntbaseengine.h"

#include <QSet>

class QAbstractScrollArea;

namespace Qdrnt
{
//* Dolphin's folders push each other out like the pages of a stacked widget, its breadcrumb fades, and its files move on springs
/**
Needs no headers of Dolphin's, only the names of its classes and signals. Where
these have changed, nothing is animated.
*/
class DolphinMotion : public BaseEngine
{
    Q_OBJECT

public:
    using BaseEngine::BaseEngine;

    //* takes KItemListContainers
    void registerWidget(QAbstractScrollArea *area);

    //* takes KUrlNavigators, which file dialogs have too
    void registerBreadcrumb(QWidget *bar);

public Q_SLOTS:
    bool unregisterWidget(QObject *object) override
    {
        return _areas.remove(object);
    }

private:
    QSet<QObject *> _areas; // and breadcrumbs
};
}
