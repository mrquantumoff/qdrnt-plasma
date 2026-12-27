/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QObject>
#include <QVariantList>

#include <optional>

namespace Qdrnt
{
//* the installed apps, for the overview. An app is {id, name, icon}, id is its desktop file
class Apps : public QObject
{
    Q_OBJECT
    //* those of the application menu, by name
    Q_PROPERTY(QVariantList all READ all NOTIFY changed)

public:
    Apps();
    ~Apps() override;

    QVariantList all();
    //* those pinned to Plasma's task managers, in their order
    Q_INVOKABLE QVariantList pinned() const;
    //* the icon of Plasma's application launcher, of the one beside a task manager if there are more; empty if there is none
    Q_INVOKABLE QString launcherIcon() const;
    //* the app of a window, by the window's desktopFileName; null if there is none
    Q_INVOKABLE QVariant find(const QString &desktopFileName) const;
    Q_INVOKABLE void launch(const QString &id) const;

Q_SIGNALS:
    void changed();

private:
    std::optional<QVariantList> m_all;
};
}
