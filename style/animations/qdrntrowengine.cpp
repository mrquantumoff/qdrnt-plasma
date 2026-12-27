/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrntrowengine.h"

#include "qdrntlastframe.h"
#include "qdrntstackedwidgetdata.h"

#include <QListView>
#include <QPainter>
#include <QTreeView>

#include <algorithm>

namespace Qdrnt
{
//* more rows than this go at once: a search, not something taken away
static constexpr size_t MaximumRows = 4;

class RowData::Effect : public QGraphicsEffect
{
public:
    explicit Effect(RowData *data)
        : _data(data)
    {
    }

protected:
    void draw(QPainter *painter) override
    {
        QPoint at;
        const QPixmap rows = sourcePixmap(Qt::LogicalCoordinates, &at, NoPad);
        _data->paint(painter, rows, at);
    }

private:
    RowData *_data;
};

RowData::RowData(QObject *parent, QAbstractItemView *view, int duration)
    : AnimationData(parent, view)
    , _clock(nullptr, [this](qreal ms) {
        for (Removal &removal : _removals) {
            removal.age += ms;
        }
        std::erase_if(_removals, [](const Removal &removal) {
            return removal.age > Spring::GapDelay + Spring::Move * Spring::Span;
        });
        if (!_effect || _removals.empty()) {
            finish();
        } else {
            _effect->update();
        }
    })
    , _duration(duration)
{
    view->viewport()->installEventFilter(this);
}

RowData::~RowData()
{
    finish();
}

bool RowData::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() == QEvent::Paint && enabled() && view() && object == view()->viewport()) {
        remember();
    }
    return AnimationData::eventFilter(object, event);
}

void RowData::followModel()
{
    const auto model = view()->model();
    if (model == _model) {
        return;
    }
    if (_model) {
        disconnect(_model, nullptr, this, nullptr);
    }
    _model = model;
    forget();
    if (model) {
        connect(model, &QAbstractItemModel::rowsAboutToBeRemoved, this, &RowData::remove);
        connect(model, &QAbstractItemModel::rowsAboutToBeInserted, this, &RowData::cancel);
        connect(model, &QAbstractItemModel::layoutAboutToBeChanged, this, &RowData::forget);
        connect(model, &QAbstractItemModel::modelAboutToBeReset, this, &RowData::forget);
    }
}

void RowData::remember()
{
    followModel();
    _rows.clear();
    if (!_model) {
        return;
    }
    const int bottom = view()->viewport()->height();
    const auto tree = qobject_cast<const QTreeView *>(view());
    const auto next = [&](const QModelIndex &index) {
        if (tree) {
            return tree->indexBelow(index);
        }
        const auto list = static_cast<const QListView *>(view());
        const QModelIndex below = index.siblingAtRow(index.row() + 1);
        if (!below.isValid() || !list->isRowHidden(below.row())) {
            return below;
        }
        // any number of rows can be hidden, so this does not go through them
        const QRect rect = list->visualRect(index);
        const QModelIndex shown = list->indexAt(QPoint(rect.center().x(), rect.bottom() + 1 + 2 * list->spacing()));
        return shown.row() > index.row() ? shown : QModelIndex();
    };

    QModelIndex index;
    // there may be space above the first row
    for (int y = 0; y < std::min(bottom, 64) && !index.isValid(); y += 4) {
        index = view()->indexAt(QPoint(view()->viewport()->width() / 2, y));
    }
    if (tree) {
        index = index.siblingAtColumn(0);
    }
    for (; index.isValid(); index = next(index)) {
        const QRect rect = view()->visualRect(index);
        if (rect.top() >= bottom) {
            break;
        }
        if (!rect.isEmpty()) {
            _rows.push_back({index, rect});
        }
    }

    for (Removal &removal : _removals) {
        if (removal.laidOut) {
            continue;
        }
        // a row that was out of sight moves with its neighbour
        const auto known = [&](const Row &row) {
            return removal.places.contains(row.index);
        };
        const auto first = std::ranges::find_if(_rows, known);
        qreal shift = first == _rows.end() ? 0 : removal.places.value(first->index) - first->rect.top();
        for (const Row &row : _rows) {
            if (known(row)) {
                shift = removal.places.value(row.index) - row.rect.top();
            }
            removal.places[row.index] = shift;
        }
        removal.laidOut = true;
    }
}

void RowData::remove(const QModelIndex &parent, int first, int last)
{
    if (!enabled() || _duration <= 0 || !view()->isVisible()) {
        return;
    }
    const auto viewport = view()->viewport();
    const auto leaves = [&](QModelIndex index) {
        for (; index.isValid(); index = index.parent()) {
            if (index.parent() == parent) {
                return index.row() >= first && index.row() <= last;
            }
        }
        return false;
    };
    const auto leaving = std::ranges::count_if(_rows, [&](const Row &row) {
        return leaves(row.index);
    });
    if (leaving == 0) {
        return;
    }

    // rows taken away one by one before the next paint leave together
    const bool together = !_removals.empty() && !_removals.back().laidOut;
    if (leaving + (together ? _removals.back().pictures.size() : 0) > MaximumRows || (!_effect && !StackedWidgetData::isDrawable(viewport))) {
        cancel();
        return;
    }
    if (!together) {
        Removal removal;
        for (const Row &row : _rows) {
            removal.places[row.index] = row.rect.top();
        }
        _removals.push_back(std::move(removal));
    }
    for (const Row &row : _rows) {
        if (leaves(row.index)) {
            const QRect rect = QRect(0, row.rect.top() + qRound(offset(row.index)), viewport->width(), row.rect.height()) & viewport->rect();
            _removals.back().pictures.push_back({lastFrame(viewport, rect), QRectF(rect).center()});
        }
    }
    std::erase_if(_rows, [&](const Row &row) {
        return leaves(row.index);
    });
    if (!_effect) {
        _effect = new Effect(this);
        viewport->setGraphicsEffect(_effect);
        _seeThrough.begin(viewport);
    }
    _clock.start(view(), _duration / Spring::Move);
}

qreal RowData::offset(const QPersistentModelIndex &index) const
{
    qreal out = 0;
    for (const Removal &removal : _removals) {
        if (removal.laidOut) {
            out += removal.places.value(index) * (1 - Spring::progress((removal.age - Spring::GapDelay) / Spring::Move));
        }
    }
    return out;
}

void RowData::paint(QPainter *painter, const QPixmap &rows, const QPoint &at)
{
    const auto viewport = view()->viewport();
    const qreal ratio = rows.devicePixelRatio();
    painter->save();
    painter->setClipRect(viewport->rect(), Qt::IntersectClip);
    if (viewport->autoFillBackground()) {
        painter->fillRect(viewport->rect(), viewport->palette().brush(viewport->backgroundRole()));
    }

    // a picture has a background, so it gives way to the one that is there and doesn't lie on it
    painter->setCompositionMode(QPainter::CompositionMode_Source);
    for (const Removal &removal : _removals) {
        const qreal gone = Spring::progress(removal.age / Spring::Leave);
        const qreal scale = 1 - (1 - Spring::LeaveScale) * gone;
        painter->setOpacity(1 - gone);
        for (const Picture &picture : removal.pictures) {
            const QSizeF size = picture.pixmap.deviceIndependentSize() * scale;
            painter->drawPixmap(QRectF(picture.centre - QPointF(size.width() / 2, size.height() / 2), size), picture.pixmap, picture.pixmap.rect());
        }
    }

    painter->setCompositionMode(QPainter::CompositionMode_SourceOver);
    painter->setOpacity(1);
    // what is between two rows, a heading perhaps, belongs to the lower one
    const auto strip = [&](qreal top, qreal bottom, qreal away) {
        // whole pixels of the screen, so that the text stays sharp and a row at rest is where it was
        const int y = qRound((top + away) * ratio);
        const int height = qRound((bottom + away) * ratio) - y;
        const qreal width = viewport->width() * ratio;
        painter->drawPixmap(QRectF(0, y / ratio, width / ratio, height / ratio), rows, QRectF(-at.x() * ratio, qRound(top * ratio) - at.y() * ratio, width, height));
    };
    int top = 0;
    for (const Row &row : _rows) {
        const int bottom = row.rect.bottom() + 1;
        strip(top, bottom, offset(row.index));
        top = bottom;
    }
    if (top < viewport->height()) {
        strip(top, viewport->height(), 0);
    }
    painter->restore();
}

void RowData::cancel()
{
    _removals.clear();
}

void RowData::forget()
{
    // the model may not keep these up to date
    _rows.clear();
    cancel();
}

void RowData::finish()
{
    _clock.stop();
    _removals.clear();
    if (_effect && view()) {
        view()->viewport()->setGraphicsEffect(nullptr);
    }
    _seeThrough.end();
}

void RowEngine::registerWidget(QAbstractItemView *view)
{
    const auto list = qobject_cast<const QListView *>(view);
    if (!qobject_cast<const QTreeView *>(view) && !(list && list->viewMode() == QListView::ListMode && list->flow() == QListView::TopToBottom && !list->isWrapping())) {
        return;
    }
    if (!_data.contains(view)) {
        _data.insert(view, new RowData(this, view, duration()), enabled());
        connect(view, &QObject::destroyed, this, &RowEngine::unregisterWidget, Qt::UniqueConnection);
    }
}
}
