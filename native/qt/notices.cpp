#include "notices.h"
#include <QDBusMessage>
#include <QDBusPendingReply>
namespace {
const QString server = "org.freedesktop.Notifications", path = "/org/freedesktop/Notifications",
              iface = "org.kde.NotificationManager", watcher = "/NotificationWatcher",
              screen = "org.freedesktop.ScreenSaver";
QDBusMessage method(QString owner, QString name) {
    auto m = QDBusMessage::createMethodCall(owner, path, iface, name);
    m.setAutoStartService(false);
    return m;
}
template <class T, class F> void ask(QObject *q, QDBusConnection bus, QDBusMessage msg, F finish) {
    msg.setAutoStartService(false);
    auto pending = new QDBusPendingCallWatcher(bus.asyncCall(msg, 2000), q);
    QObject::connect(pending, &QDBusPendingCallWatcher::finished, q, [pending, finish] {
        pending->deleteLater();
        finish(QDBusPendingReply<T>(*pending));
    });
}
} // namespace
Notices::Notices() {
    clock.start();
    owners.setConnection(bus);
    connect(&owners, &QDBusServiceWatcher::serviceOwnerChanged, this, [this] { reset(); });
    expiry.setSingleShot(true);
    connect(&expiry, &QTimer::timeout, this, &Notices::expire);
}
Notices::~Notices() {
    detach();
}
void Notices::report(QString text) {
    message = text;
    emit changed();
}
void Notices::configure(bool history, bool guard, int minutes) {
    if (history == enabled && (guard || history) == needed && minutes == retention)
        return;
    retention = minutes;
    enabled = history;
    needed = guard || history;
    reset();
}
void Notices::detach() {
    ++epoch;
    if (!owner.isEmpty()) {
        bus.disconnect(owner, path, server, "NotificationClosed", this, SLOT(closed(uint, uint)));
        bus.send(method(owner, "UnRegisterWatcher"));
    }
    if (exported)
        bus.unregisterObject(watcher);
    registered = exported = false;
    owner.clear();
    expiry.stop();
    events.clear();
    bus.disconnect(screen, "/ScreenSaver", screen, "ActiveChanged", this, SLOT(active(bool)));
    owners.setWatchedServices({});
    if (clearSession) {
        clearSession = false;
        emit lockChanged();
    }
}
void Notices::reset() {
    detach();
    if (!needed || !bus.isConnected()) {
        report("Native only · use Plasma notifications.");
        return;
    }
    owners.addWatchedService(screen);
    if (enabled)
        owners.addWatchedService(server);
    if (!bus.connect(screen, "/ScreenSaver", screen, "ActiveChanged", this, SLOT(active(bool)))) {
        report("Lock state unavailable. Native only.");
        return;
    }
    report("Checking lock state…");
    ask<bool>(this, bus, QDBusMessage::createMethodCall(screen, "/ScreenSaver", screen, "GetActive"),
              [this, g = epoch](auto reply) {
                  if (epoch == g)
                      active(!reply.isValid() || reply.value());
              });
}
void Notices::active(bool locked) {
    if (!needed)
        return;
    if (locked) {
        ++epoch;
        clearSession = false;
        registered = false;
        events.clear();
        expiry.stop();
        if (!owner.isEmpty()) {
            bus.send(method(owner, "UnRegisterWatcher"));
            bus.disconnect(owner, path, server, "NotificationClosed", this, SLOT(closed(uint, uint)));
            owner.clear();
        }
        report("Locked or unknown · native only.");
        emit lockChanged();
        return;
    }
    if (clearSession)
        return;
    clearSession = true;
    emit lockChanged();
    if (!enabled) {
        report("Native only · use Plasma notifications.");
        return;
    }
    auto lookup = QDBusMessage::createMethodCall("org.freedesktop.DBus", "/org/freedesktop/DBus",
                                                 "org.freedesktop.DBus", "GetNameOwner");
    lookup << server;
    ask<QString>(this, bus, lookup, [this, g = ++epoch](auto reply) {
        if (epoch != g)
            return;
        if (!exported)
            exported = bus.registerObject(watcher, this, QDBusConnection::ExportScriptableSlots);
        if (!exported || !reply.isValid() || !reply.value().startsWith(':')) {
            report("Watcher unavailable · native only.");
            return;
        }
        owner = reply.value();
        bus.connect(owner, path, server, "NotificationClosed", this, SLOT(closed(uint, uint)));
        ask<void>(this, bus, method(owner, "RegisterWatcher"), [this, g](auto result) {
            if (epoch != g)
                return;
            registered = result.isValid();
            report(registered ? "New notifications only · local history"
                              : "Watcher unavailable · native only.");
        });
    });
}
void Notices::Notify(uint id, QString app, uint replaces, QString, QString title, QString body,
                     QStringList actions, QVariantMap hints, int timeout) {
    if (!calledFromDBus() || !registered || !clearSession || QDBusContext::message().service() != owner)
        return;
    if (hints.value("transient").toBool() || hints.value("x-kde-skipGrouping").toBool() ||
        hints.value("x-kde-urls").isValid() || hints.value("x-kde-reply-placeholder-text").isValid()) {
        forget(id);
        if (replaces)
            forget(replaces);
        return;
    }
    record(id, app, replaces, title, body, actions, timeout);
}
void Notices::record(uint id, QString app, uint replaces, QString title, QString body, QStringList actions,
                     int timeout) {
    if (!id)
        return;
    events.removeIf([=](const QVariant &v) {
        auto n = v.toMap()["id"].toUInt();
        return n == id || n == replaces;
    });
    QVariantList choices;
    for (int i = 0; i + 1 < actions.size() && i < 12; i += 2) {
        if (actions[i].size() > 128 || actions[i] == "inline-reply" || actions[i].isEmpty())
            continue;
        choices.append(
            QVariantMap{{"key", actions[i]},
                        {"label", actions[i + 1].isEmpty() ? QString("Open") : actions[i + 1].left(64)}});
    }
    const auto age = qint64(retention) * 60000;
    events.prepend(
        QVariantMap{{"id", id},
                    {"app", app.left(96)},
                    {"title", title.left(160)},
                    {"body", body.left(1024)},
                    {"choices", choices},
                    {"until", clock.elapsed() + (timeout > 0 ? qMin<qint64>(age, timeout) : age)}});
    if (events.size() > 100)
        events.removeLast();
    expire();
}
void Notices::expire() {
    const auto now = clock.elapsed();
    qint64 next = 86400000;
    events.removeIf([&](const QVariant &v) {
        const auto delay = v.toMap()["until"].toLongLong() - now;
        if (delay <= 0)
            return true;
        next = qMin(next, delay);
        return false;
    });
    expiry.stop();
    if (!events.isEmpty())
        expiry.start(int(next));
    emit changed();
}
void Notices::forget(uint id) {
    events.removeIf([id](const QVariant &v) { return !id || v.toMap()["id"].toUInt() == id; });
    expire();
}
void Notices::closed(uint id, uint) {
    if (id)
        forget(id);
}
void Notices::CloseNotification(uint id) {
    if (id && registered && calledFromDBus() && QDBusContext::message().service() == owner)
        forget(id);
}
void Notices::invoke(uint id, QString key) {
    if (!registered || !clearSession)
        return;
    expire();
    for (auto v : events) {
        auto m = v.toMap();
        if (m["id"].toUInt() != id)
            continue;
        for (auto a : m["choices"].toList())
            if (a.toMap()["key"] == key) {
                auto msg = method(owner, "InvokeAction");
                msg << id << key;
                ask<void>(this, bus, msg, [this, g = epoch](auto reply) {
                    if (g == epoch && !reply.isValid())
                        report("Action unavailable. Open the original app.");
                });
                return;
            }
    }
}
