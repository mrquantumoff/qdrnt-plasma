/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "desktops.h"
#include "overview.h"

#include <core/output.h>
#include <effect/effecthandler.h>
#include <effect/effectwindow.h>
#include <virtualdesktops.h>

#include <QScopedValueRollback>

#include <algorithm>

using KWin::effects;
using KWin::EffectsHandler;
using KWin::EffectWindow;
using KWin::LogicalOutput;
using KWin::VirtualDesktop;

namespace Qdrnt
{
static bool isHorizontal(const QPointF &offset)
{
    return std::abs(offset.x()) > std::abs(offset.y());
}

static double along(const QPointF &offset)
{
    return isHorizontal(offset) ? offset.x() : offset.y();
}

Desktops::Desktops(const Fingers &fingers, const Overview &overview)
    : m_fingers(fingers)
    , m_overview(overview)
    , m_track(fingers)
{
    connect(effects, &EffectsHandler::desktopChanging, this, &Desktops::follow);
    connect(effects, &EffectsHandler::desktopChanged, this, &Desktops::change);
    connect(effects, &EffectsHandler::desktopChangingCancelled, this, &Desktops::cancel);
    connect(effects, &EffectsHandler::desktopGridSizeChanged, this, &Desktops::finish);
    connect(effects, &EffectsHandler::screenAdded, this, &Desktops::finish);
    connect(effects, &EffectsHandler::screenRemoved, this, &Desktops::finish);
    // or slide would take over for the last pixel
    connect(&overview, &Overview::closed, this, &Desktops::finish);
}

Desktops::~Desktops()
{
    finish();
}

//* whether something draws what this says
bool Desktops::drives() const
{
    if (effects->animationTimeFactor() <= 0) {
        return false;
    }
    if (m_overview.isRunning()) {
        return m_overview.followsDesktops();
    }
    const KWin::Effect *fullScreen = effects->activeFullScreenEffect();
    KWin::Effect *slide = effects->findEffect(QStringLiteral("slide"));
    return slide && (!fullScreen || fullScreen == slide);
}

//* whether there is a desktop beyond the edge; the overview draws none
bool Desktops::wraps() const
{
    return effects->optionRollOverDesktops() && !m_overview.isRunning();
}

void Desktops::follow(VirtualDesktop *current, const QPointF &offset, EffectWindow *with, LogicalOutput *output)
{
    if (m_ours) {
        return;
    }
    m_cancelled = false;
    m_offset = offset;
    m_track.add(along(offset), 0);
    if (!drives()) {
        return;
    }

    const QPointF origin = effects->desktopGridCoords(current);
    const auto [it, isNew] = m_screens.try_emplace(output);
    Screen &screen = it->second;
    if (!screen.held) {
        screen.held = true;
        screen.base = isNew ? QPointF() : screen.position() - origin;
    }
    screen.with = with;
    QPointF position = origin + screen.base + offset;
    if (!wraps()) {
        position.setX(std::clamp(position.x(), 0.0, effects->desktopGridWidth() - 1.0));
        position.setY(std::clamp(position.y(), 0.0, effects->desktopGridHeight() - 1.0));
    }
    screen.moveTo(position);
    effects->addRepaintFull();
}

void Desktops::change(VirtualDesktop *old, VirtualDesktop *current, EffectWindow *with, LogicalOutput *output)
{
    if (!drives()) {
        return;
    }
    const auto [it, isNew] = m_screens.try_emplace(output);
    if (isNew) {
        it->second.moveTo(effects->desktopGridCoords(old));
    }
    it->second.with = with;
    spring(it->second, current);
}

void Desktops::cancel()
{
    if (m_ours) {
        return;
    }
    // KWin also says this when the fingers turn around. With one finger more on a
    // touchscreen it says nothing after this, see step()
    m_cancelled = m_fingers.down();
    if (m_cancelled) {
        return;
    }
    const double speed = m_track.speed();
    if (std::abs(speed) >= FlickSpeed && speed * along(m_offset) > 0) {
        auto *manager = KWin::VirtualDesktopManager::self();
        const auto direction = isHorizontal(m_offset) ? (speed > 0 ? KWin::VirtualDesktopManager::Direction::Right : KWin::VirtualDesktopManager::Direction::Left)
                                                      : (speed > 0 ? KWin::VirtualDesktopManager::Direction::Down : KWin::VirtualDesktopManager::Direction::Up);
        VirtualDesktop *next = manager->inDirection(nullptr, direction, manager->isNavigationWrappingAround());
        if (manager->setCurrent(next)) {
            return;
        }
    }
    for (auto &[output, screen] : m_screens) {
        if (screen.held) {
            spring(screen, effects->currentDesktop(output));
        }
    }
}

void Desktops::spring(Screen &screen, VirtualDesktop *to)
{
    if (screen.held) {
        const double speed = m_track.speed();
        screen.x.velocity = isHorizontal(m_offset) ? speed : 0;
        screen.y.velocity = isHorizontal(m_offset) ? 0 : speed;
        screen.held = false;
    }
    const QPointF target = effects->desktopGridCoords(to);
    if (wraps()) {
        // the shorter way around
        const auto wrap = [](double &position, double target, int size) {
            if (std::abs(target - position) > size / 2.0) {
                position += position < target ? size : -size;
            }
        };
        wrap(screen.x.position, target.x(), effects->desktopGridWidth());
        wrap(screen.y.position, target.y(), effects->desktopGridHeight());
    }
    const double time = Motion::Screen.out * effects->animationTimeFactor();
    springTo(screen.x, target.x(), time);
    springTo(screen.y, target.y(), time);
    effects->addRepaintFull();
}

void Desktops::step(LogicalOutput *output, std::chrono::nanoseconds time)
{
    if (m_cancelled && !m_fingers.down()) {
        cancel();
    }
    const auto it = m_screens.find(output);
    if (it == m_screens.end()) {
        return;
    }
    Screen &screen = it->second;
    // the clock runs under the fingers too, or the first frame after them would stand still
    const double elapsed = screen.clock.tick(time);
    if (!screen.held) {
        screen.x.step(elapsed);
        screen.y.step(elapsed);
    }

    const QScopedValueRollback ours(m_ours, true);
    VirtualDesktop *current = effects->currentDesktop(output);
    // half a pixel
    const QSizeF size = output->geometryF().size();
    const bool settled = !screen.held && screen.x.settled(0.5 / size.width()) && screen.y.settled(0.5 / size.height());
    const QPointF offset = settled ? QPointF() : screen.position() - effects->desktopGridCoords(current);
    Q_EMIT effects->desktopChanging(current, offset, screen.with, output);
    if (settled) {
        m_screens.erase(it);
        if (m_screens.empty()) {
            // slide springs on from where it is: nowhere
            Q_EMIT effects->desktopChangingCancelled();
        }
    }
}

void Desktops::finish()
{
    if (!m_screens.empty()) {
        m_screens.clear();
        const QScopedValueRollback ours(m_ours, true);
        Q_EMIT effects->desktopChangingCancelled();
    }
}
}

#include "moc_desktops.cpp"
