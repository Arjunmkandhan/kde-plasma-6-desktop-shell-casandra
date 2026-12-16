#include <QDBusMessage>
#include "hub.h"
#include <QDBusVirtualObject>
#include <QDBusVariant>
#include <QFile>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QProcess>
#include <QTemporaryDir>
#include <QTest>
#include <QtConcurrentRun>

using Map = QVariantMap;
class Bus final : public QDBusVirtualObject {
  public:
    bool locked = true, paired = true, open = false;
    int actions = 0;
    QMap<QString, QString> secrets;
    QString introspect(const QString &) const override { return {}; }
    bool handleMessage(const QDBusMessage &msg, const QDBusConnection &bus) override {
        auto send = [&](QVariant v) { return bus.send(msg.createReply(v)); };
        auto m = msg.member();
        auto a = msg.arguments();
        if (m == "networkWallet")
            return send("test");
        if (m == "isOpen")
            return send(!locked);
        if (m == "open") {
            open = true;
            return send(7);
        }
        if (m == "hasEntry")
            return send(secrets.contains(a[2].toString()));
        if (m == "hasFolder")
            return send(true);
        if (m == "writePassword") {
            secrets[a[2].toString()] = a[3].toString();
            return send(0);
        }
        if (m == "readPassword")
            return send(secrets[a[2].toString()]);
        if (m == "removeEntry") {
            secrets.remove(a[2].toString());
            return send(0);
        }
        if (m == "GetActive")
            return send(locked);
        if (m == "devices")
            return send(QStringList{"alpha", "beta"});
        if (m == "Get") {
            auto key = a[1].toString();
            Map info{{"isPaired", paired}, {"isReachable", true}, {"charge", 76}, {"name", "Test"}};
            return send(QVariant::fromValue(QDBusVariant(info[key])));
        }
        if (m == "hasPlugin")
            return send(true);
        if (m == "activeNotifications")
            return send(QStringList{"i", "j"});
        if (m == "ring")
            actions++;
        return bus.send(msg.createReply());
    }
};
class Reply final : public QNetworkReply {
    QByteArray bytes;

  public:
    Reply(QNetworkRequest r, int status, QByteArray body, QObject *parent)
        : QNetworkReply(parent), bytes(body) {
        setRequest(r);
        setUrl(r.url());
        setAttribute(QNetworkRequest::HttpStatusCodeAttribute, status);
        setRawHeader("ETag", "abc");
        open(ReadOnly | Unbuffered);
        QTimer::singleShot(2, this, [this] {
            setFinished(true);
            emit finished();
        });
    }
    void abort() override {}
    qint64 readData(char *data, qint64 size) override {
        auto n = qMin(qint64(bytes.size()), size);
        if (!n)
            return -1;
        memcpy(data, bytes.constData(), n);
        bytes.remove(0, n);
        return n;
    }
    qint64 bytesAvailable() const override { return bytes.size() + QNetworkReply::bytesAvailable(); }
};
class Transport final : public QNetworkAccessManager {
  public:
    int calls = 0, http = 200;
    QByteArray body;
    QNetworkRequest last;
    QNetworkReply *createRequest(Operation, const QNetworkRequest &r, QIODevice *) override {
        calls++;
        last = r;
        return new Reply(r, http, body, this);
    }
};
class HubTest : public QObject {
    Q_OBJECT
  private slots:
    void callback() {
        auto check = [](QByteArray query) {
            return Accounts::callback("GET " + query + " HTTP/1.1\r\nHost: 127.0.0.1:4222",
                                      "http://127.0.0.1:4222/callback", "nonce");
        };
        QCOMPARE(check("/callback?code=approved&state=nonce"), "approved");
        QCOMPARE(check("/callback?error=access_denied&state=nonce"), "denied");
        for (auto url : {"/callback?code=ok&state=wrong", "/wrong?code=ok&state=nonce",
                         "/callback?code=x&state=nonce&state=x", "/callback?code=x&state=nonce&code=z"})
            QVERIFY(check(url).isEmpty());
        QVERIFY(!Accounts::allowedLink(QUrl("https://github.com.example.org")));
        QVERIFY(!Accounts::allowedLink(QUrl("file:///tmp/a")));
    }
    void cancellations() {
        Transport net;
        Accounts a;
        a.transport = &net;
        a.select("spotify");
        net.body = R"({"id":"one","display_name":"Fixture"})";
        for (int i = 0; i < 100; ++i) {
            a.busy = true;
            a.token["access_token"] = "sensitive";
            a.verify(false);
            a.cancel();
        }
        QTest::qWait(40);
        QVERIFY(!a.verified);
        QVERIFY(a.token.isEmpty());
        QVERIFY(!QJsonDocument::fromVariant(a.view()).toJson().contains("sensitive"));
        for (int i = 0; i < 20; ++i) {
            a.busy = true;
            a.exchange();
            QVERIFY(!a.busy);
            QVERIFY(a.status.contains("reauth"));
        }
        a.busy = true;
        a.verify(false);
        QTRY_VERIFY(a.verified);
        a.select("github");
        QVERIFY(!a.verified && a.identity.isEmpty());
        net.body = R"({"error":"slow_down"})";
        a.interval = 5;
        a.busy = true;
        a.devicePoll();
        QTRY_VERIFY(a.poll.isActive());
        QCOMPARE(a.interval, 10);
        a.cancel();
        net.http = 401;
        a.busy = true;
        a.verify(false);
        QTRY_VERIFY(!a.busy);
        QVERIFY(!a.verified);
        net.http = 429;
        a.busy = true;
        a.verify(false);
        QTRY_VERIFY(!a.busy);
        auto calls = net.calls;
        a.busy = true;
        a.verify(false);
        QCOMPARE(net.calls, calls);
    }
    void widgets() {
        Transport net;
        Accounts a;
        a.transport = &net;
        a.select("spotify");
        net.body = R"({"items":[{"track":{"name":"Album","artists":[{"name":"Artist"}]}}]})";
        a.busy = true;
        a.key = "library:";
        a.readWidget("library", {});
        QTRY_VERIFY(!a.busy);
        QCOMPARE(a.cache[a.key].rows.size(), 1);
        a.verified = true;
        for (int i = 0; i < 50; ++i)
            a.fetch("library");
        QCOMPARE(net.calls, 1);
        net.http = 304;
        a.busy = true;
        a.readWidget("library", {});
        QTRY_VERIFY(!a.busy);
        QCOMPARE(net.last.rawHeader("If-None-Match"), "abc");
        a.select("calendar");
        QVERIFY(a.cache.isEmpty());
        net.http = 200;
        net.body =
            R"({"items":[{"summary":"All day","start":{"date":"2026-12-19"}},{"summary":"Timed","start":{"dateTime":"2026-12-19T05:00:00+05:30"}}]})";
        a.busy = true;
        a.key = "agenda:";
        a.readWidget("agenda", {});
        QTRY_VERIFY(!a.busy);
        QCOMPARE(a.cache[a.key].rows.size(), 2);
        QCOMPARE(a.cache[a.key].rows.first().toMap()["detail"], "2026-12-19");
        net.http = 0;
        for (int i = 0; i < 20; ++i) {
            a.busy = true;
            a.readWidget("agenda", {});
            QTRY_VERIFY(!a.busy);
            QCOMPARE(a.cache[a.key].rows.size(), 2);
        }
        a.select("github");
        a.mode = "public";
        auto before = net.calls;
        a.busy = true;
        a.readWidget("notifications", {});
        QCOMPARE(net.calls, before);
    }
    void github() {
        Transport net;
        Accounts a;
        a.transport = &net;
        a.select("github");
        a.mode = "private";
        a.verified = true;
        for (int i = 0; i < 10; ++i) {
            auto repo = "owner/project" + QString::number(i);
            for (QString widget : {"runs", "releases"}) {
                net.body = widget == "runs" ? R"({"workflow_runs":[{"name":"CI","status":"queued"}]})"
                                            : R"([{"tag_name":"v1"}])";
                a.key = widget + ":" + repo;
                a.busy = true;
                a.readWidget(widget, repo);
                QTRY_VERIFY(!a.busy);
                QCOMPARE(a.cache[a.key].rows.size(), 1);
                QVERIFY(net.last.url().path().contains(repo));
                a.fetch(widget, repo);
            }
        }
        QCOMPARE(net.calls, 20);
        for (QString widget : {"repos", "pulls", "issues", "reviews", "graph"}) {
            net.body =
                widget == "repos" ? R"([{"full_name":"owner/project"}])"
                : widget == "graph"
                    ? R"({"data":{"viewer":{"contributionsCollection":{"contributionCalendar":{"totalContributions":3,"weeks":[{"contributionDays":[{"contributionCount":3}]}]}}}}})"
                    : R"({"items":[{"title":"Report","state":"open"}]})";
            a.key = widget + ":";
            a.busy = true;
            a.readWidget(widget, {});
            QTRY_VERIFY(!a.busy);
            QCOMPARE(a.cache[a.key].rows.size(), 1);
            a.fetch(widget);
        }
        QCOMPARE(net.calls, 25);
        a.select("discord");
        QVERIFY(a.cache.isEmpty());
        for (int i = 0; i < 20; i++) {
            for (QString provider : {"whatsapp", "telegram", "discord"}) {
                a.select(provider);
                a.start("sync");
                a.cancel();
                QVERIFY(!a.verified);
            }
        }
        QCOMPARE(net.calls, 25);
    }
    void persistence() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        auto run = [&](QString op) {
            return hubRequest({{"dir", dir.path()}, {"op", op}, {"text", "sample"}});
        };
        run("notes");
        QCOMPARE(run("load")["notes"], "sample");
        QFile f(dir.filePath("tools-v1.json"));
        QVERIFY(!(f.permissions() & (QFileDevice::ReadGroup | QFileDevice::ReadOther)));
        QVERIFY(f.open(QFile::WriteOnly));
        f.write("{");
        f.close();
        QVERIFY(run("notes").contains("error"));
        QCOMPARE(f.size(), 1);
    }
    void gitRead() {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QStringList paths;
        for (int i = 0; i < 20; i++) {
            auto folder = dir.filePath("project " + QString::number(i));
            QCOMPARE(QProcess::execute("/usr/bin/git", {"init", "-q", "-b", "main", folder}), 0);
            QFile f(folder + "/file");
            QVERIFY(f.open(QFile::WriteOnly));
            for (int n = 0; n < 5; ++n)
                f.write("change");
            paths << folder;
        }
        auto rows = Hub::projects(paths, std::make_shared<std::atomic_bool>(false))["rows"].toList();
        QCOMPARE(rows.size(), 20);
        for (auto row : rows) {
            auto m = row.toMap();
            QVERIFY(m["detail"].toString().contains("changes"));
            QVERIFY(!QFile::exists(m["path"].toString() + "/.git/index"));
        }
    }
    void privateBus() {
        if (qgetenv("CASANDRA_PRIVATE_BUS_TEST") != "1")
            QSKIP("Requires a private disposable bus");
        Bus service;
        auto bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "hub-fixture");
        QVERIFY(bus.registerVirtualObject("/", &service, QDBusConnection::SubPath));
        for (auto name : {"org.kde.kwalletd6", "org.kde.kdeconnect", "org.freedesktop.ScreenSaver"})
            QVERIFY(bus.registerService(name));
        Accounts a;
        Transport net;
        a.transport = &net;
        a.select("mail");
        a.start("sync");
        QTRY_VERIFY(!a.busy);
        QVERIFY(!service.open && a.status.contains("KWallet"));
        service.locked = false;
        a.token = {
            {"access_token", "test"}, {"provider", "mail"}, {"subject", "abc"}, {"label", "Fixture"}};
        a.busy = true;
        a.wallet("save", [&](Map) { a.commit(); });
        QTRY_VERIFY(!a.busy);
        QVERIFY(service.secrets.contains("mail"));
        net.body = R"({"sub":"abc","email":"fixture"})";
        a.start("sync");
        QTRY_VERIFY(!a.busy);
        QVERIFY(a.verified);
        a.select("calendar");
        a.start("sync");
        QTRY_VERIFY(!a.busy);
        QVERIFY(!a.verified);
        a.select("mail");
        a.start("remove");
        QTRY_VERIFY(!a.busy);
        QVERIFY(service.secrets.isEmpty());
        auto devices = []() {
            return QtConcurrent::run(&Hub::devices, QString("findmyphone"), QString("alpha"), QString(),
                                     std::make_shared<std::atomic_bool>(false));
        };
        auto d = devices();
        QTRY_VERIFY(d.isFinished());
        auto rows = d.result()["rows"].toList();
        QCOMPARE(rows.size(), 2);
        QCOMPARE(rows[0].toMap()["count"], 2);
        QCOMPARE(rows[0].toMap()["charge"], 76);
        QCOMPARE(service.actions, 1);
        service.locked = true;
        d = devices();
        QTRY_VERIFY(d.isFinished());
        QCOMPARE(service.actions, 1);
        service.paired = false;
        d = devices();
        QTRY_VERIFY(d.isFinished());
        QVERIFY(d.result()["rows"].toList().isEmpty());
    }
};
QTEST_GUILESS_MAIN(HubTest)
#include "hub.moc"
