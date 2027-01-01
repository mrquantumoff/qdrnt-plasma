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
#include <QStyleFactory>
#include <QTest>

#include <ctime>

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
        component.setData("import QtQuick\nimport QtQuick.Controls\nApplicationWindow { width: 600; height: 400; visible: true\n" + contents + "}", QUrl());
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

private Q_SLOTS:
    void initTestCase()
    {
        const auto style = QStyleFactory::create(QStringLiteral("qdrnt"));
        QVERIFY(style);
        _style = new CountingStyle(style);
        qApp->setStyle(_style);
        setGlaze(true);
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

    void paintsNoControlAgain()
    {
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
    // offscreen, where there are no shaders: this is about what is lit, not how it looks
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    QApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    QuickGlazeTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "quickglazetest.moc"
