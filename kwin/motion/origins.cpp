/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "origins.h"

#include "effect/effecthandler.h"
#include "internalwindow.h"
#include "wayland/slide.h"
#include "wayland/surface.h"
#include "wayland/xdgshell.h"
#include "wayland_server.h"
#include "window.h"

#include <QDBusConnection>
#include <QSharedData>

namespace KWin
{
using namespace std::chrono_literals;

static const QString s_path = QStringLiteral("/org/qdrnt/Motion");

/**
 * The start of KWin's XdgPositionerData (wayland/xdgshell_p.h), which has the
 * anchor but no accessor for it. KWin loads only effects built for its exact
 * version, and anchor() compares the size: compare this with every new KWin.
 */
struct PositionerData : QSharedData {
    Qt::Orientations slide, flip, resize;
    Qt::Edges anchorEdges, gravityEdges;
    QPoint offset;
    QSize size;
    Rect anchorRect;
};

Origins::Origins()
{
    connect(effects, &EffectsHandler::mouseChanged, this, [this](const QPointF &pos, const QPointF &, Qt::MouseButtons now, Qt::MouseButtons before) {
        if (now & ~before) {
            m_press = pos;
            m_pressTime = Clock::now();
        }
    });
    if (auto shell = waylandServer()->findChild<XdgShellInterface *>()) {
        connect(shell, &XdgShellInterface::popupCreated, this, [this](XdgPopupInterface *popup) {
            m_popups.removeIf([](auto it) {
                return !it.value();
            });
            m_popups[popup->xdgSurface()->surface()] = popup;
        });
    }
    QDBusConnection::sessionBus().registerObject(s_path, this, QDBusConnection::ExportScriptableSlots);
}

Origins::~Origins()
{
    QDBusConnection::sessionBus().unregisterObject(s_path);
}

void Origins::setOrigin(int pid, double x, double y, double width, double height)
{
    // anybody may call this, and a spring that is sent to nan never arrives
    const auto isPlace = [](double value) {
        return std::abs(value) < 1e6;
    };
    if (!isPlace(x) || !isPlace(y) || !isPlace(width) || !isPlace(height) || width < 0 || height < 0) {
        return;
    }
    const auto now = Clock::now();
    m_told.removeIf([now](auto it) {
        return now - it->time > 1s;
    });
    m_told[pid] = {RectF(x, y, width, height), now};
}

std::optional<RectF> Origins::told(EffectWindow *w)
{
    const auto it = m_told.find(w->pid());
    if (it == m_told.end()) {
        return {};
    }
    const Told told = *it;
    m_told.erase(it);
    if (Clock::now() - told.time > 1s) {
        return {};
    }
    // Plasma knows where its windows are, other programs only know their widgets
    if (const EffectWindow *parent = w->transientFor(); parent && m_popups.value(w->surface())) {
        return told.rect.translated(parent->clientGeometry().topLeft());
    }
    return told.rect;
}

std::optional<RectF> Origins::anchor(EffectWindow *w) const
{
    EffectWindow *parent = w->transientFor();
    const auto popup = m_popups.value(w->surface());
    if (!popup || !parent) {
        return {};
    }
    const XdgPositioner positioner = popup->positioner();
    const PositionerData *data = nullptr; // its first member
    memcpy(&data, &positioner, sizeof(data));
    if (!data || QSizeF(data->size) != positioner.size()) {
        return {};
    }
    return RectF(data->anchorRect).translated(parent->window()->nextFramePosToClientPos(parent->pos()));
}

EffectWindow *Origins::panelAt(const QPointF &point)
{
    const auto windows = effects->stackingOrder();
    for (EffectWindow *w : windows) {
        if (w->isDock() && !w->isDeleted() && w->frameGeometry().contains(point)) {
            return w;
        }
    }
    return nullptr;
}

//* a square of the panel around a point: the button there, more or less
static RectF buttonAt(const EffectWindow *panel, const QPointF &point)
{
    const RectF bar = panel->frameGeometry();
    const double side = std::min(bar.width(), bar.height());
    return RectF(std::clamp(point.x() - side / 2, bar.left(), bar.right() - side), std::clamp(point.y() - side / 2, bar.top(), bar.bottom() - side), side, side);
}

std::optional<RectF> Origins::pressed(std::chrono::milliseconds within)
{
    if (Clock::now() - m_pressTime > within) {
        return {};
    }
    const EffectWindow *panel = panelAt(m_press);
    if (!panel) {
        return {};
    }
    m_pressTime = {};
    return buttonAt(panel, m_press);
}

//* The task switcher calls itself a tooltip, to be above everything, but a key opens it and not the pointer.
static bool isSwitcher(const EffectWindow *w)
{
    const auto internal = qobject_cast<const InternalWindow *>(w->window());
    return internal && internal->handle() && internal->handle()->inherits("PlasmaQuick::Dialog");
}

std::optional<RectF> Origins::find(EffectWindow *w)
{
    if (isSwitcher(w)) {
        return RectF(w->frameGeometry().center(), QSizeF(0, 0));
    }
    // KWin's own windows, such as a window's menu, belong to no client
    const bool ofClient = w->isWaylandClient() || w->isX11Client();
    if (m_popups.value(w->surface()) || (!w->isWaylandClient() && w->isPopupWindow())) {
        // a menu's own anchor is exact, a tooltip's is the pointer
        if (!w->window()->hasPopupGrab()) {
            if (const auto rect = told(w)) {
                return rect;
            }
        }
        if (const auto rect = anchor(w)) {
            return rect;
        }
        return RectF(effects->cursorPos(), QSizeF(1, 1));
    }
    if (w->isTooltip() || w->isAppletPopup()) {
        if (const auto rect = told(w)) {
            m_pressTime = {};
            return rect;
        }
        if (w->isTooltip()) {
            return RectF(effects->cursorPos() - QPointF(12, 12), QSizeF(24, 24));
        }
        if (const auto rect = pressed(1s)) {
            return rect;
        }
        // opened by a shortcut: the part of its panel next to it
        const SlideInterface *slide = w->surface() ? w->surface()->slideOnShowHide() : nullptr;
        if (!slide) {
            return {};
        }
        const RectF home = w->frameGeometry(), screen = w->screen()->geometryF();
        QPointF edge = home.center();
        switch (slide->location()) {
        case SlideInterface::Left:
            edge.setX(screen.left() + 1);
            break;
        case SlideInterface::Top:
            edge.setY(screen.top() + 1);
            break;
        case SlideInterface::Right:
            edge.setX(screen.right() - 1);
            break;
        case SlideInterface::Bottom:
            edge.setY(screen.bottom() - 1);
            break;
        }
        const EffectWindow *panel = panelAt(edge);
        return panel ? std::optional(buttonAt(panel, edge)) : std::nullopt;
    }
    // a program started from the panel, which may take its time
    if (ofClient && w->isNormalWindow() && !w->isModal() && !w->transientFor()) {
        return pressed(5s);
    }
    return {};
}
}

#include "moc_origins.cpp"
