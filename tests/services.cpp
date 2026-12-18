#include "services.h"
#include "art.h"
#include "dock.h"
#include "notices.h"
#include "sound.h"
#include <QBuffer>
#include <QDBusMetaType>
#include <QDBusVirtualObject>
#include <QImage>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using Interfaces = QMap<QString, QVariantMap>;
using Objects = QMap<QDBusObjectPath, Interfaces>;
class Fixture final : public QDBusVirtualObject {
  public:
    QString watcher;
    int light = 38, actions = 0;
    bool denied = false;
    QString introspect(const QString &) const override { return {}; }
    bool handleMessage(const QDBusMessage &msg, const QDBusConnection &bus) override {
        auto reply = [&](QVariant v) { return bus.send(msg.createReply(v)); };
        auto args = msg.arguments();
        auto method = msg.member();
        if (method == "GetActive")
            return reply(false);
        if (method == "Screenshot") {
            auto options = qdbus_cast<QVariantMap>(args[1]);
            auto path = "/org/freedesktop/portal/desktop/request/" +
                        msg.service().mid(1).replace('.', '_') + "/" + options["handle_token"].toString();
            auto response = QDBusMessage::createSignal(path, "org.freedesktop.portal.Request", "Response");
            response << uint(1) << QVariantMap{};
            reply(QVariant::fromValue(QDBusObjectPath(path)));
            return bus.send(response);
        }
        if (method == "RegisterWatcher")
            watcher = msg.service();
        if (method == "InvokeAction")
            actions++;
        if (method == "SetBrightness") {
            if (denied)
                return bus.send(msg.createErrorReply(QDBusError::AccessDenied, "Denied"));
            light = args[0].toInt();
        }
        if (method == "GetAll") {
            auto iface = args[0].toString();
            if (iface == "org.kde.ScreenBrightness")
                return reply(QVariantMap{{"DisplaysDBusNames", QStringList{"screen0"}}});
            if (iface == "org.kde.ScreenBrightness.Display")
                return reply(
                    QVariantMap{{"Label", "Panel"}, {"MaxBrightness", 100}, {"Brightness", light}});
            if (iface == "org.freedesktop.UPower.Device")
                return reply(QVariantMap{{"IsPresent", false}});
            if (iface == "org.freedesktop.NetworkManager")
                return reply(QVariantMap{{"WirelessEnabled", true},
                                         {"WirelessHardwareEnabled", true},
                                         {"Devices", QStringList{"/wireless"}}});
            if (iface.endsWith(".Wireless")) {
                QStringList points;
                for (int i = 0; i < 100; i++)
                    points << "/ap/" + QString::number(i);
                return reply(QVariantMap{{"AccessPoints", points}});
            }
            if (iface.endsWith(".Device"))
                return reply(QVariantMap{{"DeviceType", 2}});
            if (iface.endsWith(".AccessPoint"))
                return reply(QVariantMap{{"Ssid", msg.path().toUtf8()}, {"Strength", 86}});
            return reply(QVariantMap{});
        }
        if (method == "GetManagedObjects") {
            Objects devices;
            for (int i = 0; i < 30; i++)
                devices[QDBusObjectPath("/device" + QString::number(i))]["org.bluez.Device1"] = {
                    {"Paired", true},
                    {"Connected", i % 2 == 0},
                    {"ServicesResolved", false},
                    {"Alias", QString::number(i)}};
            return reply(QVariant::fromValue(devices));
        }
        return bus.send(msg.createReply());
    }
};
class NoticeTest : public QObject {
    Q_OBJECT
  private slots:
    void quotedEntry() {
        const QString root = qEnvironmentVariable("XDG_DATA_HOME");
        QVERIFY(!root.isEmpty() && root.startsWith(QDir::tempPath() + "/"));
        QVERIFY(QDir().mkpath(root + "/applications"));
        const QString executable = root + "/fixture program";
        const QString output = root + "/received argument";
        QVERIFY(QFile::link(QCoreApplication::applicationFilePath(), executable));
        QFile desktop(root + "/applications/org.example.Quoted.desktop");
        QVERIFY(desktop.open(QIODevice::WriteOnly));
        desktop.write("[Desktop Entry]\nName=Quoted Fixture\nType=Application\nExec=\"" +
                      executable.toUtf8() + "\" --record \"" + output.toUtf8() +
                      "\" \"two words ; literal\"\n");
        desktop.close();
        Dock dock;
        dock.configure(true, {"org.example.Quoted"});
        QTRY_VERIFY(!dock.find("quoted fixture").isEmpty());
        QVERIFY(!dock.launch("org.example.Quoted; false", ""));
        QVERIFY(dock.launch("org.example.Quoted", ""));
        QFile recorded(output);
        QTRY_VERIFY(recorded.size() > 0);
        QVERIFY(recorded.open(QIODevice::ReadOnly));
        QCOMPARE(recorded.readAll(), QByteArray("two words ; literal"));
        dock.configure(false, {});
    }
    void history() {
        Notices notices;
        for (uint i = 1; i <= 1000; i++)
            notices.record(i, "Test", 0, "Example", QString(2000, 'x'), {"default", "Open"}, 0);
        QCOMPARE(notices.items().size(), 100);
        QCOMPARE(notices.items().first().toMap()["body"].toString().size(), 1024);
        notices.record(1001, "Test", 1000, "Replacement", "", {}, 30);
        QCOMPARE(notices.items().size(), 100);
        QTRY_COMPARE(notices.items().size(), 99);
        notices.forget(0);
        QVERIFY(notices.items().isEmpty() && !notices.expiry.isActive());
    }
    void covers() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        Artwork art;
        QVariantMap track{{"id", "player"}};
        for (int i = 0; i < 200; i++) {
            QImage pic(48, 48, QImage::Format_RGB32);
            pic.fill(QColor(i, 50, 30));
            QByteArray bytes;
            QBuffer out(&bytes);
            out.open(QIODevice::WriteOnly);
            QVERIFY(pic.save(&out, "PNG"));
            auto data = Artwork::decode(bytes);
            QCOMPARE(data["accent"].toString(), QColor(i, 50, 30).name());
            auto name = dir.filePath(QString::number(i) + ".png");
            QFile file(name);
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(bytes);
            file.close();
            track["art"] = QUrl::fromLocalFile(name).toString();
            art.select(track, false, false);
        }
        QTRY_COMPARE(art.data()["accent"].toString(), QColor(199, 50, 30).name());
        art.select({}, false, false);
        QVERIFY(art.data().isEmpty());
        QVERIFY(Artwork::decode(QByteArray(4194305, 'x')).isEmpty());
        track["art"] = "https://example.invalid/x";
        art.select(track, true, false);
        QTest::qWait(200);
        QVERIFY(art.data().isEmpty());
    }
    void catalog() {
        QVariantMap catalog;
        for (int i = 0; i < 5000; i++) {
            auto id = "org.example." + QString::number(i);
            catalog[id] = QVariantMap{{"name", "Music Library " + QString::number(i)}, {"id", id}};
        }
        QElapsedTimer t;
        t.start();
        for (int i = 0; i < 100; i++) {
            auto list = Dock::rank(catalog, "msclb", {"org.example.92"}, {});
            QCOMPARE(list.size(), 24);
            QCOMPARE(list.first().toMap()["id"].toString(), "org.example.92");
        }
        qInfo() << "100 searches, 5000 entries (ms)" << t.elapsed();
        QVERIFY(Dock::rank(catalog, "; echo unsafe", {}, {}).isEmpty());
        // Equal scores retain descending ID order, including at the limit.
        const auto ids = catalog.keys();
        for (const QString &query : {QString(), QString("msclb")}) {
            const auto rows = Dock::rank(catalog, query, {ids.first()}, {ids[1]});
            QCOMPARE(rows.size(), 24);
            QCOMPARE(rows[0].toMap()["id"].toString(), ids.first());
            QCOMPARE(rows[1].toMap()["id"].toString(), ids[1]);
            for (int n = 2; n < 24; ++n)
                QCOMPARE(rows[n].toMap()["id"].toString(), ids[ids.size() + 1 - n]);
        }
    }
    void captureEvidence() {
        QMap<int, QVariantMap> nodes;
        nodes[1] = {{"media.class", "Audio/Source"}, {"state", "idle"}};
        QVERIFY(Services::indicators(nodes).isEmpty());
        nodes[1]["state"] = "running";
        auto label = Services::indicators(nodes)[0].toMap()["label"].toString();
        QVERIFY(label.contains("unknown"));
        nodes[2] = {{"media.class", "Video/Source"}, {"media.role", "Screen"}, {"state", "running"}};
        QCOMPARE(Services::indicators(nodes).size(), 2);
    }
    void privateBus() {
        if (qgetenv("CASANDRA_PRIVATE_BUS_TEST") != "1" || qgetenv("DBUS_SESSION_BUS_ADDRESS").isEmpty() ||
            qgetenv("DBUS_SYSTEM_BUS_ADDRESS") != qgetenv("DBUS_SESSION_BUS_ADDRESS"))
            QSKIP("Disposable shared test bus required");
        qDBusRegisterMetaType<Interfaces>();
        qDBusRegisterMetaType<Objects>();
        auto bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "services-test");
        Fixture fake;
        QVERIFY(bus.registerVirtualObject("/", &fake, QDBusConnection::SubPath));
        for (auto name : {"org.freedesktop.portal.Desktop", "org.kde.ScreenBrightness",
                          "org.freedesktop.Notifications", "org.freedesktop.ScreenSaver", "org.bluez",
                          "org.freedesktop.UPower", "org.freedesktop.NetworkManager"})
            QVERIFY(bus.registerService(name));
        Notices watcher;
        watcher.configure(true, true, 10);
        QTRY_VERIFY(watcher.registered);
        auto msg = QDBusMessage::createMethodCall(fake.watcher, "/NotificationWatcher",
                                                  "org.kde.NotificationWatcher", "Notify");
        msg << uint(47) << QString("Fixture") << uint(0) << QString() << QString("Event") << QString("Test")
            << QStringList{"default", "Open"} << QVariantMap{} << 5000;
        QVERIFY(bus.send(msg));
        QTRY_COMPARE(watcher.items().size(), 1);
        watcher.invoke(47, "default");
        QTRY_COMPARE(fake.actions, 1);
        auto lock =
            QDBusMessage::createSignal("/ScreenSaver", "org.freedesktop.ScreenSaver", "ActiveChanged");
        lock << true;
        QVERIFY(bus.send(lock));
        QTRY_VERIFY(!watcher.unlocked() && watcher.items().isEmpty());
        Services s;
        s.select("display", {});
        QTRY_COMPARE(s.rows().size(), 1);
        QCOMPARE(s.rows()[0].toMap()["level"].toInt(), 38);
        s.run(0, 73);
        QTRY_VERIFY(!s.busy());
        QCOMPARE(fake.light, 73);
        fake.denied = true;
        s.run(0, 58);
        QTRY_VERIFY(!s.busy());
        QCOMPARE(fake.light, 73);
        QVERIFY(s.status().contains("denied"));
        s.select("bluetooth", {});
        QTRY_COMPARE(s.rows().size(), 30);
        QVERIFY(s.rows()[0].toMap()["detail"].toString().contains("unconfirmed"));
        s.select("network", {});
        QTRY_VERIFY_WITH_TIMEOUT(s.rows().size() >= 2, 15000);
        QVERIFY(s.rows().last().toMap()["detail"].toString().contains("/ap/99"));
        s.select("power", {});
        QTRY_VERIFY(!s.rows().isEmpty());
        QCOMPARE(s.rows()[0].toMap()["detail"].toString(), "No battery reported");
        s.select("privacy", {});
        s.native("screenshot");
        QTRY_VERIFY(s.status().contains("cancelled"));
        s.select("", {});
        QVERIFY(s.rows().isEmpty());
    }
    void privateAudio() {
        if (qgetenv("CASANDRA_PRIVATE_AUDIO_TEST") != "1" || qgetenv("PULSE_SERVER").isEmpty())
            QSKIP("Disposable null sink required");
        Sound sound;
        sound.configure(true, "off");
        QTRY_VERIFY(!sound.rows().isEmpty());
        auto sink = sound.rows().first().toMap();
        QCOMPARE(sink["kind"].toString(), "sink");
        sound.apply(sink["key"].toString(), "mute");
        QTRY_VERIFY(sound.rows()[0].toMap()["mute"].toBool() != sink["mute"].toBool());
        if (qgetenv("CASANDRA_AUDIO_STRESS") == "1") {
            auto streams = [&] {
                QVariantList result;
                for (auto v : sound.rows())
                    if (v.toMap()["kind"] == "stream")
                        result.append(v);
                return result;
            };
            QTRY_COMPARE(streams().size(), 32);
            auto first = streams().first().toMap();
            auto target = sound.rows()[1].toMap();
            QCOMPARE(target["kind"].toString(), "sink");
            if (target["index"] == first["sink"])
                target = sink;
            sound.apply(first["key"].toString(), target["key"].toString());
            QTRY_COMPARE(streams().first().toMap()["sink"], target["index"]);
            QElapsedTimer elapsed;
            elapsed.start();
            for (int i = 0; i < 100; i++) {
                const auto n = i % 32;
                auto current = streams()[n].toMap();
                sound.apply(current["key"].toString(), "mute");
                QVERIFY(QTest::qWaitFor(
                    [&] { return streams().value(n).toMap()["mute"] != current["mute"]; }, 3000));
            }
            qInfo() << "32 streams and 100 mute updates (ms)" << elapsed.elapsed();
        }
        sound.configure(false, "linear");
        QTRY_COMPARE_WITH_TIMEOUT(sound.levels().size(), 48, 10000);
        sound.configure(false, "off");
        QSignalSpy frames(&sound, &Sound::frame);
        QTest::qWait(250);
        QCOMPARE(frames.count(), 0);
        QVERIFY(sound.levels().isEmpty());
    }
};
int main(int argc, char **argv) {
    QTemporaryDir temp;
    if (!temp.isValid())
        return 1;
    qputenv("XDG_DATA_HOME", temp.path().toUtf8());
    QCoreApplication app(argc, argv);
    auto args = app.arguments();
    if (args.size() == 4 && args[1] == "--record") {
        QFile out(args[2]);
        if (!out.open(QIODevice::WriteOnly | QIODevice::NewOnly))
            return 1;
        out.write(args[3].toUtf8());
        return 0;
    }
    NoticeTest suite;
    return QTest::qExec(&suite, argc, argv);
}
#include "services.moc"
