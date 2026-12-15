// GDBusSignalInfo::signals must be parsed before Qt defines its signals macro.
#include <gio/gio.h>

#include "providers.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QStandardPaths>
#include <optional>

extern "C" char *casandra_metrics(bool, bool, bool);
extern "C" void casandra_free(char *);
namespace {
using V = QVariant;
using Map = QVariantMap;
using List = QVariantList;
using Fn = std::function<bool(int)>;
const QString nm = "org.freedesktop.NetworkManager", root = "/org/freedesktop/NetworkManager",
              blue = "org.bluez", bright = "org.kde.ScreenBrightness", light = "/org/kde/ScreenBrightness",
              props = "org.freedesktop.DBus.Properties", up = "org.freedesktop.UPower",
              manager = "org.freedesktop.login1";
thread_local const std::atomic_bool *stop = nullptr;
bool cancelled() {
    return stop && stop->load();
}
V unpack(GVariant *v, int level = 0) {
    if (!v || level > 12)
        return {};
    auto child = [&](int i) {
        auto c = g_variant_get_child_value(v, i);
        auto result = unpack(c, level + 1);
        g_variant_unref(c);
        return result;
    };
    switch (g_variant_classify(v)) {
    case G_VARIANT_CLASS_VARIANT:
        return child(0);
    case G_VARIANT_CLASS_BOOLEAN:
        return bool(g_variant_get_boolean(v));
    case G_VARIANT_CLASS_BYTE:
        return g_variant_get_byte(v);
    case G_VARIANT_CLASS_UINT32:
        return g_variant_get_uint32(v);
    case G_VARIANT_CLASS_INT32:
        return g_variant_get_int32(v);
    case G_VARIANT_CLASS_INT64:
        return qlonglong(g_variant_get_int64(v));
    case G_VARIANT_CLASS_UINT64:
        return qulonglong(g_variant_get_uint64(v));
    case G_VARIANT_CLASS_DOUBLE:
        return g_variant_get_double(v);
    case G_VARIANT_CLASS_STRING:
    case G_VARIANT_CLASS_OBJECT_PATH:
        return QString::fromUtf8(g_variant_get_string(v, nullptr)).left(512);
    case G_VARIANT_CLASS_ARRAY:
    case G_VARIANT_CLASS_TUPLE:
    case G_VARIANT_CLASS_DICT_ENTRY: {
        int count = int(std::min<gsize>(g_variant_n_children(v), 1024));
        if (g_variant_is_of_type(v, G_VARIANT_TYPE("ay"))) {
            gsize n = 0;
            auto p = static_cast<const char *>(g_variant_get_fixed_array(v, &n, 1));
            return QString::fromUtf8(p, std::min<gsize>(n, 128));
        }
        if (g_variant_is_of_type(v, G_VARIANT_TYPE_DICTIONARY)) {
            Map out;
            for (int i = 0; i < count; i++) {
                auto pair = child(i).toList();
                if (pair.size() == 2)
                    out[pair[0].toString()] = pair[1];
            }
            return out;
        }
        List out;
        for (int i = 0; i < count; i++)
            out.append(child(i));
        return out;
    }
    default:
        return {};
    }
}
// Calls run only on a worker. No method accepts a bus address or executable from QML.
V call(QString service, QString path, QString iface, QString op, GVariant *args = nullptr,
       bool user = false, bool action = false) {
    if (args)
        g_variant_ref_sink(args);
    auto bus = cancelled()
                   ? nullptr
                   : g_bus_get_sync(user ? G_BUS_TYPE_SESSION : G_BUS_TYPE_SYSTEM, nullptr, nullptr);
    auto reply = bus && g_variant_is_object_path(path.toUtf8())
                     ? g_dbus_connection_call_sync(
                           bus, service.toUtf8(), path.toUtf8(), iface.toUtf8(), op.toUtf8(), args, nullptr,
                           action ? G_DBUS_CALL_FLAGS_ALLOW_INTERACTIVE_AUTHORIZATION
                                  : G_DBUS_CALL_FLAGS_NO_AUTO_START,
                           action ? 18000 : 1400, nullptr, nullptr)
                     : nullptr;
    if (args)
        g_variant_unref(args);
    if (bus)
        g_object_unref(bus);
    if (!reply)
        return {};
    auto data = unpack(reply).toList();
    g_variant_unref(reply);
    return data.isEmpty() ? V(true) : data.first();
}
Map get(QString service, QString path, QString iface, bool user = false) {
    return call(service, path, props, "GetAll", g_variant_new("(s)", iface.toUtf8().constData()), user)
        .toMap();
}
bool set(QString service, QString path, QString iface, QString key, GVariant *val) {
    return call(service, path, props, "Set",
                g_variant_new("(ssv)", iface.toUtf8().constData(), key.toUtf8().constData(), val), false,
                true)
        .isValid();
}
struct Builder : ServiceResult {
    Map button(QString text, Fn fn, bool confirm = false) {
        const int i = commands.size();
        commands.append(std::move(fn));
        return {{"label", text}, {"command", i}, {"confirm", confirm}};
    }
    void add(QString label, QString detail, List actions = {}, int level = -1, Fn slider = {}) {
        Map row{{"label", label}, {"detail", detail}, {"actions", actions}};
        if (slider) {
            row["level"] = level;
            row["set"] = commands.size();
            commands.append(std::move(slider));
        }
        rows.append(row);
    }
    void network();
    void bluetooth();
    void display();
    void power();
};
void Builder::network() {
    auto state = get(nm, root, nm);
    if (state.isEmpty())
        return;
    if (state.contains("WirelessEnabled")) {
        bool on = state["WirelessEnabled"].toBool();
        add("Wi-Fi",
            state["WirelessHardwareEnabled"].toBool() ? (on ? "Enabled" : "Off") : "Hardware unavailable",
            {button(
                on ? "Turn off" : "Turn on",
                [on](int) { return set(nm, root, nm, "WirelessEnabled", g_variant_new_boolean(!on)); },
                on)});
    }
    Map active;
    for (auto v : state["ActiveConnections"].toList()) {
        auto path = v.toString();
        auto a = get(nm, path, nm + ".Connection.Active");
        if (a.isEmpty())
            continue;
        active[a["Connection"].toString()] = true;
        QString status =
            QMap<int, QString>{
                {1, "Connecting"}, {2, "Connected"}, {3, "Disconnecting"}, {4, "Disconnected"}}
                .value(a["State"].toInt(), "Unknown");
        add(a["Id"].toString(), a["Type"].toString() + " · " + status,
            {button(
                "Disconnect",
                [path](int) {
                    return call(nm, root, nm, "DeactivateConnection",
                                g_variant_new("(o)", path.toUtf8().constData()), false, true)
                        .isValid();
                },
                true)});
    }
    for (auto v : state["Devices"].toList()) {
        auto device = v.toString();
        auto d = get(nm, device, nm + ".Device");
        auto type = d["DeviceType"].toInt();
        if (type == 1)
            add("Ethernet · " + d["Interface"].toString(),
                d["State"].toInt() == 100 ? "Connected" : "Not activated");
        if (type != 2)
            continue;
        auto wifi = get(nm, device, nm + ".Device.Wireless");
        // Read cached access points. Never request a periodic radio scan.
        QMap<QString, int> strengths;
        for (auto ap : wifi["AccessPoints"].toList().mid(0, 100)) {
            if (cancelled())
                return;
            auto info = get(nm, ap.toString(), nm + ".AccessPoint");
            auto name = info["Ssid"].toString();
            if (!name.isEmpty())
                strengths[name] = qMax(strengths.value(name), info["Strength"].toInt());
        }
        QStringList labels;
        for (auto it = strengths.cbegin(); it != strengths.cend(); ++it)
            labels << it.key() + "  " + QString::number(it.value()) + "%";
        if (!labels.isEmpty())
            add("Nearby · use Plasma to join new networks", labels.join("   ·   "));
    }
    auto profiles = call(nm, root + "/Settings", nm + ".Settings", "ListConnections").toList();
    for (auto v : profiles.mid(0, 128)) {
        if (cancelled())
            return;
        auto path = v.toString();
        if (active.contains(path))
            continue;
        auto profile = call(nm, path, nm + ".Settings.Connection", "GetSettings").toMap();
        auto c = profile["connection"].toMap();
        auto type = c["type"].toString();
        if (!QStringList{"802-3-ethernet", "802-11-wireless", "vpn", "wireguard"}.contains(type))
            continue;
        bool ap = profile["802-11-wireless"].toMap()["mode"] == "ap";
        add(c["id"].toString(), ap ? "Saved hotspot" : type + " · saved",
            {button(
                ap ? "Start hotspot" : "Connect",
                [path](int) {
                    return call(nm, root, nm, "ActivateConnection",
                                g_variant_new("(ooo)", path.toUtf8().constData(), "/", "/"), false, true)
                        .isValid();
                },
                ap)});
    }
}
void Builder::bluetooth() {
    auto objects = call(blue, "/", "org.freedesktop.DBus.ObjectManager", "GetManagedObjects").toMap();
    for (auto it = objects.cbegin(); it != objects.cend(); ++it) {
        auto entry = it.value().toMap();
        auto path = it.key();
        auto a = entry[blue + ".Adapter1"].toMap();
        if (a.contains("Powered")) {
            bool on = a["Powered"].toBool();
            add(a["Alias"].toString(), on ? "Bluetooth on" : "Bluetooth off",
                {button(
                    on ? "Turn off" : "Turn on",
                    [path, on](int) {
                        return set(blue, path, blue + ".Adapter1", "Powered", g_variant_new_boolean(!on));
                    },
                    on)});
        }
        auto d = entry[blue + ".Device1"].toMap();
        if (!d["Paired"].toBool() && !d["Connected"].toBool())
            continue;
        bool connected = d["Connected"].toBool();
        QString detail = d["Paired"].toBool() ? "Paired" : "Not paired";
        detail += !connected                       ? " · disconnected"
                  : d["ServicesResolved"].toBool() ? " · connected, services resolved"
                                                   : " · connected, profiles unconfirmed";
        auto battery = entry[blue + ".Battery1"].toMap();
        if (battery.contains("Percentage"))
            detail += " · " + battery["Percentage"].toString() + "%";
        add(d["Alias"].toString(), detail,
            {button(connected ? "Disconnect" : "Connect", [path, connected](int) {
                return call(blue, path, blue + ".Device1", connected ? "Disconnect" : "Connect", nullptr,
                            false, true)
                    .isValid();
            })});
    }
}
void Builder::display() {
    auto rootProps = get(bright, light, bright, true);
    for (auto v : rootProps["DisplaysDBusNames"].toList()) {
        auto path = light + "/" + v.toString();
        auto data = get(bright, path, bright + ".Display", true);
        int max = data["MaxBrightness"].toInt();
        if (max <= 0 || !data.contains("Brightness"))
            continue;
        int value = qRound(data["Brightness"].toDouble() * 100 / max);
        add(data["Label"].toString(), "Brightness · " + QString::number(value) + "%", {}, value,
            [path, max](int percent) {
                return call(bright, path, bright + ".Display", "SetBrightness",
                            g_variant_new("(iu)", qRound(percent * 0.01 * max), 0u), true, true)
                    .isValid();
            });
    }
}
void Builder::power() {
    auto data = get(up, "/org/freedesktop/UPower/devices/DisplayDevice", up + ".Device");
    if (data["IsPresent"].toBool()) {
        auto state = data["State"].toInt();
        const auto sec = data[state == 1 ? "TimeToFull" : "TimeToEmpty"].toLongLong();
        auto text = QMap<int, QString>{{1, "Charging"}, {2, "Discharging"},    {3, "Empty"},
                                       {4, "Full"},     {5, "Pending charge"}, {6, "Pending discharge"}}
                        .value(state, "Unknown");
        if (sec > 0)
            text += QString(" · %1 min estimated").arg(sec / 60);
        if (data["EnergyRate"].toDouble() > 0)
            text += QString(" · %1 W").arg(data["EnergyRate"].toDouble(), 0, 'f', 1);
        add(QString("Battery · %1%").arg(qRound(data["Percentage"].toDouble())), text);
        for (auto item : call(up, "/org/freedesktop/UPower", up, "EnumerateDevices").toList()) {
            auto dev = get(up, item.toString(), up + ".Device");
            if (dev["PowerSupply"].toBool() && dev["Type"].toInt() == 2 && dev["Capacity"].toDouble() > 0)
                add("Battery health",
                    QString("%1% of design capacity").arg(qRound(dev["Capacity"].toDouble())));
        }
    } else
        add("Battery", data.isEmpty() ? "UPower unavailable" : "No battery reported");
    for (QString service : {"org.freedesktop.UPower.PowerProfiles", "net.hadess.PowerProfiles"}) {
        QString path = service.startsWith("net") ? "/net/hadess/PowerProfiles"
                                                 : "/org/freedesktop/UPower/PowerProfiles";
        auto pp = get(service, path, service);
        if (pp.isEmpty())
            continue;
        List list;
        for (auto p : pp["Profiles"].toList()) {
            auto profile = p.toMap()["Profile"].toString();
            if (profile.isEmpty() || profile == pp["ActiveProfile"])
                continue;
            list.append(button(profile, [=](int) {
                return set(service, path, service, "ActiveProfile",
                           g_variant_new_string(profile.toUtf8().constData()));
            }));
        }
        add("Power profile", pp["ActiveProfile"].toString(), list);
        break;
    }
    auto blockers = call(manager, "/org/freedesktop/login1", manager + ".Manager", "ListInhibitors");
    QStringList names;
    for (auto v : blockers.toList()) {
        auto info = v.toList();
        if (info.size() >= 4)
            names << info[1].toString() + " · " + info[0].toString() + " (" + info[3].toString() + ")";
    }
    add("Inhibitors", !blockers.isValid() ? "Unavailable"
                      : names.isEmpty()   ? "None reported"
                                          : names.join("\n"));
    List actions{button("Lock", [](int) {
        return call("org.freedesktop.ScreenSaver", "/ScreenSaver", "org.freedesktop.ScreenSaver", "Lock",
                    nullptr, true, true)
            .isValid();
    })};
    auto can = call(manager, "/org/freedesktop/login1", manager + ".Manager", "CanSuspend").toString();
    if (can == "yes" || can == "challenge")
        actions.append(button(
            "Suspend",
            [](int) {
                return call(manager, "/org/freedesktop/login1", manager + ".Manager", "Suspend",
                            g_variant_new("(b)", true), false, true)
                    .isValid();
            },
            true));
    for (QString verb : {"Logout", "Reboot", "ShutDown"})
        actions.append(button(
            verb,
            [verb](int) {
                return call("org.kde.LogoutPrompt", "/LogoutPrompt", "org.kde.LogoutPrompt",
                            "prompt" + verb, nullptr, true, true)
                    .isValid();
            },
            true));
    add("Session", "KDE handles sign-out and power prompts.", actions);
}
} // namespace
ServiceResult snapshot(QString page, Map prefs, bool fresh, std::shared_ptr<std::atomic_bool> flag) {
    stop = flag.get();
    Builder b;
    if (page == "notifications") {
        auto info = get("org.freedesktop.Notifications", "/org/freedesktop/Notifications",
                        "org.freedesktop.Notifications", true);
        if (info.contains("Inhibited"))
            b.add("Plasma",
                  info["Inhibited"].toBool() ? "Notifications inhibited" : "No inhibition reported");
        else
            b.add("Plasma", "Inhibition state unavailable");
    }
    if (page == "network")
        b.network();
    if (page == "bluetooth")
        b.bluetooth();
    if (page == "display")
        b.display();
    if (page == "power")
        b.power();
    if (page == "metrics") {
        auto ptr = casandra_metrics(fresh, prefs["sensors"].toBool(), prefs["gpu"].toBool());
        b.rows = QJsonDocument::fromJson(ptr).array().toVariantList();
        casandra_free(ptr);
    }
    stop = nullptr;
    if (b.rows.isEmpty())
        b.error = "Service or controls unavailable. Use Plasma settings.";
    return b;
}
bool launchNative(QString action) {
    const QMap<QString, QString> modules = {
        {"audio", "kcm_pulseaudio"},           {"display", "kcm_kscreen"},
        {"night", "kcm_nightlight"},           {"network", "kcm_networkmanagement"},
        {"bluetooth", "kcm_bluetooth"},        {"power", "kcm_powerdevilprofilesconfig"},
        {"notifications", "kcm_notifications"}};
    if (modules.contains(action))
        return QProcess::startDetached("systemsettings", {modules[action]});
    if (action == "pair")
        return QProcess::startDetached("bluedevil-wizard", {});
    if (action == "spectacle")
        return QProcess::startDetached("spectacle", {});
    if (action == "settings")
        return QProcess::startDetached("systemsettings", {});
    if (action == "krunner")
        return QProcess::startDetached("krunner", {});
    if (action == "emoji")
        return QProcess::startDetached("plasma-emojier", {});
    if (action == "clipboard")
        return call("org.kde.klipper", "/klipper", "org.kde.klipper.klipper", "showKlipperPopupMenu",
                    nullptr, true, true)
            .isValid();
    if (action == "overview" || action == "dnd") {
        const auto path = action == "overview" ? "/component/kwin" : "/component/plasmashell";
        const auto key = action == "overview" ? "Overview" : "toggle do not disturb";
        auto names = call("org.kde.kglobalaccel", path, "org.kde.kglobalaccel.Component", "shortcutNames",
                          nullptr, true)
                         .toList();
        if (names.contains(QString(key)))
            return call("org.kde.kglobalaccel", path, "org.kde.kglobalaccel.Component", "invokeShortcut",
                        g_variant_new("(s)", key), true, true)
                .isValid();
    }
    return false;
}
