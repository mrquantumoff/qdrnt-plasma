/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "qdrntcontentmotion.h"

#include "qdrnt_logging.h"

#include <QCoreApplication>
#include <QEvent>
#include <QMatrix4x4>
#include <QPropertyAnimation>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlProperty>
#include <QQuickWidget>
#include <QQuickWindow>
#include <QTimer>
#include <QVarLengthArray>

#include <private/qquickitem_p.h>
#include <private/qquickwindow_p.h>

#include <algorithm>
#include <cmath>

namespace Qdrnt
{
//* times to 99 % of the way in ms, see docs/motion.md
static constexpr double MoveTime = 240;
static constexpr double LeaveTime = 160;
static constexpr double FadeTime = Motion::FadeIn;
//* rows close a gap this long after the one that leaves it began to
static constexpr double GapDelay = 90;
static constexpr double LeaveShrink = 0.06;
//* a lifted row's card is there until this much of the way is left
static constexpr double CardFade = 0.17;
//* a view needs a moment to take away what has left
static constexpr double Afterwards = 50;
//* after a hitch things go on from where they were, and do not jump
static constexpr double LongestStep = 50;

//* an easing curve ends, so its duration covers 99.9 %: this much more than the 99 %
static constexpr double CurveLength = 1.39;

static qreal critical(qreal t)
{
    constexpr qreal w = Motion::Settled * CurveLength;
    static const qreal end = 1 - (1 + w) * std::exp(-w);
    return t <= 0 ? 0 : t >= 1 ? 1 : (1 - (1 + w * t) * std::exp(-w * t)) / end;
}

static const char adoptedProperty[] = "_qdrnt_motion";

//______________________________________________________________________________
class ItemMover::Shift : public QQuickTransform
{
public:
    explicit Shift(QQuickItem *item)
    {
        appendToItem(item);
    }

    void set(const QPointF &by)
    {
        if (by != _by) {
            _by = by;
            update();
        }
    }

    void applyTo(QMatrix4x4 *matrix) const override
    {
        matrix->translate(_by.x(), _by.y());
    }

private:
    QPointF _by;
};

ItemMover::Way::Way() = default;
ItemMover::Way::~Way() = default;

ItemMover::ItemMover(QObject *parent)
    : QAbstractAnimation(parent)
{
}

ItemMover::~ItemMover() = default;

void ItemMover::setSpeed(qreal factor)
{
    if (factor != _speed) {
        _speed = factor;
        Q_EMIT speedChanged();
    }
}

int ItemMover::moveTime() const
{
    return qRound(MoveTime * _speed);
}

int ItemMover::leaveTime() const
{
    return qRound(LeaveTime * _speed);
}

ItemMover::Way &ItemMover::way(QQuickItem *item)
{
    const auto known = _ways.find(item);
    if (known != _ways.end()) {
        if (known->second.item) {
            return known->second;
        }
        // another item at the address of one that is gone
        _ways.erase(known);
    }

    Way &way = _ways[item];
    way.item = item;
    way.opacity = item->opacity();
    way.scale = item->scale();
    way.z = item->z();
    way.shift = std::make_unique<Shift>(item);
    if (state() == Stopped) {
        _time = 0;
        start();
    }
    return way;
}

void ItemMover::enter(QQuickItem *page, const QPointF &from)
{
    turn(page, from, false);
}

void ItemMover::exit(QQuickItem *page, const QPointF &to)
{
    turn(page, to, true);
}

void ItemMover::turn(QQuickItem *page, const QPointF &side, bool leaving)
{
    if (!page) {
        return;
    }
    const bool fresh = !_ways.contains(page) || !_ways[page].item;
    Way &way = this->way(page);
    const double away = side.x() + side.y() < 0 ? -1 : 1;
    if (fresh) {
        way.kind = Way::Page;
        way.opacity = 1;
        way.presence.jump(leaving ? 0 : away);
    }
    way.side = side * away;
    way.leaving = leaving;
    way.presence.target = leaving ? away : 0;
    way.presence.setTime(std::max(1.0, MoveTime * _speed));
    way.age = 0;
    way.moved = false;
    show(way);
}

void ItemMover::finish(QQuickItem *page)
{
    const auto it = _ways.find(page);
    if (it != _ways.end() && !it->second.moved) {
        restore(page);
    }
}

void ItemMover::travel(QQuickItem *item, const QPointF &from, const QPointF &to, bool waits, QQmlComponent *card)
{
    const QPointF back = from - to;
    if (!item || back.isNull() || _speed <= 0) {
        return;
    }
    const bool fresh = !_ways.contains(item) || !_ways[item].item;
    Way &way = this->way(item);
    if (fresh && waits) {
        way.wait = GapDelay * _speed;
    }
    // from where it is seen now, at the speed it has
    way.x.position += back.x();
    way.y.position += back.y();
    way.length = std::hypot(way.x.position, way.y.position);
    // up and down leads, which bends the way into an arc
    const bool arc = std::abs(way.x.position) > 1 && std::abs(way.y.position) > 1;
    way.x.setTime(MoveTime * _speed);
    way.y.setTime(MoveTime * _speed * (arc ? Motion::Lead : 1));
    for (Motion::Spring *axis : {&way.x, &way.y}) {
        // sent somewhere nearer than its speed would take it: slow down instead of going past
        const double rush = axis->velocity + axis->omega * axis->position;
        if (rush * axis->position <= 0) {
            axis->velocity -= rush;
        }
    }

    if (card && !way.card) {
        const auto object = card->create(card->creationContext());
        way.card = qobject_cast<QQuickItem *>(object);
        if (way.card) {
            way.card->setParent(item);
            way.card->setParentItem(item);
            item->setZ(way.z + 10);
        } else {
            qCWarning(QDRNT) << "no card:" << card->errorString();
            delete object;
        }
    }
    show(way);
}

void ItemMover::leave(QQuickItem *item, QObject *attached)
{
    if (!item || _speed <= 0) {
        return;
    }
    connect(attached, SIGNAL(reused()), this, SLOT(reused()), Qt::UniqueConnection);
    Way &way = this->way(item);
    way.leaving = true;
    way.age = 0;
    way.presence.jump(0);
    way.presence.target = 1;
    way.presence.setTime(LeaveTime * _speed);
}

void ItemMover::reused()
{
    restore(static_cast<QQuickItem *>(sender()->parent()));
}

void ItemMover::dip(QQuickItem *item)
{
    Way &way = this->way(item);
    way.kind = Way::Header;
    way.presence.jump(0);
    way.presence.target = 1;
    way.presence.setTime(MoveTime * _speed);
}

QPointF ItemMover::offset(QQuickItem *item) const
{
    const auto it = _ways.find(item);
    return it == _ways.end() ? QPointF() : QPointF(it->second.x.position, it->second.y.position);
}

void ItemMover::restore(QQuickItem *item)
{
    const auto it = _ways.find(item);
    if (it == _ways.end()) {
        return;
    }
    if (it->second.item) {
        land(it->second);
    }
    _ways.erase(it);
}

void ItemMover::updateCurrentTime(int time)
{
    const double ms = std::min<double>(time - _time, LongestStep * std::max(1.0, _speed));
    _time = time;
    if (ms <= 0) {
        return;
    }

    // what is set here can make a view start other ways
    QVarLengthArray<QQuickItem *, 32> items;
    for (const auto &[item, way] : _ways) {
        items.append(item);
    }
    for (const auto item : items) {
        const auto it = _ways.find(item);
        if (it != _ways.end() && !step(it->second, ms)) {
            restore(item);
        }
    }
    if (_ways.empty()) {
        stop();
    }
}

bool ItemMover::step(Way &way, double ms)
{
    if (!way.item) {
        return false;
    }

    if (way.kind == Way::Page && !way.moved && way.still.empty()) {
        // only now does Kirigami have the header in its page
        const auto keep = [&way](QQuickItem *part) {
            way.still.push_back(std::make_unique<Shift>(part));
        };
        for (const char *name : {"header", "footer"}) {
            const auto part = way.item->property(name).value<QQuickItem *>();
            if (part && way.item->isAncestorOf(part)) {
                keep(part);
            }
        }
        // its headers lie above the page and its footers below
        const auto children = way.item->childItems();
        for (const auto child : children) {
            if (child->height() > 0 && (child->y() + child->height() <= 0 || child->y() >= way.item->height())) {
                keep(child);
            }
        }
    }

    way.moved = true;
    way.age += ms;
    way.presence.step(ms);
    way.wait -= ms;
    if (way.wait < 0) {
        const double rest = std::min(ms, -way.wait);
        way.x.step(rest);
        way.y.step(rest);
    }
    show(way);

    if (way.leaving) {
        const double time = way.kind == Way::Page ? MoveTime : LeaveTime;
        return way.item->isVisible() && way.age < time * _speed + Afterwards;
    }
    return !(way.presence.settled(0.001) && way.x.settled(0.05) && way.y.settled(0.05));
}

void ItemMover::show(Way &way)
{
    if (way.kind == Way::Page) {
        const double p = way.presence.position;
        way.shift->set(way.side * p);
        for (const auto &part : way.still) {
            part->set(way.side * -p);
        }
        // the old page is gone at two thirds of the way, the new one shows from one third on
        const qreal opacity = std::clamp(1 - 1.5 * std::abs(p), 0.0, 1.0);
        way.item->setOpacity(way.leaving ? std::min(opacity, way.item->opacity()) : opacity);
        return;
    }
    if (way.kind == Way::Header) {
        way.item->setOpacity(way.opacity * std::abs(1 - 2 * way.presence.position));
        return;
    }

    way.shift->set({way.x.position, way.y.position});
    if (way.card) {
        const double left = std::hypot(way.x.position, way.y.position) / way.length;
        way.card->setOpacity(std::min(1.0, left / CardFade));
    }
    if (way.leaving) {
        way.item->setOpacity(way.opacity * (1 - way.presence.position));
        way.item->setScale(way.scale * (1 - LeaveShrink * way.presence.position));
    }
}

void ItemMover::land(Way &way)
{
    if (way.kind != Way::Row || way.leaving) {
        way.item->setOpacity(way.opacity);
        way.item->setScale(way.scale);
    }
    if (way.card) {
        way.item->setZ(way.z);
        way.card->setParentItem(nullptr);
        way.card->deleteLater();
    }
}

void ItemMover::follow(QQuickItem *view, QQmlComponent *card)
{
    new SortFollower(view, this, card);
}

//______________________________________________________________________________
SortFollower::SortFollower(QQuickItem *view, ItemMover *mover, QQmlComponent *card)
    : QObject(view)
    , _view(view)
    , _mover(mover)
    , _card(card)
{
    connect(view, SIGNAL(modelChanged()), this, SLOT(setModel()));
    setModel();
}

void SortFollower::setModel()
{
    const auto model = qobject_cast<QAbstractItemModel *>(_view->property("model").value<QObject *>());
    if (model == _model) {
        return;
    }
    if (_model) {
        disconnect(_model, nullptr, this, nullptr);
    }
    _model = model;
    _places.clear();
    _others.clear();
    if (model) {
        connect(model, &QAbstractItemModel::layoutAboutToBeChanged, this, &SortFollower::remember);
        connect(model, &QAbstractItemModel::layoutChanged, this, &SortFollower::follow);
    }
}

QQuickItem *SortFollower::itemAt(int row) const
{
    QQuickItem *item = nullptr;
    QMetaObject::invokeMethod(_view, "itemAtIndex", Q_RETURN_ARG(QQuickItem *, item), Q_ARG(int, row));
    return item;
}

int SortFollower::rowOf(const QQuickItem *item) const
{
    int row = -1;
    QMetaObject::invokeMethod(_view,
                              "indexAt",
                              Q_RETURN_ARG(int, row),
                              Q_ARG(qreal, item->x() + item->width() / 2),
                              Q_ARG(qreal, item->y() + item->height() / 2));
    return row >= 0 && itemAt(row) == item ? row : -1;
}

QList<QQuickItem *> SortFollower::shown() const
{
    auto items = _view->property("contentItem").value<QQuickItem *>()->childItems();
    const auto highlight = _view->property("highlightItem").value<QQuickItem *>();
    items.removeIf([highlight](const QQuickItem *item) {
        return !item->isVisible() || item == highlight;
    });
    return items;
}

void SortFollower::remember()
{
    _places.clear();
    _others.clear();
    if (!_mover || _mover->speed() <= 0 || !_view->isVisible()) {
        return;
    }
    const auto items = shown();
    for (const auto item : items) {
        const int row = rowOf(item);
        if (row >= 0) {
            _places.append({_model->index(row, 0), item->position() + _mover->offset(item), item});
        } else {
            _others.insert(item, item->position());
        }
    }
}

void SortFollower::follow()
{
    if (_places.isEmpty()) {
        return;
    }
    QMetaObject::invokeMethod(_view, "forceLayout");

    std::sort(_places.begin(), _places.end(), [](const Place &a, const Place &b) {
        return a.index.row() < b.index.row();
    });
    // the longest run of rows that kept their order made room, the others were moved
    const int count = _places.size();
    QVarLengthArray<int, 32> length(count, 1), before(count, -1);
    const auto above = [](const QPointF &a, const QPointF &b) {
        return a.y() < b.y() || (a.y() == b.y() && a.x() < b.x());
    };
    int last = 0;
    for (int i = 0; i < count; ++i) {
        for (int j = 0; j < i; ++j) {
            if (above(_places[j].seenAt, _places[i].seenAt) && length[j] >= length[i]) {
                length[i] = length[j] + 1;
                before[i] = j;
            }
        }
        if (length[i] >= length[last]) {
            last = i;
        }
    }
    QVarLengthArray<bool, 32> moved(count, true);
    for (int i = last; i >= 0; i = before[i]) {
        moved[i] = false;
    }

    // everything in another order is another list
    if (count - length[last] > ItemMover::Few) {
        return;
    }
    // the same delegate now shows another row
    for (const auto &place : std::as_const(_places)) {
        _mover->restore(place.item);
    }
    QSet<QQuickItem *> crossed;
    const auto items = shown();
    for (int i = 0; i < count; ++i) {
        const auto item = _places[i].index.isValid() ? itemAt(_places[i].index.row()) : nullptr;
        if (!item) {
            continue;
        }
        const QPointF from = _places[i].seenAt;
        const QPointF to = item->position();
        _mover->travel(item, from, to, false, moved[i] ? _card : nullptr);
        for (const auto other : items) {
            if (other->y() + other->height() > std::min(from.y(), to.y()) && other->y() < std::max(from.y(), to.y()) + item->height()) {
                crossed.insert(other);
            }
        }
    }
    for (const auto item : items) {
        if (rowOf(item) >= 0) {
            continue;
        }
        const auto old = _others.constFind(item);
        if (old == _others.cend() || *old != item->position()) {
            _mover->enter(item, {});
        } else if (crossed.contains(item)) {
            _mover->dip(item);
        }
    }
}

//______________________________________________________________________________
ContentMotion::ContentMotion(QObject *parent)
    : QObject(parent)
    , _mover(new ItemMover(this))
{
    _spring.setCustomType(critical);
}

void ContentMotion::setSpeed(qreal factor)
{
    const bool changed = factor != _mover->speed();
    _mover->setSpeed(factor);
    if (!_started) {
        if (factor <= 0) {
            return;
        }
        _started = true;
        // the effects of the compositor are not an application's views
        if (qApp->inherits("KWin::Application")) {
            return;
        }
        qApp->installEventFilter(this);
        const auto windows = qApp->allWindows();
        for (const auto window : windows) {
            if (const auto quick = qobject_cast<QQuickWindow *>(window); quick && quick->isVisible()) {
                watch(quick);
            }
        }
    } else if (changed) {
        // Behaviors and page rows were given a time
        for (const auto window : std::as_const(_windows)) {
            scan(window->contentItem());
        }
    }
}

bool ContentMotion::eventFilter(QObject *object, QEvent *event)
{
    if (event->type() == QEvent::Show) {
        if (object->isWindowType()) {
            if (const auto window = qobject_cast<QQuickWindow *>(object)) {
                watch(window);
            }
        } else if (object->isWidgetType()) {
            // draws from a window of its own that is never shown
            if (const auto widget = qobject_cast<QQuickWidget *>(object)) {
                watch(widget->quickWindow());
            }
        }
    }
    return false;
}

void ContentMotion::watch(QQuickWindow *window)
{
    if (_windows.contains(window)) {
        return;
    }
    _windows.insert(window);
    connect(window, &QObject::destroyed, this, [this, window] {
        _windows.remove(window);
    });
    scan(window->contentItem());

    // the list of new items is private to Qt, so this needs the very Qt it was built with
    if (qstrcmp(qVersion(), QT_VERSION_STR) == 0) {
        connect(window, &QQuickWindow::afterAnimating, this, [this, window] {
            collect(window);
        });
        return;
    }
    const auto timer = new QTimer(window);
    timer->setSingleShot(true);
    timer->setInterval(1000);
    connect(timer, &QTimer::timeout, this, [this, window] {
        scan(window->contentItem());
    });
    connect(window, &QQuickWindow::afterAnimating, timer, [timer] {
        if (!timer->isActive()) {
            timer->start();
        }
    });
}

void ContentMotion::collect(QQuickWindow *window)
{
    // an item that enters a scene is marked so, and stays in this list until the frame is drawn
    QVarLengthArray<QQuickItem *, 32> entered;
    for (auto item = QQuickWindowPrivate::get(window)->dirtyItemList; item; item = QQuickItemPrivate::get(item)->nextDirtyItem) {
        if (QQuickItemPrivate::get(item)->dirtyAttributes & QQuickItemPrivate::Window) {
            entered.append(item);
        }
    }
    for (const auto item : entered) {
        adoptBehaviors(item);
        consider(item);
    }
}

void ContentMotion::scan(QQuickItem *item)
{
    adoptBehaviors(item);
    consider(item);
    const auto children = item->childItems();
    for (const auto child : children) {
        scan(child);
    }
}

ContentMotion::Kind ContentMotion::kindOf(const QQuickItem *item)
{
    // types written in QML (Foo_QMLTYPE_3, Foo_QML_7) have a meta object each, some every instance
    const QMetaObject *meta = item->metaObject();
    while (std::strchr(meta->className(), '_')) {
        meta = meta->superClass();
    }
    const auto known = _kinds.constFind(meta);
    if (known != _kinds.cend()) {
        return *known;
    }
    Kind kind = None;
    for (auto base = meta; base; base = base->superClass()) {
        const QByteArrayView name(base->className());
        if (name == "QQuickStackView") {
            kind = Stack;
        } else if (name == "QQuickListView" || name == "QQuickGridView") {
            kind = List;
        } else if (name == "ColumnView") {
            kind = Columns;
        }
    }
    _kinds.insert(meta, kind);
    return kind;
}

void ContentMotion::consider(QQuickItem *item)
{
    const Kind kind = kindOf(item);
    if (kind == None || (kind != Columns && item->property(adoptedProperty).toBool())) {
        return;
    }
    item->setProperty(adoptedProperty, true);
    // not while a frame is put together
    QMetaObject::invokeMethod(
        this,
        [this, item = QPointer(item), kind] {
            if (item) {
                adopt(item, kind);
            }
        },
        Qt::QueuedConnection);
}

//* the file an object was written in
static QString origin(const QObject *object)
{
    const auto context = object ? qmlContext(object) : nullptr;
    return context ? context->baseUrl().toString() : QString();
}

static bool contains(const QString &file, std::initializer_list<QLatin1StringView> places)
{
    return std::any_of(places.begin(), places.end(), [&file](QLatin1StringView place) {
        return file.contains(place);
    });
}

void ContentMotion::adopt(QQuickItem *item, Kind kind)
{
    using namespace Qt::StringLiterals;

    if (kind == Columns) {
        // Kirigami slides its row of pages in C++
        item->setProperty("scrollDuration", qRound(_mover->moveTime() * CurveLength));
        const auto children = item->childItems();
        for (const auto child : children) {
            if (const auto slide = child->findChild<QPropertyAnimation *>(Qt::FindDirectChildrenOnly)) {
                slide->setEasingCurve(_spring);
            }
        }
        return;
    }

    if (kind == List) {
        const QString file = origin(item);
        // moves its rows itself
        if (file.contains("/plasma/notifications/"_L1)) {
            return;
        }
        // the rows of menus, tab bars and the like are not the view's: they can be deleted when they
        // are taken away, but a view with transitions still looks at them
        const auto model = item->property("model").value<QObject *>();
        if (model && model->inherits("QQmlObjectModel")) {
            return;
        }
        QStringList stock;
        for (const char *name : {"move", "moveDisplaced"}) {
            if (origin(item->property(name).value<QObject *>()).contains("/plasma/kickoff/"_L1)) {
                stock << QString::fromLatin1(name);
            }
        }
        create(u"ListMotion"_s, item, {{u"stock"_s, stock}});

        if (file.contains("/plasma/kickoff/"_L1)) {
            const auto kickoff = qmlContext(item)->contextProperty(u"kickoff"_s).value<QObject *>();
            if (const auto source = kickoff ? kickoff->property("dragSource") : QVariant(); source.isValid()) {
                create(u"KickoffMotion"_s, item, {{u"dragSource"_s, source}});
            }
        }
        return;
    }

    // what a style gives every StackView is replaced, what an application wrote for its own is not
    QStringList replaced;
    for (const auto change : {"push"_L1, "pop"_L1, "replace"_L1}) {
        bool ours = true;
        for (const auto side : {"Enter"_L1, "Exit"_L1}) {
            const QString file = origin(QQmlProperty::read(item, change + side).value<QObject *>());
            ours &= file.isEmpty()
                || contains(file,
                            {"/org/kde/desktop/"_L1,
                             "/org/kde/breeze/"_L1,
                             "/org/kde/plasma/components/"_L1,
                             "/QtQuick/Controls/"_L1,
                             "/kirigami/controls/PageRow.qml"_L1,
                             "/plasma/kickoff/"_L1,
                             "/plasma/volume/HorizontalStackView.qml"_L1});
        }
        if (ours) {
            replaced << change;
        }
    }
    // StackMotion looks at which way it goes, and its animations are not there before it runs
    if (const auto transition = item->property("replaceEnter").value<QObject *>()) {
        qmlExecuteDeferred(transition);
    }
    // Kirigami's pages have their header above them, outside of the view
    const bool clips = !origin(item).contains("/kirigami/controls/PageRow.qml"_L1);
    create(u"StackMotion"_s, item, {{u"replaced"_s, replaced}, {u"clips"_s, clips}});

    if (origin(item).contains("/systemtray/"_L1)) {
        create(u"TrayMotion"_s, item, {});
    }
}

void ContentMotion::adoptBehaviors(QQuickItem *item)
{
    using namespace Qt::StringLiterals;

    for (const auto child : item->children()) {
        // "Behavior on x { NumberAnimation … }" is a child of what it animates
        if (!child->inherits("QQuickBehavior")
            || !contains(origin(child), {"/org/kde/desktop/"_L1, "/org/kde/breeze/"_L1, "/org/kde/kirigami/"_L1, "/org/kde/plasma/"_L1, "/usr/share/plasma/"_L1})) {
            continue;
        }
        // its animation is not there before it first runs
        qmlExecuteDeferred(child);
        const auto animation = child->property("animation").value<QObject *>();
        if (!animation || !animation->inherits("QQuickPropertyAnimation") || animation->inherits("QQuickSmoothedAnimation")
            || animation->inherits("QQuickSpringAnimation")) {
            continue;
        }
        if (!animation->property(adoptedProperty).isValid()) {
            const QString name = child->property("targetProperty").value<QQmlProperty>().name();
            const bool fades = name == "opacity"_L1 || name.contains("color"_L1, Qt::CaseInsensitive);
            animation->setProperty("easing", QVariant::fromValue(fades ? QEasingCurve(QEasingCurve::Linear) : _spring));
            animation->setProperty(adoptedProperty, fades ? FadeTime : MoveTime * CurveLength);
            connect(animation, SIGNAL(durationChanged(int)), this, SLOT(retime()));
        }
        setTime(animation);
    }
}

void ContentMotion::retime()
{
    setTime(sender());
}

void ContentMotion::setTime(QObject *animation) const
{
    // 0 is a Behavior that is turned off
    if (animation->property("duration").toInt() > 0) {
        animation->setProperty("duration", qMax(1, qRound(animation->property(adoptedProperty).toDouble() * _mover->speed())));
    }
}

void ContentMotion::create(const QString &file, QQuickItem *view, QVariantMap properties)
{
    const auto engine = qmlEngine(view);
    if (!engine) {
        return;
    }
    auto &component = _components[{engine, file}];
    if (!component) {
        component = new QQmlComponent(engine, QUrl(QStringLiteral("qrc:/qdrnt/%1.qml").arg(file)), QQmlComponent::PreferSynchronous, engine);
        connect(component, &QObject::destroyed, this, [this, engine, file] {
            _components.remove({engine, file});
        });
    }
    properties.insert({{QStringLiteral("view"), QVariant::fromValue(view)}, {QStringLiteral("mover"), QVariant::fromValue(_mover)}});
    if (const auto motion = component->createWithInitialProperties(properties)) {
        motion->setParent(view);
    } else {
        qCWarning(QDRNT) << "no motion for" << view << component->errorString();
    }
}
}
