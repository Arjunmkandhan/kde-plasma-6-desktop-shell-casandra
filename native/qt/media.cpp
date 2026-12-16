#include "media.h"
#include "host.h"
#include <QDBusArgument>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QRegularExpression>
#include <cmath>

namespace {
const QString prefix = "org.mpris.MediaPlayer2.";
const QString path = "/org/mpris/MediaPlayer2";
const QString player = "org.mpris.MediaPlayer2.Player";
const QString props = "org.freedesktop.DBus.Properties";
QDBusMessage method(QString owner, QString interface, QString name, QVariantList args = {}) {
    auto msg = QDBusMessage::createMethodCall(owner, path, interface, name);
    msg.setAutoStartService(false);
    msg.setArguments(args);
    return msg;
}
QDBusMessage directory(QString name) {
    return QDBusMessage::createMethodCall("org.freedesktop.DBus", "/org/freedesktop/DBus",
                                          "org.freedesktop.DBus", name);
}
template <class T, class F>
void async(QObject *parent, const QDBusConnection &bus, QDBusMessage msg, F done) {
    auto watcher = new QDBusPendingCallWatcher(bus.asyncCall(msg, 1800), parent);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, parent, [watcher, done] {
        watcher->deleteLater();
        done(QDBusPendingReply<T>(*watcher));
    });
}
QVariantMap normalize(const QVariantMap &raw) {
    QVariantMap out;
    for (auto key :
         {"CanControl", "CanPause", "CanPlay", "CanGoNext", "CanGoPrevious", "CanSeek", "Shuffle"})
        if (raw.value(key).typeId() == QMetaType::Bool)
            out[key] = raw[key];
    for (auto key : {"Rate", "Volume"})
        if (raw.value(key).typeId() == QMetaType::Double && std::isfinite(raw[key].toDouble()))
            out[key] = raw[key];
    for (auto key : {"PlaybackStatus", "LoopStatus"})
        if (raw.contains(key))
            out[key] = raw[key].toString().left(16);
    const auto meta = qdbus_cast<QVariantMap>(raw.value("Metadata"));
    out["title"] = meta.value("xesam:title").toString().left(256);
    out["artist"] = meta.value("xesam:artist").toStringList().mid(0, 8).join(", ").left(256);
    out["album"] = meta.value("xesam:album").toString().left(256);
    auto url = meta.value("mpris:artUrl").toString();
    if (url.size() <= 2048)
        out["art"] = url;
    const auto track = meta.value("mpris:trackid").value<QDBusObjectPath>().path();
    if (track.size() <= 1024 && track != "/org/mpris/MediaPlayer2/TrackList/NoTrack")
        out["track"] = track;
    out["length"] = qBound<qint64>(0, meta.value("mpris:length").toLongLong(), 9007199254740991LL);
    if (raw.contains("Position"))
        out["Position"] = qMax<qint64>(0, raw["Position"].toLongLong());
    return out;
}
} // namespace

Media::Media(QDBusConnection connection) : bus(connection) {
    ticker.setInterval(250);
    connect(&ticker, &QTimer::timeout, this, &Media::moved);
    timeout.setSingleShot(true);
    connect(&timeout, &QTimer::timeout, this, [this] {
        queued.clear();
        message = "Player discovery timed out.";
        if (!visible)
            stop();
        emit changed();
    });
}
void Media::configure(bool on, QString name) {
    if (enabled == on && preferred == name)
        return;
    enabled = on;
    preferred = name;
    manual.clear();
    if (!enabled) {
        stop();
        return;
    }
    if (visible) {
        start();
        reconcile();
    }
}
void Media::show(bool foreground, bool metadata) {
    progress = foreground;
    bool on = foreground || metadata;
    if (visible == on) {
        updateTimer();
        return;
    }
    visible = on;
    if (!visible)
        stop();
    else if (enabled)
        start();
}
void Media::start() {
    if (listening)
        return;
    if (!bus.isConnected()) {
        message = "Session bus unavailable.";
        emit changed();
        return;
    }
    listening = true;
    message = "Looking for players…";
    bus.connect("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus", "NameOwnerChanged",
                this, SLOT(ownerChanged(QString, QString, QString)));
    bus.connect({}, path, props, "PropertiesChanged", this,
                SLOT(properties(QString, QVariantMap, QStringList, QDBusMessage)));
    bus.connect({}, path, player, "Seeked", this, SLOT(seeked(qlonglong, QDBusMessage)));
    ++pending;
    async<QStringList>(this, bus, directory("ListNames"), [this, g = generation](auto reply) {
        if (g != generation)
            return;
        --pending;
        if (reply.isValid()) {
            for (const auto &name : reply.value())
                if (name.startsWith(prefix) && pending < 64)
                    lookup(name);
        }
        settle();
    });
}
void Media::stop() {
    ++generation;
    if (listening) {
        bus.disconnect("org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
                       "NameOwnerChanged", this, SLOT(ownerChanged(QString, QString, QString)));
        bus.disconnect({}, path, props, "PropertiesChanged", this,
                       SLOT(properties(QString, QVariantMap, QStringList, QDBusMessage)));
        bus.disconnect({}, path, player, "Seeked", this, SLOT(seeked(qlonglong, QDBusMessage)));
    }
    ticker.stop();
    timeout.stop();
    entries.clear();
    active.clear();
    rejected.clear();
    queued.clear();
    command = listening = false;
    pending = 0;
    emit changed();
}
void Media::lookup(QString name) {
    ++pending;
    auto msg = directory("GetNameOwner");
    msg << name;
    async<QString>(this, bus, msg, [this, name, g = generation](auto reply) {
        if (g != generation)
            return;
        --pending;
        if (reply.isValid() && !entries.contains(name))
            add(name, reply.value());
        settle();
    });
}
void Media::ownerChanged(QString name, QString former, QString owner) {
    if (!listening || !name.startsWith(prefix))
        return;
    if (!former.isEmpty() && entries.value(name).owner == former) {
        entries.remove(name);
        if (manual == name)
            manual.clear();
    }
    if (!owner.isEmpty())
        add(name, owner);
    reconcile();
}
void Media::add(QString id, QString owner) {
    if (entries.size() >= 64 || !owner.startsWith(':'))
        return;
    Player entry;
    entry.owner = owner;
    entry.version = ++serial;
    entries.insert(id, entry);
    // Root properties are optional presentation data. They never block playback.
    async<QVariantMap>(this, bus, method(owner, props, "GetAll", {QString("org.mpris.MediaPlayer2")}),
                       [this, g = generation, id, version = entry.version](auto reply) {
                           if (g != generation || !reply.isValid())
                               return;
                           auto item = entries.find(id);
                           if (item == entries.end() || item->version != version)
                               return;
                           item->identity = reply.value()["Identity"].toString().left(80);
                           const auto icon = reply.value()["DesktopEntry"].toString();
                           static const QRegularExpression themeName(
                               R"(^[A-Za-z0-9_][A-Za-z0-9_.-]{0,127}$)");
                           if (themeName.match(icon).hasMatch())
                               item->icon = icon;
                           emit changed();
                       });
    refresh(id);
}
void Media::refresh(QString id) {
    auto it = entries.find(id);
    if (it == entries.end())
        return;
    if (it->loading) {
        it->dirty = true;
        return;
    }
    it->loading = true;
    ++pending;
    async<QVariantMap>(this, bus, method(it->owner, props, "GetAll", {player}),
                       [this, g = generation, id, version = it->version](auto reply) {
                           if (g != generation)
                               return;
                           --pending;
                           auto item = entries.find(id);
                           if (item != entries.end() && item->version == version) {
                               item->loading = false;
                               if (item->dirty) {
                                   item->dirty = false;
                                   refresh(id);
                               } else if (reply.isValid()) {
                                   item->data = normalize(reply.value());
                                   item->sampled.start();
                               } else {
                                   item->data.clear();
                               }
                           }
                           settle();
                       });
}
void Media::properties(QString iface, QVariantMap, QStringList, const QDBusMessage &signal) {
    if (iface != player)
        return;
    const auto from = signal.service();
    for (auto it = entries.begin(); it != entries.end(); ++it)
        if (it->owner == from)
            refresh(it.key());
}
void Media::seeked(qlonglong pos, const QDBusMessage &signal) {
    const auto from = signal.service();
    for (auto &entry : entries) {
        if (entry.owner != from)
            continue;
        entry.data["Position"] = qMax<qint64>(0, pos);
        entry.sampled.start();
        if (entry.loading)
            entry.dirty = true;
    }
    updateTimer();
    emit moved();
}
QVariantList Media::players() const {
    QVariantList result;
    for (auto it = entries.cbegin(); it != entries.cend(); ++it)
        if (!it->data.isEmpty())
            result << QVariantMap{
                {"id", it.key()},
                {"name", it->identity.isEmpty() ? it.key().mid(prefix.size()) : it->identity}};
    return result;
}
QVariantMap Media::current() const {
    auto it = entries.constFind(active);
    if (it == entries.cend())
        return {};
    auto data = it->data;
    data["id"] = active;
    data["icon"] = it->icon;
    data["version"] = it->version;
    return data;
}
double Media::position() const {
    auto it = entries.constFind(active);
    if (it == entries.cend() || !it->data.contains("Position"))
        return 0;
    double us = it->data["Position"].toDouble();
    if (it->data["PlaybackStatus"] == "Playing" && it->sampled.isValid())
        us += it->sampled.elapsed() * 1000.0 * it->data.value("Rate", 1.0).toDouble();
    const auto length = it->data["length"].toDouble();
    return qMax(0.0, length > 0 ? qMin(us, length) : us);
}
void Media::updateTimer() {
    const auto p = current();
    if (visible && progress && p["PlaybackStatus"] == "Playing" && p.contains("Position")) {
        if (!ticker.isActive())
            ticker.start();
    } else
        ticker.stop();
}
void Media::select(QString id) {
    if (!id.isEmpty() && !entries.contains(id))
        return;
    manual = id;
    reconcile();
}
void Media::reconcile() {
    auto ready = [this](const QString &id) { return !entries.value(id).data.isEmpty(); };
    QString best;
    if (ready(manual))
        best = manual;
    else if (ready(preferred))
        best = preferred;
    else {
        if (ready(active))
            best = active;
        for (auto it = entries.cbegin(); it != entries.cend(); ++it) {
            if (it->data.isEmpty())
                continue;
            if (best.isEmpty())
                best = it.key();
            if (it->data["PlaybackStatus"] == "Playing" &&
                entries.value(best).data["PlaybackStatus"] != "Playing")
                best = it.key();
        }
    }
    if (best != active)
        rejected.clear();
    active = best;
    if (!command)
        message =
            active.isEmpty() ? (pending ? "Looking for players…" : "No available MPRIS player.") : rejected;
    updateTimer();
    emit changed();
    emit moved();
}
void Media::settle() {
    reconcile();
    if (pending || queued.isEmpty())
        return;
    timeout.stop();
    const auto operation = std::exchange(queued, {});
    control(operation);
    if (!visible && !command)
        stop();
}
QString Media::control(QString op, double value, QString track) {
    if (!enabled || !bus.isConnected())
        return "error: media unavailable";
    if (command || !queued.isEmpty())
        return "error: media busy";
    if (!listening) {
        if (op != "play_pause" && op != "previous" && op != "next")
            return "error: open media first";
        queued = op;
        timeout.start(4000);
        start();
        return "queued";
    }
    const auto data = current();
    if (data.isEmpty())
        return "error: no player";
    if (op == "seek" && (track.isEmpty() || track != data["track"]))
        return "error: track changed";
    auto plan = request(
        {{"op", "media"}, {"action", op}, {"player", QJsonObject::fromVariantMap(data)}, {"value", value}});
    if (plan.contains("error"))
        return "error: " + plan["error"].toString();
    const auto id = active;
    const auto owner = entries.value(id).owner;
    QDBusMessage msg;
    if (plan.contains("property")) {
        msg = method(owner, props, "Set",
                     {player, plan["property"].toString(),
                      QVariant::fromValue(QDBusVariant(
                          plan["property"] == "Volume" ? QVariant(value) : plan["value"].toVariant()))});
    } else {
        msg = method(owner, player, plan["method"].toString());
        if (op == "seek")
            msg << QDBusObjectPath(track) << qlonglong(plan["position"].toInteger());
    }
    rejected.clear();
    command = true;
    message = "Waiting for player…";
    emit changed();
    async<void>(this, bus, msg, [this, id, owner, g = generation](auto reply) {
        if (generation != g)
            return;
        command = false;
        if (!visible) {
            stop();
            return;
        }
        if (entries.value(id).owner == owner)
            refresh(id);
        if (active == id && entries.value(id).owner == owner && !reply.isValid())
            rejected = "Player rejected the request.";
        message = rejected;
        emit changed();
    });
    return "queued";
}
