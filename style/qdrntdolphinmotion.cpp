/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrntdolphinmotion.h"

#include "qdrntframeclock.h"
#include "qdrntlastframe.h"
#include "qdrntspring.h"
#include "qdrntviewchange.h"

#include <QAbstractScrollArea>
#include <QApplication>
#include <QChildEvent>
#include <QComboBox>
#include <QElapsedTimer>
#include <QGraphicsEffect>
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsWidget>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QUrl>

#include <dlfcn.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace Qdrnt
{
static QGraphicsView *canvasOf(const QAbstractScrollArea *area)
{
    return static_cast<QGraphicsView *>(area->viewport());
}

//* the column titles of the details view, which stay
static QGraphicsWidget *headerOf(const QGraphicsWidget *content)
{
    const auto items = content->childItems();
    for (auto item : items) {
        if (item->isWidget() && item->isVisible() && static_cast<QGraphicsWidget *>(item)->inherits("KItemListHeaderWidget")) {
            return static_cast<QGraphicsWidget *>(item);
        }
    }
    return nullptr;
}

static int headerBottom(const QGraphicsWidget *content)
{
    const auto widget = headerOf(content);
    return widget ? qRound(widget->geometry().bottom()) : 0;
}

//* what is below the header
static QPixmap pictureOf(const QAbstractScrollArea *area, const QGraphicsWidget *content)
{
    QWidget *viewport = canvasOf(area)->viewport();
    const QRect rect = viewport->rect().adjusted(0, headerBottom(content), 0, 0);
    if (rect.isEmpty()) {
        return QPixmap();
    }
    const qreal ratio = viewport->devicePixelRatio();
    QPixmap out((QSizeF(rect.size()) * ratio).toSize());
    out.setDevicePixelRatio(ratio);
    out.fill(Qt::transparent);
    // not QGraphicsView::render(), which gives the files no widget to look at
    viewport->render(&out, QPoint(), rect, QWidget::DrawChildren);
    return out;
}

//* one view of folders
class FolderMotion : public QObject
{
    Q_OBJECT

public:
    FolderMotion(DolphinMotion *engine, QAbstractScrollArea *area, QWidget *dolphinView, QGraphicsWidget *content)
        : QObject(engine)
        , _engine(engine)
        , _area(area)
        , _content(content)
        , _clock(nullptr, [this](qreal ms) {
            advance(ms);
        })
    {
        connect(area, &QObject::destroyed, this, &QObject::deleteLater);
        connect(dolphinView, SIGNAL(urlChanged(QUrl)), this, SLOT(changed(QUrl)));
        connect(dolphinView, SIGNAL(directoryLoadingCompleted()), this, SLOT(loaded()));
        // by the time the view says so its files are gone. The hidden navigator of the view's
        // container knows earlier. It has no parent, so whose it is shows with the first change
        const auto windows = QApplication::topLevelWidgets();
        for (auto widget : windows) {
            if (widget->inherits("KUrlNavigator")) {
                connect(widget, SIGNAL(urlAboutToBeChanged(QUrl)), this, SLOT(aboutToChange()));
            }
        }
    }

    ~FolderMotion() override
    {
        if (_area) {
            finish();
        }
    }

private Q_SLOTS:
    void aboutToChange()
    {
        if (!_engine->enabled() || !_area->isVisible() || (_navigator && sender() != _navigator)) {
            return;
        }
        _candidate = sender();
        if (_history.isEmpty()) {
            // the folder it was opened with. The function is in KIO, which is loaded in Dolphin but not linked
            // here; a const method is called like a function that takes the object first
            using LocationUrl = QUrl (*)(const void *, int);
            if (const auto locationUrl = reinterpret_cast<LocationUrl>(dlsym(RTLD_DEFAULT, "_ZNK13KUrlNavigator11locationUrlEi"))) {
                _start = locationUrl(sender(), -1);
            }
        }
        _before = pictureOf(_area, _content);
        // the change follows at once or not at all
        QMetaObject::invokeMethod(
            this,
            [this] {
                _before = QPixmap();
            },
            Qt::QueuedConnection);
    }

    void changed(const QUrl &url)
    {
        const int direction = follow(url);
        if (_before.isNull() || direction == 0) {
            finish();
            return;
        }
        _navigator = _candidate;

        if (!_old) {
            _old = new QGraphicsPixmapItem;
            _old->setZValue(-1);
            _content->scene()->addItem(_old);
        }
        _old->setPixmap(_before);
        _at = canvasOf(_area)->mapToScene(0, headerBottom(_content));
        _out.begin(_area->layoutDirection() == Qt::RightToLeft ? -direction : direction);
        _in = _out;
        _isLoaded = false;
        _age = 0;
        place();
        _clock.start(_area, _engine->duration() / Spring::Move);
    }

    void loaded()
    {
        _isLoaded = true;
    }

private:
    //* where the url lies: 1 further in, -1 back
    int follow(const QUrl &url)
    {
        if (_history.isEmpty()) {
            if (!_start.isValid()) {
                _history = {url};
                return 0;
            }
            _history = {_start};
        }
        if (_here > 0 && _history[_here - 1] == url) {
            --_here;
            return -1;
        }
        if (_here + 1 < _history.size() && _history[_here + 1] == url) {
            ++_here;
            return 1;
        }
        // up the tree is back, also when it was not visited; a place beside is a step on
        const int direction = url.isParentOf(_history[_here]) ? -1 : 1;
        _history.resize(++_here);
        _history << url;
        return direction;
    }

    void advance(qreal ms)
    {
        if (!_area || !_old) {
            _clock.stop();
            return;
        }
        _age += ms;
        _out.advance(ms);
        // a folder that takes longer to list than the old one needs to give way comes in when it is there
        ViewChange next = _in;
        next.advance(ms);
        if (_isLoaded || next.newOpacity() == 0 || _age > MaximumWait) {
            _in = next;
        }
        if (_out.isDone() && _in.isDone()) {
            finish();
        } else {
            place();
        }
    }

    void place()
    {
        _old->setPos(_at + QPointF(_out.oldPosition(), 0));
        _old->setOpacity(_out.oldOpacity());
        _content->setTransform(QTransform::fromTranslate(_in.newPosition(), 0));
        _content->setOpacity(_in.newOpacity());
        if (const auto widget = headerOf(_content)) {
            widget->setFlag(QGraphicsItem::ItemIgnoresParentOpacity);
            widget->setTransform(QTransform::fromTranslate(-_in.newPosition(), 0));
        }
    }

    void finish()
    {
        _clock.stop();
        _out.end();
        _in.end();
        delete std::exchange(_old, nullptr);
        _content->setTransform({});
        _content->setOpacity(1);
        if (const auto widget = headerOf(_content)) {
            widget->setFlag(QGraphicsItem::ItemIgnoresParentOpacity, false);
            widget->setTransform({});
        }
    }

    static constexpr qreal MaximumWait = 1000;

    const DolphinMotion *_engine;
    QPointer<QAbstractScrollArea> _area;
    QPointer<QGraphicsWidget> _content;
    FrameClock _clock;

    QPointer<QObject> _candidate;
    QPointer<QObject> _navigator;
    QUrl _start;
    QList<QUrl> _history;
    qsizetype _here = 0;

    QPixmap _before;
    QGraphicsPixmapItem *_old = nullptr;
    QPointF _at;
    ViewChange _out;
    ViewChange _in;
    bool _isLoaded = false;
    qreal _age = 0;
};

//* a part of a picture of the rows
class RowPicture : public QGraphicsItem
{
public:
    using QGraphicsItem::QGraphicsItem;

    //* `part` is in logical px
    void show(const QPixmap &picture, const QRectF &part)
    {
        if (_part.size() != part.size()) {
            prepareGeometryChange();
        }
        _picture = picture;
        _part = part;
        update();
    }

    QRectF boundingRect() const override
    {
        return {QPointF(), _part.size()};
    }

    void paint(QPainter *painter, const QStyleOptionGraphicsItem *, QWidget *) override
    {
        const qreal ratio = _picture.devicePixelRatio();
        painter->drawPixmap(boundingRect(), _picture, QRectF(_part.topLeft() * ratio, _part.size() * ratio));
    }

private:
    QPixmap _picture;
    QRectF _part;
};

//* cuts a row off below a height, or turns its arrow
class RowEffect : public QGraphicsEffect
{
public:
    explicit RowEffect(DolphinMotion *engine)
        : _engine(engine)
    {
    }

    void set(qreal bottom, qreal turn)
    {
        if (_bottom != bottom || _turn != turn) {
            _bottom = bottom;
            _turn = turn;
            update();
        }
    }

protected:
    void draw(QPainter *painter) override
    {
        painter->save();
        const QRectF rect = sourceBoundingRect();
        if (_bottom < rect.bottom()) {
            painter->setClipRect(QRectF(rect.topLeft(), QPointF(rect.right(), std::max(rect.top(), _bottom))), Qt::IntersectClip);
        }
        _engine->setArrowTurn(_turn);
        drawSource(painter);
        _engine->setArrowTurn(0);
        painter->restore();
    }

private:
    DolphinMotion *_engine;
    qreal _bottom = 0;
    qreal _turn = 0;
};

//* the layout of Dolphin's KItemRange
struct ItemRange {
    int index;
    int count;
};

//* a folder that unfolds in the details view or in the folders panel
/**
Dolphin puts the rows where they belong at once. A transform on top lets those below the
folder travel there, and its own come into view above them. Rows that have no place in the
view any more are gone by then, so they are shown from a picture.
*/
class TreeMotion : public QObject
{
    Q_OBJECT

public:
    TreeMotion(DolphinMotion *engine, QAbstractScrollArea *area, QGraphicsWidget *content, QObject *model)
        : QObject(engine)
        , _engine(engine)
        , _area(area)
        , _content(content)
        , _itemRect(reinterpret_cast<ItemRect>(dlsym(RTLD_DEFAULT, "_ZNK13KItemListView8itemRectEi")))
        , _clock(nullptr, [this](qreal ms) {
            advance(ms);
        })
    {
        connect(area, &QObject::destroyed, this, &QObject::deleteLater);
        if (!_itemRect) {
            return;
        }
        // by their index, because the type of an argument is Dolphin's
        const auto listen = [&](const char *signal, const char *slot) {
            const int from = model->metaObject()->indexOfSignal(signal);
            if (from >= 0) {
                QMetaObject::connect(model, from, this, metaObject()->indexOfSlot(slot), Qt::DirectConnection);
            }
        };
        _isFilling = isEmpty();
        listen("directoryLoadingCompleted()", "filled()");
        listen("directoryLoadingCanceled()", "filled()");
        listen("itemsChanged(KItemRangeList,QSet<QByteArray>)", "changed(QList<ItemRange>,QSet<QByteArray>)");
        listen("itemsInserted(KItemRangeList)", "inserted(QList<ItemRange>)");
        listen("itemsRemoved(KItemRangeList)", "removed(QList<ItemRange>)");
    }

    ~TreeMotion() override
    {
        if (_content) {
            finish();
        }
    }

private Q_SLOTS:
    void filled()
    {
        _isFilling = false;
    }

    //* A folder says that it is open before its files are there, and that it is closed before they are gone.
    void changed(const QList<ItemRange> &ranges, const QSet<QByteArray> &roles)
    {
        if (ranges.size() != 1 || !roles.contains("isExpanded")) {
            return;
        }
        if (_isFilling || _content->opacity() < 1) {
            finish();
            return;
        }
        const int folder = ranges.first().index;
        if (_isMoving && _isOpen && folder > _folder && folder <= _folder + _count) {
            return; // it unfolds with the one it is in
        }
        if (_hasChanged) { // there is a picture for each, and only one could move
            finish();
            return;
        }
        _hasChanged = true;
        QMetaObject::invokeMethod(this, [this] {
            _hasChanged = false;
        }, Qt::QueuedConnection);

        const bool again = folder == _folder && _clock.isActive();
        if (!again) {
            finish();
        }
        _before = {};
        const QRectF row = rectOf(folder);
        if (!_engine->enabled() || !_area || !_area->isVisible() || row.bottom() <= headerBottom(_content) || row.bottom() >= viewHeight()) {
            finish();
            return;
        }
        _folder = folder;
        _before = {pictureOf(_area, _content), qreal(headerBottom(_content)), row.bottom(), _isMoving ? height() : -1, {}};
        _before.age.start();
        _turn = again ? Spring::Motion{1 - _turn.offset, -_turn.speed} : Spring::Motion{1, 0};
        _bottom = row.bottom();
        _scroll = scroll();
        _clock.start(_area, _engine->duration() / Spring::Move);
        place();
    }

    void inserted(const QList<ItemRange> &ranges)
    {
        const int count = total(ranges);
        if (_isMoving && _isOpen && areInside(ranges, _folder + 1 + _count)) {
            resize(_count + count);
        } else if (follows(ranges)) {
            const qreal shown = _isMoving ? height() : 0;
            begin(true, count, shown);
        } else {
            finish();
        }
    }

    void removed(const QList<ItemRange> &ranges)
    {
        const int count = total(ranges);
        if (follows(ranges)) {
            const qreal full = count * rectOf(_folder).height();
            const qreal shown = _before.shown >= 0 ? _before.shown : std::min(full, viewHeight() - _before.bottom);
            begin(false, count, shown);
        } else if (_isMoving && _isOpen && areInside(ranges, _folder + _count) && ranges.last().index + ranges.last().count <= _folder + 1 + _count) {
            resize(_count - count);
        } else {
            finish();
            _isFilling = _isFilling || isEmpty();
        }
    }

private:
    using ItemRect = QRectF (*)(const void *, int);

    //* for the files of a folder that opens, in ms; later the picture may be out of date
    static constexpr qint64 MaximumWait = 1000;

    struct Before {
        QPixmap picture;
        qreal top = 0; // of the picture
        qreal bottom = 0; // of the folder's row
        qreal shown = -1; // the height that its files took up, if they were moving
        QElapsedTimer age;
    };

    //* a const method is called like a function that takes the object first
    QRectF rectOf(int index) const
    {
        return _itemRect(static_cast<const QGraphicsObject *>(_content.data()), index);
    }

    bool isEmpty() const
    {
        return rectOf(0).isEmpty();
    }

    qreal viewHeight() const
    {
        return _content->size().height();
    }

    qreal scroll() const
    {
        return _content->property("scrollOffset").toReal();
    }

    static int total(const QList<ItemRange> &ranges)
    {
        int count = 0;
        for (const ItemRange &range : ranges) {
            count += range.count;
        }
        return count;
    }

    bool areInside(const QList<ItemRange> &ranges, int last) const
    {
        return !ranges.isEmpty() && ranges.first().index > _folder && ranges.last().index <= last;
    }

    //* these are the files of the folder that has just changed
    bool follows(const QList<ItemRange> &ranges) const
    {
        return !_before.picture.isNull() && _before.age.elapsed() < MaximumWait && ranges.size() == 1 && ranges.first().index == _folder + 1;
    }

    //* where the folder's row ends now
    qreal bottom() const
    {
        return _bottom + _scroll - scroll();
    }

    //* the height that its files are to take up in the view; more of them fit once it is scrolled
    qreal goal() const
    {
        return std::min(_full, std::max(0.0, viewHeight() - bottom()));
    }

    //* of the folder's files, as far as they are in the view
    qreal height() const
    {
        return _goal + _rows.offset;
    }

    void begin(bool open, int count, qreal shown)
    {
        const QRectF row = rectOf(_folder);
        // a list that gets shorter may have to scroll
        _shift = {open ? 0 : _before.bottom - row.bottom(), 0};
        _bottom = row.bottom();
        _scroll = scroll();
        _isOpen = open;
        _count = open ? count : 0;
        _full = open ? rectOf(_folder + count).bottom() - row.bottom() : 0;
        _goal = goal();
        _rows.offset = shown - _goal;
        if (!_isMoving) {
            _rows.speed = 0;
        }
        _start = shown;
        _opacity = 0;
        _isMoving = true;
        _old = std::exchange(_before, {});
        _clock.start(_area, _engine->duration() / Spring::Move);
        place();
    }

    //* more files came in, or some went, while it opens
    void resize(int count)
    {
        const qreal shown = height();
        _count = count;
        _full = rectOf(_folder + count).bottom() - rectOf(_folder).bottom();
        _goal = goal();
        _rows.offset = shown - _goal;
        place();
    }

    void advance(qreal ms)
    {
        if (!_area || !_content) {
            _clock.stop();
            return;
        }
        _turn.advance(ms, Spring::Move);
        _rows.advance(ms, Spring::Move);
        _shift.advance(ms, Spring::Move);
        if (_turn.resting(0.004)) {
            _turn = {};
        }
        if (_rows.resting(0.3) && _shift.resting(0.3)) {
            _isMoving = false;
            delete std::exchange(_picture, nullptr);
        }
        if (!_isMoving && _turn.offset == 0) {
            const Before before = std::exchange(_before, {}); // its files may still come
            finish();
            _before = before;
        } else {
            place();
        }
    }

    RowEffect *effectOf(QGraphicsWidget *row)
    {
        auto effect = dynamic_cast<RowEffect *>(row->graphicsEffect());
        if (!effect) {
            effect = new RowEffect(_engine);
            row->setGraphicsEffect(effect);
        }
        return effect;
    }

    void place()
    {
        const qreal ratio = _area->devicePixelRatio();
        // on whole pixels, like the text in the rows
        const auto snapped = [ratio](qreal y) {
            return std::round(y * ratio) / ratio;
        };
        const qreal bottom = this->bottom();
        _goal = goal();
        const qreal shift = _isMoving ? snapped(_shift.offset) : 0;
        const qreal height = _isMoving ? snapped(std::max(0.0, this->height())) : 0;
        _opacity = std::max(_opacity, _goal > 0 ? std::clamp(height / _goal, 0.0, 1.0) : 1.0);

        qreal last = 0; // how far the rows below go that are still there
        QHash<QGraphicsWidget *, QPointer<QGraphicsWidget>> rows;
        const auto items = _content->childItems();
        for (auto item : items) {
            const auto row = item->isWidget() ? static_cast<QGraphicsWidget *>(item) : nullptr;
            if (!row || !row->isVisible() || !(row->inherits("KItemListWidget") || row->inherits("KItemListGroupHeader"))) {
                continue;
            }
            const qreal y = row->pos().y();
            const bool isFolder = y < bottom - 1 && y + row->size().height() > bottom - 1;
            const bool isFile = _isMoving && _isOpen && y >= bottom - 1 && y < bottom + _full - 1;
            const bool isBelow = _isMoving && y >= bottom - 1 && !isFile;
            const qreal dy = shift + (isBelow ? height - snapped(_goal) : 0);
            if (isBelow) {
                last = std::max(last, y + row->size().height() - bottom - _full);
            }
            if (dy == 0 && !isFile && !(isFolder && _turn.offset > 0)) {
                continue;
            }
            rows.insert(row, row);
            row->setTransform(QTransform::fromTranslate(0, dy));
            row->setOpacity(isFile ? _opacity : 1);
            if (isFile) {
                effectOf(row)->set(bottom + height - y, 0);
            } else if (isFolder && _turn.offset > 0) {
                effectOf(row)->set(row->size().height(), std::min(1.0, _turn.offset));
            } else if (row->graphicsEffect()) {
                row->setGraphicsEffect(nullptr);
            }
        }
        for (auto it = _touched.cbegin(); it != _touched.cend(); ++it) {
            if (it.value() && !rows.contains(it.key())) {
                reset(it.value());
            }
        }
        _touched = rows;

        if (!_isMoving) {
            return;
        }
        // the files that go, or the rows below that have to leave the view
        const qreal from = _old.bottom - _old.top + (_isOpen ? std::max(0.0, _old.shown) + last : 0);
        const QSizeF size = _old.picture.deviceIndependentSize();
        const qreal to = _isOpen ? size.height() : std::min(size.height(), from + height);
        const qreal at = bottom + shift + (_isOpen ? height + last : 0);
        if (from >= to || at >= viewHeight()) {
            if (_picture) {
                _picture->hide();
            }
            return;
        }
        if (!_picture) {
            _picture = new RowPicture(_content);
        }
        _picture->show(_old.picture, QRectF(0, from, size.width(), to - from));
        _picture->setPos(0, at);
        _picture->setOpacity(_isOpen || _start <= 0 ? 1 : std::clamp(height / _start, 0.0, 1.0));
        _picture->QGraphicsItem::show();
    }

    static void reset(QGraphicsWidget *row)
    {
        row->setTransform({});
        row->setOpacity(1);
        row->setGraphicsEffect(nullptr);
    }

    void finish()
    {
        _clock.stop();
        _isMoving = false;
        _turn = _rows = _shift = {};
        _before = _old = {};
        delete std::exchange(_picture, nullptr);
        for (const auto &row : std::as_const(_touched)) {
            if (row) {
                reset(row);
            }
        }
        _touched.clear();
    }

    DolphinMotion *_engine;
    QPointer<QAbstractScrollArea> _area;
    QPointer<QGraphicsWidget> _content;
    ItemRect _itemRect;
    FrameClock _clock;

    //* the folder's index and its files'
    int _folder = -1;
    int _count = 0;
    bool _isOpen = false;
    bool _isMoving = false;
    //* The folder's list is being read. The model then opens again what was open before.
    bool _isFilling = false;
    //* since control last went back to the event loop
    bool _hasChanged = false;
    //* where its row ends, when the view was scrolled to there
    qreal _bottom = 0;
    qreal _scroll = 0;
    //* the height of its files, and of those that fit in the view
    qreal _full = 0;
    qreal _goal = 0;
    qreal _start = 0;
    qreal _opacity = 0;
    Spring::Motion _rows;
    Spring::Motion _shift;
    //* its arrow, from 1 to 0
    Spring::Motion _turn;
    //* until its files come or go
    Before _before;
    Before _old;
    RowPicture *_picture = nullptr;
    QHash<QGraphicsWidget *, QPointer<QGraphicsWidget>> _touched;
};

//* what a breadcrumb bar showed before its folder changed, on its way out
/**
It lies on the bar and lets more and more of the new crumbs through. What is the same in
both stays as it is.
*/
class OldCrumbs : public QWidget
{
public:
    explicit OldCrumbs(QWidget *bar)
        : QWidget(bar)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        setFocusPolicy(Qt::NoFocus);
    }

    QPixmap picture;
    qreal opacity = 1;

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter painter(this);
        // the picture has the window around the pill in it, which may be see-through
        QPainterPath pill;
        pill.addRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), height() / 2.0 - 1, height() / 2.0 - 1);
        painter.setClipPath(pill);
        painter.setOpacity(opacity);
        painter.drawPixmap(0, 0, picture);
    }
};

//* a breadcrumb bar whose folder changes: the crumbs that are not in both fade
class CrumbMotion : public QObject
{
    Q_OBJECT

public:
    CrumbMotion(DolphinMotion *engine, QWidget *bar)
        : QObject(engine)
        , _engine(engine)
        , _bar(bar)
        , _clock(nullptr, [this](qreal ms) {
            advance(ms);
        })
    {
        connect(bar, &QObject::destroyed, this, &QObject::deleteLater);
        connect(bar, SIGNAL(urlAboutToBeChanged(QUrl)), this, SLOT(aboutToChange()));
        connect(bar, SIGNAL(urlChanged(QUrl)), this, SLOT(changed()));
        bar->installEventFilter(this);
    }

    ~CrumbMotion() override
    {
        finish();
    }

    bool eventFilter(QObject *object, QEvent *event) override
    {
        // the bar makes its new crumbs after it has told of the change, and they would lie on top;
        // this comes before the next frame
        if (event->type() == QEvent::ChildAdded && _old && static_cast<QChildEvent *>(event)->child() != _old) {
            QMetaObject::invokeMethod(
                this,
                [this] {
                    if (_old) {
                        _old->raise();
                    }
                },
                Qt::QueuedConnection);
        }
        return QObject::eventFilter(object, event);
    }

private Q_SLOTS:
    void aboutToChange()
    {
        const auto editor = _bar->findChild<QComboBox *>();
        if (!_engine->enabled() || !_bar->isVisible() || (editor && editor->isVisible())) {
            return;
        }
        // in the middle of a change this has what is left of the older crumbs in it
        _before = lastFrame(_bar, _bar->rect());
        // the change follows at once or not at all
        QMetaObject::invokeMethod(
            this,
            [this] {
                _before = QPixmap();
            },
            Qt::QueuedConnection);
    }

    void changed()
    {
        finish();
        if (_before.isNull()) {
            return;
        }
        _old = new OldCrumbs(_bar);
        _old->picture = std::exchange(_before, QPixmap());
        _old->setGeometry(_bar->rect());
        _old->show();
        _left = {.offset = 1};
        _clock.start(_bar, _engine->duration() / Spring::Move);
    }

private:
    void advance(qreal ms)
    {
        _left.advance(ms, Spring::Move);
        if (!_old || _old->size() != _bar->size() || _left.resting(0.004)) {
            finish();
            return;
        }
        _old->opacity = _left.offset;
        _old->update();
    }

    void finish()
    {
        _clock.stop();
        delete _old;
    }

    const DolphinMotion *_engine;
    QPointer<QWidget> _bar;
    FrameClock _clock;
    QPixmap _before;
    QPointer<OldCrumbs> _old;
    //* from 1 to 0
    Spring::Motion _left;
};

//* the files of one view
/**
Dolphin moves and fades them itself, along curves of its own. A transform on top makes
up the difference to the spring, and the opacity is set again each time Dolphin does.
*/
class FileMotion : public QObject
{
    Q_OBJECT

public:
    FileMotion(DolphinMotion *engine, QAbstractScrollArea *area, QObject *animations)
        : QObject(engine)
        , _engine(engine)
        , _area(area)
        , _clock(nullptr, [this](qreal ms) {
            advance(ms);
        })
    {
        connect(animations, &QObject::destroyed, this, &QObject::deleteLater);
        // by their index, because the type of an argument is Dolphin's
        const auto listen = [&](const char *signal, const char *slot) {
            const int from = animations->metaObject()->indexOfSignal(signal);
            if (from >= 0) {
                QMetaObject::connect(animations, from, this, metaObject()->indexOfSlot(slot), Qt::DirectConnection);
            }
        };
        listen("started(QGraphicsWidget*,KItemListViewAnimation::AnimationType,QVariant)", "started(QGraphicsWidget*,int,QVariant)");
        listen("finished(QGraphicsWidget*,KItemListViewAnimation::AnimationType)", "finished(QGraphicsWidget*,int)");
    }

    ~FileMotion() override
    {
        for (const Move &move : std::as_const(_moves)) {
            reset(move);
        }
    }

private Q_SLOTS:
    void started(QGraphicsWidget *widget, int type, const QVariant &value)
    {
        if (!_engine->enabled() || (type != Moving && type != Deleting)) {
            return;
        }
        Move &move = _moves[widget];
        if (!move.widget || move.isLost()) {
            move = {widget, widget->pos(), widget->pos()};
            // Dolphin's animation ticks on its own, also after ours
            connect(widget, &QGraphicsWidget::xChanged, this, &FileMotion::moved, Qt::UniqueConnection);
            connect(widget, &QGraphicsWidget::yChanged, this, &FileMotion::moved, Qt::UniqueConnection);
            connect(widget, &QGraphicsWidget::opacityChanged, this, &FileMotion::moved, Qt::UniqueConnection);
        }
        move.isOver = false;
        if (type == Deleting) {
            move.gone = 0;
            _sinceDeletion.start();
        } else {
            move.next = value.toPointF();
            move.wait = _sinceDeletion.isValid() && _sinceDeletion.elapsed() < SameChange ? Spring::GapDelay : 0;
            if (move.wait == 0) {
                move.turn();
            }
        }
        place(move);
        _clock.start(_area, _engine->duration() / Spring::Move);
    }

    void finished(QGraphicsWidget *widget, int type)
    {
        const auto it = _moves.find(widget);
        if (it == _moves.end()) {
            return;
        }
        it->isOver = true;
        if (type == Deleting) {
            // Dolphin uses it again for another file, and may have made it ready for that already
            const Move move = *it;
            _moves.erase(it);
            reset(move);
        }
    }

    void moved()
    {
        const auto it = _moves.constFind(static_cast<QGraphicsWidget *>(sender()));
        if (it != _moves.cend() && !it->isLost()) {
            place(*it);
        }
    }

private:
    //* KItemListViewAnimation::AnimationType
    enum Type {
        Moving = 0,
        Deleting = 2,
    };

    //* Dolphin starts to move the others at most this many ms after one leaves
    static constexpr qint64 SameChange = 20;

    struct Move {
        QPointer<QGraphicsWidget> widget;
        //* where it goes, and where it goes after the wait
        QPointF goal;
        QPointF next;
        qreal wait = 0;
        Spring::Motion x;
        Spring::Motion y;
        //* for how long it has been leaving
        qreal gone = -1;
        //* Dolphin's own animation is
        bool isOver = false;

        void turn()
        {
            x.offset += goal.x() - next.x();
            y.offset += goal.y() - next.y();
            goal = next;
        }

        //* Dolphin has put it elsewhere, without an animation
        bool isLost() const
        {
            return isOver && widget->pos() != next;
        }
    };

    static void reset(const Move &move)
    {
        if (move.widget) {
            if (move.gone >= 0) {
                move.widget->setOpacity(1);
            }
            move.widget->setTransform({});
        }
    }

    static void place(const Move &move)
    {
        const QPointF off = move.goal + QPointF(move.x.offset, move.y.offset) - move.widget->pos();
        QTransform transform = QTransform::fromTranslate(off.x(), off.y());
        if (move.gone >= 0) {
            const QPointF centre = move.widget->boundingRect().center();
            const qreal progress = Spring::progress(move.gone / Spring::Leave);
            const qreal scale = 1 - (1 - Spring::LeaveScale) * progress;
            transform.translate(centre.x(), centre.y()).scale(scale, scale).translate(-centre.x(), -centre.y());
            move.widget->setOpacity(1 - progress);
        }
        move.widget->setTransform(transform);
    }

    void advance(qreal ms)
    {
        for (auto it = _moves.begin(); it != _moves.end();) {
            Move &move = *it;
            if (move.gone >= 0) {
                move.gone += ms;
            }
            const auto go = [&move](qreal ms) {
                move.x.advance(ms, Spring::Move);
                move.y.advance(ms, Spring::Move);
            };
            if (move.wait > ms) {
                move.wait -= ms;
                go(ms);
            } else {
                const qreal before = std::max(0.0, move.wait);
                go(before);
                if (move.wait > 0) {
                    move.wait = 0;
                    move.turn();
                }
                go(ms - before);
            }

            const bool rests = move.gone < 0 && move.wait <= 0 && move.isOver && move.x.resting(0.1) && move.y.resting(0.1);
            if (!move.widget || move.isLost() || rests) {
                reset(move);
                it = _moves.erase(it);
            } else {
                place(move);
                ++it;
            }
        }
        if (_moves.isEmpty()) {
            _clock.stop();
        }
    }

    const DolphinMotion *_engine;
    QPointer<QAbstractScrollArea> _area;
    FrameClock _clock;
    QHash<QGraphicsWidget *, Move> _moves;
    QElapsedTimer _sinceDeletion;
};

void DolphinMotion::registerBreadcrumb(QWidget *bar)
{
    if (_areas.contains(bar)) {
        return;
    }
    _areas.insert(bar);
    connect(bar, &QObject::destroyed, this, &DolphinMotion::unregisterWidget);
    new CrumbMotion(this, bar);
}

void DolphinMotion::registerWidget(QAbstractScrollArea *area)
{
    const auto canvas = qobject_cast<QGraphicsView *>(area->viewport());
    if (!area->inherits("KItemListContainer") || !canvas || !canvas->scene() || _areas.contains(area)) {
        return;
    }
    QWidget *view = area->parentWidget();
    while (view && !view->inherits("DolphinView")) {
        view = view->parentWidget();
    }
    const auto items = canvas->scene()->items();
    const auto content = std::ranges::find_if(items, [](const QGraphicsItem *item) {
        return item->isWidget() && static_cast<const QGraphicsWidget *>(item)->inherits("KItemListView");
    });
    if (content == items.end()) {
        return;
    }
    _areas.insert(area);
    connect(area, &QObject::destroyed, this, &DolphinMotion::unregisterWidget);

    const auto list = static_cast<QGraphicsWidget *>(*content);
    // the folders panel has a tree too; Dolphin's controller owns the list and its model
    if (const QObject *controller = list->parent()) {
        const auto siblings = controller->children();
        for (auto model : siblings) {
            if (model->inherits("KFileItemModel")) {
                new TreeMotion(this, area, list, model);
            }
        }
    }
    if (!view) {
        return;
    }
    // in columns a folder opens beside the one it is in
    if (!view->inherits("DolphinColumnsView")) {
        new FolderMotion(this, area, view, list);
    }
    const auto children = list->children();
    for (auto child : children) {
        if (child->inherits("KItemListViewAnimation")) {
            new FileMotion(this, area, child);
        }
    }
}
}

#include "qdrntdolphinmotion.moc"
