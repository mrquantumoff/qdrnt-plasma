/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "shortcutsmodel.h"

#include <QCollator>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QKeySequence>
#include <QStandardPaths>

#include <algorithm>
#include <utility>

#include <KDescendantsProxyModel>
#include <KDirWatch>
#include <KSycoca>

#include "basemodel.h"
#include "filteredmodel.h"
#include "globalaccelmodel.h"

using namespace Qt::StringLiterals;

class ActiveShortcutsModel : public FilteredShortcutsModel
{
public:
    using FilteredShortcutsModel::FilteredShortcutsModel;

    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override
    {
        // Components are shown through recursive filtering when one of their actions is
        if (!sourceParent.isValid()) {
            return false;
        }
        const QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
        if (index.data(BaseModel::ActiveShortcutsRole).value<QSet<QKeySequence>>().isEmpty()) {
            return false;
        }
        return FilteredShortcutsModel::filterAcceptsRow(sourceRow, sourceParent);
    }
};

ShortcutsModel::ShortcutsModel(QObject *parent)
    : QSortFilterProxyModel(parent)
    , m_globalAccelModel(new GlobalAccelModel(this))
    , m_activeModel(new ActiveShortcutsModel(this))
    , m_flatModel(new KDescendantsProxyModel(this))
{
    m_activeModel->setSourceModel(m_globalAccelModel);
    m_flatModel->setSourceModel(m_activeModel);
    setSourceModel(m_flatModel);

    connect(m_globalAccelModel, &QAbstractItemModel::modelReset, this, [this] {
        m_loading = false;
        Q_EMIT loadingChanged();
        if (std::exchange(m_outdated, false)) {
            reload();
        }
    });
    connect(m_activeModel, &FilteredShortcutsModel::filterChanged, this, &ShortcutsModel::filterChanged);

    followChanges();
    reload();
}

// On the desktop the widget is always open, so the list has to change by itself
void ShortcutsModel::followChanges()
{
    m_changed.setSingleShot(true);
    m_changed.setInterval(1000); // longer than kglobalaccel needs to take in a new application
    connect(&m_changed, &QTimer::timeout, this, &ShortcutsModel::reload);
    const auto changed = qOverload<>(&QTimer::start);

    // kglobalaccel has no signal for a new component. It saves each change, but not what a new application brings.
    const QString file = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/kglobalshortcutsrc"_s;
    auto watch = new KDirWatch(this);
    watch->addFile(file);
    connect(watch, &KDirWatch::dirty, &m_changed, changed);
    connect(watch, &KDirWatch::created, &m_changed, changed);
    connect(KSycoca::self(), &KSycoca::databaseChanged, &m_changed, changed);
}

QVariant ShortcutsModel::data(const QModelIndex &index, int role) const
{
    const QModelIndex activeIndex = m_flatModel->mapToSource(mapToSource(index));
    switch (role) {
    case ComponentNameRole:
        return activeIndex.parent().data(Qt::DisplayRole);
    case ShortcutsTextRole: {
        const auto shortcuts = activeIndex.data(BaseModel::ActiveShortcutsRole).value<QSet<QKeySequence>>();
        QStringList texts;
        for (const QKeySequence &shortcut : shortcuts) {
            texts.append(shortcut.toString(QKeySequence::NativeText));
        }
        QCollator collator;
        std::sort(texts.begin(), texts.end(), collator);
        return texts.join(u", ");
    }
    }
    return QSortFilterProxyModel::data(index, role);
}

QHash<int, QByteArray> ShortcutsModel::roleNames() const
{
    QHash<int, QByteArray> roles = QSortFilterProxyModel::roleNames();
    roles.insert(ComponentNameRole, "componentName");
    roles.insert(ShortcutsTextRole, "shortcutsText");
    return roles;
}

QString ShortcutsModel::filter() const
{
    return m_activeModel->filter();
}

void ShortcutsModel::setFilter(const QString &filter)
{
    m_activeModel->setFilter(filter);
}

bool ShortcutsModel::loading() const
{
    return m_loading;
}

void ShortcutsModel::reload()
{
    if (m_loading) {
        m_outdated = true;
        return;
    }
    if (!m_globalAccelModel->isValid()) {
        return;
    }
    m_loading = true;
    Q_EMIT loadingChanged();
    m_globalAccelModel->load();
}

void ShortcutsModel::invoke(int row)
{
    const QModelIndex activeIndex = m_flatModel->mapToSource(mapToSource(index(row, 0)));
    if (!activeIndex.parent().isValid()) {
        return;
    }
    QString dbusPath = activeIndex.parent().data(BaseModel::ComponentRole).toString();
    // D-Bus paths can only contain ASCII letters, digits and '_'
    std::replace_if(
        dbusPath.begin(),
        dbusPath.end(),
        [](QChar ch) {
            const char16_t c = ch.unicode();
            return !(c == '_' || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'));
        },
        u'_');
    QDBusMessage msg =
        QDBusMessage::createMethodCall(u"org.kde.kglobalaccel"_s, u"/component/" + dbusPath, u"org.kde.kglobalaccel.Component"_s, u"invokeShortcut"_s);
    msg << activeIndex.data(BaseModel::ActionRole).toString();
    QDBusConnection::sessionBus().call(msg, QDBus::NoBlock);
}

bool ShortcutsModel::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const
{
    // Only actions, their components become section headers
    return m_flatModel->mapToSource(m_flatModel->index(sourceRow, 0, sourceParent)).parent().isValid();
}

#include "moc_shortcutsmodel.cpp"
