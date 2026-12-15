#include "media.h"
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QDBusVirtualObject>
#include <QSignalSpy>
#include <QTest>

namespace {
const QString path = "/org/mpris/MediaPlayer2";
const QString player = "org.mpris.MediaPlayer2.Player";
const QString props = "org.freedesktop.DBus.Properties";

struct Source final : QDBusVirtualObject {
    QDBusConnection bus;
    QString name;
    QVariantMap data;
    QDBusMessage last;
    explicit Source(int i)
        : bus(QDBusConnection::connectToBus(QDBusConnection::SessionBus, "fixture" + QString::number(i))),
          name("org.mpris.MediaPlayer2.casandraTest" + QString::number(i)) {
        data = {{"CanControl", true},
                {"CanPlay", true},
                {"CanPause", true},
                {"Position", qlonglong(1000000)},
                {"PlaybackStatus", i == 2 ? "Playing" : "Paused"}};
        if (i != 0) {
            data.insert("CanSeek", true);
            data.insert("Volume", 0.8);
            data.insert("Shuffle", false);
            data.insert("LoopStatus", "None");
            track(0);
        }
    }
    void track(int i) {
        data["Metadata"] = QVariantMap{
            {"xesam:title", "Song " + QString::number(i)},
            {"xesam:artist", QStringList{"Artist"}},
            {"mpris:trackid", QVariant::fromValue(QDBusObjectPath("/tracks/t" + QString::number(i)))},
            {"mpris:length", qlonglong(100000000)}};
    }
    void invalidate() {
        auto s = QDBusMessage::createSignal(path, props, "PropertiesChanged");
        s << player << QVariantMap{} << QStringList{"Metadata", "Position", "PlaybackStatus"};
        QVERIFY(bus.send(s));
    }
    void jump(qlonglong pos) {
        data["Position"] = pos;
        auto s = QDBusMessage::createSignal(path, player, "Seeked");
        s << pos;
        QVERIFY(bus.send(s));
    }
    QString introspect(const QString &) const override { return {}; }
    bool handleMessage(const QDBusMessage &msg, const QDBusConnection &conn) override {
        if (msg.member() == "GetAll" && msg.arguments().value(0) == "org.mpris.MediaPlayer2")
            return conn.send(msg.createReply(
                QVariant::fromValue(QVariantMap{{"Identity", "Player"}, {"DesktopEntry", "test-player"}})));
        if (msg.member() == "GetAll")
            return conn.send(msg.createReply(QVariant::fromValue(data)));
        last = msg;
        if (msg.member() == "Pause")
            data["PlaybackStatus"] = "Paused";
        if (msg.member() == "Play")
            data["PlaybackStatus"] = "Playing";
        if (msg.member() == "SetPosition")
            data["Position"] = msg.arguments().at(1);
        if (msg.member() == "Set")
            data[msg.arguments().at(1).toString()] = msg.arguments().at(2).value<QDBusVariant>().variant();
        return conn.send(msg.createReply());
    }
};
} // namespace
class MediaTest : public QObject {
    Q_OBJECT
  private slots:
    void vlc() {
        if (qgetenv("CASANDRA_PRIVATE_BUS_TEST") != "1" || qgetenv("DBUS_SESSION_BUS_ADDRESS").isEmpty() ||
            qgetenv("CASANDRA_TEST_VLC") != "1")
            QSKIP("Requires a disposable session bus with only a test VLC playing a long WAV");
        Media m;
        m.configure(true, {});
        m.show(true);
        QTRY_COMPARE(m.players().size(), 1);
        QVERIFY(m.current()["id"].toString().startsWith("org.mpris.MediaPlayer2.vlc"));
        QTRY_COMPARE(m.current()["PlaybackStatus"].toString(), "Playing");
        QVERIFY(m.current()["length"].toLongLong() > 10000000);
        QCOMPARE(m.control("play_pause"), "queued");
        QTRY_COMPARE(m.current()["PlaybackStatus"].toString(), "Paused");
        QCOMPARE(m.control("seek", 0.50, m.current()["track"].toString()), "queued");
        QTRY_VERIFY(std::abs(m.position() - m.current()["length"].toDouble() / 2.0) < 1000000.0);
        QCOMPARE(m.control("play_pause"), "queued");
        QTRY_COMPARE(m.current()["PlaybackStatus"].toString(), "Playing");
        m.show(false);
    }
    void lifecycle() {
        if (qgetenv("CASANDRA_PRIVATE_BUS_TEST") != "1" || qgetenv("DBUS_SESSION_BUS_ADDRESS").isEmpty())
            QSKIP("Requires a disposable session bus");
        std::vector<std::unique_ptr<Source>> sources;
        for (int i = 0; i < 5; ++i) {
            auto &s = *sources.emplace_back(std::make_unique<Source>(i));
            QVERIFY(s.bus.registerVirtualObject(path, &s));
            QVERIFY(s.bus.registerService(s.name));
        }
        Media m;
        m.configure(true, {});
        m.show(true);
        QTRY_COMPARE(m.players().size(), 5);
        auto &active = *sources[2];
        QTRY_COMPARE(m.current()["id"].toString(), active.name);
        QTRY_COMPARE(m.current()["icon"].toString(), "test-player");
        QCOMPARE(m.current()["artist"].toString(), "Artist");
        QTRY_VERIFY(m.position() > 1010000.0);
        QCOMPARE(m.control("play_pause"), "queued");
        QTRY_COMPARE(m.current()["PlaybackStatus"].toString(), "Paused");
        QCOMPARE(active.last.member(), "Pause");
        QVERIFY(m.control("seek", 0.25, "/tracks/old").startsWith("error"));
        QCOMPARE(m.control("seek", 0.25, "/tracks/t0"), "queued");
        QTRY_COMPARE(m.position(), 25000000.0);
        QCOMPARE(active.last.signature(), "ox");
        QCOMPARE(m.control("shuffle"), "queued");
        QTRY_VERIFY(m.current()["Shuffle"].toBool());
        QCOMPARE(m.control("volume", 0.4), "queued");
        QTRY_COMPARE(m.current()["Volume"].toDouble(), 0.4);
        QCOMPARE(m.control("repeat"), "queued");
        QTRY_COMPARE(m.current()["LoopStatus"].toString(), "Playlist");
        QElapsedTimer t;
        t.start();
        for (int i = 1; i <= 100; ++i) {
            active.track(i);
            active.invalidate();
            QVERIFY(QTest::qWaitFor([&] { return m.current()["title"] == "Song " + QString::number(i); },
                                    2000));
            active.jump(100000 * i);
            QVERIFY(QTest::qWaitFor([&] { return m.position() == 100000.0 * i; }, 2000));
        }
        qInfo() << "100 track and seek pairs (ms)" << t.elapsed();
        m.select(sources[0]->name);
        QVERIFY(m.control("next").startsWith("error"));
        QVERIFY(m.control("volume", 0.5).startsWith("error"));
        QVERIFY(!m.current().contains("CanSeek"));
        QVERIFY(m.current()["title"].toString().isEmpty());
        m.configure(true, sources[4]->name);
        QCOMPARE(m.current()["id"].toString(), sources[4]->name);
        QVERIFY(sources[4]->bus.unregisterService(sources[4]->name));
        QTRY_COMPARE(m.players().size(), 4);
        QVERIFY(m.current()["id"].toString() != sources[4]->name);
        QVERIFY(sources[4]->bus.registerService(sources[4]->name));
        QTRY_COMPARE(m.current()["id"].toString(), sources[4]->name);
        m.show(false);
        QVERIFY(m.players().isEmpty());
        QSignalSpy progress(&m, &Media::moved);
        QCOMPARE(m.control("play_pause"), "queued");
        QTRY_COMPARE(sources[4]->last.member(), "Play");
        QTest::qWait(100);
        progress.clear();
        QTest::qWait(400);
        QCOMPARE(progress.count(), 0);
        QVERIFY(m.players().isEmpty());
        m.configure(false, {});
        QVERIFY(m.control("play_pause").startsWith("error"));
    }
};
QTEST_GUILESS_MAIN(MediaTest)
#include "media.moc"
