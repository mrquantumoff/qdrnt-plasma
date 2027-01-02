/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <QApplication>
#include <QCheckBox>
#include <QDir>
#include <QElapsedTimer>
#include <QGridLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QPaintEvent>
#include <QPointingDevice>
#include <QPushButton>
#include <QScrollBar>
#include <QStandardItemModel>
#include <QStyle>
#include <QStyleFactory>
#include <QTabBar>
#include <QTest>
#include <QTreeView>

#include <ctime>

//* counts what is painted, and how often
class Paints : public QObject
{
public:
    Paints()
    {
        qApp->installEventFilter(this);
    }

    bool eventFilter(QObject *object, QEvent *event) override
    {
        if (event->type() == QEvent::Paint) {
            ++counts[object];
            ++total;
            for (const QRect &rect : static_cast<QPaintEvent *>(event)->region()) {
                area += rect.width() * rect.height();
            }
        } else if (event->type() == QEvent::Timer) {
            ++timers;
        }
        return false;
    }

    void reset()
    {
        counts.clear();
        total = area = timers = 0;
    }

    QHash<QObject *, int> counts;
    int total = 0;
    qint64 area = 0;
    int timers = 0;
};

static void setStyle(bool glaze, bool animated = true)
{
    const QString config = qEnvironmentVariable("XDG_CONFIG_HOME");
    QDir().mkpath(config);
    QFile style(config + QLatin1String("/qdrntrc"));
    QVERIFY(style.open(QIODevice::WriteOnly));
    style.write("[Style]\nGlaze=" + QByteArray(glaze ? "true" : "false") + "\nAnimationsEnabled=" + (animated ? "true" : "false") + "\n");
    style.close();
    QMetaObject::invokeMethod(qApp->style(), "configurationChanged");
}

static void move(QWidget &window, const QPoint &at)
{
    QTest::mouseMove(window.windowHandle(), at);
}

static void leave(QWidget &window)
{
    QEvent event(QEvent::Leave);
    QCoreApplication::sendEvent(window.windowHandle(), &event);
}

static void show(QWidget &window, const QSize &size)
{
    window.resize(size);
    window.show();
    QVERIFY(QTest::qWaitForWindowExposed(&window));
    QTest::qWait(50);
}

static int difference(const QImage &a, const QImage &b, const QRect &rect)
{
    int most = 0;
    for (int y = rect.top(); y <= rect.bottom(); ++y) {
        for (int x = rect.left(); x <= rect.right(); ++x) {
            const QColor p = a.pixelColor(x, y);
            const QColor q = b.pixelColor(x, y);
            most = std::max({most, std::abs(p.red() - q.red()), std::abs(p.green() - q.green()), std::abs(p.blue() - q.blue())});
        }
    }
    return most;
}

static qint64 cpu()
{
    timespec time;
    clock_gettime(CLOCK_THREAD_CPUTIME_ID, &time);
    return time.tv_sec * 1000000000LL + time.tv_nsec;
}

class GlazeTest : public QObject
{
    Q_OBJECT

private:
    static QImage picture(QWidget &window)
    {
        return window.grab().toImage();
    }

private Q_SLOTS:
    void initTestCase()
    {
        QCOMPARE(qApp->style()->name(), QStringLiteral("qdrnt"));
    }

    void init()
    {
        setStyle(true);
    }

    void glowsWhenNear()
    {
        QWidget window;
        QPushButton button(QStringLiteral("Near"), &window);
        button.setGeometry(100, 100, 120, 34);
        show(window, {400, 300});
        const QImage dark = picture(window);

        move(window, {160, 220}); // further away than the light reaches
        QTest::qWait(300);
        QCOMPARE(picture(window), dark);

        move(window, {160, 150});
        QTest::qWait(300);
        const QImage near = picture(window);
        const int close = difference(near, dark, button.geometry());
        QVERIFY(close > 5);
        // the whole outline, also at the other side
        QVERIFY(difference(near, dark, QRect(130, 100, 60, 4)) > 2);

        move(window, {110, 117});
        QTest::qWait(400);
        const QImage on = picture(window);
        QVERIFY(difference(on, dark, QRect(100, 100, 30, 34)) > close);
        // more on the side that faces the pointer
        QVERIFY(difference(on, dark, QRect(120, 101, 10, 1)) > difference(on, dark, QRect(190, 101, 10, 1)));

        leave(window);
        QTest::qWait(600);
        QVERIFY(difference(picture(window), dark, window.rect()) <= 1);
    }

    void staysDark()
    {
        QWidget window;
        QPushButton disabled(QStringLiteral("Disabled"), &window);
        disabled.setEnabled(false);
        disabled.setGeometry(20, 20, 120, 34);
        QLineEdit field(&window);
        field.setGeometry(20, 100, 120, 34);
        field.setFocusPolicy(Qt::NoFocus); // the cursor blinks
        QTabBar tabs(&window);
        tabs.setTabsClosable(true);
        tabs.addTab(QStringLiteral("Current"));
        tabs.setGeometry(20, 180, 200, 34);
        show(window, {400, 300});
        const QImage dark = picture(window);
        for (const QPoint &at : {QPoint(80, 60), QPoint(80, 95), QPoint(80, 175)}) {
            move(window, at);
            QTest::qWait(250);
            const QImage now = picture(window);
            QVERIFY2(difference(now, dark, window.rect()) <= 1, qPrintable(QStringLiteral("at %1").arg(at.y())));
        }
    }

    void isOff()
    {
        setStyle(false);
        QWidget window;
        QPushButton button(QStringLiteral("Off"), &window);
        button.setGeometry(100, 100, 120, 34);
        show(window, {400, 300});
        const QImage dark = picture(window);
        move(window, {160, 145});
        QTest::qWait(250);
        QCOMPARE(picture(window), dark);
        // and can be turned on while the window is there
        setStyle(true);
        window.repaint();
        move(window, {161, 145});
        QTest::qWait(250);
        QVERIFY(difference(picture(window), dark, window.rect()) > 5);
        setStyle(false);
        QTest::qWait(50);
        QCOMPARE(picture(window), dark);
    }

    void instantHasNoFades()
    {
        setStyle(true, false);
        QWidget window;
        QPushButton button(QStringLiteral("Instant"), &window);
        button.setGeometry(100, 100, 120, 34);
        show(window, {400, 300});
        Paints paints;
        move(window, {160, 145});
        QTest::qWait(300);
        QCOMPARE(paints.counts.value(&button), 1);
        leave(window);
        QTest::qWait(300);
        QCOMPARE(paints.counts.value(&button), 2);
    }

    void clickSendsAWave()
    {
        QWidget window;
        QPushButton button(QStringLiteral("Wave"), &window);
        button.setGeometry(20, 20, 560, 34);
        QPushButton other(QStringLiteral("Other"), &window);
        other.setGeometry(20, 58, 560, 34);
        show(window, {600, 300});
        // far from the pointer, where the pressed button's own colour can be told from it
        const QRect near(70, 24, 20, 26);
        const QRect far(500, 24, 20, 26);
        const auto handle = window.windowHandle();
        const auto light = [](const QImage &image, const QRect &rect) {
            qint64 sum = 0;
            for (int y = rect.top(); y <= rect.bottom(); ++y) {
                for (int x = rect.left(); x <= rect.right(); ++x) {
                    sum += qGray(image.pixel(x, y));
                }
            }
            return double(sum) / (rect.width() * rect.height());
        };
        for (const auto mouse : {Qt::LeftButton, Qt::RightButton}) {
            move(window, {40, 36});
            QTest::qWait(500);
            const QImage before = picture(window);
            QTest::mousePress(handle, mouse, {}, {40, 36});
            double nearFirst = 0;
            double most = 0;
            double otherMost = 0;
            double atNear = 0;
            QElapsedTimer clock;
            clock.start();
            while (clock.elapsed() < 600) {
                QTest::qWait(16);
                const QImage now = picture(window);
                // against each other: pressing changes all of it
                const double lead = (light(now, near) - light(before, near)) - (light(now, far) - light(before, far));
                if (clock.elapsed() < 120) {
                    nearFirst = std::max(nearFirst, std::abs(lead));
                }
                atNear = std::max(atNear, lead);
                most = std::min(most, lead);
                otherMost = std::max(otherMost, std::abs(light(now, other.geometry()) - light(before, other.geometry())));
            }
            qInfo("button %d: near first %.1f, then far %.1f, the other one %.1f", int(mouse), nearFirst, -most, otherMost);
            if (mouse == Qt::LeftButton) {
                QVERIFY(nearFirst > 5);
                QVERIFY(-most > 5);
            } else {
                QVERIFY(nearFirst < 1);
                QVERIFY(-most < 1);
            }
            QVERIFY(otherMost < 1);
            QTest::mouseRelease(handle, mouse, {}, {40, 36});
            QTest::qWait(400);
            QVERIFY(difference(picture(window), before, far) <= 1);
        }

        Paints paints;
        QTest::qWait(300);
        QCOMPARE(paints.total, 0);
    }

    void waveGoesOnOverTheCurrentTab()
    {
        QWidget window;
        QTabBar tabs(&window);
        tabs.addTab(QStringLiteral("First"));
        tabs.addTab(QStringLiteral("Second"));
        tabs.setGeometry(20, 20, 360, 40);
        show(window, {400, 300});
        const QPoint at = tabs.pos() + tabs.tabRect(1).center();
        move(window, at);
        QTest::qWait(300);
        QTest::mouseClick(window.windowHandle(), Qt::LeftButton, {}, at);
        QCOMPARE(tabs.currentIndex(), 1);
        QTest::qWait(120);
        const QImage during = picture(window);
        QTest::qWait(900);
        const QImage after = picture(window);
        QVERIFY(difference(during, after, tabs.tabRect(1).translated(tabs.pos())) > 10);
        window.repaint();
        QCOMPARE(picture(window), after);
    }

    void touchLeavesNothing()
    {
        QWidget window;
        QPushButton button(QStringLiteral("Touch"), &window);
        button.setGeometry(100, 100, 120, 34);
        QPushButton other(QStringLiteral("Other"), &window);
        other.setGeometry(100, 140, 120, 34);
        show(window, {400, 300});
        const QImage dark = picture(window);
        const auto device = QTest::createTouchDevice();
        QTest::touchEvent(window.windowHandle(), device).press(0, QPoint(160, 120));
        QTest::touchEvent(window.windowHandle(), device).release(0, QPoint(160, 120));
        QTest::qWait(600);
        // the other button was close to the finger
        QCOMPARE(difference(picture(window), dark, other.geometry()), 0);
    }

    void nativeChildren()
    {
        QWidget window;
        QWidget box(&window);
        box.setGeometry(20, 20, 360, 260);
        QPushButton button(QStringLiteral("Native"), &box);
        button.setGeometry(50, 50, 120, 34);
        box.winId();
        show(window, {400, 300});
        const QImage dark = picture(window);
        const QRect rect = button.geometry().translated(box.pos());
        QTest::mouseMove(box.windowHandle(), {190, 60});
        QTest::qWait(300);
        QVERIFY(difference(picture(window), dark, rect) > 5);
        // from one part of the window into another one
        QTest::mouseMove(window.windowHandle(), {212, 80});
        QEvent late(QEvent::Leave);
        QCoreApplication::sendEvent(box.windowHandle(), &late);
        QTest::qWait(300);
        QVERIFY(difference(picture(window), dark, rect) > 5);
        leave(window);
        QTest::qWait(600);
        QVERIFY(difference(picture(window), dark, window.rect()) <= 1);
    }

    void repaintsLittle()
    {
        constexpr int Columns = 40;
        constexpr int Rows = 125;
        QWidget window;
        QList<QPushButton *> buttons;
        for (int i = 0; i < Columns * Rows; ++i) {
            const auto button = new QPushButton(QString::number(i), &window);
            button->setGeometry(310 + i % Columns * 70, 10 + i / Columns * 40, 60, 30);
            buttons << button;
        }
        show(window, {1700, 900});
        Paints paints;
        constexpr int Moves = 200;
        qint64 time[2];
        for (const bool glaze : {false, true}) {
            setStyle(glaze);
            window.repaint();
            move(window, {600, 300});
            QTest::qWait(400);
            paints.reset();
            const qint64 start = cpu();
            for (int i = 0; i < Moves; ++i) {
                move(window, {600 + i * 2, 300 + i});
                QTest::qWait(17);
            }
            time[glaze] = cpu() - start;
            int widgets = paints.counts.size();
            int most = 0;
            for (const auto button : std::as_const(buttons)) {
                most = std::max(most, paints.counts.value(button));
            }
            qInfo("glaze %s: %d moves among %d buttons: %.1f paint events per move on %d widgets, at most %d for one, %.0f px² per move, %.0f µs of CPU per move",
                  glaze ? "on" : "off", Moves, int(buttons.size()), double(paints.total) / Moves, widgets, most, double(paints.area) / Moves, time[glaze] / 1000.0 / Moves);
            if (glaze) {
                QVERIFY(widgets < 120);
                QVERIFY(most <= Moves + 30);
            }
        }

        // finding what is close takes no time worth mentioning
        for (const bool glaze : {false, true}) {
            setStyle(glaze);
            window.repaint();
            move(window, {20, 20});
            QTest::qWait(400);
            paints.reset();
            const qint64 start = cpu();
            for (int i = 0; i < Moves; ++i) {
                move(window, {20 + i, 300 + i});
                QTest::qWait(17);
            }
            time[glaze] = cpu() - start;
            QCOMPARE(paints.total, 0);
        }
        qInfo("away from the buttons: %.0f µs of CPU per move without glaze, %.0f µs with it", time[0] / 1000.0 / Moves, time[1] / 1000.0 / Moves);

        // at most one update per frame
        QTest::qWait(400);
        paints.reset();
        QElapsedTimer clock;
        clock.start();
        int events = 0;
        while (clock.elapsed() < 200) {
            move(window, {900 + events % 50, 400});
            QCoreApplication::processEvents();
            ++events;
        }
        int most = 0;
        for (const auto button : std::as_const(buttons)) {
            most = std::max(most, paints.counts.value(button));
        }
        qInfo("%d events in 200 ms: at most %d paints of one button", events, most);
        QVERIFY(most <= 200 / 16 + 14); // hover has an animation of its own

        // nothing while the pointer rests
        QTest::qWait(600);
        paints.reset();
        QTest::qWait(500);
        qInfo("at rest for 500 ms: %d paint events, %d timers", paints.total, paints.timers);
        QCOMPARE(paints.total, 0);
        QVERIFY(paints.timers <= 1); // that of this wait
    }

    void listsAndScrolling()
    {
        QWidget window;
        QListWidget list(&window);
        list.setGeometry(0, 0, 300, 400);
        for (int i = 0; i < 1000; ++i) {
            list.addItem(QStringLiteral("Item %1").arg(i));
        }
        show(window, {300, 400});
        Paints paints;
        move(window, {100, 200});
        QTest::qWait(400);
        paints.reset();
        for (int i = 0; i < 100; ++i) {
            move(window, {100 + i, 200});
            QTest::qWait(17);
        }
        qInfo("along a row of a list: %.1f paint events per move, %.0f px² each of %d",
              paints.total / 100.0, double(paints.area) / std::max(paints.total, 1), list.viewport()->width() * list.viewport()->height());

        // nothing is left behind where the rows were
        list.verticalScrollBar()->setValue(37);
        QTest::qWait(500);
        const QImage scrolled = picture(window);
        list.viewport()->repaint();
        QCOMPARE(difference(picture(window), scrolled, window.rect()), 0);
    }

    void menus()
    {
        QWidget window;
        show(window, {300, 300});
        move(window, {10, 10});
        QMenu menu;
        for (int i = 0; i < 6; ++i) {
            menu.addAction(QStringLiteral("Action %1").arg(i));
        }
        menu.popup({400, 400});
        QVERIFY(QTest::qWaitForWindowExposed(&menu));
        QTest::qWait(400);
        const QImage dark = picture(menu);
        move(menu, menu.actionGeometry(menu.actions().at(2)).center());
        QTest::qWait(500);
        const QImage lit = picture(menu);
        QVERIFY(difference(lit, dark, menu.actionGeometry(menu.actions().at(1))) > 2);
        QCOMPARE(difference(lit, dark, menu.actionGeometry(menu.actions().at(5))), 0);
    }

    void rowsOfATree()
    {
        QWidget window;
        QTreeView tree(&window);
        QStandardItemModel model(200, 8);
        for (int row = 0; row < 200; ++row) {
            for (int column = 0; column < 8; ++column) {
                model.setItem(row, column, new QStandardItem(QStringLiteral("%1 %2").arg(row).arg(column)));
            }
        }
        tree.setModel(&model);
        tree.setGeometry(0, 0, 900, 600);
        show(window, {900, 600});
        qint64 time[2];
        for (const bool glaze : {false, true}) {
            setStyle(glaze);
            tree.viewport()->repaint();
            const qint64 start = cpu();
            for (int i = 0; i < 50; ++i) {
                tree.viewport()->repaint();
            }
            time[glaze] = (cpu() - start) / 50;
        }
        qInfo("a whole tree with 8 columns: %.2f ms without glaze, %.2f ms with it", time[0] / 1e6, time[1] / 1e6);
    }
};

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QApplication::setStyle(QStringLiteral("qdrnt"));
    GlazeTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "glazetest.moc"
