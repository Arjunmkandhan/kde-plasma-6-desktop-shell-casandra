#include "art.h"
#include <QBuffer>
#include <QDir>
#include <QImageReader>
#include <QStandardPaths>
#include <QtConcurrentRun>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {
constexpr int limit = 4 * 1024 * 1024;
QByteArray local(QString name, qsizetype cap) {
    QFile f;
    const int fd =
        open(QFile::encodeName(name).constData(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0)
        return {};
    struct stat st{};
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_uid != getuid() || st.st_size > cap ||
        !f.open(fd, QIODevice::ReadOnly, QFileDevice::AutoCloseHandle)) {
        close(fd);
        return {};
    }
    auto bytes = f.read(cap + 1);
    return bytes.size() <= cap ? bytes : QByteArray{};
}
} // namespace
QVariantMap Artwork::decode(QByteArray bytes) {
    if (bytes.isEmpty() || bytes.size() > limit)
        return {};
    QBuffer buf(&bytes);
    buf.open(QIODevice::ReadOnly);
    QImageReader reader(&buf);
    if (!QList<QByteArray>{"png", "jpeg", "webp"}.contains(reader.format()))
        return {};
    const auto size = reader.size();
    if (size.isEmpty() || size.width() > 4096 || size.height() > 4096 ||
        qint64(size.width()) * size.height() > 10000000)
        return {};
    const auto box = size.scaled(224, 224, Qt::KeepAspectRatio);
    reader.setScaledSize(box);
    auto image = reader.read();
    if (image.isNull())
        return {};
    auto color = image.scaled(1, 1, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).pixelColor(0, 0);
    QByteArray png;
    QBuffer out(&png);
    out.open(QIODevice::WriteOnly);
    if (!image.save(&out, "PNG") || png.size() > 320000)
        return {};
    return {{"source", "data:image/png;base64," + QString::fromLatin1(png.toBase64())},
            {"accent", color.name()}};
}
Artwork::Artwork() {
    delay.setSingleShot(true);
    connect(&delay, &QTimer::timeout, this, &Artwork::fetch);
    connect(&worker, &QFutureWatcher<QVariantMap>::finished, this, [this] {
        if (started == epoch) {
            result = worker.result();
            emit changed();
        } else if (!key.isEmpty() && !delay.isActive() && !job)
            fetch();
    });
}
void Artwork::select(QVariantMap track, bool remote, bool lyrics) {
    QVariantMap next;
    if (track.contains("id")) {
        for (auto k : {"id", "version", "track", "artist", "title", "art"})
            next.insert(k, track.value(k));
        next["remote"] = remote;
        next["lyrics"] = lyrics;
    }
    if (next == key)
        return;
    ++epoch;
    key = next;
    delay.stop();
    if (job) {
        job->disconnect(this);
        job->abort();
        job->deleteLater();
        job = nullptr;
    }
    result.clear();
    emit changed();
    if (!key.isEmpty())
        delay.start(130);
}
void Artwork::fetch() {
    if (worker.isRunning() || key.isEmpty())
        return;
    QUrl url(key["art"].toString(), QUrl::StrictMode);
    if (key["remote"].toBool() && url.isValid() && url.scheme() == "https" && url.userInfo().isEmpty() &&
        url.port(443) == 443 &&
        (url.host() == "i.scdn.co" || url.host() == "i.ytimg.com" ||
         url.host() == "lh3.googleusercontent.com")) {
        if (!network)
            network = new QNetworkAccessManager(this);
        QNetworkRequest req(url);
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
        req.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
        req.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
        job = network->get(req);
        job->setReadBufferSize(limit + 1);
        QTimer::singleShot(8000, job, [reply = job] {
            if (!reply->isFinished())
                reply->abort();
        });
        connect(job, &QNetworkReply::readyRead, this, [this] {
            if (job->bytesAvailable() > limit)
                job->abort();
        });
        connect(job, &QNetworkReply::finished, this, [this] {
            auto reply = std::exchange(job, nullptr);
            reply->deleteLater();
            render(reply->error() == QNetworkReply::NoError &&
                           reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200
                       ? reply->readAll()
                       : QByteArray());
        });
    } else
        render({});
}
void Artwork::render(QByteArray bytes) {
    started = epoch;
    worker.setFuture(QtConcurrent::run([bytes = std::move(bytes), info = key]() mutable {
        QUrl url(info["art"].toString(), QUrl::StrictMode);
        if (url.isLocalFile() && url.host().isEmpty() && QDir::isAbsolutePath(url.toLocalFile()))
            bytes = local(url.toLocalFile(), limit);
        auto data = decode(bytes);
        const auto title = info["title"].toString(), artist = info["artist"].toString();
        const auto name = artist + " - " + title + ".txt";
        if (info["lyrics"].toBool() && !title.isEmpty() && !artist.isEmpty() && !name.contains('/') &&
            !name.contains(QChar(0)) && name.toUtf8().size() < 256) {
            auto text = local(QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) +
                                  "/casandra/lyrics/" + name,
                              32768);
            if (!text.isEmpty())
                data["lyrics"] = QString::fromUtf8(text);
        }
        return data;
    }));
}
