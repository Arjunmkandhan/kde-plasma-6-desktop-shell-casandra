#include "desktops.h"
#include "host.h"
#include <QDBusArgument>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QGuiApplication>

namespace {
const QString kwin = "org.kde.KWin", path = "/VirtualDesktopManager",
              iface = kwin + ".VirtualDesktopManager";
const QString properties = "org.freedesktop.DBus.Properties", accel = "org.kde.kglobalaccel";
const QStringList dynamic = {"DynamicDesktopsCreate", "DynamicDesktopsPrevious", "DynamicDesktopsNext",
                             "DynamicDesktopsRemove"};
const QStringList effects = {"Overview", "Grid View"};
const QStringList tiles = {"Window Quick Tile Left", "Window Quick Tile Right", "Window Quick Tile Top",
                           "Window Quick Tile Bottom"};
QDBusMessage component(QString method) {
    return QDBusMessage::createMethodCall(accel, "/component/kwin", accel + ".Component", method);
}
} // namespace
Desktops::Desktops(QObject *parent)
    : QObject(parent), watcher(kwin, bus, QDBusServiceWatcher::WatchForOwnerChange) {
    watcher.addWatchedService(accel);
    connect(&watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &Desktops::reset);
    debounce.setSingleShot(true);
    connect(&debounce, &QTimer::timeout, this, [this] {
        if (reading || pending) {
            again = true;
            return;
        }
        reading = true;
        read([this](QJsonObject next) {
            reading = false;
            if (pending) {
                again = true;
                return;
            }
            if (state != next || next.isEmpty()) {
                state = next;
                message = state.isEmpty() ? "KWin desktop data unavailable" : "";
                emit changed();
            }
            if (again) {
                again = false;
                invalidate();
            }
        });
    });
}
void Desktops::enable(bool on) {
    if (on == enabled)
        return;
    enabled = on;
    for (auto sig : {"currentChanged", "desktopCreated", "desktopRemoved", "desktopDataChanged",
                     "countChanged", "rowsChanged"}) {
        if (on)
            bus.connect(kwin, path, iface, sig, this, SLOT(invalidate()));
        else
            bus.disconnect(kwin, path, iface, sig, this, SLOT(invalidate()));
    }
    auto system = QDBusConnection::systemBus();
    if (on)
        system.connect("org.freedesktop.login1", "/org/freedesktop/login1",
                       "org.freedesktop.login1.Manager", "PrepareForSleep", this, SLOT(resume(bool)));
    else
        system.disconnect("org.freedesktop.login1", "/org/freedesktop/login1",
                          "org.freedesktop.login1.Manager", "PrepareForSleep", this, SLOT(resume(bool)));
    reset();
}
void Desktops::resume(bool sleeping) {
    if (!sleeping)
        reset();
}
void Desktops::reset() {
    ++epoch;
    pending = reading = again = false;
    debounce.stop();
    state = {};
    names.clear();
    message = enabled ? "Waiting for KWin" : "Workspace model disabled";
    emit changed();
    refresh();
}
void Desktops::call(QDBusMessage msg, std::function<void(QDBusMessage)> done) {
    if (!bus.isConnected()) {
        done({});
        return;
    }
    msg.setAutoStartService(false);
    auto w = new QDBusPendingCallWatcher(bus.asyncCall(msg, 1800), this);
    connect(w, &QDBusPendingCallWatcher::finished, this, [this, w, token = epoch, done] {
        w->deleteLater();
        if (token == epoch)
            done(w->reply());
    });
}
void Desktops::invalidate() {
    if (enabled && !debounce.isActive())
        debounce.start(12);
}
void Desktops::refresh() {
    if (!enabled)
        return;
    invalidate();
    discover([this](QStringList available) {
        if (available != names) {
            names = available;
            emit changed();
        }
    });
}
void Desktops::discover(std::function<void(QStringList)> done) {
    call(component("shortcutNames"), [this, done](QDBusMessage reply) {
        const auto registered = QDBusReply<QStringList>(reply).value();
        QStringList safe;
        for (const auto &key : tiles)
            if (registered.contains(key))
                safe << key;
        auto msg = QDBusMessage::createMethodCall(kwin, "/Scripting", "org.kde.kwin.Scripting",
                                                  "isScriptLoaded");
        msg << QString("dynamicdesktops");
        call(msg, [this, registered, safe, done](QDBusMessage loaded) mutable {
            if (QDBusReply<bool>(loaded).value())
                for (const auto &key : dynamic)
                    if (registered.contains(key))
                        safe << key;
            auto check = QDBusMessage::createMethodCall(kwin, "/Effects", "org.kde.kwin.Effects",
                                                        "isEffectLoaded");
            check << QString("overview");
            call(check, [safe, registered, done](QDBusMessage reply) mutable {
                if (QDBusReply<bool>(reply).value())
                    for (const auto &key : effects)
                        if (registered.contains(key))
                            safe << key;
                done(safe);
            });
        });
    });
}
void Desktops::read(Read done) {
    auto msg = QDBusMessage::createMethodCall(kwin, path, properties, "GetAll");
    msg << iface;
    call(msg, [done](QDBusMessage reply) {
        auto data = QDBusReply<QVariantMap>(reply).value();
        auto v = data.value("desktops");
        if (!v.canConvert<QDBusArgument>()) {
            done({});
            return;
        }
        const QDBusArgument a = v.value<QDBusArgument>();
        const bool unsignedPosition = a.currentSignature() == "a(uss)";
        if (!unsignedPosition && a.currentSignature() != "a(iss)") {
            done({});
            return;
        }
        QJsonArray rows;
        a.beginArray();
        while (!a.atEnd()) {
            int index;
            QString id, name;
            a.beginStructure();
            if (unsignedPosition) {
                uint pos;
                a >> pos;
                index = int(pos);
            } else
                a >> index;
            a >> id >> name;
            a.endStructure();
            rows.append(QJsonObject{{"id", id}, {"name", name.left(128)}, {"index", index}});
        }
        a.endArray();
        QJsonObject snap{{"desks", rows}, {"current", data.value("current").toString()}};
        done(request({{"op", "desktops"}, {"snapshot", snap}})["snapshot"].toObject());
    });
}
void Desktops::finish(QString result) {
    message = result;
    pending = false;
    emit changed();
    invalidate();
}
void Desktops::perform(QString op, QString target) {
    if (!enabled || pending || state.isEmpty())
        return;
    if (op == "DynamicDesktopsRemove") {
        finish("Use the Dynamic Desktops removal shortcut on the intended desktop.");
        return;
    }
    if (op == "switch") {
        bool found = false;
        for (auto row : list())
            if (row.toMap()["id"] == target)
                found = true;
        if (!found || target == current())
            return;
    } else if (!names.contains(op) || target != current()) {
        finish("Action unavailable or selection changed");
        return;
    }
    pending = true;
    message.clear();
    emit changed();
    const auto before = state;
    auto dispatch = [this, op, target, before](QStringList verified) {
        if (op != "switch" && !verified.contains(op)) {
            names = verified;
            finish("KWin action unavailable");
            return;
        }
        read([this, op, target, before](QJsonObject fresh) {
            if (fresh != before) {
                finish("Desktop changed. Select again.");
                return;
            }
            if (op == "DynamicDesktopsCreate" && list().size() >= 25) {
                finish("KWin desktop limit reached");
                return;
            }
            QDBusMessage msg;
            if (op == "switch") {
                msg = QDBusMessage::createMethodCall(kwin, path, properties, "Set");
                msg << iface << QString("current") << QVariant::fromValue(QDBusVariant(target));
            } else {
                msg = component("invokeShortcut");
                msg << op;
            }
            call(msg, [this, op, target, before](QDBusMessage reply) {
                if (reply.type() == QDBusMessage::ErrorMessage) {
                    finish("KWin request failed. Check the native desktop.");
                    return;
                }
                if (effects.contains(op) || tiles.contains(op)) {
                    finish("");
                    return;
                }
                QTimer::singleShot(80, this, [this, before, op, target, token = epoch] {
                    if (token != epoch)
                        return;
                    read([this, before, op, target](QJsonObject after) {
                        state = after;
                        const bool ok = request({{"op", "verify"},
                                                 {"before", before},
                                                 {"after", after},
                                                 {"operation", op},
                                                 {"target", target}})["ok"]
                                            .toBool();
                        finish(ok ? "" : "Desktop change unconfirmed. No retry.");
                    });
                });
            });
        });
    };
    if (op == "switch")
        dispatch({});
    else
        discover(dispatch);
}
