/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "takeover.h"

#include "effect/effecthandler.h"
#include "wayland/slide.h"

#include <KConfigGroup>

#include <QCoreApplication>
#include <QTimer>

namespace KWin
{
static bool isReplaced(const QString &name)
{
    static const QStringList replaced{
        QStringLiteral("scale"),
        QStringLiteral("glide"),
        QStringLiteral("sheet"),
        QStringLiteral("fade"),
        QStringLiteral("fallapart"),
        QStringLiteral("fadingpopups"),
        QStringLiteral("slidingpopups"),
        QStringLiteral("squash"),
        QStringLiteral("magiclamp"),
        QStringLiteral("maximize"),
        QStringLiteral("qdrnt-spring"),
    };
    // kinetic_*: the third-party variants of the same effects
    return replaced.contains(name) || name.startsWith(QLatin1String("kinetic_"));
}

Takeover::Takeover()
{
    // KWin has no public signal for this, but the loader announces every effect:
    // at startup, on a reconfigure, and when it is switched on in System Settings.
    for (QObject *loader : effects->children()) {
        if (loader->inherits("KWin::AbstractEffectLoader")) {
            connect(loader, SIGNAL(effectLoaded(KWin::Effect *, QString)), this, SLOT(loaded(KWin::Effect *, QString)));
        }
    }
    // not from here: the loader is still busy with us
    QTimer::singleShot(0, this, [this] {
        const QStringList names = effects->loadedEffects();
        for (const QString &name : names) {
            if (isReplaced(name)) {
                unload(name);
            }
        }
        offerSlide();
    });
}

Takeover::~Takeover()
{
    if (m_slide) {
        m_slide->remove();
    }
    QTimer::singleShot(0, effects, [names = m_unloaded] {
        // the user may have turned them off since; these are off unless turned on
        static const QStringList optional{
            QStringLiteral("glide"),
            QStringLiteral("sheet"),
            QStringLiteral("fade"),
            QStringLiteral("fallapart"),
            QStringLiteral("magiclamp"),
        };
        const KConfigGroup plugins(effects->config(), QStringLiteral("Plugins"));
        for (const QString &name : names) {
            if (plugins.readEntry(name + QLatin1String("Enabled"), !optional.contains(name))) {
                effects->loadEffect(name);
            }
        }
    });
}

void Takeover::loaded(Effect *, const QString &name)
{
    if (isReplaced(name)) {
        QTimer::singleShot(0, this, [this, name] {
            unload(name);
            if (name == QLatin1String("slidingpopups")) {
                offerSlide();
            }
        });
    }
}

void Takeover::unload(const QString &name)
{
    effects->unloadEffect(name);
    if (!m_unloaded.contains(name)) {
        m_unloaded << name;
    }
}

// Plasma only tells which edge a popup belongs to while somebody offers this
// global. slidingpopups takes its own away a second after it was unloaded, and
// clients miss a new one that comes before that.
void Takeover::offerSlide()
{
    if (m_slide) {
        m_slide->remove();
        m_slide = nullptr;
    }
    if (auto theirs = qApp->findChild<SlideManagerInterface *>()) {
        connect(theirs, &QObject::destroyed, this, &Takeover::offerSlide, Qt::UniqueConnection);
    } else {
        m_slide = new SlideManagerInterface(effects->waylandDisplay());
    }
}
}

#include "moc_takeover.cpp"
