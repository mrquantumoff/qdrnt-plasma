/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#pragma once

#include <QQmlEngine>
#include <QSortFilterProxyModel>
#include <QTimer>

class KDescendantsProxyModel;
class GlobalAccelModel;
class ActiveShortcutsModel;

// Flat list of the global shortcuts that have a key assigned, for a ListView with sections
class ShortcutsModel : public QSortFilterProxyModel
{
    Q_OBJECT
    QML_ELEMENT

    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)

public:
    enum Roles {
        ComponentNameRole = Qt::UserRole + 100,
        ShortcutsTextRole,
    };
    Q_ENUM(Roles)

    explicit ShortcutsModel(QObject *parent = nullptr);

    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString filter() const;
    void setFilter(const QString &filter);

    bool loading() const;

    Q_INVOKABLE void reload();
    Q_INVOKABLE void invoke(int row);

Q_SIGNALS:
    void filterChanged();
    void loadingChanged();

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;

private:
    void followChanges();

    GlobalAccelModel *m_globalAccelModel;
    ActiveShortcutsModel *m_activeModel;
    KDescendantsProxyModel *m_flatModel;
    QTimer m_changed;
    bool m_loading = false;
    bool m_outdated = false; // changed while it was loading
};
