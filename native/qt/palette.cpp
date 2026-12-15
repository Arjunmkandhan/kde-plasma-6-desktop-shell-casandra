#include "host.h"
#include <QDir>
#include <QJsonDocument>
#include <sys/socket.h>
#include <unistd.h>

static constexpr int limit = 256 * 1024;
Palette::Palette() {
    for (auto timer : {&retry, &deadline, &debounce})
        timer->setSingleShot(true);
    connect(&retry, &QTimer::timeout, this, &Palette::connectFeed);
    connect(&deadline, &QTimer::timeout, this, &Palette::fail);
    connect(&debounce, &QTimer::timeout, this, [this] { step("fetch"); });
}
void Palette::report(QString text) {
    if (message != text) {
        message = text;
        emit statusChanged();
    }
}
void Palette::enable(bool active) {
    if (enabled == active)
        return;
    enabled = active;
    if (enabled) {
        refresh();
    } else {
        closeFeed();
        colors.clear();
        emit colorsChanged();
        report("Using fixed colors");
    }
}
void Palette::closeFeed() {
    retry.stop();
    debounce.stop();
    deadline.stop();
    if (socket) {
        socket->disconnect(this);
        socket->abort();
        socket->deleteLater();
        socket = nullptr;
    }
}
void Palette::refresh() {
    if (enabled) {
        attempts = 0;
        connectFeed();
    }
}
void Palette::connectFeed() {
    closeFeed();
    QString path = qEnvironmentVariable("SKWD_WALL_V2_SOCK");
    if (path.isEmpty()) {
        const auto runtime = qEnvironmentVariable("XDG_RUNTIME_DIR");
        if (!runtime.isEmpty())
            path = QDir(runtime).filePath("skwd-wall-v2/wall.sock");
    }
    if (!QDir::isAbsolutePath(path)) {
        report("No private SKWD runtime socket configured");
        return;
    }
    report("Connecting to SKWD…");
    prepareSocket();
    socket->connectToServer(path);
}
void Palette::prepareSocket() {
    socket = new QLocalSocket(this);
    socket->setReadBufferSize(limit + 1);
    connect(socket, &QLocalSocket::connected, this, [this] {
        struct ucred peer {};
        socklen_t size = sizeof(peer);
        if (getsockopt(socket->socketDescriptor(), SOL_SOCKET, SO_PEERCRED, &peer, &size) ||
            peer.uid != geteuid()) {
            fail();
            return;
        }
        step("connect");
    });
    connect(socket, &QLocalSocket::readyRead, this, &Palette::read);
    connect(socket, &QLocalSocket::disconnected, this, &Palette::fail);
    connect(socket, &QLocalSocket::errorOccurred, this, &Palette::fail);
    deadline.start(2500);
}
void Palette::fail() {
    closeFeed();
    if (!enabled)
        return;
    if (attempts < 5) {
        report("SKWD unavailable. Retrying with existing colors.");
        retry.start(1000 << attempts++);
    } else {
        report("SKWD unavailable. Refresh after the daemon starts.");
    }
}
void Palette::read() {
    // Limit work per GUI turn even if unrelated daemon events arrive continuously.
    for (int n = 0; socket && socket->canReadLine() && n < 16; ++n) {
        const auto line = socket->readLine();
        auto doc = QJsonDocument::fromJson(line);
        if (line.size() > limit || !doc.isObject()) {
            fail();
            return;
        }
        auto frame = doc.object();
        const auto event = frame.value("event").toString();
        if (!event.isEmpty() && event != "skwd.wall.theme_done" && event != "skwd.wall.unsubscribed")
            continue;
        // Keep optional material schemes and wallpaper metadata outside the core bridge.
        if (frame.contains("result")) {
            auto r = frame["result"].toObject();
            r.remove("scheme");
            r.remove("thumb");
            r.remove("name");
            r.remove("key");
            frame["result"] = r;
        }
        step("frame", frame);
    }
    if (socket && socket->canReadLine())
        QTimer::singleShot(0, socket, [this] { read(); });
    else if (socket && socket->bytesAvailable() > limit)
        fail();
}
void Palette::step(QString kind, QJsonObject frame) {
    if (!socket)
        return;
    const auto result = request({{"op","palette"},{"kind",kind},{"frame",frame}});
    if (result["retry"].toBool() || result.contains("error")) {
        fail();
        return;
    }
    if (result["stop"].toBool() || result["defer"].toBool()) {
        debounce.stop();
        deadline.stop();
    }
    if (result["defer"].toBool())
        debounce.start(60);
    if (result["send"].isObject()) {
        auto bytes = QJsonDocument(result["send"].toObject()).toJson(QJsonDocument::Compact) + '\n';
        deadline.start(2500);
        if (socket->write(bytes) != bytes.size())
            fail();
    }
    if (result.contains("status")) {
        attempts = 0;
        report(result["status"].toString());
    }
    if (result.contains("roles")) {
        colors = result["roles"].toObject().toVariantMap();
        emit colorsChanged();
    }
}
