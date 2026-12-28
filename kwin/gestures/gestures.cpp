/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "desktops.h"
#include "fingers.h"
#include "apps.h"
#include "overview.h"

#include <effect/effect.h>
#include <effect/effecthandler.h>
#include <scene/scene.h>

namespace Qdrnt
{
/** The gestures of docs/motion.md, on KWin's own slide and overview effects. */
class Gestures : public KWin::Effect
{
    Q_OBJECT

public:
    Gestures()
        : m_overview(m_fingers)
        , m_desktops(m_fingers, m_overview)
    {
        // when it was not there yet
        connect(KWin::effects, &KWin::EffectsHandler::activeFullScreenEffectChanged, &m_overview, &Overview::attach, Qt::QueuedConnection);
        QMetaObject::invokeMethod(&m_overview, &Overview::attach, Qt::QueuedConnection);
        connect(&m_overview, &Overview::closed, &m_apps, &Apps::overviewClosed);
    }

    void reconfigure(ReconfigureFlags) override
    {
        m_overview.attach();
    }

    bool isActive() const override
    {
        return m_overview.isActive() || m_desktops.isActive();
    }

    int requestedEffectChainPosition() const override
    {
        return 1; // what they draw in this frame is decided before them: slide is at 50, overview at 70
    }

    void prePaintScreen(KWin::ScreenPrePaintData &data) override
    {
        const auto time = data.view->nextPresentationTimestamp();
        m_overview.step(time);
        m_desktops.step(data.screen, time);
        m_overview.publish();
        KWin::effects->prePaintScreen(data);
    }

    void postPaintScreen() override
    {
        KWin::effects->addRepaintFull();
        KWin::effects->postPaintScreen();
    }

private:
    Apps m_apps;
    Fingers m_fingers;
    Overview m_overview;
    Desktops m_desktops;
};

KWIN_EFFECT_FACTORY_SUPPORTED(Gestures, "metadata.json", return KWin::effects->animationsSupported();)
}

#include "gestures.moc"
