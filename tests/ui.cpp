#include "host.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QTest>
#include <QQuickItem>
#include <QQmlContext>
#include <QFile>
#include <QDir>
#include <algorithm>

#define REQUIRE(x)                                                                                      \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            qCritical() << "Check failed" << #x << __LINE__;                                            \
            return 1;                                                                                   \
        }                                                                                               \
    } while (false)
static QQuickItem *visualItem(QQuickItem *root, const QString &name) {
    if (root->objectName() == name) return root;
    for (auto *child : root->childItems())
        if (auto *item = visualItem(child, name)) return item;
    return nullptr;
}
static QQuickView *findView(QString name) {
    for (auto w : QApplication::topLevelWindows())
        if (w->isVisible() && w->title().contains(name))
            return qobject_cast<QQuickView *>(w);
    return nullptr;
}
// Never launch a real picker or daemon from the test.
static int checkPicker(Host &host, const QString &home) {
    auto cfg = host.state()["config"].toMap();
    cfg["picker"] = "local";
    host.preview(cfg);
    REQUIRE(host.state()["config"].toMap()["picker"] == "local");
    REQUIRE(host.Invoke("wallpaper.open").startsWith("error"));
    REQUIRE(host.picker()->profile("").startsWith("error"));
    REQUIRE(host.Invoke("wallpaper.open --debug").startsWith("error"));
    const auto bin = home + "/.local/bin/";
    REQUIRE(QDir().mkpath(bin));
    auto install = [&](QString name, QByteArray script) {
        QFile file(bin + name);
        return file.open(QIODevice::WriteOnly) && file.write("#!/bin/sh\n" + script) > 0 &&
               file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner);
    };
    const QByteArray log = "printf '%s|%s|%s|%s\\n' \"$#\" \"$1\" \"$2\" \"$3\" >> \"$HOME/received\"\n";
    REQUIRE(install("skwd-wall-custom", log));
    REQUIRE(install("skwd-helm", "echo outdated\n"));
    REQUIRE(host.picker()->inspect()["controls"].toBool());
    for (auto key : {"Return","Enter","Escape","Meta+Shift+Return","Meta+Ctrl+Return",
                     "Meta+Shift+Enter","Meta+Ctrl+Enter","Meta+L"})
        REQUIRE(host.keys()->check({{"wallpaper.open", QStringList{key}}}).contains("reserved"));
    auto idle = [&]{ return !host.picker()->busy(); };
    REQUIRE(host.Invoke("wallpaper.next") == "queued");
    REQUIRE(QTest::qWaitFor(idle, 3000));
    REQUIRE(host.picker()->status().contains("require"));
    REQUIRE(install("skwd-helm", "if [ \"$1\" = --version ]; then echo skwd-helm 1.0.0-beta.29; exit; fi\n" + log));
    QFile received(home + "/received");
    REQUIRE(!received.exists());
    QByteArray expected;
    QList<qint64> times;
    for (int i = 0; i < 20; ++i) {
        QElapsedTimer elapsed;
        elapsed.start();
        REQUIRE(host.Invoke("wallpaper.open") == "dispatched");
        times << elapsed.nsecsElapsed() / 1000;
        expected += "0|||\n";
        REQUIRE(QTest::qWaitFor([&]{ return received.size() >= expected.size(); }, 2000));
    }
    std::sort(times.begin(), times.end());
    qInfo() << "20 picker dispatches (us), min/median/max" << times.first()
            << (times[9] + times[10]) / 2 << times.last();
    REQUIRE(host.Invoke("wallpaper.mixer") == "dispatched");
    expected += "1|--mixer||\n";
    REQUIRE(QTest::qWaitFor([&]{ return received.size() >= expected.size(); }, 2000));
    REQUIRE(host.picker()->profile("Night sky $HOME") == "dispatched");
    expected += "2|--profile|Night sky $HOME|\n";
    REQUIRE(QTest::qWaitFor([&]{ return received.size() >= expected.size(); }, 2000));
    for (auto id : {"wallpaper.settings","wallpaper.next","wallpaper.previous"}) {
        REQUIRE(host.Invoke(id) == "queued");
        REQUIRE(QTest::qWaitFor(idle, 3000));
    }
    expected += "3|ui|open|settings\n1|next||\n1|prev||\n";
    REQUIRE(received.open(QIODevice::ReadOnly));
    REQUIRE(received.readAll() == expected);
    for (int i = 0; i < 100; ++i) {
        cfg["picker"] = "off";
        host.preview(cfg);
        REQUIRE(host.action("wallpaper.open").startsWith("error"));
        REQUIRE(host.action("wallpaper.next").startsWith("error"));
        cfg["picker"] = "local";
        host.preview(cfg);
        REQUIRE(host.picker()->inspect().contains("location"));
    }
    REQUIRE(QFile::remove(bin + "skwd-wall-custom"));
    REQUIRE(host.action("wallpaper.open").startsWith("error"));
    host.cancel();
    REQUIRE(!host.state()["dirty"].toBool());
    return 0;
}

#include "studio.inc"
int main(int argc, char **argv) {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const auto home = dir.filePath("temporary home");
    REQUIRE(QDir().mkpath(home));
    REQUIRE(qputenv("HOME", home.toUtf8()));
    REQUIRE(qputenv("XDG_DATA_HOME", home.toUtf8()));
    QApplication app(argc, argv);
    const bool rtl = argc >= 2 && QString(argv[1]) == "--studio-rtl";
    if (rtl)
        app.setLayoutDirection(Qt::RightToLeft);
    const auto path = dir.filePath("config.toml");
    auto init = request({{"op", "init"}, {"safe", false}, {"path", path}});
    Host host(false, init);
    REQUIRE(checkPicker(host, home) == 0);
    REQUIRE(host.start());
    QTest::qWait(100);
    auto bar = findView("Preview");
    REQUIRE(bar);
    if (rtl || (argc >= 2 && QString(argv[1]) == "--studio"))
        return studioChecks(host, bar, argc > 2 ? argv[2] : "");
    for (auto side : {"left", "right", "top", "bottom"}) {
        QRect area(-1366, 240, 960, 540);
        REQUIRE(area.contains(Dashboard::bounds(area, QRect(-1110, 245, 300, 72), side, QSize(800, 900))));
    }
    REQUIRE(host.action("dashboard.toggle") == "opened");
    QTest::qWait(240);
    auto drawer = findView("Dashboard");
    REQUIRE(drawer);
    auto content = drawer->rootObject()->findChild<QQuickItem *>("dashboard-content");
    REQUIRE(content && content->property("active").toBool());
    auto calendar = visualItem(drawer->rootObject(), "month-card");
    REQUIRE(calendar);
    if (argc == 2)
        REQUIRE(drawer->grabWindow().save(QString(argv[1]) + "/today.png"));
    calendar->setProperty("selection", QDateTime(QDate(2024, 1, 31), QTime(12, 0)));
    REQUIRE(QMetaObject::invokeMethod(calendar, "offset", Q_ARG(QVariant, 1)));
    REQUIRE(calendar->property("selection").toDateTime().date() == QDate(2024, 2, 29));
    calendar->setProperty("selection", QDateTime(QDate(2026, 12, 31), QTime(12, 0)));
    REQUIRE(QMetaObject::invokeMethod(calendar, "move", Q_ARG(QVariant, 1)));
    REQUIRE(calendar->property("selection").toDateTime().date() == QDate(2027, 1, 1));
    QTest::keyClick(drawer, Qt::Key_Tab, Qt::ControlModifier);
    REQUIRE(host.dashboard()->page() == "media");
    QTest::qWait(200);
    if (argc == 2)
        REQUIRE(drawer->grabWindow().save(QString(argv[1]) + "/playback.png"));
    QTest::keyClick(drawer, Qt::Key_Escape);
    REQUIRE(!host.dashboard()->opened() && !content->property("active").toBool());
    REQUIRE(host.dashboard()->toggle("workspaces") == "opened");
    QEvent lost(QEvent::WindowDeactivate);
    QCoreApplication::sendEvent(drawer, &lost);
    REQUIRE(!host.dashboard()->opened());
    auto dashboardCfg = host.state()["config"].toMap();
    auto layout = dashboardCfg["dashboard"].toMap();
    auto unsaved = dashboardCfg;
    unsaved["weather"] =
        QVariantMap{{"enabled", true}, {"label", "Example"}, {"latitude", "52.52"}, {"longitude", "13.41"}};
    host.preview(unsaved);
    REQUIRE(host.state()["dirty"].toBool());
    REQUIRE(host.action("dashboard.toggle") == "opened");
    REQUIRE(host.weather()->status().startsWith("Save"));
    REQUIRE(host.action("dashboard.toggle") == "closed");
    host.cancel();
    layout["width"] = 360;
    layout["height"] = 360;
    layout["tabs"] = QStringList{"workspaces", "home", "media"};
    dashboardCfg["dashboard"] = layout;
    host.preview(dashboardCfg);
    for (auto tab : {"controls", "metrics", "notifications", "launcher"}) {
        REQUIRE(host.dashboard()->toggle(tab) == "opened");
        QTest::qWait(160);
        REQUIRE(content->property("item").value<QObject *>());
        if (QString(tab) == "controls") {
            for (auto control : {"network", "bluetooth", "display", "power", "privacy", "audio"}) {
                host.chooseControl(control);
                QTest::qWait(70);
                REQUIRE(host.controlPage() == control);
            }
        }
        if (QString(tab) == "launcher") {
            auto search = visualItem(drawer->rootObject(), "launch-query");
            REQUIRE(search);
            search->setProperty("text", "> dashboard");
            QTest::keyClick(drawer, Qt::Key_Down);
        }
        if (argc == 2)
            REQUIRE(drawer->grabWindow().save(QString(argv[1]) + "/" + tab + ".png"));
        host.dashboard()->dismiss();
    }
    auto minimal = dashboardCfg;
    auto prefs = minimal["services"].toMap();
    prefs["disabled"] = QStringList{"art",   "audio",   "network", "bluetooth",     "display",
                                    "power", "privacy", "metrics", "notifications", "launcher"};
    minimal["services"] = prefs;
    host.preview(minimal);
    REQUIRE(host.extraTabs().isEmpty());
    for (auto id : {"launcher.toggle", "controls.toggle", "notifications.toggle"})
        REQUIRE(host.action(id).startsWith("error"));
    host.preview(dashboardCfg);
    QElapsedTimer cycles;
    cycles.start();
    for (int i = 0; i < 100; ++i) {
        REQUIRE(host.Invoke("dashboard.toggle") == "opened");
        REQUIRE(host.dashboard()->page() == "workspaces");
        REQUIRE(drawer->size() == QSize(360, 360));
        host.dashboard()->select("home");
        host.dashboard()->select("media");
        REQUIRE(host.Invoke("dashboard.toggle") == "closed");
        QCoreApplication::processEvents();
    }
    qInfo() << "100 dashboard cycles (ms)" << cycles.elapsed();
    auto media = dashboardCfg["media"].toMap();
    media["enabled"] = false;
    dashboardCfg["media"] = media;
    host.preview(dashboardCfg);
    REQUIRE(host.action("media.toggle").startsWith("error"));
    REQUIRE(host.action("media.next").startsWith("error"));
    REQUIRE(host.action("dashboard.toggle") == "opened");
    layout["enabled"] = false;
    dashboardCfg["dashboard"] = layout;
    host.preview(dashboardCfg);
    REQUIRE(!host.dashboard()->opened());
    REQUIRE(host.action("dashboard.toggle").startsWith("error"));
    host.cancel();
    QTest::qWait(50);

    REQUIRE(host.Invoke("shell.disable with args").startsWith("error"));
    REQUIRE(host.action("settings.open") == "opened");
    QTest::qWait(150);
    auto settings = findView("Settings");
    REQUIRE(settings);
    REQUIRE(host.action("motion.open") == "opened");
    auto motion = settings->rootContext()->contextProperty("motionTokens").value<QObject *>();
    auto pill = settings->rootObject()->findChild<QQuickItem *>("motion-pill");
    auto trigger = settings->rootObject()->findChild<QQuickItem *>("try-motion");
    REQUIRE(motion && pill && trigger && trigger->isVisible());
    for (QString quality : {"efficient","balanced","full"}) {
        auto cfg = host.state()["config"].toMap();
        auto prefs = cfg["motion"].toMap();
        prefs["quality"] = quality;
        prefs["easing"] = "spring";
        prefs["duration"] = 80;
        cfg["motion"] = prefs;
        host.preview(cfg);
        REQUIRE((motion->property("panels").toInt() == 0) == (quality == "efficient"));
        REQUIRE(pill->width() == 40);
        QElapsedTimer elapsed;
        elapsed.start();
        for (int i = 0; i < 100; ++i) {
            REQUIRE(QMetaObject::invokeMethod(trigger,"clicked"));
            QTest::qWait(3);
        }
        REQUIRE(QTest::qWaitFor([&] { return qAbs(pill->width() - 40) < 0.01; }, 1200));
        qInfo() << quality << "100 motion reversals including waits (ms)" << elapsed.elapsed();
        REQUIRE(QMetaObject::invokeMethod(trigger,"clicked"));
        REQUIRE(QTest::qWaitFor([&] { return pill->width() > 100; }, 1200));
        REQUIRE(QMetaObject::invokeMethod(trigger,"clicked"));
        QTest::qWait(150);
        REQUIRE(qAbs(pill->width() - 40) < 0.01);
        cfg["theme"] = "sage";
        host.preview(cfg);
        REQUIRE(motion->property("running").toBool() == (quality != "efficient"));
        REQUIRE(host.action("motion.toggle") == "motion paused");
        REQUIRE(!motion->property("running").toBool());
        REQUIRE(motion->property("duration").toInt() == 0);
        REQUIRE(host.action("motion.toggle") == "motion preference restored");
        cfg["reduced_motion"] = true;
        host.preview(cfg);
        REQUIRE(motion->property("duration").toInt() == 0);
        REQUIRE(QMetaObject::invokeMethod(trigger,"clicked"));
        REQUIRE(pill->width() > 100);
        REQUIRE(QMetaObject::invokeMethod(trigger,"clicked"));
        REQUIRE(pill->width() == 40);
        host.cancel();
    }
    host.section("");
    auto firstColors = host.tokens();
    host.importStyle(R"({"version":1,"theme":"ink","design":{"radius":99}})");
    REQUIRE(!host.error().isEmpty() && host.tokens() == firstColors);
    host.importStyle(R"({"version":1,"theme":"oled","design":{"radius":9,"monochrome":true}})");
    REQUIRE(host.error().isEmpty() && host.tokens()["canvas"] == "#000000");
    REQUIRE(host.state()["config"].toMap()["design"].toMap()["radius"] == 9);
    host.cancel();
    REQUIRE(host.tokens() == firstColors);
    QElapsedTimer switchTime;
    switchTime.start();
    auto style = host.state()["config"].toMap();
    for (int i = 0; i < 100; ++i) {
        style["theme"] = QStringList{"cream","ink","sage","oled","contrast"}[i % 5];
        host.preview(style);
        REQUIRE(host.tokens().contains("accent"));
        QCoreApplication::processEvents();
    }
    qInfo() << "100 theme edits (ms)" << switchTime.elapsed();
    host.cancel();
    QTest::qWait(250);
    if (argc == 2) {
        REQUIRE(settings->grabWindow().save(QString(argv[1]) + "/settings.png"));
        REQUIRE(bar->grabWindow().save(QString(argv[1]) + "/bar.png"));
        for (auto filter : {"workspaces", "dock", "shortcuts", "wallpaper", "accent", "motion", "dashboard",
                            "weather", "media", "services"}) {
            host.section(filter);
            QTest::qWait(100);
            REQUIRE(settings->grabWindow().save(QString(argv[1]) + "/" + filter + ".png"));
        }
        host.section("");
    }
    QTest::keyClick(settings, Qt::Key_F, Qt::ControlModifier);
    REQUIRE(settings->activeFocusItem() && settings->activeFocusItem()->objectName() == "search");
    QTest::keyClick(settings, Qt::Key_Tab);
    REQUIRE(settings->activeFocusItem()->objectName() != "search");
    auto focusControl = [&](const QString &name) {
        for (int i = 0; i < 65; ++i) {
            if (settings->activeFocusItem() && settings->activeFocusItem()->objectName() == name)
                return true;
            QTest::keyClick(settings, Qt::Key_Tab);
        }
        return false;
    };
    host.section("wallpaper");
    QTest::keyClick(settings, Qt::Key_F, Qt::ControlModifier);
    REQUIRE(focusControl("picker-off"));
    QTest::keyClick(settings, Qt::Key_Space);
    REQUIRE(host.state()["config"].toMap()["picker"] == "off");
    host.cancel();
    host.section("shortcuts");
    QTest::keyClick(settings, Qt::Key_F, Qt::ControlModifier);
    REQUIRE(focusControl("settings.open-0"));
    QTest::keyClick(settings, Qt::Key_Space);
    QTest::keyClick(settings, Qt::Key_F8, Qt::ControlModifier | Qt::AltModifier);
    REQUIRE(host.bindingsDirty());
    host.save();
    REQUIRE(!host.saving() && !QFile::exists(path));
    host.cancel();
    host.section("");
    QTest::keyClick(settings, Qt::Key_F, Qt::ControlModifier);
    REQUIRE(focusControl("clock-start"));
    QTest::keyClick(settings, Qt::Key_Space);
    REQUIRE(host.state()["config"].toMap()["start"].toStringList().contains("clock"));
    QTest::keyClick(settings, Qt::Key_F, Qt::ControlModifier);
    REQUIRE(focusControl("toggle-clock"));
    QTest::keyClick(settings, Qt::Key_Space);
    REQUIRE(host.state()["config"].toMap()["disabled"].toStringList().contains("clock"));
    QTest::keyClick(settings, Qt::Key_Z, Qt::ControlModifier);
    REQUIRE(!host.state()["dirty"].toBool());
    auto cfg = host.state()["config"].toMap();
    QElapsedTimer t;
    t.start();
    for (int i = 0; i < 100; i++) {
        cfg["edge"] = QStringList{"left", "right", "bottom", "top"}[i % 4];
        cfg["theme"] = "ink";
        cfg["disabled"] = QStringList{"tray", "date"};
        host.preview(cfg);
        QCoreApplication::processEvents();
        REQUIRE(host.state()["dirty"].toBool());
        REQUIRE(!host.state()["tray"].toBool());
        REQUIRE((bar->height() > bar->width()) == (i % 4 < 2));
        host.cancel();
        REQUIRE(!host.state()["dirty"].toBool());
    }
    qInfo() << "100 preview/cancel pairs (ms)" << t.elapsed();
    REQUIRE(!QFile::exists(path));
    auto options = cfg;
    options["pins"] = QStringList{"org.kde.dolphin", "org.kde.konsole"};
    options["dock_mode"] = "hover";
    auto styles = QStringList{"numbers", "dots", "pills",    "icons", "names",
                              "counts",  "grid", "carousel", "hybrid"};
    t.restart();
    for (int i = 0; i < 100; ++i) {
        options["style"] = styles[i % styles.size()];
        host.preview(options);
        REQUIRE(host.dock()->groups().size() == 2);
        REQUIRE(host.action("dock.toggle") == "toggled");
        REQUIRE(host.dock()->revealed());
        REQUIRE(host.action("dock.toggle") == "toggled");
        REQUIRE(!host.dock()->revealed());
        QCoreApplication::processEvents();
    }
    qInfo() << "100 style changes + dock reveals (ms)" << t.elapsed();
    REQUIRE(host.action("workspaces.open") == "opened");
    REQUIRE(settings->rootObject()->property("filter") == "workspaces");
    host.section("");
    host.preview(cfg);
    QTest::keyClick(settings, Qt::Key_S, Qt::ControlModifier);
    REQUIRE(QTest::qWaitFor([&] { return !host.saving() && QFile::exists(path); }, 3000));
    REQUIRE(!host.state()["dirty"].toBool());
    REQUIRE(host.error().isEmpty());
    host.defaults();
    REQUIRE(host.state()["dirty"].toBool());
    QTest::keyClick(settings, Qt::Key_Escape);
    QTest::qWait(40);
    REQUIRE(!findView("Settings"));
    REQUIRE(!host.state()["dirty"].toBool());
    REQUIRE(host.state()["config"].toMap()["theme"] == "ink");
    for (auto tab : {"github", "spotify", "calendar", "mail", "telegram", "whatsapp", "discord", "events",
                     "phone", "codeforces", "projects", "tasks", "notes", "timer"}) {
        host.openHub(tab);
        QTest::qWait(90);
        auto view = findView("Hub");
        REQUIRE(view);
        auto panel = view->rootObject()->findChild<QQuickItem *>("hub-content");
        REQUIRE(panel && panel->property("item").value<QObject *>());
        if (argc == 2)
            REQUIRE(view->grabWindow().save(QString(argv[1]) + "/hub-" + tab + ".png"));
        if (QString(tab) == "tasks") {
            auto title = visualItem(view->rootObject(), "task-title");
            REQUIRE(title);
            title->setProperty("text", "Sample task");
            title->forceActiveFocus();
            QTest::keyClick(view, Qt::Key_Return);
            REQUIRE(QTest::qWaitFor([&] { return QFile::exists(home + "/casandra/tools-v1.json"); }));
        }
    }
    findView("Hub")->close();
    QCoreApplication::processEvents();
    t.restart();
    for (int i = 0; i < 100; ++i) {
        bar->hide();
        bar->resize(i % 2 ? 360 : 760, 128);
        bar->show();
        QCoreApplication::processEvents();
        REQUIRE(bar->isExposed());
        REQUIRE(bar->rootObject()->findChild<QQuickItem *>("settingsButton")->isVisible());
    }
    qInfo() << "100 bar reveals (ms)" << t.elapsed();
    return 0;
}
