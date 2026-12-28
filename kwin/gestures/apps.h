/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <QVariantList>

#include <vector>

namespace KWin
{
class VirtualDesktop;
class Window;
}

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
    //* the icon of the application launcher in the dock, the panel with a task manager; empty if it has none
    Q_INVOKABLE QString launcherIcon() const;
    //* opens the application launcher once the overview is gone, which would cover it
    Q_INVOKABLE void openLauncher();
    void overviewClosed();
    //* the app of a window, by the window's desktopFileName; null if there is none
    Q_INVOKABLE QVariant find(const QString &desktopFileName) const;
    Q_INVOKABLE void launch(const QString &id);
    //* opens a window of the app on @p desktop
    Q_INVOKABLE void launchOn(const QString &id, KWin::VirtualDesktop *desktop);
    //* whether the app takes another window when it already has one
    Q_INVOKABLE bool opensAnother(const QString &id) const;

private:
    void place(KWin::Window *window);

    //* an app whose window is to come to a desktop
    struct Awaited
    {
        QString id;
        QString desktop;
        QList<qint64> pids;
        QElapsedTimer since;
    };
    std::vector<Awaited> m_awaited;
    bool m_launcherWanted = false;
};
}
