#include "weather.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QTest>

class Response : public QNetworkReply {
    QByteArray payload;

  public:
    Response(QObject *parent) : QNetworkReply(parent) { open(QIODevice::ReadOnly); }
    void abort() override {
        setError(OperationCanceledError, "cancelled");
        complete(0);
    }
    void complete(int code, QByteArray data = {}, QByteArray retry = {}) {
        payload = data;
        setAttribute(QNetworkRequest::HttpStatusCodeAttribute, code);
        if (!retry.isEmpty())
            setRawHeader("Retry-After", retry);
        setFinished(true);
        emit finished();
    }
    qint64 bytesAvailable() const override { return payload.size(); }
    qint64 readData(char *buffer, qint64 max) override {
        auto count = qMin<qint64>(max, payload.size());
        if (!count)
            return -1;
        memcpy(buffer, payload.constData(), count);
        payload.remove(0, count);
        return count;
    }
};
class TestTransport : public QNetworkAccessManager {
  public:
    int calls = 0;
    QUrl url;
    Response *last = nullptr;
    QNetworkReply *createRequest(Operation, const QNetworkRequest &req, QIODevice *) override {
        url = req.url();
        ++calls;
        return last = new Response(this);
    }
};
class WeatherTest : public QObject {
    Q_OBJECT
  private slots:
    void offlineAndStale() {
        TestTransport transport;
        Weather weather(&transport);
        QVariantMap config{{"enabled", false}, {"latitude", "1"}, {"longitude", "2"}};
        weather.configure(config);
        weather.show(true);
        QCOMPARE(transport.calls, 0);
        config["enabled"] = true;
        weather.configure(config);
        transport.last->abort();
        QVERIFY(weather.current().isEmpty() && weather.nextTry >= 30000);
        weather.nextTry = 0;
        weather.check();
        transport.last->complete(
            200,
            R"({"current_units":{"temperature_2m":"°C","wind_speed_10m":"km/h","time":"unixtime"},"current":{"time":1,"temperature_2m":10,"wind_speed_10m":8,"weather_code":1}})");
        QVERIFY(weather.current().isEmpty());
        weather.nextTry = 0;
        weather.check();
        transport.last->complete(200, QByteArray(17000, 'x'));
        weather.nextTry = 0;
        weather.check();
        QCOMPARE(transport.calls, 3);
        QVERIFY(weather.retryable());
        weather.retry();
        QCOMPARE(transport.calls, 4);
        auto request = transport.last;
        weather.show(false);
        QVERIFY(request->isFinished() && !weather.wake.isActive());
    }
    void consentAndCache() {
        TestTransport transport;
        Weather weather(&transport);
        weather.show(true);
        QCOMPARE(transport.calls, 0);
        QVariantMap config{
            {"enabled", true}, {"label", "Private name"}, {"latitude", "52.52"}, {"longitude", "13.41"}};
        weather.configure(config);
        weather.show(true);
        QCOMPARE(transport.calls, 1);
        QCOMPARE(transport.url.host(), "api.open-meteo.com");
        QVERIFY(!transport.url.toString().contains("Private"));
        QByteArray body =
            R"({"current_units":{"temperature_2m":"°C","wind_speed_10m":"km/h","time":"unixtime"},"current":{"time":TIME,"temperature_2m":17.5,"wind_speed_10m":9,"weather_code":2}})";
        body.replace("TIME", QByteArray::number(QDateTime::currentSecsSinceEpoch()));
        transport.last->complete(200, body);
        QCOMPARE(weather.current()["condition"].toString(), "Partly cloudy");
        for (int i = 0; i < 20; ++i) {
            weather.show(false);
            weather.show(true);
        }
        QCOMPARE(transport.calls, 1);
        weather.expires = 0;
        weather.check();
        transport.last->complete(429, {}, "3600");
        QVERIFY(weather.nextTry >= 3600000);
        weather.retry();
        QCOMPARE(transport.calls, 2);
        QVERIFY(!weather.current().isEmpty() && weather.status().contains("Stale"));
        weather.nextTry = 0;
        weather.check();
        transport.last->complete(200, "malformed");
        QVERIFY(weather.current().contains("temperature"));
        weather.nextTry = 0;
        weather.check();
        auto pending = transport.last;
        weather.configure({});
        QVERIFY(pending->isFinished());
        QVERIFY(!weather.wake.isActive() && !weather.reply && weather.current().isEmpty());
        weather.show(true);
        QCOMPARE(transport.calls, 4);
        weather.configure(config);
        transport.last->complete(401);
        QVERIFY(weather.failures >= 3);
        weather.show(false);
        QVERIFY(!weather.wake.isActive());
    }
};
QTEST_GUILESS_MAIN(WeatherTest)
#include "weather.moc"
