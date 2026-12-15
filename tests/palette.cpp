#include "host.h"
#include <QJsonDocument>
#include <QSignalSpy>
#include <QTest>
#include <sys/socket.h>

// Same wire protocol and peer check as the daemon. No connection to the session.
class PaletteTest : public QObject {
    Q_OBJECT
  private slots:
    void subscription() {
        auto init = request({{"op","init"},{"safe",false},{"path","/nonexistent/casandra-test.toml"}});
        auto cfg = init["config"].toObject();
        cfg["follow_wallpaper"] = true;
        QVERIFY(request({{"op","preview"},{"revision",init["revision"]},{"config",cfg}}).contains("config"));
        Palette feed;
        QSignalSpy changes(&feed, &Palette::colorsChanged);
        QLocalSocket peer;
        int fd[2];
        QVERIFY(socketpair(AF_UNIX, SOCK_STREAM, 0, fd) == 0);
        QVERIFY(peer.setSocketDescriptor(fd[0]));
        feed.enabled = true;
        feed.prepareSocket();
        QVERIFY(feed.socket->setSocketDescriptor(fd[1]));
        emit feed.socket->connected();
        QTRY_VERIFY(peer.canReadLine());
        auto sub = QJsonDocument::fromJson(peer.readLine()).object();
        QCOMPARE(sub["method"].toString(), "subscribe");
        peer.write("{\"id\":1,\"result\":{\"subscribed\":true}}\n");
        QTRY_VERIFY(peer.canReadLine());
        QCOMPARE(QJsonDocument::fromJson(peer.readLine()).object()["method"].toString(), "theme.current");
        const QByteArray event = R"({"event":"skwd.wall.theme_done","data":{"source":"blue","ok":true}})";
        peer.write((event + '\n').repeated(100));
        QTRY_VERIFY(peer.canReadLine());
        QCOMPARE(QJsonDocument::fromJson(peer.readLine()).object()["id"].toInt(), 3);
        QByteArray reply = R"({"id":3,"result":{"source":"blue","dark":true,"palette":{"surface":"#111111","background":"#000000","surfaceContainer":"#222222","surfaceText":"#eeeeee","primary":"#aabbff","primaryText":"#111111","tertiary":"#cccccc","surfaceVariant":"#343434","outline":"#666666"}}})";
        peer.write(reply.left(24));
        peer.flush();
        QTest::qWait(10);
        QCOMPARE(changes.size(), 0);
        peer.write(reply.mid(24) + '\n');
        QTRY_COMPARE(changes.size(), 1);
        QCOMPARE(feed.roles()["accent"].toString(), "#aabbff");
        peer.write(event + '\n');
        QTRY_VERIFY(peer.canReadLine());
        peer.readLine();
        peer.write(reply.replace("\"id\":3", "\"id\":4") + '\n');
        QTRY_VERIFY(!feed.deadline.isActive());
        QCOMPARE(changes.size(), 1);
        peer.write("malformed\n");
        QTRY_VERIFY(feed.retry.isActive());
        QCOMPARE(feed.roles()["accent"].toString(), "#aabbff");
        feed.enable(false);
        QVERIFY(!feed.socket && feed.roles().isEmpty() && !feed.retry.isActive());
    }
};
QTEST_GUILESS_MAIN(PaletteTest)
#include "palette.moc"
