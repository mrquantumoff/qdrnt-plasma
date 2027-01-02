/*
 * SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>
 *
 * SPDX-License-Identifier: LGPL-3.0-only OR LGPL-2.1-only OR LicenseRef-KDE-Accepted-LGPL
 */

#pragma once

#include <QColor>
#include <QElapsedTimer>
#include <QHash>
#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QRectF>
#include <QSet>
#include <QTimer>

#include <array>
#include <functional>
#include <memory>
#include <unordered_map>

class QPalette;
class QPainter;
class QStyleOption;
class QWidget;
class QWindow;

namespace Qdrnt
{
class WidgetGlaze;
class QuickGlaze;

//* what the light of the pointer looks like on something
enum class Glaze {
    None,
    Ink, // what does something
    Accent, // what can be selected
    AccentEven, // the same where the pointer is often far from it, on its label
    White, // what is filled with a colour already
};

//* how far the light reaches, in px: the glow of what the pointer comes close to, and on the same thing its edge and the rest of it
inline constexpr qreal GlazeNear = 60;
inline constexpr qreal GlazeRim = 88;
inline constexpr qreal GlazeFill = 160;

//* something that is lit
struct GlazeShape {
    QRectF rect;
    //* -1 for a pill
    qreal radius = -1;
    Glaze tone = Glaze::None;
    //* where the pointer is on it; without one, its rect
    QRectF hit = {};
    //* in Qt Quick, where it is not `radius`: from the top left one on, clockwise
    std::array<float, 4> corners = {-1, -1, -1, -1};
};

struct GlazeLook {
    //* right at the pointer
    QColor rim;
    QColor fill;
    //* how much of that there is far from it
    qreal rimFar = 0;
    qreal fillFar = 0;
    //* the same where the wave of a click is
    QColor pulseRim;
    QColor pulseFill;

    GlazeLook() = default;
    GlazeLook(Glaze tone, const QColor &text, const QColor &accent);
    GlazeLook(Glaze tone, const QPalette &palette);
};

//* 1 at the pointer, 0 from `reach` on
qreal glazeFalloff(qreal distance, qreal reach);

//* where the pointer is in a window, and how much it is there: this fades when it enters or leaves
struct GlazePointer {
    QPointF at;
    bool inside = false;
    qreal presence = 0;
    //* a click begins here, which only the update right at it is told
    bool pressed = false;
};

//* the wave that runs from a click across the thing that was clicked
struct GlazePulse {
    QPointF at;
    //* to the furthest corner
    qreal reach = 0;
    //* 1 when it is over
    qreal age = 1;

    void start(const QPointF &from, const QRectF &rect);

    bool isOver() const
    {
        return age >= 1;
    }
    //* px: how far it has come, how much is lit behind that, and how soon it ends before it
    qreal front() const;
    qreal band() const;
    qreal soft() const;
    qreal strength() const;
};

//* how much light one thing gets
class Glow
{
public:
    //* what it is painted with
    qreal rim = 0;
    qreal fill = 0;
    QPointF at;
    //* on top of that
    GlazePulse pulse;

    enum Place {
        Outside,
        On,
        OnInner, // on something inside of it, which is lit instead
    };

    Glow() = default;
    //* of something that had no light so far
    explicit Glow(Place place)
        : _share(place == OnInner ? 0 : 1)
    {
    }

    //* returns whether it goes on in the next frame though the pointer rests
    bool advance(const GlazePointer &pointer, const QPointF &at, qreal distance, Place place, qreal ms);

    //* the part of the thing that looks different from `before`
    QRectF changed(const Glow &before, const QRectF &rect, const GlazeLook &look) const;

    bool isDark() const
    {
        return rim <= 0 && _hover <= 0 && pulse.isOver();
    }

private:
    qreal _hover = 0;
    qreal _share = 1;
};

//* everything in one window that can be lit
class GlazeScene : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    //* returns whether it goes on in the next frame though the pointer rests
    virtual bool update(const GlazePointer &pointer, qreal ms) = 0;
};

//* Tokamak's glaze: what can be clicked is lit by the pointer
/**
What the pointer comes close to begins to glow with its whole outline, what it is on is lit
most, and more where the pointer is. A click sends a wave of light across it. See docs/motion.md
for the numbers.

One for the application, whatever the number of styles. It knows where the pointer is in the
windows with something to light, and wakes up once per frame while that changes or a light fades.
*/
class GlazeLight : public QObject
{
    Q_OBJECT

public:
    static std::shared_ptr<GlazeLight> instance();
    ~GlazeLight() override;

    //* `speed` is the animation duration factor, 0 for no fades
    void setup(bool enabled, qreal speed);

    bool isEnabled() const
    {
        return _enabled;
    }

    //* for the style: this is being painted. Draws the light it has, and keeps it up to date
    void paint(QPainter *painter, const QStyleOption *option, const QWidget *widget, const GlazeShape &shape);

    //* follow the pointer in this window
    void watch(QWindow *window, GlazeScene *scene);
    //* the same when it is in this one, which is somewhere inside of a watched one
    void follow(QWindow *child);
    //* something in the window is not what or where it was
    void invalidate(QWindow *window);
    const GlazePointer *pointer(QWindow *window) const;

    bool eventFilter(QObject *object, QEvent *event) override;

private:
    GlazeLight();

    struct Window {
        QPointer<GlazeScene> scene;
        GlazePointer pointer;
        //* the one that got the last event, itself or one that it follows
        QWindow *source = nullptr;
        bool moved = false;
        bool fading = false;
    };

    void tick();
    void wake();
    void move(QWindow *window, const QPointF &at, QWindow *source);
    void leave(QWindow *window, QWindow *source = nullptr);
    void press(QWindow *window);
    void clear();

    bool _enabled = false;
    qreal _speed = 1;
    //* the last one to touch the screen was a finger
    bool _touch = false;
    QTimer _clock;
    QElapsedTimer _elapsed;
    std::unordered_map<QWindow *, Window> _windows;
    QSet<QWindow *> _children;
    std::unique_ptr<WidgetGlaze> _widgets;
    QuickGlaze *_quick = nullptr;
};
}
