/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "overview.h"

#include <core/output.h>
#include <effect/effecthandler.h>
#include <effect/effectwindow.h>
#include <effect/quickeffect.h>
#include <scene/backgroundeffectitem.h>
#include <scene/borderradius.h>
#include <scene/windowitem.h>
#include <wayland/surface.h>
#include <window.h>

#include <KConfigGroup>
#include <KSharedConfig>

#include <QCryptographicHash>
#include <QFile>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QScopedValueRollback>

#include <algorithm>
#include <array>
#include <cmath>

using KWin::effects;
using KWin::EffectTogglableState;
using KWin::EffectWindow;
using KWin::QuickSceneEffect;
using Status = KWin::EffectTogglableState::Status;

namespace Qdrnt
{
// the Main.qml that Overview.qml was made from, KWin 6.8.4
constexpr QByteArrayView DerivedFrom = "84ba37f08612302aa60bf4bd9b06bed354b4f007f88fb3726604b8d74da4691e";

static QString effectName()
{
    return QStringLiteral("overview");
}

static QString contextName()
{
    return QStringLiteral("qdrntOverview");
}

Overview::Overview(const Fingers &fingers)
    : m_track(fingers)
{
    effects->qmlEngine()->rootContext()->setContextProperty(contextName(), this);
}

Overview::~Overview()
{
    if (m_effect) {
        m_effect->setRunning(false);
        m_effect->setProperty(Motion::SceneVeil, QVariant());
        // loaded again it has its own view and its own rule for gestures
        const auto reload = [] {
            effects->unloadEffect(effectName());
            effects->loadEffect(effectName());
        };
        QMetaObject::invokeMethod(effects, reload, Qt::QueuedConnection);
    }
    effects->qmlEngine()->rootContext()->setContextProperty(contextName(), nullptr);
}

void Overview::attach()
{
    auto *effect = qobject_cast<QuickSceneEffect *>(effects->findEffect(effectName()));
    if (!effect || effect == m_effect) {
        return;
    }
    const auto states = effect->findChildren<EffectTogglableState *>(Qt::FindDirectChildrenOnly);
    if (states.size() != StateCount) {
        qWarning("qdrnt_gestures does not know this overview effect");
        return;
    }
    m_effect = effect;
    m_shutdown = effect->findChild<QTimer *>(Qt::FindDirectChildrenOnly);
    m_ownView = false;
    for (int i = 0; i < StateCount; ++i) {
        const auto state = State(i);
        m_states[i] = states[i];
        // the effect's own rule: 10 % of the way, at any speed
        disconnect(states[i]->activateAction(), &QAction::triggered, states[i], nullptr);
        disconnect(states[i]->deactivateAction(), &QAction::triggered, states[i], nullptr);
        connect(states[i]->activateAction(), &QAction::triggered, this, [this, state] {
            lift(state, Status::Activating);
        });
        connect(states[i]->deactivateAction(), &QAction::triggered, this, [this, state] {
            lift(state, Status::Deactivating);
        });
        connect(states[i], &EffectTogglableState::partialActivationFactorChanged, this, [this, state] {
            follow(state);
        });
        connect(states[i], &EffectTogglableState::statusChanged, this, &Overview::retarget);
    }
    // the screen was locked, or another effect took over
    connect(effect, &QuickSceneEffect::deactivated, this, &Overview::reset);
    connect(effect, &QuickSceneEffect::deactivated, this, &Overview::closed);
    connect(effect, &QObject::destroyed, this, &Overview::reset);
    useOwnView();
    retarget();
}

void Overview::useOwnView()
{
    QFile original(QStringLiteral(":/qt/qml/org/kde/kwin/overview/Main.qml"));
    if (!original.open(QIODevice::ReadOnly) || QCryptographicHash::hash(original.readAll(), QCryptographicHash::Sha256).toHex() != DerivedFrom) {
        qWarning("qdrnt_gestures was made for another overview: its axes move together");
        return;
    }
    auto *view = new QQmlComponent(effects->qmlEngine(), m_effect);
    connect(view, &QQmlComponent::statusChanged, this, [this, view](QQmlComponent::Status status) {
        if (status == QQmlComponent::Ready) {
            m_ownView = true;
            m_effect->setDelegate(view);
            show();
        } else if (status == QQmlComponent::Error) {
            qWarning() << view->errorString();
        }
    });
    view->loadUrl(QUrl(QStringLiteral("qrc:/qdrnt/gestures/Overview.qml")), QQmlComponent::Asynchronous);
}

qreal Overview::horizontal() const
{
    return std::clamp(m_x.position, 0.0, 1.0);
}

qreal Overview::vertical() const
{
    return std::clamp(m_y.position, 0.0, 1.0);
}

qreal Overview::grid() const
{
    return std::clamp(m_grid.position, 0.0, 1.0);
}

bool Overview::isOpen() const
{
    return m_grip || m_x.target > 0 || m_grid.target > 0;
}

//* as the panels, it is gone halfway
double Overview::veil() const
{
    return std::max(0.0, 1 - 2 * (horizontal() + grid()));
}

void Overview::draws(KWin::Window *window, QQuickItem *item, bool shown)
{
    EffectWindow *w = window ? window->effectWindow() : nullptr;
    std::erase_if(m_drawn, [item, w](const Drawn &drawn) {
        return !drawn.item || drawn.item == item || !drawn.window;
    });
    if (w && shown) {
        m_drawn.push_back({w, item});
    } else if (w) {
        w->setData(Motion::SceneRectRole, QVariant());
    }
}

void Overview::publish()
{
    if (!m_ownView || !isRunning()) {
        return;
    }
    const bool veiled = veil() > 0;
    for (const auto &[w, item] : m_drawn) {
        if (!w) {
            continue;
        }
        const auto *view = veiled && item ? KWin::QuickSceneView::findView(item) : nullptr;
        const QVariant rect = view ? QVariant(item->mapRectToScene(QRectF(0, 0, item->width(), item->height())).translated(view->screen()->geometryF().topLeft())) : QVariant();
        if (w->data(Motion::SceneRectRole) != rect) {
            w->setData(Motion::SceneRectRole, rect);
        }
    }
}

// Better Blur DX is KWin's blur effect with more settings, and takes its place
static KConfigGroup blurSettings()
{
    const bool better = effects->isEffectLoaded(QStringLiteral("better_blur_dx"));
    return KConfigGroup(effects->config(), better ? QStringLiteral("Effect-better-blur-dx") : QStringLiteral("Effect-blur"));
}

//* the radius of the corners of a region that has them all alike
static double cornerRadius(const KWin::RegionF &region)
{
    const KWin::RectF bounds = region.boundingRect();
    double top = bounds.height();
    for (const KWin::RectF &rect : region.rects()) {
        if (rect.left() <= bounds.left()) {
            top = std::min(top, rect.top() - bounds.top());
        }
    }
    return top;
}

double Overview::corner(KWin::Window *window) const
{
    if (!window) {
        return 0;
    }
    if (const KWin::BorderRadius corners = window->borderRadius(); !corners.isNull()) {
        return corners.bottomLeft();
    }
    if (window->isFullScreen() || window->maximizeMode() == KWin::MaximizeFull) {
        return 0;
    }
    return blurSettings().readEntry("CornerRadius", 0.0);
}

QVariant Overview::glass(KWin::Window *window) const
{
    if (!window || !window->windowItem()) {
        return {};
    }
    const auto items = window->windowItem()->childItems();
    if (std::ranges::none_of(items, [](KWin::Item *item) {
            return qobject_cast<KWin::BackgroundEffectItem *>(item);
        })) {
        return {};
    }
    QRectF rect(QPointF(), window->frameGeometry().size());
    double radius = 0;
    if (window->isDock()) {
        // it says itself where its glass is
        const KWin::RegionF region = window->surface() ? window->surface()->blurRegion() : KWin::RegionF();
        if (region.isEmpty()) {
            return {};
        }
        rect = region.boundingRect();
        radius = cornerRadius(region);
    } else {
        radius = corner(window);
    }
    return QVariantMap{{QStringLiteral("rect"), rect}, {QStringLiteral("radius"), radius}};
}

QVariantMap Overview::look() const
{
    // the effect's steps: how often it halves the picture, and how far it then looks
    struct Step {
        int halvings;
        double offset;
    };
    static constexpr auto steps = std::to_array<Step>({
        {1, 1.5}, {1, 2.0},
        {2, 2.5}, {2, 3.0},
        {3, 2.6}, {3, 3.2}, {3, 3.8}, {3, 4.4}, {3, 5.0},
        {4, 3 + 5 / 6.0}, {4, 3 + 10 / 6.0}, {4, 5.5}, {4, 3 + 20 / 6.0}, {4, 3 + 25 / 6.0}, {4, 8.0},
    });
    const KConfigGroup settings = blurSettings();
    const Step step = steps[std::clamp<int>(settings.readEntry("BlurStrength", 15), 1, steps.size()) - 1];
    // the variances of its passes add up: o^2 p^2 / 8 on the way down and o^2 p^2 / 3 up, for pixels of size p
    const double power = std::pow(4, step.halvings);
    // a Gaussian of 0.85 times that looks most like it
    const double sigma = 0.85 * step.offset * std::sqrt((power - 1) / 24 + (4 * power - 4) / 9);
    const auto part = [&settings](const char *key, int normal) {
        return settings.readEntry(key, normal) / 100.0;
    };
    const auto theme = KSharedConfig::openConfig(QStringLiteral("qdrntrc"));
    theme->reparseConfiguration();
    return {
        {QStringLiteral("sigma"), sigma}, // in logical pixels, as the effect's own
        {QStringLiteral("saturation"), part("Saturation", 150)},
        {QStringLiteral("contrast"), part("Contrast", 100)},
        {QStringLiteral("brightness"), part("Brightness", 100)},
        {QStringLiteral("tint"), theme->group(QStringLiteral("Adaptive")).readEntry("PlasmaGlass", 0.75)},
        {QStringLiteral("magnification"), std::clamp(theme->group(QStringLiteral("Style")).readEntry("DockMagnification", 200) / 100.0, 1.0, 3.0)},
    };
}

bool Overview::isRunning() const
{
    return m_effect && m_effect->isRunning();
}

//* what the fingers show
Overview::View Overview::along(State state, double progress)
{
    switch (state) {
    case TransitionState:
        return {1 - progress, 1 - progress, progress};
    case GridState:
        return {0, 0, progress};
    default:
        return {progress, 1 - std::pow(1 - progress, 1 / Motion::Lead), 0};
    }
}

//* the same, coming from what was drawn as they took it
Overview::View Overview::held(double progress) const
{
    const double end = m_grip->opening ? 1 : 0;
    const double rest = m_grip->from == end ? 0 : (end - progress) / (end - m_grip->from);
    const View from = along(m_grip->state, m_grip->from);
    View view = along(m_grip->state, progress);
    view.x += (m_grip->start.x - from.x) * rest;
    view.y += (m_grip->start.y - from.y) * rest;
    view.grid += (m_grip->start.grid - from.grid) * rest;
    return view;
}

void Overview::start()
{
    if (!m_moving) {
        m_moving = true;
        m_clock.reset();
        effects->addRepaintFull();
    }
}

void Overview::follow(State state)
{
    // without a gesture the status follows, see retarget()
    if (m_ours || !m_states[state]->inProgress()) {
        return;
    }
    const bool opening = m_states[state]->status() == Status::Activating;
    if (!m_grip || m_grip->state != state || m_grip->opening != opening) {
        const double from = state == OverviewState ? horizontal() : grid();
        m_grip = Grip{.state = state, .opening = opening, .progress = from, .from = from, .start = view()};
        m_track.clear();
        start();
    }
    const double factor = m_states[state]->partialActivationFactor();
    m_grip->progress = std::clamp(m_grip->from + (opening ? factor : factor - 1), 0.0, 1.0);
    m_track.add(m_grip->progress, m_grip->from);

    const View view = held(m_grip->progress);
    m_x.position = view.x;
    m_y.position = view.y;
    m_grid.position = view.grid;
    show();
}

//* @p gesture is the one that ended; every gesture of the other direction says so too when one begins
void Overview::lift(State state, Status gesture)
{
    if (m_states[state]->status() != gesture) {
        return;
    }
    const bool opening = gesture == Status::Activating;
    double way = 0;
    double speed = 0;
    if (m_grip) {
        way = opening ? m_grip->progress : 1 - m_grip->progress;
        speed = m_track.speed();
        // each axis goes on at its own speed
        const double before = std::max(m_grip->progress - 0.001, 0.0);
        const double after = std::min(m_grip->progress + 0.001, 1.0);
        const View a = held(before);
        const View b = held(after);
        m_x.velocity = speed * (b.x - a.x) / (after - before);
        m_y.velocity = speed * (b.y - a.y) / (after - before);
        m_grid.velocity = speed * (b.grid - a.grid) / (after - before);
        m_grip.reset();
    }
    const bool completes = way > Threshold || (opening ? speed : -speed) >= FlickSpeed;
    if (completes == opening) {
        m_states[state]->activate();
    } else {
        m_states[state]->deactivate();
    }
}

//* sends the springs to the view the effect's states ask for
void Overview::retarget()
{
    for (const EffectTogglableState *state : m_states) {
        if (state->status() == Status::Activating || state->status() == Status::Deactivating) {
            return; // the fingers decide
        }
    }
    m_grip.reset();
    const double overview = m_states[OverviewState]->status() == Status::Active;
    const double grid = m_states[GridState]->status() == Status::Active;
    const double time = Motion::Screen.out * effects->animationTimeFactor();
    if (!isRunning()) {
        reset();
        return;
    }
    if (time <= 0) {
        m_x.target = m_y.target = overview;
        m_grid.target = grid;
        settle(); // the effect ends by itself, after 0 ms
        return;
    }
    // the vertical axis leads into the overview, the horizontal one out of it; the grid has no arc
    const bool arc = m_ownView && grid == 0 && m_grid.position == 0;
    const bool opening = overview > 0;
    springTo(m_x, overview, arc && !opening ? time * Motion::Lead : time);
    springTo(m_y, overview, arc && opening ? time * Motion::Lead : time);
    springTo(m_grid, grid, time);
    start();
    show();
}

void Overview::step(std::chrono::nanoseconds time)
{
    // the clock runs under the fingers too, or the first frame after them would stand still
    const double elapsed = m_clock.tick(time);
    if (!m_moving || m_grip || !isRunning() || !m_effect->isActive()) {
        return;
    }
    // it would end the effect before the springs are there
    m_shutdown->stop();
    bool settled = true;
    for (Motion::Spring *spring : {&m_x, &m_y, &m_grid}) {
        spring->step(elapsed);
        settled = settled && spring->settled(0.002);
    }
    if (!settled) {
        show();
        return;
    }
    settle();
    // not in settle(): the view may be the caller, and this deletes it
    if (!isOpen()) {
        m_effect->setRunning(false);
    }
}

void Overview::settle()
{
    m_moving = false;
    for (Motion::Spring *spring : {&m_x, &m_y, &m_grid}) {
        spring->jump(spring->target);
    }
    show();
}

void Overview::reset()
{
    m_grip.reset();
    m_moving = false;
    for (Motion::Spring *spring : {&m_x, &m_y, &m_grid}) {
        spring->jump(0);
    }
    for (const Drawn &drawn : m_drawn) {
        if (drawn.window) {
            drawn.window->setData(Motion::SceneRectRole, QVariant());
        }
    }
    show();
}

void Overview::show()
{
    Q_EMIT moved();
    if (!m_effect) {
        return;
    }
    if (m_ownView) {
        m_effect->setProperty(Motion::SceneVeil, veil());
        return;
    }
    // KWin's view reads one scalar from the states, and only takes it as it is during a gesture
    const QScopedValueRollback ours(m_ours, true);
    const State shown = m_grid.position <= 0 ? OverviewState : m_x.position > 0 ? TransitionState : GridState;
    for (int i = 0; i < StateCount; ++i) {
        const bool moving = isActive() && i == shown;
        m_states[i]->setInProgress(moving);
        m_states[i]->setPartialActivationFactor(!moving ? m_states[i]->status() == Status::Active : shown == OverviewState ? horizontal() : grid());
    }
}
}

#include "moc_overview.cpp"
