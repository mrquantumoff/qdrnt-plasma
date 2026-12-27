/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrntstackedwidgetdata.h"

#include <QPainter>
#include <QStackedLayout>
#include <private/qwidget_p.h>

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

void StackedWidgetData::setSeeThrough(QWidget *widget, bool on)
{
    const auto children = widget->findChildren<QWidget *>();
    for (auto child : children) {
        if (on) {
            QWidgetPrivate::get(child)->setOpaque(false);
        } else {
            QWidgetPrivate::get(child)->updateIsOpaque();
        }
    }
}

QPixmap StackedWidgetData::picture(QWidget *widget)
{
    const qreal ratio = widget->devicePixelRatio();
    QPixmap out((QSizeF(widget->size()) * ratio).toSize());
    out.setDevicePixelRatio(ratio);
    out.fill(Qt::transparent);
    widget->render(&out, QPoint(), QRegion(), QWidget::DrawChildren);
    return out;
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

    setEffect(false);
    QPixmap leaving = picture(old);
    if (back) {
        _change.turnBack();
    } else {
        if (running) {
            // both pages of the change that is not over go on together
            QPixmap both(leaving.size());
            both.setDevicePixelRatio(leaving.devicePixelRatio());
            both.fill(Qt::transparent);
            QPainter painter(&both);
            paint(&painter, leaving);
            leaving = both;
        }
        _change.begin((stack->currentIndex() > from) == (stack->layoutDirection() == Qt::LeftToRight) ? 1 : -1);
    }
    _old = leaving;
    _oldPage = back || !running ? old : nullptr;
    _page = page;
    setEffect(true);
    _clock.start(stack, _duration / Spring::Move);
}

void StackedWidgetData::paint(QPainter *painter, const QPixmap &page) const
{
    painter->setOpacity(_change.oldOpacity());
    painter->drawPixmap(QPointF(_change.oldPosition(), 0), _old);
    painter->setOpacity(_change.newOpacity());
    painter->drawPixmap(QPointF(_change.newPosition(), 0), page);
}

void StackedWidgetData::setEffect(bool on)
{
    if (on) {
        _effect = new Effect(this);
        _page->setGraphicsEffect(_effect);
        setSeeThrough(_page, true);
    } else if (_effect) {
        _page->setGraphicsEffect(nullptr);
        setSeeThrough(_page, false);
    }
}

void StackedWidgetData::finish()
{
    _clock.stop();
    _change.end();
    setEffect(false);
    _old = QPixmap();
    _oldPage = nullptr;
}
}
