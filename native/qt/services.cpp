#include "providers.h"
#include <QDBusConnection>
#include <QDBusObjectPath>
#include <QDBusPendingReply>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>
#include <QtConcurrentRun>

namespace {
const QString portalName = "org.freedesktop.portal.Desktop";
const QString requestIface = "org.freedesktop.portal.Request";
} // namespace
Services::Services() {
    timer.setSingleShot(true);
    connect(&timer, &QTimer::timeout, this, &Services::refresh);
    connect(&worker, &QFutureWatcher<ServiceResult>::finished, this, [this] {
        performing = running = false;
        if (epoch != started) {
            refresh();
            return;
        }
        state = worker.result();
        report(state.error);
        if (repeat) {
            repeat = false;
            timer.start(180);
        } else if (current == "metrics")
            timer.start(1000 * settings["interval"].toInt());
    });
    portalTimeout.setSingleShot(true);
    connect(&portalTimeout, &QTimer::timeout, this, [this] {
        if (portal.isEmpty())
            return;
        auto bus = QDBusConnection::sessionBus();
        bus.send(QDBusMessage::createMethodCall(portalName, portal, requestIface, "Close"));
        bus.disconnect(portalName, portal, requestIface, "Response", this,
                       SLOT(portalResponse(uint, QVariantMap, QDBusMessage)));
        portal.clear();
        report("Screenshot request ended.");
    });
}
Services::~Services() {
    select("", {});
}
void Services::report(QString text) {
    message = text;
    emit changed();
}
void Services::select(QString page, QVariantMap prefs) {
    if (!portal.isEmpty() && (prefs.isEmpty() || prefs["disabled"].toStringList().contains("privacy")))
        portalTimeout.start(1);
    if (current == page && settings == prefs)
        return;
    watch(false);
    ++epoch;
    timer.stop();
    if (cancelled)
        cancelled->store(true);
    if (pipe) {
        pipe->disconnect(this);
        pipe->kill();
        pipe->deleteLater();
        pipe = nullptr;
    }
    graph.clear();
    input.clear();
    depth = offset = 0;
    quoted = escaped = false;
    state = {};
    current = page;
    settings = prefs;
    fresh = true;
    repeat = false;
    message.clear();
    emit changed();
    watch(true);
    refresh();
}
void Services::watch(bool attach) {
    auto watchSignal = [&](bool user, QString owner, QString iface, QString name) {
        auto bus = user ? QDBusConnection::sessionBus() : QDBusConnection::systemBus();
        if (attach)
            bus.connect(owner, {}, iface, name, this, SLOT(dirty()));
        else
            bus.disconnect(owner, {}, iface, name, this, SLOT(dirty()));
    };
    QStringList services;
    if (current == "notifications")
        services = {"org.freedesktop.Notifications"};
    if (current == "power")
        services = {"org.freedesktop.UPower", "org.freedesktop.UPower.PowerProfiles",
                    "net.hadess.PowerProfiles", "org.freedesktop.login1"};
    if (current == "network")
        services = {"org.freedesktop.NetworkManager"};
    if (current == "bluetooth")
        services = {"org.bluez"};
    if (current == "display")
        services = {"org.kde.ScreenBrightness"};
    for (auto owner : services)
        watchSignal(current == "display" || current == "notifications", owner,
                    "org.freedesktop.DBus.Properties", "PropertiesChanged");
    if (current == "display")
        for (auto name : {"DisplayAdded", "DisplayRemoved", "BrightnessChanged", "BrightnessRangeChanged"})
            watchSignal(true, services.first(), services.first(), name);
    if (current == "bluetooth")
        for (auto name : {"InterfacesAdded", "InterfacesRemoved"})
            watchSignal(false, services.first(), "org.freedesktop.DBus.ObjectManager", name);
    if (current == "network")
        for (auto name : {"NewConnection", "ConnectionRemoved"})
            watchSignal(false, services.first(), services.first() + ".Settings", name);
}
void Services::dirty() {
    if (!timer.isActive() && !current.isEmpty())
        timer.start(240);
}
void Services::refresh() {
    if (current == "privacy") {
        if (!pipe)
            privacy();
        return;
    }
    if (!QStringList{"network", "bluetooth", "display", "power", "metrics", "notifications"}.contains(
            current))
        return;
    if (running) {
        repeat = true;
        return;
    }
    perform();
}
void Services::run(int id, int value) {
    if (id < 0 || id >= state.commands.size() || value < 0 || value > 100 || running)
        return;
    perform(state.commands[id], value);
}
void Services::perform(std::function<bool(int)> command, int value) {
    running = true;
    started = epoch;
    cancelled = std::make_shared<std::atomic_bool>(false);
    performing = bool(command);
    if (performing || fresh)
        report(performing ? "Waiting for the service…" : "Reading…");
    worker.setFuture(QtConcurrent::run(
        [flag = cancelled, page = current, prefs = settings, reset = fresh, command, value] {
            bool ok = !command || (!flag->load() && command(value));
            auto result = snapshot(page, prefs, reset, flag);
            if (!ok)
                result.error = "Request denied or unavailable. Check the native settings.";
            return result;
        }));
    fresh = false;
}
void Services::native(QString id) {
    if (id == "screenshot") {
        if (current == "privacy")
            screenshot();
        return;
    }
    auto reply = new QFutureWatcher<bool>(this);
    connect(reply, &QFutureWatcher<bool>::finished, this, [this, reply, id, g = epoch] {
        reply->deleteLater();
        if (g != epoch)
            return;
        if (!reply->result())
            report("Native action unavailable in this session.");
        else if (id != "dnd")
            emit handoff();
        else
            dirty();
    });
    reply->setFuture(QtConcurrent::run(launchNative, id));
}
void Services::screenshot() {
    if (!portal.isEmpty())
        return;
    auto bus = QDBusConnection::sessionBus();
    if (!bus.isConnected()) {
        report("No portal bus.");
        return;
    }
    auto token = "casandra" + QUuid::createUuid().toString(QUuid::Id128);
    portal = "/org/freedesktop/portal/desktop/request/" + bus.baseService().mid(1).replace('.', '_') + "/" +
             token;
    if (!bus.connect(portalName, portal, requestIface, "Response", this,
                     SLOT(portalResponse(uint, QVariantMap, QDBusMessage)))) {
        portal.clear();
        report("Cannot observe portal response.");
        return;
    }
    auto msg = QDBusMessage::createMethodCall(portalName, "/org/freedesktop/portal/desktop",
                                              "org.freedesktop.portal.Screenshot", "Screenshot");
    msg << QString() << QVariantMap{{"handle_token", token}, {"interactive", true}};
    auto call = new QDBusPendingCallWatcher(bus.asyncCall(msg), this);
    portalTimeout.start(120000);
    report("Waiting for screenshot permission…");
    connect(call, &QDBusPendingCallWatcher::finished, this, [this, call, expected = portal] {
        call->deleteLater();
        if (portal != expected)
            return;
        QDBusPendingReply<QDBusObjectPath> reply = *call;
        if (!reply.isValid() || reply.value().path() != portal) {
            QDBusConnection::sessionBus().disconnect(portalName, portal, requestIface, "Response", this,
                                                     SLOT(portalResponse(uint, QVariantMap, QDBusMessage)));
            portalTimeout.stop();
            portal.clear();
            report("Portal unavailable. Use Spectacle.");
        }
    });
}
void Services::portalResponse(uint code, QVariantMap data, const QDBusMessage &msg) {
    if (msg.path() != portal)
        return;
    QDBusConnection::sessionBus().disconnect(portalName, portal, requestIface, "Response", this,
                                             SLOT(portalResponse(uint, QVariantMap, QDBusMessage)));
    portalTimeout.stop();
    portal.clear();
    report(code == 0 && data.contains("uri") ? "Screenshot returned by portal."
           : code == 1                       ? "Screenshot cancelled."
                                             : "Screenshot denied or unavailable.");
}
void Services::privacy() {
    pipe = new QProcess(this);
    connect(pipe, &QProcess::readyReadStandardOutput, this, &Services::readGraph);
    auto failure = [this] {
        state.rows.clear();
        report("PipeWire activity unknown. Check Plasma privacy indicators.");
    };
    connect(pipe, &QProcess::errorOccurred, this, failure);
    connect(pipe, &QProcess::finished, this, failure);
    pipe->setStandardErrorFile(QProcess::nullDevice());
    pipe->start("pw-dump", {"--monitor", "--no-colors"});
    report("Checking visible PipeWire nodes…");
}
void Services::readGraph() {
    input += pipe->readAllStandardOutput();
    if (input.size() > 8 * 1024 * 1024) {
        pipe->kill();
        input.clear();
        return;
    }
    while (offset < input.size()) {
        char c = input[offset++];
        if (quoted) {
            if (escaped)
                escaped = false;
            else if (c == '\\')
                escaped = true;
            else if (c == '"')
                quoted = false;
            continue;
        }
        if (c == '"')
            quoted = true;
        else if (c == '[')
            depth++;
        else if (c == ']' && --depth == 0) {
            auto doc = QJsonDocument::fromJson(input.left(offset));
            input.remove(0, offset);
            offset = 0;
            if (!doc.isArray()) {
                pipe->kill();
                return;
            }
            for (auto v : doc.array()) {
                auto object = v.toObject();
                auto id = object["id"].toInt(-1);
                if (id < 0)
                    continue;
                if (object["info"].isNull()) {
                    graph.remove(id);
                    continue;
                }
                auto info = object["info"].toObject();
                auto props = info["props"].toObject();
                if (!graph.contains(id) &&
                    (!object["type"].toString().endsWith(":Node") || graph.size() >= 2048))
                    continue;
                auto &node = graph[id];
                if (info.contains("state"))
                    node["state"] = info["state"].toString();
                for (auto k : {"media.class", "media.role", "device.api", "node.name"})
                    if (props.contains(k))
                        node[k] = props[k].toString().left(128);
            }
            state.rows = indicators(graph);
            report("Visible running nodes only. Other activity is unknown.");
        }
    }
}
QVariantList Services::indicators(const QMap<int, QVariantMap> &nodes) {
    QVariantList result;
    for (const auto &node : nodes) {
        if (node["state"] != "running")
            continue;
        auto cls = node["media.class"].toString(), api = node["device.api"].toString(),
             role = node["media.role"].toString();
        QString type;
        if (cls == "Audio/Source")
            type = role == "Microphone" ? "Microphone active" : "Audio input active · type unknown";
        if (cls == "Video/Source") {
            if (role == "Screen")
                type = "Screen capture source active";
            else if (role == "Camera" || api == "libcamera" || api == "v4l2")
                type = "Camera or video input active";
            else
                type = "Video source active · type unknown";
        }
        if (!type.isEmpty())
            result.append(QVariantMap{{"label", type}, {"detail", node["node.name"]}});
    }
    return result;
}
