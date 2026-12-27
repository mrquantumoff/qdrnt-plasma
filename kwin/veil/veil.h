/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "core/rect.h"
#include "effect/effect.h"
#include "effect/effectwindow.h"
#include "opengl/glframebuffer.h"
#include "opengl/glshader.h"
#include "opengl/gltexture.h"
#include "scene/backgroundeffectitem.h"

#include <QHash>
#include <QPointer>

#include <array>
#include <chrono>
#include <unordered_map>

namespace KWin
{
class XdgPopupInterface;

//* the veil that one window carries, drawn right under it; the numbers are in docs/motion.md
struct Veil {
    enum State {
        Shown,
        Unfocused,
        Gone, // closed, minimized, or it covers the screen
    };

    struct Shape {
        RectF rect;
        QVector4D radius; // as BorderRadius::toVector()
    };

    struct Buffer {
        std::unique_ptr<GLTexture> texture;
        std::unique_ptr<GLFramebuffer> framebuffer;
        bool ensure(GLenum format, const QSize &size);
    };

    //* what lies behind, not softened: a repaint of a part needs its neighbours, and on the screen those are veiled
    struct Backdrop : Buffer {
        Rect rect; // global device px; empty: out of date
    };

    State state = Shown;
    qreal reach = 0;
    double fade = 0;
    double strength = 0;

    // Global logical px, set for every frame
    Shape surface;
    QList<Shape> parents; // a dialog's: under the veil as a whole
    QList<Shape> menus; // that opened this one, and have a veil of their own already
    QList<RectF> sharp;
    RectF bounds;

    //* above the surface, below it, left and right: they tell the scene what to repaint
    std::array<std::unique_ptr<BackgroundEffectItem>, 4> items;
    std::unordered_map<RenderView *, Backdrop> backdrops;
};

class VeilEffect : public Effect
{
    Q_OBJECT

public:
    VeilEffect();
    ~VeilEffect() override;

    static bool supported();

    void reconfigure(ReconfigureFlags flags) override;

    void prePaintScreen(ScreenPrePaintData &data) override;
    bool paintScreen(const RenderTarget &renderTarget, const RenderViewport &viewport, int mask, const Region &deviceRegion, LogicalOutput *screen) override;
    void postPaintScreen() override;
    bool drawWindow(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, int mask, const Region &deviceRegion, WindowPaintData &data) override;
    bool isActive() const override;
    bool blocksDirectScanout() const override;
    int requestedEffectChainPosition() const override;

private:
    void watch(EffectWindow *w);
    void update();
    void step(EffectWindow *w, Veil &veil, double ms);
    void place(EffectWindow *w, Veil &veil);
    void paintVeil(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, const Region &deviceRegion, const WindowPaintData &data, Veil &veil);
    RectF originOf(EffectWindow *w) const;
    qreal reachOf(const EffectWindow *w) const;
    qreal kernel() const;

    struct {
        std::unique_ptr<GLShader> shader;
        int mvp, origin, extent, boxes, radii, around, beneath, count, reach, menuReach, edge, sigma, saturation, strength, luma, vertical;
    } m_pass;
    std::unordered_map<EffectWindow *, Veil> m_veils;
    QHash<SurfaceInterface *, QPointer<XdgPopupInterface>> m_popups;
    Veil::Buffer m_scratch; // the backdrop, blurred along x
    qreal m_sigma = 0, m_reach = 0; // logical px
    float m_saturation = 1;
    RenderView *m_view = nullptr;
    GLFramebuffer *m_screen = nullptr;
    std::chrono::nanoseconds m_time{0}; // of the last frame, while something fades
    bool m_fading = false;
};
}
