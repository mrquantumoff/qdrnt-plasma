/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "apps.h"

#include <effect/effecthandler.h>
#include <virtualdesktops.h>
#include <window.h>
#include <workspace.h>

#include <KApplicationTrader>
#include <KConfig>
#include <KConfigGroup>
#include <KIO/ApplicationLauncherJob>
#include <KService>
#include <KServiceAction>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QQmlContext>
#include <QQmlEngine>
#include <QSet>
#include <QTimer>
#include <QUrl>

#include <algorithm>
#include <chrono>
#include <optional>
#include <utility>

namespace Qdrnt
{
static QString contextName()
{
    return QStringLiteral("qdrntApps");
}

using namespace std::chrono_literals;

// an app that takes longer has had its window put somewhere else meanwhile
static constexpr auto patience = 20s;

static std::optional<KServiceAction> newWindow(const KService::Ptr &service)
{
    for (const KServiceAction &action : service->actions()) {
        if (action.name().remove(QLatin1Char('-')).compare(QLatin1String("newwindow"), Qt::CaseInsensitive) == 0) {
            return action;
        }
    }
    return std::nullopt;
}

static QVariantMap describe(const KService::Ptr &service)
{
    return {
        {QStringLiteral("id"), service->storageId()},
        {QStringLiteral("name"), service->name()},
        {QStringLiteral("icon"), service->icon()},
    };
}

//* an entry of the task manager's launchers: applications:, preferred: or a file, maybe with "[activities]\n" before it
static KService::Ptr launcher(const QString &entry)
{
    const QUrl url(entry.section(QLatin1Char('\n'), -1));
    if (url.scheme() == QLatin1String("applications")) {
        return KService::serviceByStorageId(url.path());
    }
    if (url.scheme() == QLatin1String("preferred")) {
        const bool browser = url.host() == QLatin1String("browser");
        return KApplicationTrader::preferredService(browser ? QStringLiteral("x-scheme-handler/https") : QStringLiteral("inode/directory"));
    }
    return url.isLocalFile() ? KService::serviceByDesktopPath(url.toLocalFile()) : KService::Ptr();
}

Apps::Apps()
{
    KWin::effects->qmlEngine()->rootContext()->setContextProperty(contextName(), this);
    connect(KWin::workspace(), &KWin::Workspace::windowAdded, this, &Apps::place);
}

Apps::~Apps()
{
    KWin::effects->qmlEngine()->rootContext()->setContextProperty(contextName(), nullptr);
}

QVariantList Apps::pinned() const
{
    const KConfig plasma(QStringLiteral("plasma-org.kde.plasma.desktop-appletsrc"), KConfig::SimpleConfig);
    const KConfigGroup containments(&plasma, QStringLiteral("Containments"));
    QVariantList pinned;
    QSet<QString> seen;
    for (const QString &containment : containments.groupList()) {
        const KConfigGroup applets = containments.group(containment).group(QStringLiteral("Applets"));
        for (const QString &applet : applets.groupList()) {
            const KConfigGroup general = applets.group(applet).group(QStringLiteral("Configuration")).group(QStringLiteral("General"));
            for (const QString &entry : general.readEntry("launchers", QStringList())) {
                const KService::Ptr service = launcher(entry);
                if (service && !seen.contains(service->storageId())) {
                    seen.insert(service->storageId());
                    pinned.append(describe(service));
                }
            }
        }
    }
    return pinned;
}

QString Apps::launcherIcon() const
{
    const KConfig plasma(QStringLiteral("plasma-org.kde.plasma.desktop-appletsrc"), KConfig::SimpleConfig);
    const KConfigGroup containments(&plasma, QStringLiteral("Containments"));
    for (const QString &containment : containments.groupList()) {
        const KConfigGroup applets = containments.group(containment).group(QStringLiteral("Applets"));
        QString icon;
        bool isDock = false;
        for (const QString &name : applets.groupList()) {
            const KConfigGroup applet = applets.group(name);
            const QString plugin = applet.readEntry("plugin");
            if (plugin == QLatin1String("org.kde.plasma.icontasks") || plugin == QLatin1String("org.kde.plasma.taskmanager")) {
                isDock = true;
            } else if (plugin == QLatin1String("org.kde.plasma.kickoff") || plugin == QLatin1String("org.kde.plasma.kicker")
                       || plugin == QLatin1String("org.kde.plasma.kickerdash")) {
                const KConfigGroup general = applet.group(QStringLiteral("Configuration")).group(QStringLiteral("General"));
                if (general.readEntry("useCustomButtonImage", false)) {
                    icon = general.readEntry("customButtonImage");
                }
                if (icon.isEmpty()) {
                    icon = general.readEntry("icon", QStringLiteral("start-here-kde-symbolic"));
                }
            }
        }
        if (isDock && !icon.isEmpty()) {
            return icon;
        }
    }
    return QString();
}

void Apps::openLauncher()
{
    m_launcherWanted = true;
}

void Apps::overviewClosed()
{
    if (!std::exchange(m_launcherWanted, false)) {
        return;
    }
    // Plasma gets the keyboard back from the overview now, and would take that for a click
    // outside of a menu that is already open
    QTimer::singleShot(150ms, this, [] {
        QDBusConnection::sessionBus().asyncCall(QDBusMessage::createMethodCall(QStringLiteral("org.kde.plasmashell"),
                                                                               QStringLiteral("/PlasmaShell"),
                                                                               QStringLiteral("org.kde.PlasmaShell"),
                                                                               QStringLiteral("activateLauncherMenu")));
    });
}

QVariant Apps::find(const QString &desktopFileName) const
{
    const KService::Ptr service = desktopFileName.isEmpty() ? KService::Ptr() : KService::serviceByStorageId(desktopFileName);
    return service ? QVariant(describe(service)) : QVariant();
}

void Apps::launch(const QString &id)
{
    if (const KService::Ptr service = KService::serviceByStorageId(id)) {
        auto *job = new KIO::ApplicationLauncherJob(service);
        job->start();
    }
}

bool Apps::opensAnother(const QString &id) const
{
    const KService::Ptr service = KService::serviceByStorageId(id);
    return service
        && (newWindow(service)
            || !(service->property<bool>(QStringLiteral("SingleMainWindow")) || service->property<bool>(QStringLiteral("X-GNOME-SingleWindow"))));
}

void Apps::launchOn(const QString &id, KWin::VirtualDesktop *desktop)
{
    const KService::Ptr service = KService::serviceByStorageId(id);
    if (!service || !desktop) {
        return;
    }
    const std::optional<KServiceAction> action = newWindow(service);
    auto *job = action ? new KIO::ApplicationLauncherJob(*action) : new KIO::ApplicationLauncherJob(service);
    Awaited awaited{.id = service->storageId(), .desktop = desktop->id(), .pids = {}, .since = {}};
    awaited.since.start();
    m_awaited.push_back(awaited);
    connect(job, &KJob::result, this, [this, job, id = awaited.id] {
        // the newest one of this app is the one that was just started
        const auto it = std::find_if(m_awaited.rbegin(), m_awaited.rend(), [&id](const Awaited &awaited) {
            return awaited.id == id && awaited.pids.isEmpty();
        });
        if (it == m_awaited.rend()) {
            return;
        }
        if (job->error()) {
            m_awaited.erase(std::next(it).base());
        } else {
            it->pids = job->pids();
        }
    });
    job->start();
}

void Apps::place(KWin::Window *window)
{
    std::erase_if(m_awaited, [](const Awaited &awaited) {
        return awaited.since.durationElapsed() > patience;
    });
    if (m_awaited.empty() || !window->isNormalWindow()) {
        return;
    }
    const QString id = find(window->desktopFileName()).toMap().value(QStringLiteral("id")).toString();
    const auto it = std::find_if(m_awaited.begin(), m_awaited.end(), [&](const Awaited &awaited) {
        return awaited.id == id || awaited.pids.contains(window->pid());
    });
    if (it == m_awaited.end()) {
        return;
    }
    KWin::VirtualDesktop *desktop = KWin::VirtualDesktopManager::self()->desktopForId(it->desktop);
    m_awaited.erase(it);
    if (desktop) {
        window->setDesktops({desktop});
    }
}
}

#include "moc_apps.cpp"
