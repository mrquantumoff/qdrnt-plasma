/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QObject>
#include <QVariantList>

namespace Qdrnt
{
//* the installed apps, for the overview. An app is {id, name, icon}, id is its desktop file
class Apps : public QObject
{
    Q_OBJECT
public:
    Apps();
    ~Apps() override;

    //* those pinned to Plasma's task managers, in their order
    Q_INVOKABLE QVariantList pinned() const;
    //* the app of a window, by the window's desktopFileName; null if there is none
    Q_INVOKABLE QVariant find(const QString &desktopFileName) const;
    Q_INVOKABLE void launch(const QString &id) const;
};
}
