#include "weather.h"
#include "host.h"
#include <QJsonDocument>
#include <QUrlQuery>

static constexpr int ttl = 15 * 60 * 1000;
static constexpr int limit = 16 * 1024;
Weather::Weather(QNetworkAccessManager *transport) : network(transport) {
    clock.start();
    wake.setSingleShot(true);
    connect(&wake, &QTimer::timeout, this, &Weather::check);
}
void Weather::configure(QVariantMap options) {
    if (!options["enabled"].toBool() || options["latitude"].toString().isEmpty() ||
        options["longitude"].toString().isEmpty())
        options.clear();
    if (config == options)
        return;
    cancel();
    cached.clear();
    config = options;
    expires = nextTry = failures = 0;
    report(config.isEmpty() ? "Save a location to enable weather." : "Ready");
    check();
}
void Weather::cancel() {
    wake.stop();
    if (reply) {
        reply->disconnect(this);
        reply->abort();
        reply->deleteLater();
        reply = nullptr;
    }
}
void Weather::show(bool active) {
    visible = active;
    if (visible)
        check();
    else
        cancel();
}
void Weather::report(QString status) {
    message = status;
    emit changed();
}
bool Weather::retryable() const {
    return visible && !reply && failures && clock.elapsed() >= nextTry;
}
void Weather::retry() {
    if (!retryable())
        return;
    failures = 0;
    check();
}
void Weather::check() {
    if (!visible || config.isEmpty() || reply)
        return;
    const auto remaining = qMax(expires, nextTry) - clock.elapsed();
    if (remaining > 0) {
        wake.start(int(qMin<qint64>(remaining, 86400000)));
        return;
    }
    if (failures >= 3) {
        report(cached.isEmpty() ? "Weather unavailable. Retry when online." : "Stale · retry when online.");
        return;
    }
    if (!network)
        network = new QNetworkAccessManager(this);
    QUrl url("https://api.open-meteo.com/v1/forecast");
    QUrlQuery query;
    for (auto key : {"latitude", "longitude"})
        query.addQueryItem(key, config[key].toString());
    query.addQueryItem("current", "temperature_2m,weather_code,wind_speed_10m");
    query.addQueryItem("timeformat", "unixtime");
    url.setQuery(query);
    QNetworkRequest req(url);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    req.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    req.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    req.setTransferTimeout(8000);
    reply = network->get(req);
    reply->setReadBufferSize(limit + 1);
    connect(reply, &QNetworkReply::readyRead, this, [this] {
        if (reply->bytesAvailable() > limit)
            reply->abort();
    });
    QTimer::singleShot(10000, reply, [this, job = reply] {
        if (reply == job)
            job->abort();
    });
    connect(reply, &QNetworkReply::finished, this, &Weather::finish);
    report(cached.isEmpty() ? "Loading conditions…" : "Updating conditions…");
}
void Weather::finish() {
    auto job = reply;
    reply = nullptr;
    job->deleteLater();
    const int status = job->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (status == 200 && job->error() == QNetworkReply::NoError && job->bytesAvailable() <= limit) {
        const auto doc = QJsonDocument::fromJson(job->readAll());
        const auto result = request({{"op", "weather"}, {"body", doc.object()}});
        const auto age = QDateTime::currentSecsSinceEpoch() - result["time"].toInteger();
        if (result.contains("condition") && age >= -900 && age <= 3600) {
            cached = result.toVariantMap();
            failures = 0;
            expires = clock.elapsed() + ttl;
            wake.start(ttl);
            report("Current conditions");
            return;
        }
    }
    ++failures;
    if (status == 401 || status == 403)
        failures = 3;
    const auto header = job->rawHeader("Retry-After");
    bool numeric = false;
    auto delay = header.toLongLong(&numeric);
    if (!numeric) {
        const auto date = QDateTime::fromString(QString::fromLatin1(header), Qt::RFC2822Date);
        delay = date.isValid() ? QDateTime::currentDateTimeUtc().secsTo(date) : 0;
    }
    const auto backoff = qMax<qint64>(status == 429 ? 900 : 30 * (1 << (failures - 1)), delay);
    nextTry = clock.elapsed() + qMin<qint64>(backoff, 315360000) * 1000;
    report((cached.isEmpty() ? QString("Unavailable") : QString("Stale · last known conditions")) +
           (status == 429 ? " · provider rate limit" : " · refresh failed"));
    check();
}
