/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrntstackedwidgetdata.h"

#include "qdrntlastframe.h"

#include <QPainter>
#include <QStackedLayout>
#include <QtMath>

#include <algorithm>

namespace Qdrnt
{
class StackedWidgetData::Effect : public QGraphicsEffect
{
public:
    explicit Effect(StackedWidgetData *data)
        : QGraphicsEffect()
        , _data(data)
    {
    }

protected:
    void draw(QPainter *painter) override
    {
        const QPixmap page = sourcePixmap(Qt::LogicalCoordinates, nullptr, NoPad);
        painter->save();
        painter->setClipRect(sourceBoundingRect(), Qt::IntersectClip);
        _data->paint(painter, page);
        painter->restore();
    }

private:
    StackedWidgetData *_data;
};

StackedWidgetData::StackedWidgetData(QObject *parent, QStackedWidget *target, int duration)
    : AnimationData(parent, target)
    , _clock(nullptr, [this](qreal ms) {
        _change.advance(ms);
        if (!_effect || _change.isDone()) {
            finish();
        } else {
            _effect->update();
        }
    })
    , _duration(duration)
    , _page(target->currentWidget())
{
    connect(target, &QStackedWidget::currentChanged, this, &StackedWidgetData::changePage);
}

StackedWidgetData::~StackedWidgetData()
{
    finish();
}

bool StackedWidgetData::isDrawable(const QWidget *widget)
{
    const auto children = widget->findChildren<QWidget *>();
    return !widget->graphicsEffect() && std::ranges::none_of(children, [](const QWidget *child) {
        return child->graphicsEffect() || child->testAttribute(Qt::WA_NativeWindow) || child->testAttribute(Qt::WA_PaintOnScreen) || child->inherits("QOpenGLWidget")
            || child->inherits("QQuickWidget") || child->inherits("QWindowContainer");
    });
}

void StackedWidgetData::changePage()
{
    const auto stack = static_cast<QStackedWidget *>(target().data());
    const auto page = stack->currentWidget();
    const auto old = _page.data();
    if (page == old) {
        return;
    }
    const bool running = _effect;
    const bool back = running && page == _oldPage;
    const int from = old ? stack->indexOf(old) : -1;
    const auto layout = qobject_cast<const QStackedLayout *>(stack->layout());

    if (!enabled() || _duration <= 0 || !stack->isVisible() || !page || from < 0 || !isDrawable(page) || !(running || isDrawable(old))
        || (layout && layout->stackingMode() == QStackedLayout::StackAll)) {
        finish();
        _page = page;
        return;
    }

    // while a change is not over, both of its pages go on together
    const QPixmap leaving = back ? _shown : lastFrame(stack, old->geometry());
    if (leaving.isNull()) {
        finish();
        _page = page;
        return;
    }
    setEffect(false);
    if (back) {
        _change.turnBack();
    } else {
        _change.begin((stack->currentIndex() > from) == (stack->layoutDirection() == Qt::LeftToRight) ? 1 : -1);
    }
    _old = leaving;
    _oldHasBackground = !back;
    _oldPage = back || !running ? old : nullptr;
    _shown = QPixmap();
    _page = page;
    setEffect(true);
    _clock.start(stack, _duration / Spring::Move);
}

QList<std::pair<QRect, QColor>> StackedWidgetData::glassTerminals(const QWidget *page, const QPixmap &picture)
{
    QList<std::pair<QRect, QColor>> out;
    auto widgets = page->findChildren<const QWidget *>();
    widgets.append(page);
    QImage image;
    for (const auto widget : std::as_const(widgets)) {
        if (!widget->inherits("Konsole::TerminalDisplay") || !(widget == page || widget->isVisibleTo(page))) {
            continue;
        }
        if (image.isNull()) {
            image = picture.toImage();
        }
        // a terminal has a margin, so its corners are empty, but for a title, scroll bar or search bar
        const auto inside = widget->rect();
        const auto corners = {inside.bottomLeft(), inside.bottomRight(), inside.topLeft(), inside.topRight()};
        const auto corner = std::ranges::find_if(corners, [widget](const QPoint &at) {
            return !widget->childAt(at);
        });
        if (corner == corners.end()) {
            continue;
        }
        const QRect rect(widget->mapTo(page, QPoint()), widget->size());
        const QPointF middle = (QPointF(rect.topLeft() + *corner) + QPointF(0.5, 0.5)) * picture.devicePixelRatio();
        const QPoint pixel(qFloor(middle.x()), qFloor(middle.y()));
        const auto background = image.valid(pixel) ? image.pixelColor(pixel) : QColor(Qt::black);
        if (background.alpha() < 255) {
            out.append({rect, background});
        }
    }
    return out;
}

void StackedWidgetData::paint(QPainter *painter, const QPixmap &page)
{
    _shown = page;

    // Konsole's window is opaque, and its terminals replace that with their see-through background.
    // They have to do so here too, or they lie on the window and are solid until the change is over
    const auto terminals = glassTerminals(_page, page);
    QRegion glass;
    painter->setCompositionMode(QPainter::CompositionMode_Source);
    for (const auto &[rect, background] : terminals) {
        painter->fillRect(rect, background);
        glass += rect;
    }
    const auto draw = [&](const QPixmap &picture, qreal x, qreal opacity, const QRegion &replaced) {
        const QRect whole(QPoint(), picture.deviceIndependentSize().toSize());
        painter->save();
        painter->translate(x, 0);
        painter->setOpacity(opacity);
        for (const auto &[part, mode] : {std::pair(QRegion(whole) - replaced, QPainter::CompositionMode_SourceOver),
                                         std::pair(replaced & whole, QPainter::CompositionMode_Source)}) {
            if (part.isEmpty()) {
                continue;
            }
            painter->save();
            if (part != whole) {
                painter->setClipRegion(part, Qt::IntersectClip);
            }
            painter->setCompositionMode(mode);
            painter->drawPixmap(0, 0, picture);
            painter->restore();
        }
        painter->restore();
    };
    // with a background the old page gives way to the one that is there, and doesn't lie on it
    const QRect old(QPoint(), _old.deviceIndependentSize().toSize());
    draw(_old, _change.oldPosition(), _change.oldOpacity(), _oldHasBackground ? QRegion(old) : glass);
    draw(page, _change.newPosition(), _change.newOpacity(), glass);
}

void StackedWidgetData::setEffect(bool on)
{
    if (on) {
        _effect = new Effect(this);
        _page->setGraphicsEffect(_effect);
        _seeThrough.begin(_page);
        return;
    }
    if (_effect) {
        _page->setGraphicsEffect(nullptr);
    }
    _seeThrough.end();
}

void StackedWidgetData::finish()
{
    _clock.stop();
    _change.end();
    setEffect(false);
    _old = QPixmap();
    _shown = QPixmap();
    _oldPage = nullptr;
}
}
