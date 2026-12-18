#include "windows.h"
#include "desktops.h"
#include "dock.h"
#include <QApplication>
#include <QProcess>
#include <QTest>
#include <QWindow>
#include <QWidget>
#define CHECK(test)                                                                                     \
    do {                                                                                                \
        if (!(test)) {                                                                                  \
            qCritical() << #test << __LINE__;                                                           \
            return 1;                                                                                   \
        }                                                                                               \
    } while (false)
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    if (app.arguments().contains("--client")) {
        QWidget w;
        w.setWindowTitle("Casandra fixture");
        w.resize(360, 240);
        w.show();
        QTimer::singleShot(90000, &app, &QGuiApplication::quit);
        return app.exec();
    }
    WindowFeed f;
    Dock dock;
    QStringList pins;
    for (int i = 0; i < 50; ++i)
        pins << "fixture" + QString::number(i);
    dock.configure(true, pins);
    QVariantList rows;
    for (int i = 0; i < 200; i++)
        rows << QVariantMap{
            {"id", QString::number(i)}, {"app", pins[i % 50] + ".desktop"}, {"title", "Fixture"}};
    QElapsedTimer t;
    t.start();
    for (int i = 0; i < 1000; i++) {
        auto w = rows[i % 200].toMap();
        w["active"] = bool(i % 2);
        w["title"] = QString::number(i);
        rows[i % 200] = w;
        dock.updateWindows(rows);
    }
    qInfo() << "200 windows, 50 pins, 1000 updates (ms)" << t.elapsed();
    CHECK(dock.groups().size() == 50 && dock.groups().first().toMap()["windows"].toList().size() == 4);
    dock.configure(false, {});
    CHECK(dock.groups().isEmpty());
    f.enable(true);
    if (app.platformName() == "offscreen") {
        CHECK(!f.available() && !f.act("invalid", "close"));
        return 0;
    }
    CHECK(qEnvironmentVariable("WAYLAND_DISPLAY") == "test-casandra");
    if (!QTest::qWaitFor([&] { return f.available(); }, 3000)) {
        qWarning() << "Window protocol unavailable";
        return 77;
    }
    if (f.outputs().size() == 2) {
        dock.configure(true, {"window-test"});
        CHECK(QTest::qWaitFor([&] { return !dock.search("Window test").isEmpty(); }, 4000));
        for (auto action : QStringList{"", "Another"}) {
            CHECK(dock.launch("window-test", action));
            CHECK(QTest::qWaitFor([&] { return f.list().size() == 1; }, 8000));
            auto key = f.list().first().toMap()["id"].toString();
            CHECK(f.act(key, "close"));
            CHECK(QTest::qWaitFor([&] { return f.list().isEmpty(); }, 5000));
        }
        qInfo() << "Pinned launch and desktop action passed";
    }
    QProcess child;
    child.start(app.applicationFilePath(), {"--client"});
    CHECK(child.waitForStarted());
    CHECK(QTest::qWaitFor([&] { return !f.list().isEmpty(); }, 7000));
    auto w = f.list().first().toMap();

    auto id = w["id"].toString();
    CHECK(w["title"] == "Casandra fixture");
    if (qEnvironmentVariableIsSet("CASANDRA_TEST_OWNER_DIR")) {
        CHECK(qEnvironmentVariable("XDG_RUNTIME_DIR") == qEnvironmentVariable("HOME") + "/run");
        Desktops model;
        model.enable(true);
        CHECK(QTest::qWaitFor([&] {
            return model.list().size() == 1 && model.actions().contains("DynamicDesktopsCreate");
        }));
        auto first = model.current();
        model.perform("DynamicDesktopsCreate", first);
        CHECK(QTest::qWaitFor(
            [&] { return !model.busy() && model.current() != first && model.list().size() == 2; }));
        for (auto target : QStringList{model.current(), first}) {
            CHECK(f.act(id, "move", target));
            CHECK(QTest::qWaitFor([&] {
                return !f.list().isEmpty() &&
                       f.list().first().toMap()["desks"].toStringList() == QStringList{target};
            }));
        }
        // The isolated owner removes its own newly created, now empty desktop.
        auto msg = QDBusMessage::createMethodCall("org.kde.kglobalaccel", "/component/kwin",
                                                  "org.kde.kglobalaccel.Component", "invokeShortcut");
        msg << QString("DynamicDesktopsRemove");
        CHECK(QDBusConnection::sessionBus().call(msg).type() == QDBusMessage::ReplyMessage);
        CHECK(QTest::qWaitFor([&] { return model.current() == first && model.list().size() == 1; }));
        qInfo() << "Virtual desktop moves passed";
    }
    if (f.outputs().size() == 2) {
        const auto screens = f.outputs();
        for (int i = 0; i < 50; ++i) {
            auto current = f.list().first().toMap()["output"].toString();
            QString dest = current == screens.first() ? screens.last() : screens.first();
            CHECK(f.act(id, "output", dest));
            CHECK(QTest::qWaitFor(
                [&] { return !f.list().isEmpty() && f.list().first().toMap()["output"] == dest; },
                3000));
        }
        qInfo() << "50 output moves passed";
    }
    CHECK(f.act(id, "minimize"));
    CHECK(QTest::qWaitFor(
        [&] { return !f.list().isEmpty() && f.list().first().toMap()["minimized"].toBool(); }));
    CHECK(f.act(id, "focus"));
    CHECK(QTest::qWaitFor(
        [&] { return !f.list().isEmpty() && f.list().first().toMap()["active"].toBool(); }));
    CHECK(f.act(id, "close"));
    CHECK(QTest::qWaitFor([&] { return f.list().isEmpty(); }));
    CHECK(!f.act(id, "focus"));
    child.waitForFinished(1000);
    f.enable(false);
    CHECK(!f.available());
    qInfo() << "Window controls passed";
    return 0;
}
