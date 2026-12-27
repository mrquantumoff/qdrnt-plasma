/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "apps.h"

#include <effect/effecthandler.h>

#include <KApplicationTrader>
#include <KConfig>
#include <KConfigGroup>
#include <KIO/ApplicationLauncherJob>
#include <KService>
#include <KSycoca>

#include <QCollator>
#include <QQmlContext>
#include <QQmlEngine>
#include <QSet>
#include <QUrl>

#include <algorithm>

namespace Qdrnt
{
static QString contextName()
{
    return QStringLiteral("qdrntApps");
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
    connect(KSycoca::self(), &KSycoca::databaseChanged, this, [this] {
        m_all.reset();
        Q_EMIT changed();
    });
}

Apps::~Apps()
{
    KWin::effects->qmlEngine()->rootContext()->setContextProperty(contextName(), nullptr);
}

QVariantList Apps::all()
{
    if (!m_all) {
        KService::List services = KApplicationTrader::query([](const KService::Ptr &service) {
            return !service->noDisplay();
        });
        QCollator byName;
        byName.setCaseSensitivity(Qt::CaseInsensitive);
        std::ranges::sort(services, [&byName](const KService::Ptr &a, const KService::Ptr &b) {
            return byName.compare(a->name(), b->name()) < 0;
        });
        m_all.emplace();
        for (const KService::Ptr &service : std::as_const(services)) {
            m_all->append(describe(service));
        }
    }
    return *m_all;
}

QString Apps::launcherIcon() const
{
    const KConfig plasma(QStringLiteral("plasma-org.kde.plasma.desktop-appletsrc"), KConfig::SimpleConfig);
    const KConfigGroup containments(&plasma, QStringLiteral("Containments"));
    QString icon;
    for (const QString &containment : containments.groupList()) {
        const KConfigGroup applets = containments.group(containment).group(QStringLiteral("Applets"));
        QString own;
        bool isDock = false;
        for (const QString &name : applets.groupList()) {
            const KConfigGroup applet = applets.group(name);
            const QString plugin = applet.readEntry("plugin");
            if (plugin == QLatin1String("org.kde.plasma.icontasks") || plugin == QLatin1String("org.kde.plasma.taskmanager")) {
                isDock = true;
            } else if (plugin == QLatin1String("org.kde.plasma.kickoff") || plugin == QLatin1String("org.kde.plasma.kicker") || plugin == QLatin1String("org.kde.plasma.kickerdash")) {
                own = applet.group(QStringLiteral("Configuration")).group(QStringLiteral("General")).readEntry("icon", QStringLiteral("start-here-kde-symbolic"));
            }
        }
        if (!own.isEmpty() && isDock) {
            return own;
        }
        if (icon.isEmpty()) {
            icon = own;
        }
    }
    return icon;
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

QVariant Apps::find(const QString &desktopFileName) const
{
    const KService::Ptr service = desktopFileName.isEmpty() ? KService::Ptr() : KService::serviceByStorageId(desktopFileName);
    return service ? QVariant(describe(service)) : QVariant();
}

void Apps::launch(const QString &id) const
{
    if (const KService::Ptr service = KService::serviceByStorageId(id)) {
        auto *job = new KIO::ApplicationLauncherJob(service);
        job->start();
    }
}
}

#include "moc_apps.cpp"
