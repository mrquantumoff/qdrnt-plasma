/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <QApplication>
#include <QDir>
#include <QMouseEvent>
#include <QPointingDevice>
#include <QProxyStyle>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QScopeGuard>
#include <QStyleFactory>
#include <QTest>

#include <ctime>

#include "qdrntglazequick.h"

//* counts what the controls have the style paint
class CountingStyle : public QProxyStyle
{
public:
    using QProxyStyle::QProxyStyle;

    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override
    {
        ++paints;
        QProxyStyle::drawControl(element, option, painter, widget);
    }

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override
    {
        ++paints;
        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }

    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const override
    {
        ++paints;
        QProxyStyle::drawComplexControl(control, option, painter, widget);
    }

    mutable int paints = 0;
};

static qint64 cpu()
{
    timespec time;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &time);
    return time.tv_sec * 1000000000LL + time.tv_nsec;
}

class QuickGlazeTest : public QObject
{
    Q_OBJECT

private:
    QQmlEngine _engine;
    CountingStyle *_style = nullptr;

    void installStyle()
    {
        // all styles share a light, which goes with the last one
        qApp->setStyle(QStringLiteral("fusion"));
        const auto style = QStyleFactory::create(QStringLiteral("qdrnt"));
        QVERIFY(style);
        _style = new CountingStyle(style);
        qApp->setStyle(_style);
        setGlaze(true);
    }

    void setGlaze(bool on)
    {
        const QString config = qEnvironmentVariable("XDG_CONFIG_HOME");
        QDir().mkpath(config);
        QFile file(config + QLatin1String("/qdrntrc"));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("[Style]\nGlaze=" + QByteArray(on ? "true" : "false") + "\n");
        file.close();
        QMetaObject::invokeMethod(_style->baseStyle(), "configurationChanged");
    }

    std::unique_ptr<QQuickWindow> load(const QByteArray &contents)
    {
        QQmlComponent component(&_engine);
        component.setData("import QtQuick\nimport QtQuick.Controls\nimport QtQuick.Templates as T\nApplicationWindow { width: 600; height: 400; visible: true\n" + contents + "}", QUrl());
        auto window = qobject_cast<QQuickWindow *>(component.create());
        if (!window) {
            qWarning() << component.errors();
            return {};
        }
        if (!QTest::qWaitForWindowExposed(window)) {
            return {};
        }
        QTest::qWait(300);
        return std::unique_ptr<QQuickWindow>(window);
    }

    static QQuickItem *light(const QQuickItem *control)
    {
        const auto children = control->childItems();
        for (const auto child : children) {
            if (child->inherits("Qdrnt::GlazeItem")) {
                return child;
            }
        }
        return nullptr;
    }

    static bool isLit(QQuickWindow *window, const char *name)
    {
        return light(window->findChild<QQuickItem *>(QLatin1String(name)));
    }

    //* also finds what a view has made
    static QQuickItem *control(QQuickItem *item, const char *name)
    {
        if (item->objectName() == QLatin1String(name)) {
            return item;
        }
        const auto children = item->childItems();
        for (const auto child : children) {
            if (const auto found = control(child, name)) {
                return found;
            }
        }
        return nullptr;
    }

    static QQuickItem *control(QQuickWindow *window, const char *name)
    {
        return control(window->contentItem(), name);
    }

    static qreal rim(QQuickWindow *window, const char *name)
    {
        const auto item = control(window, name);
        const auto lit = item ? static_cast<Qdrnt::GlazeItem *>(light(item)) : nullptr;
        return lit ? lit->glow.rim : 0;
    }

private Q_SLOTS:
    void initTestCase()
    {
        installStyle();
        if (!load("Button {}")) {
            QSKIP("needs qqc2-desktop-style");
        }
    }

    void lightsWhatIsNear()
    {
        const auto window = load(R"(
            Button { objectName: "near"; x: 50; y: 50; width: 100; height: 32; text: "Near" }
            Button { objectName: "far"; x: 400; y: 300; width: 100; height: 32; text: "Far" }
            Button { objectName: "off"; x: 50; y: 90; width: 100; height: 32; text: "Off"; enabled: false }
            TextField { objectName: "field"; x: 50; y: 130; width: 100 }
            CheckBox { objectName: "check"; x: 170; y: 50; text: "Check" }
            ItemDelegate { objectName: "read"; x: 170; y: 90; width: 100; text: "Read"; hoverEnabled: false }
        )");
        QVERIFY(window);
        QTest::mouseMove(window.get(), {160, 66});
        QTest::qWait(400);
        QVERIFY(isLit(window.get(), "near"));
        QVERIFY(isLit(window.get(), "check"));
        QVERIFY(!isLit(window.get(), "far"));
        QVERIFY(!isLit(window.get(), "off"));
        QVERIFY(!isLit(window.get(), "field"));
        QVERIFY(!isLit(window.get(), "read"));

        // the light lies on what the style has painted, below the label
        const auto button = window->findChild<QQuickItem *>(QStringLiteral("near"));
        QVERIFY(QRectF(0, 0, 100, 32).contains(QRectF(light(button)->position(), light(button)->size())));
        QVERIFY(light(button)->width() > 90 && light(button)->height() > 26);
        QVERIFY(light(button)->z() < 0);

        QEvent leave(QEvent::Leave);
        QCoreApplication::sendEvent(window.get(), &leave);
        QTest::qWait(400);
        QVERIFY(!isLit(window.get(), "near"));
        QVERIFY(!isLit(window.get(), "check"));
    }

    void touchLeavesNothing()
    {
        const auto window = load("Button { objectName: \"button\"; x: 50; y: 50; text: \"Button\" }");
        QVERIFY(window);
        const auto screen = QTest::createTouchDevice();
        QTest::touchEvent(window.get(), screen).press(0, {60, 60});
        QTest::touchEvent(window.get(), screen).release(0, {60, 60});
        QTest::qWait(300);
        QVERIFY(!isLit(window.get(), "button"));
    }

    void switchesOffWhileLit()
    {
        const auto window = load("Button { objectName: \"button\"; x: 50; y: 50; text: \"Button\" }");
        QVERIFY(window);
        QTest::mouseMove(window.get(), {60, 60});
        QTest::qWait(200);
        QVERIFY(isLit(window.get(), "button"));
        setGlaze(false);
        QVERIFY(!isLit(window.get(), "button"));
        QTest::mouseMove(window.get(), {62, 60});
        QTest::qWait(200);
        QVERIFY(!isLit(window.get(), "button"));
        setGlaze(true);
        QTest::mouseMove(window.get(), {64, 60});
        QTest::qWait(200);
        QVERIFY(isLit(window.get(), "button"));
    }

    void followsWhatIsBelowTheRestingPointer()
    {
        const auto window = load(R"(
            ListView { objectName: "list"; width: 300; height: 200; clip: true; model: 40; cacheBuffer: 0
                delegate: ItemDelegate { objectName: "row" + index; width: 300; height: 40; text: index } }
            TabBar { x: 320; width: 240; TabButton { text: "A" } TabButton { objectName: "tab"; text: "B" } }
            Button { objectName: "once"; x: 320; y: 80; width: 100; text: "Once"; onClicked: enabled = false }
            Button { objectName: "opens"; x: 320; y: 200; width: 100; text: "Opens"; onClicked: dialog.open() }
            CheckBox { objectName: "check"; x: 320; y: 300; text: "Check" }
            Dialog { id: dialog; modal: true; x: 0; y: 250; width: 200; height: 100 }
        )");
        QVERIFY(window);
        const auto list = window->findChild<QQuickItem *>(QStringLiteral("list"));
        const auto center = [&](const char *name) {
            const auto item = control(window.get(), name);
            return item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint();
        };
        QTest::mouseMove(window.get(), {100, 100});
        QTest::qWait(400);
        QCOMPARE(rim(window.get(), "row2"), 1);
        list->setProperty("contentY", 80);
        QTest::qWait(500);
        QCOMPARE(rim(window.get(), "row4"), 1);
        QVERIFY(rim(window.get(), "row2") < 0.6);

        for (const char *name : {"tab", "once", "opens"}) {
            QTest::mouseMove(window.get(), center(name));
            QTest::qWait(400);
            QCOMPARE(rim(window.get(), name), 1);
            QTest::mouseClick(window.get(), Qt::LeftButton, {}, center(name));
            QTest::qWait(700);
            QVERIFY2(!isLit(window.get(), name), name);
        }
    }

    void waves()
    {
        const auto window = load(R"(
            TabBar { width: 240; TabButton { text: "A" } TabButton { objectName: "tab"; text: "B" } }
            Button { objectName: "once"; y: 80; width: 300; text: "Once"; onPressed: enabled = false }
            Button { objectName: "right"; y: 140; width: 300; text: "Right" }
            CheckBox { objectName: "check"; y: 200; text: "With a long label" }
        )");
        QVERIFY(window);
        const auto pulse = [&](const char *name) {
            const auto item = light(control(window.get(), name));
            return item ? static_cast<Qdrnt::GlazeItem *>(item)->glow.pulse : Qdrnt::GlazePulse();
        };
        for (const char *name : {"tab", "once", "right", "check"}) {
            const auto item = control(window.get(), name);
            const QPoint at = item->mapToScene(QPointF(item->width() - 12, item->height() / 2)).toPoint();
            const bool isRight = !qstrcmp(name, "right");
            QTest::mouseMove(window.get(), at);
            QTest::qWait(300);
            QVERIFY(pulse(name).isOver());
            QTest::mouseClick(window.get(), isRight ? Qt::RightButton : Qt::LeftButton, {}, at);
            QTest::qWait(60);
            QVERIFY2(pulse(name).isOver() == isRight, name);
            const auto first = pulse(name);
            QTest::qWait(60);
            QVERIFY2(isRight || pulse(name).age > first.age, name);
            if (!qstrcmp(name, "check")) {
                // from the edge of the mark, not from where the label was clicked
                QVERIFY(first.at.x() < 40);
            }
            QTest::qWait(600);
            QVERIFY2(pulse(name).isOver(), name);
        }

        // as Qt does below a tooltip in Plasma's launcher
        class Keeps : public QObject
        {
            bool eventFilter(QObject *, QEvent *event) override
            {
                return event->type() == QEvent::MouseButtonPress;
            }
        } keeps;
        window->installEventFilter(&keeps);
        QTest::mouseClick(window.get(), Qt::LeftButton, {}, control(window.get(), "right")->mapToScene({20, 10}).toPoint());
        QTest::qWait(60);
        QVERIFY(!pulse("right").isOver());
    }

    void listsInOtherDirections()
    {
        const auto window = load(R"(
            TabBar { width: 560; LayoutMirroring.enabled: true; LayoutMirroring.childrenInherit: true
                TabButton { text: "A" } TabButton { objectName: "tab"; text: "B" } TabButton { text: "C" } TabButton { text: "D" } }
            ListView { y: 100; width: 500; height: 40; orientation: ListView.Horizontal; layoutDirection: Qt.RightToLeft; model: 4
                delegate: Button { objectName: "right" + index; width: 100; height: 40; text: index } }
            ListView { y: 180; width: 200; height: 200; verticalLayoutDirection: ListView.BottomToTop; model: 4
                delegate: Button { objectName: "up" + index; width: 200; height: 40; text: index } }
        )");
        QVERIFY(window);
        for (const char *name : {"tab", "right3", "up3"}) {
            const auto item = control(window.get(), name);
            QVERIFY(item);
            QTest::mouseMove(window.get(), item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
            QTest::qWait(400);
            QCOMPARE(rim(window.get(), name), 1);
        }
    }

    void backgrounds()
    {
        const auto window = load(R"(
            ItemDelegate { objectName: "none"; width: 100; height: 40; background: Item {} }
            Button { objectName: "hidden"; x: 120; width: 100; height: 40; text: "B"; Component.onCompleted: background.visible = false }
            ItemDelegate { objectName: "corners"; y: 60; width: 100; height: 40
                background: Rectangle { radius: 3; topLeftRadius: 9 } }
            ItemDelegate { objectName: "nested"; x: 120; y: 60; width: 100; height: 40
                background: Item { Item { anchors.fill: parent; Rectangle { anchors.fill: parent } } } }
        )");
        QVERIFY(window);
        QTest::mouseMove(window.get(), {110, 50});
        QTest::qWait(400);
        QVERIFY(!isLit(window.get(), "none"));
        QVERIFY(!isLit(window.get(), "hidden"));
        QVERIFY(isLit(window.get(), "corners"));
        QVERIFY(isLit(window.get(), "nested"));
    }

    void backgroundsInPlasma()
    {
        // the light looks at the name when it is made
        const QString name = QCoreApplication::applicationName();
        QCoreApplication::setApplicationName(QStringLiteral("plasmashell"));
        installStyle();
        const auto restore = qScopeGuard([&] {
            QCoreApplication::setApplicationName(name);
            installStyle();
        });
        // a row of the launcher, and a notification
        const auto window = load(R"(
            T.ItemDelegate { objectName: "row"; width: 100; height: 40; hoverEnabled: false
                property Item mouseArea: Item {}
                background: Loader { active: false } }
            T.SwipeDelegate { objectName: "notification"; x: 120; width: 100; height: 40; hoverEnabled: true }
        )");
        QVERIFY(window);
        QTest::mouseMove(window.get(), {110, 20});
        QTest::qWait(400);
        QVERIFY(isLit(window.get(), "row"));
        QVERIFY(!isLit(window.get(), "notification"));
    }

    void whatIsCovered()
    {
        const auto window = load(R"(
            Button { objectName: "solid"; width: 100; height: 40; text: "B" }
            Rectangle { width: 50; height: 40 }
            Button { objectName: "clicks"; x: 200; width: 100; height: 40; text: "B" }
            MouseArea { x: 200; width: 50; height: 40 }
            Button { objectName: "open"; y: 100; width: 100; height: 40; text: "B" }
            Rectangle { y: 100; width: 50; height: 40; color: Qt.rgba(1, 0, 0, 0.3) }
            MouseArea { y: 100; width: 50; height: 40; acceptedButtons: Qt.RightButton }
            Item { y: 100; width: 50; height: 40; WheelHandler {} }
            ItemDelegate { objectName: "row"; x: 200; y: 100; width: 200; height: 40
                contentItem: Rectangle { MouseArea { anchors.fill: parent } } }
        )");
        QVERIFY(window);
        const auto at = [&](const QPoint &at, const char *name) {
            QTest::mouseMove(window.get(), at);
            QTest::qWait(450);
            return rim(window.get(), name);
        };
        QVERIFY(at({25, 20}, "solid") < 0.6);
        QCOMPARE(at({75, 20}, "solid"), 1);
        QVERIFY(at({225, 20}, "clicks") < 0.6);
        QCOMPARE(at({275, 20}, "clicks"), 1);
        QCOMPARE(at({25, 120}, "open"), 1);
        QCOMPARE(at({300, 120}, "row"), 1);
    }

    void onlyTheInnermost()
    {
        const auto window = load(R"(
            ItemDelegate { objectName: "outer"; x: 50; y: 50; width: 300; height: 100
                Button { objectName: "inner"; x: 100; y: 30; width: 100; height: 40; text: "B" } }
        )");
        QVERIFY(window);
        int frames = 0;
        connect(window.get(), &QQuickWindow::afterRendering, this, [&frames] {
            ++frames;
        }, Qt::DirectConnection);
        QTest::mouseMove(window.get(), {200, 100});
        QTest::qWait(600);
        QCOMPARE(rim(window.get(), "inner"), 1);
        QVERIFY(!isLit(window.get(), "outer"));
        // also where the light is about to end
        for (const QPoint &at : {QPoint(200, 100), QPoint(200, 209), QPoint(200, 210), QPoint(409, 100)}) {
            QTest::mouseMove(window.get(), at);
            QTest::qWait(600);
            frames = 0;
            QTest::qWait(300);
            QCOMPARE(frames, 0);
        }
    }

    void shapeAfterSwitchingOn()
    {
        setGlaze(false);
        const auto window = load("Button { objectName: \"button\"; x: 50; y: 50; width: 120; height: 34; text: \"Button\" }");
        QVERIFY(window);
        for (int i = 0; i < 2; ++i) {
            setGlaze(true);
            QTest::mouseMove(window.get(), {180 + i, 66});
            QTest::qWait(300);
            const auto light = this->light(control(window.get(), "button"));
            QVERIFY(light);
            QVERIFY(light->width() < 119 && light->height() < 33);
            setGlaze(false);
        }
        setGlaze(true);
    }

    void paintsAmongPlainControls()
    {
        for (const bool glaze : {false, true}) {
            setGlaze(glaze);
            const auto window = load(R"(
                Flow { width: 600; spacing: 4
                    Repeater { model: 3000; T.Button { width: 40; height: 20; background: Rectangle {} } }
                })");
            QVERIFY(window);
            QTest::mouseMove(window.get(), {100, 100});
            QTest::qWait(400);
            qint64 spent = 0;
            for (int i = 0; i < 200; ++i) {
                const qint64 before = cpu();
                QTest::mouseMove(window.get(), {100 + i * 2, 100 + i % 7});
                QTest::qWait(8);
                spent += cpu() - before;
            }
            qInfo("glaze %s: 200 moves among 3000 plain buttons: %.0f us per move", glaze ? "on" : "off", spent / 200e3);
        }
    }

    void paintsNoControlAgain()
    {
        const bool hasLight = qgetenv("QT_QUICK_BACKEND") == "rhi";
        for (const bool glaze : {false, true}) {
            setGlaze(glaze);
            const auto window = load(R"(
                Grid { columns: 40; spacing: 20
                    Repeater { model: 1000; Button { width: 60; height: 30; text: "B"; hoverEnabled: false } }
                })");
            QVERIFY(window);
            int frames = 0;
            connect(window.get(), &QQuickWindow::afterRendering, this, [&frames] {
                ++frames;
            }, Qt::DirectConnection);
            QTest::mouseMove(window.get(), {100, 100});
            QTest::qWait(400);

            _style->paints = frames = 0;
            qint64 spent = 0;
            for (int i = 0; i < 200; ++i) {
                const qint64 before = cpu();
                QTest::mouseMove(window.get(), {100 + i * 2, 100 + i % 7});
                QTest::qWait(8);
                spent += cpu() - before;
            }
            qInfo("glaze %s: 200 moves among 1000 buttons: %d paints by the style, %d frames, %.0f us per move",
                  glaze ? "on" : "off", _style->paints, frames, spent / 200e3);
            QCOMPARE(_style->paints, 0);
            if (!hasLight) {
                QCOMPARE(frames, 0);
            }

            QTest::qWait(400);
            frames = 0;
            QTest::qWait(500);
            QCOMPARE(frames, 0);
            QCOMPARE(_style->paints, 0);
        }
    }
};

int main(int argc, char **argv)
{
    // draws nothing: this is about what is lit, not how it looks. Offscreen, Qt would take its software
    // renderer, which has no shaders and so no light
    if (!qEnvironmentVariableIsSet("QT_QUICK_BACKEND")) {
        qputenv("QT_QUICK_BACKEND", "rhi");
        QQuickWindow::setGraphicsApi(QSGRendererInterface::Null);
    }
    QApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    QuickGlazeTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "quickglazetest.moc"
