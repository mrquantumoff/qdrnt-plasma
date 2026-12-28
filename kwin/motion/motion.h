/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "origins.h"
#include "qdrntmotion.h"
#include "takeover.h"

#include "effect/offscreeneffect.h"
#include "scene/item.h"

#include <QTimer>

#include <map>

namespace KWin
{
class GLTexture;

//* the picture of a window before it was resized, in device pixels
struct Snapshot {
    ~Snapshot();

    std::unique_ptr<GLTexture> texture;
    RectF frame; // within the texture, without the shadow
    QVector4D radii;
    float title; // the height of its title bar
};

struct Animation {
    enum Kind {
        Grow, // out of its origin and back
        Fade, // in place, without an origin
        Resize, // the content isn't scaled
        Slide, // over the edge of the screen: panels
    };

    Kind kind = Fade;
    bool back = false;
    //* closed and out of sight, until the window is deleted
    bool gone = false;
    //* belongs to a panel at the left or right edge
    bool sideways = false;

    //* the edges as they are drawn, global logical
    Qdrnt::Motion::Spring left, right, top, bottom;
    //* 0 to 1 with the top and bottom edges; linear for a fade
    Qdrnt::Motion::Spring shown;

    std::optional<RectF> origin;
    std::shared_ptr<Snapshot> before;
    RectF drawn;

    ItemEffect effect;
    EffectWindowDeletedRef deleted;
    EffectWindowVisibleRef visible;

    RectF rect() const
    {
        return RectF(QPointF(left.position, top.position), QPointF(right.position, bottom.position));
    }
    double opacity() const;
    void jump(const RectF &to);
    void step(double ms);
    bool done() const;
};

/**
 * Tokamak's motion for windows, popups, menus and tooltips: see docs/motion.md.
 */
class MotionEffect : public OffscreenEffect
{
    Q_OBJECT

public:
    MotionEffect();
    ~MotionEffect() override;

    static bool supported();

    void prePaintScreen(ScreenPrePaintData &data) override;
    void prePaintWindow(RenderView *view, EffectWindow *w, WindowPrePaintData &data) override;
    bool paintWindow(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, int mask, const Region &deviceRegion, WindowPaintData &data) override;
    void postPaintScreen() override;
    bool isActive() const override;
    //* after the blur, which has to see the scale, and before what draws on the window itself
    int requestedEffectChainPosition() const override
    {
        return 45;
    }

protected:
    bool drawWindow(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, int mask, const Region &deviceRegion, WindowPaintData &data) override;
    void apply(EffectWindow *w, int mask, WindowPaintData &data, WindowQuadList &quads) override;

private:
    void watch(EffectWindow *w);
    void added(EffectWindow *w);
    void closed(EffectWindow *w);
    void minimizedChanged(EffectWindow *w);
    void hiddenChanged(EffectWindow *w);
    void geometryChanged(EffectWindow *w, const RectF &old);

    //* moves w between its place and its origin, or fades it if there is none
    Animation &show(EffectWindow *w, std::optional<RectF> origin, bool back);
    Animation &slide(EffectWindow *w, bool back);
    Animation &animate(EffectWindow *w, Animation::Kind kind, bool back, const RectF &from, const RectF &to);
    void aim(EffectWindow *w, Animation &animation, const RectF &to);
    void finish(EffectWindow *w);
    void finishAll();
    void setOrigin(EffectWindow *w, const RectF &origin);
    std::shared_ptr<Snapshot> capture(EffectWindow *w);

    Origins m_sources;
    Takeover m_takeover;
    std::map<EffectWindow *, Animation> m_animations;
    //* where the open popups and windows came from, to go back there
    std::map<EffectWindow *, RectF> m_origins;
    //* windows that are about to get a new size, as they were
    std::map<EffectWindow *, std::shared_ptr<Snapshot>> m_resizing;
    QTimer m_dropResizing;
    bool m_capturing = false;
    bool m_painting = false;
    std::chrono::nanoseconds m_last{0};

    std::unique_ptr<GLShader> m_shader;
    struct {
        int scale, density, now, nowRadii, before, beforeRadii, title, pinned, fade;
    } m_uniform;
};
}
