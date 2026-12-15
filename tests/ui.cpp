#include "host.h"
#include <QApplication>
#include <QTemporaryDir>
#include <QTest>
#include <QQuickItem>
#include <QFile>

#define REQUIRE(x)                                                                                      \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            qCritical() << "Check failed" << #x << __LINE__;                                            \
            return 1;                                                                                   \
        }                                                                                               \
    } while (false)
static QQuickView *findView(QString name) {
    for (auto w : QApplication::topLevelWindows())
        if (w->isVisible() && w->title().contains(name))
            return qobject_cast<QQuickView *>(w);
    return nullptr;
}
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const auto path = dir.filePath("config.toml");
    auto init = request({{"op", "init"}, {"safe", false}, {"path", path}});
    Host host(false, init);
    REQUIRE(host.start());
    QTest::qWait(100);
    auto bar = findView("Preview");
    REQUIRE(bar);
    REQUIRE(host.Invoke("shell.disable with args").startsWith("error"));
    REQUIRE(host.action("settings.open") == "opened");
    QTest::qWait(150);
    auto settings = findView("Settings");
    REQUIRE(settings);
    if (argc == 2) {
        REQUIRE(settings->grabWindow().save(QString(argv[1]) + "/settings.png"));
        REQUIRE(bar->grabWindow().save(QString(argv[1]) + "/bar.png"));
        for (auto filter : {"workspaces", "dock", "shortcuts"}) {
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
