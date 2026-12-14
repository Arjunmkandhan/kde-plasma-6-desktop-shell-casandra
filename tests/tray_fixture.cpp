// Run only in tests/isolated. The installed app never owns the watcher name.
#include "tray.h"
#include <QApplication>
#include <QDBusObjectPath>
#include <QMenu>
#include <QTest>
#include <dbusmenuexporter.h>

class Watcher : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierWatcher")
    Q_PROPERTY(QStringList RegisteredStatusNotifierItems READ list)
  public:
    int count = 25;
    QStringList list() const {
        QStringList r;
        for (int i = 0; i < count; i++)
            r << "org.example.Tray/Item" + QString::number(i);
        return r;
    }
    QString host;
  public slots:
    void RegisterStatusNotifierHost(QString id) { host = id; }
  signals:
    void StatusNotifierItemUnregistered(QString);
};
class Item : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.StatusNotifierItem")
    Q_PROPERTY(QString Title READ title)
    Q_PROPERTY(QString Status READ status)
    Q_PROPERTY(QDBusObjectPath Menu READ path)
  public:
    QString title() const { return "Fixture"; }
    QString status() const { return "NeedsAttention"; }
    QDBusObjectPath path() const { return QDBusObjectPath("/Menu"); }
    int clicks = 0;
  public slots:
    void Activate(int, int) { ++clicks; }
};
#define CHECK(x)                                                                                        \
    do {                                                                                                \
        if (!(x)) {                                                                                     \
            qCritical() << "failed" << #x << __LINE__;                                                  \
            return 1;                                                                                   \
        }                                                                                               \
    } while (false)
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    CHECK(qEnvironmentVariable("WAYLAND_DISPLAY") == "test-casandra");
    CHECK(qEnvironmentVariable("XDG_RUNTIME_DIR") == qEnvironmentVariable("HOME") + "/run");
    auto bus = QDBusConnection::sessionBus();
    const QString name = "org.kde.StatusNotifierWatcher";
    Watcher owner;
    Item item;
    QMenu menu;
    menu.addMenu("Submenu")->addAction("Nested");
    DBusMenuExporter exporter("/Menu", &menu);
    CHECK(bus.registerService(name));
    CHECK(bus.registerService("org.example.Tray"));
    CHECK(bus.registerObject("/StatusNotifierWatcher", &owner, QDBusConnection::ExportAllContents));
    for (int i = 0; i < 25; i++)
        CHECK(
            bus.registerObject("/Item" + QString::number(i), &item, QDBusConnection::ExportAllContents));
    {
        Tray tray(nullptr);
        CHECK(QTest::qWaitFor([&] { return tray.items().size() == 25; }, 10000));
        CHECK(!owner.host.isEmpty());
        auto first = tray.items().first().toMap();
        CHECK(first["attention"].toBool());
        tray.activate(first["id"].toString(), false);
        CHECK(QTest::qWaitFor([&] { return item.clicks == 1; }));
        QElapsedTimer watch;
        watch.start();
        for (int cycle = 0; cycle < 100; ++cycle) {
            tray.activate(first["id"].toString(), true);
            CHECK(QTest::qWaitFor([&] { return QApplication::activePopupWidget() != nullptr; }, 6000));
            auto popup = qobject_cast<QMenu *>(QApplication::activePopupWidget());
            CHECK(popup && !popup->actions().isEmpty() && popup->actions().first()->menu());
            popup->close();
            CHECK(QTest::qWaitFor([] { return QApplication::activePopupWidget() == nullptr; }));
        }
        qInfo() << "100 menu cycles (ms)" << watch.elapsed();
        owner.count = 24;
        emit owner.StatusNotifierItemUnregistered("org.example.Tray/Item24");
        CHECK(QTest::qWaitFor([&] { return tray.items().size() == 24; }));
        for (int cycle = 0; cycle < 20; ++cycle) {
            CHECK(bus.unregisterService(name));
            CHECK(QTest::qWaitFor([&] { return tray.items().isEmpty(); }));
            CHECK(bus.registerService(name));
            CHECK(QTest::qWaitFor([&] { return tray.items().size() == 24; }, 10000));
        }
    }
    CHECK(bus.unregisterService(name));
    qInfo() << "Tray lifecycle OK";
    return 0;
}
#include "tray_fixture.moc"
