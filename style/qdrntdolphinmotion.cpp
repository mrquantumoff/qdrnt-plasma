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
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsWidget>
#include <QPainter>
#include <QPainterPath>
#include <QPointer>
#include <QUrl>

#include <dlfcn.h>

namespace Qdrnt
{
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
        _before = picture();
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
        _at = canvas()->mapToScene(0, headerBottom());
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
    QGraphicsView *canvas() const
    {
        return static_cast<QGraphicsView *>(_area->viewport());
    }

    //* the column titles of the details view, which stay
    QGraphicsWidget *header() const
    {
        const auto items = _content->childItems();
        for (auto item : items) {
            if (item->isWidget() && item->isVisible() && static_cast<QGraphicsWidget *>(item)->inherits("KItemListHeaderWidget")) {
                return static_cast<QGraphicsWidget *>(item);
            }
        }
        return nullptr;
    }

    int headerBottom() const
    {
        const auto widget = header();
        return widget ? qRound(widget->geometry().bottom()) : 0;
    }

    QPixmap picture() const
    {
        const QRect area = canvas()->viewport()->rect().adjusted(0, headerBottom(), 0, 0);
        if (area.isEmpty()) {
            return QPixmap();
        }
        const qreal ratio = canvas()->devicePixelRatio();
        QPixmap out((QSizeF(area.size()) * ratio).toSize());
        out.setDevicePixelRatio(ratio);
        out.fill(Qt::transparent);
        // not QGraphicsView::render(), which gives the files no widget to look at
        canvas()->viewport()->render(&out, QPoint(), area, QWidget::DrawChildren);
        return out;
    }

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
        if (const auto widget = header()) {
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
        if (const auto widget = header()) {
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
    if (!view || content == items.end()) {
        return;
    }
    _areas.insert(area);
    connect(area, &QObject::destroyed, this, &DolphinMotion::unregisterWidget);

    const auto list = static_cast<QGraphicsWidget *>(*content);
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
