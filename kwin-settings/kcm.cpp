/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "effectssettings.h"

#include <KPluginFactory>
#include <KQuickManagedConfigModule>

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

using namespace Qt::StringLiterals;

static const QStringList Effects{u"qdrnt_veil"_s, u"qdrnt_motion"_s, u"qdrnt_gestures"_s};

static QDBusPendingCall callKWin(const QString &method, const QVariant &argument)
{
    auto message = QDBusMessage::createMethodCall(u"org.kde.KWin"_s, u"/Effects"_s, u"org.kde.kwin.Effects"_s, method);
    message << argument;
    return QDBusConnection::sessionBus().asyncCall(message);
}

class EffectsModule : public KQuickManagedConfigModule
{
    Q_OBJECT
    Q_PROPERTY(EffectsSettings *settings READ settings CONSTANT)
    /** KWin can run the compiled effects: they are built for this version of it, and it draws with the graphics card. */
    Q_PROPERTY(bool supported READ supported NOTIFY supportedChanged)

public:
    EffectsModule(QObject *parent, const KPluginMetaData &metaData)
        : KQuickManagedConfigModule(parent, metaData)
        , m_settings(new EffectsSettings(this))
    {
        setButtons(Apply | Default);
    }

    EffectsSettings *settings() const
    {
        return m_settings;
    }

    bool supported() const
    {
        return m_supported;
    }

    void load() override
    {
        KQuickManagedConfigModule::load();
        auto watcher = new QDBusPendingCallWatcher(callKWin(u"areEffectsSupported"_s, Effects), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
            watcher->deleteLater();
            const QDBusPendingReply<QList<bool>> reply = *watcher;
            m_supported = !reply.isError() && !reply.value().contains(false);
            Q_EMIT supportedChanged();
        });
    }

    void save() override
    {
        m_settings->setMatteVeil(m_settings->veilEnabled());
        KQuickManagedConfigModule::save();
        const bool enabled[] = {m_settings->veilEnabled(), m_settings->motionEnabled(), m_settings->gesturesEnabled()};
        for (qsizetype i = 0; i < Effects.size(); ++i) {
            callKWin(enabled[i] ? u"loadEffect"_s : u"unloadEffect"_s, Effects[i]);
        }
        callKWin(u"reconfigureEffect"_s, Effects[0]);
        // last: it takes the veil away again if it is in force
        callKWin(u"reconfigureEffect"_s, u"qdrnt_matte"_s);
    }

Q_SIGNALS:
    void supportedChanged();

private:
    EffectsSettings *const m_settings;
    bool m_supported = true; // until KWin has answered
};

K_PLUGIN_CLASS_WITH_JSON(EffectsModule, "kcm_qdrnteffects.json")

#include "kcm.moc"
