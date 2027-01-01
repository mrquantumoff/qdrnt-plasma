/*
    SPDX-FileCopyrightText: 2026 Niccolò Venerandi <niccolo@venerandi.com>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include <KAboutData>
#include <KCrash>
#include <KDBusService>
#include <KLocalizedContext>
#include <KLocalizedString>
#include <KWindowSystem>
#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QKeySequence>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>

#include "basemodel.h"
#include "filteredmodel.h"
#include "globalaccelmodel.h"

using namespace Qt::StringLiterals;

// Lists the actions that have a key, with the window manager and the desktop shell first
class ShortcutsOverviewModel : public FilteredShortcutsModel
{
public:
    enum {
        KeysRole = BaseModel::IsRemovableRole + 1,
    };

    using FilteredShortcutsModel::FilteredShortcutsModel;

    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override
    {
        // Components are shown through their actions, with recursive filtering
        if (!sourceParent.isValid()) {
            return false;
        }
        return FilteredShortcutsModel::filterAcceptsRow(sourceRow, sourceParent) && !keys(sourceModel()->index(sourceRow, 0, sourceParent)).isEmpty();
    }

    QVariant data(const QModelIndex &index, int role) const override
    {
        if (role == KeysRole) {
            return keys(mapToSource(index)).join(u", ");
        }
        return FilteredShortcutsModel::data(index, role);
    }

    QHash<int, QByteArray> roleNames() const override
    {
        QHash<int, QByteArray> roles = FilteredShortcutsModel::roleNames();
        roles.insert(KeysRole, "keys");
        return roles;
    }

protected:
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override
    {
        if (!left.parent().isValid()) {
            static const QStringList firstComponents = {u"kwin"_s, u"plasmashell"_s, u"org.kde.krunner.desktop"_s};
            auto rank = [](const QModelIndex &index) {
                const qsizetype rank = firstComponents.indexOf(index.data(BaseModel::ComponentRole).toString());
                return rank < 0 ? firstComponents.size() : rank;
            };
            if (rank(left) != rank(right)) {
                return rank(left) < rank(right);
            }
        }
        return left.row() < right.row();
    }

private:
    static QStringList keys(const QModelIndex &sourceIndex)
    {
        QStringList keys;
        const auto shortcuts = sourceIndex.data(BaseModel::ActiveShortcutsRole).value<QSet<QKeySequence>>();
        for (const QKeySequence &shortcut : shortcuts) {
            // Volume, media, brightness, power and similar keys are labelled on the keyboard itself
            const Qt::Key key = shortcut[0].key();
            if ((key < Qt::Key_Back || key > Qt::Key_Redo) && key <= Qt::Key_MediaLast) {
                keys.append(shortcut.toString(QKeySequence::NativeText));
            }
        }
        keys.sort();
        return keys;
    }
};

int main(int argc, char **argv)
{
    QCoreApplication::setAttribute(Qt::AA_DisableSessionManager);
    QApplication app(argc, argv);
    app.setWindowIcon(QIcon::fromTheme(u"preferences-desktop-keyboard-shortcut"_s));
    KCrash::initialize();

    KLocalizedString::setApplicationDomain(QByteArrayLiteral("org.qdrnt.shortcuts"));

    KAboutData about(u"shortcuts"_s,
                     i18n("Keyboard Shortcuts"),
                     QStringLiteral(QDRNT_VERSION),
                     i18n("Show the global keyboard shortcuts"),
                     KAboutLicense::GPL);
    about.setOrganizationDomain("qdrnt.org");
    about.setDesktopFileName(u"org.qdrnt.shortcuts"_s);
    about.setProgramLogo(app.windowIcon());
    KAboutData::setApplicationData(about);

    {
        QCommandLineParser parser;
        about.setupCommandLine(&parser);
        parser.process(app);
        about.processCommandLine(&parser);
    }

    KDBusService service(KDBusService::Unique);

    GlobalAccelModel globalAccelModel;
    ShortcutsOverviewModel shortcutsModel(nullptr);
    shortcutsModel.setSourceModel(&globalAccelModel);
    shortcutsModel.sort(0);
    globalAccelModel.load();

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextObject(new KLocalizedContext(&engine));
    engine.setInitialProperties({{u"shortcutsModel"_s, QVariant::fromValue(&shortcutsModel)}});
    engine.loadFromModule("org.qdrnt.shortcuts", "Shortcuts");

    QObject::connect(&service, &KDBusService::activateRequested, &engine, [&engine] {
        for (QObject *object : engine.rootObjects()) {
            if (auto window = qobject_cast<QQuickWindow *>(object)) {
                KWindowSystem::updateStartupId(window);
                KWindowSystem::activateWindow(window);
                window->setVisible(true);
                window->raise();
            }
        }
    });

    return app.exec();
}
