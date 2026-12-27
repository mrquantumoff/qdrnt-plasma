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
#include <QSet>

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

    //* global logical px
    struct Layout {
        Shape surface;
        QList<Shape> parents; // a dialog's: under the veil as a whole
        QList<Shape> menus; // that opened this one, and have a veil of their own already
        QList<RectF> sharp;
        QList<RectF> panels; // sharp too, and they stay when the desktop slides
        QList<Shape> above; // what covers the veil, where it is drawn over the finished frame
        RectF bounds;
        bool finished = false; // it goes over the finished frame, not under the surface
    };

    State state = Shown;
    qreal reach = 0;
    double fade = 0;
    double strength = 0;
    Layout layout; // set for every frame
    RectF extent; // of the window with its veil, from the window's corner

    //* above the surface, below it, left and right: they tell the scene what to repaint
    std::array<std::unique_ptr<BackgroundEffectItem>, 4> items;
    std::unique_ptr<Item> balance; // not shown: see VeilEffect::balance()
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
    //* what the frame shows
    enum Mode {
        Desktop,
        Slide, // from desktop to desktop
        Scene, // of a full-screen effect that says where the windows are in it
        Other, // something without veils
    };

    void watch(EffectWindow *w);
    EffectWindow *carrierOf(EffectWindow *w) const;
    Mode mode() const;
    double sceneVeil() const;
    bool isScene(LogicalOutput *screen) const;
    void addOtherDesktops(QSet<EffectWindow *> &shown) const;
    void update();
    void step(EffectWindow *w, Veil &veil, double ms);
    void arrange(EffectWindow *w, Veil::Layout &layout, qreal reach, bool scene) const;
    void place(EffectWindow *w, Veil &veil);
    void balance(EffectWindow *w, Veil &veil) const;
    void paintVeil(const RenderTarget &renderTarget, const RenderViewport &viewport, EffectWindow *w, const Region &deviceRegion, const WindowPaintData &data, Veil &veil);
    void paintScene(const RenderTarget &renderTarget, const RenderViewport &viewport, LogicalOutput *screen);
    void draw(const RenderTarget &renderTarget, const RenderViewport &viewport, const Region &deviceRegion, const Veil::Layout &layout, double strength, Veil &veil);
    RectF originOf(EffectWindow *w) const;
    qreal reachOf(const EffectWindow *w) const;
    qreal kernel() const;

    struct {
        std::unique_ptr<GLShader> shader;
        int mvp, origin, extent, boxes, radii, around, beneath, sharp, count, reach, menuReach, edge, sigma, saturation, strength, luma, finished, rim, vertical;
    } m_pass;
    std::unordered_map<EffectWindow *, Veil> m_veils;
    QHash<SurfaceInterface *, QPointer<XdgPopupInterface>> m_popups;
    Veil::Buffer m_scratch; // the backdrop, blurred along x
    qreal m_sigma = 0, m_reach = 0; // logical px
    float m_saturation = 1;
    bool m_dialogs = false, m_menus = false; // have veils of their own
    RenderView *m_view = nullptr;
    GLFramebuffer *m_screen = nullptr;
    Mode m_mode = Desktop;
    bool m_inScene = false; // this frame's output shows one
    //* over the scene, so that KWin composes it and does not send it to the screen as it is
    std::unique_ptr<Item> m_composed;
    std::chrono::nanoseconds m_time{0}; // of the last frame, while something fades
    bool m_fading = false;
};
}
