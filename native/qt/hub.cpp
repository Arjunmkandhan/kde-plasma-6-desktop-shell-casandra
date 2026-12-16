#include <QJsonObject>
#include "accounts.h"
#include <QJsonDocument>
extern "C" char *casandra_hub(const char *);
extern "C" void casandra_free(char *);
QVariantMap hubRequest(QVariantMap input) {
    auto request = QJsonDocument::fromVariant(input).toJson(QJsonDocument::Compact);
    auto data = casandra_hub(request.constData());
    auto result = QJsonDocument::fromJson(data).object().toVariantMap();
    casandra_free(data);
    return result;
}

#include "hub.h"
#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDesktopServices>
#include <QFileDialog>
#include <QProcess>
#include <QStandardPaths>
#include <QtConcurrentRun>

namespace {
const QString phone = "org.kde.kdeconnect", path = "/modules/kdeconnect", iface = phone + ".device";
const QStringList pages = {"github",     "spotify", "calendar", "mail",  "whatsapp", "telegram", "discord",
                           "codeforces", "tasks",   "notes",    "timer", "projects", "phone",    "events"};
const QMap<QString, QString> links = {{"whatsapp", "https://web.whatsapp.com/"},
                                      {"discord", "https://discord.com/app"},
                                      {"telegram", "https://web.telegram.org/"},
                                      {"github", "https://github.com/settings/applications"},
                                      {"spotify", "https://www.spotify.com/account/apps/"},
                                      {"calendar", "https://myaccount.google.com/connections"},
                                      {"mail", "https://myaccount.google.com/connections"}};
} // namespace
Hub::Hub(QObject *parent) : QObject(parent) {
    connect(&accounts, &Accounts::changed, this, &Hub::accountChanged);
    connect(&writer, &QFutureWatcher<Map>::finished, this, [this] {
        auto result = writer.result();
        message = result["error"].toString();
        if (message.isEmpty()) {
            bool phoneActivated = current == "phone" && disabled("phone");
            model = result;
            schedule();
            if (phoneActivated && !disabled("phone"))
                show("phone");
            if (disabled(current)) {
                accounts.select({});
                guard.configure(false, false, 30);
                list.clear();
            } else
                accounts.select(current);
        }
        emit changed();
    });
    connect(&reader, &QFutureWatcher<Map>::finished, this, [this] {
        if (reading == generation) {
            auto result = reader.result();
            list = result["rows"].toList();
            message = result["message"].toString();
        }
        emit changed();
    });
    connect(&guard, &Notices::lockChanged, this, [this] {
        if (!unlocked()) {
            ++generation;
            if (stop)
                stop->store(true);
            list.clear();
            refresh.stop();
            message = "Lock state unavailable or locked";
        } else if (current == "phone")
            refreshPhone();
        emit changed();
    });
    refresh.setSingleShot(true);
    connect(&refresh, &QTimer::timeout, this, [this] {
        if (busy())
            refreshPhone();
        else
            inspect();
    });
    alarm.setSingleShot(true);
    connect(&alarm, &QTimer::timeout, this, [this] {
        if (model["end"].toLongLong() > QDateTime::currentSecsSinceEpoch()) {
            schedule();
            return;
        }
        auto msg = QDBusMessage::createMethodCall("org.freedesktop.Notifications",
                                                  "/org/freedesktop/Notifications",
                                                  "org.freedesktop.Notifications", "Notify");
        msg << QString("Casandra") << uint(0) << QString("chronometer") << QString("Focus session finished")
            << QString() << QStringList() << QVariantMap{} << int(-1);
        QDBusConnection::sessionBus().send(msg);
        emit changed();
    });
    edit("load");
}
Hub::~Hub() {
    guard.disconnect(this);
    if (stop)
        stop->store(true);
    writer.waitForFinished();
}
void Hub::schedule() {
    alarm.stop();
    auto seconds = model["end"].toLongLong() - QDateTime::currentSecsSinceEpoch();
    if (seconds > 0 && !disabled("timer"))
        alarm.start(int(qMin<qint64>(seconds, 5)) * 1000);
}
bool Hub::disabled(const QString &id) const {
    return model.isEmpty() || model["disabled"].toStringList().contains(id);
}
void Hub::show(QString id) {
    if ((!id.isEmpty() && !pages.contains(id)) || (accounts.committing() && !id.isEmpty()))
        return;
    ++generation;
    if (stop)
        stop->store(true);
    refresh.stop();
    list.clear();
    message.clear();
    current = id;
    accounts.select(disabled(id) ? QString() : id);
    guard.configure(false, false, 30);
    auto bus = QDBusConnection::sessionBus();
    for (auto signal :
         {"deviceListChanged", "pairStateChanged", "reachableChanged", "pluginsChanged", "refreshed",
          "notificationPosted", "notificationRemoved", "allNotificationsRemoved"}) {
        bus.disconnect(phone, {}, {}, signal, this, SLOT(refreshPhone()));
        if (id == "phone" && !disabled(id))
            bus.connect(phone, {}, {}, signal, this, SLOT(refreshPhone()));
    }
    if (id == "phone" && !disabled(id))
        guard.configure(false, true, 30);
    emit pageChanged();
    emit changed();
}
void Hub::refreshPhone() {
    if (current == "phone" && unlocked() && !disabled(current) && !refresh.isActive())
        refresh.start(300);
}
void Hub::edit(QString op, QString text, qint64 value) {
    if (writer.isRunning() || (op != "load" && model.isEmpty()))
        return;
    if (op == "toggle") {
        if (accounts.committing())
            return;
        if (!pages.contains(text)) {
            accounts.cancel();
            accounts.clear();
        }
        if (text == current) {
            accounts.cancel();
            accounts.select({});
            ++generation;
            if (stop)
                stop->store(true);
            list.clear();
            guard.configure(false, false, 30);
        }
    } else if (op != "load" && disabled(current))
        return;
    if (op == "project") {
        QFileInfo info(text);
        text = info.canonicalFilePath();
        if (text.isEmpty() || !QFileInfo::exists(text + "/.git")) {
            message = "Select the root of a trusted Git working tree.";
            emit changed();
            return;
        }
    }
    if (op == "remove" || op == "project") {
        ++generation;
        if (stop)
            stop->store(true);
        list.clear();
    }
    if (op == "unpin")
        accounts.clear();
    auto dir = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/casandra";
    writer.setFuture(
        QtConcurrent::run(hubRequest, Map{{"dir", dir}, {"op", op}, {"text", text}, {"value", value}}));
    emit changed();
}
void Hub::connectAccount(QString operation, QString client, QString mode) {
    if (disabled(current) || accounts.view()["id"] != current)
        return;
    if (operation == "cancel")
        accounts.cancel();
    else if (operation == "clear") {
        accounts.cancel();
        accounts.clear();
    } else
        accounts.start(operation, client.trimmed(), mode);
}
void Hub::fetch(QString widget, QString value) {
    if (disabled(current) || accounts.view()["id"] != current)
        return;
    if (disabled(widget == "mail" ? "inbox" : widget))
        return;
    if ((widget == "runs" || widget == "releases") && !model["pins"].toStringList().contains(value))
        return;
    accounts.fetch(widget, value.trimmed());
}
QString Hub::choose(QString type) {
    if (type == "project")
        return QFileDialog::getExistingDirectory(nullptr, "Trusted Git working tree");
    return QFileDialog::getOpenFileName(nullptr, type == "client" ? "Desktop OAuth client JSON"
                                                                  : "Choose a file to share");
}
void Hub::open(QString action, QString target) {
    if (disabled(current))
        return;
    bool ok = false;
    if (action == "provider" && links.contains(current)) {
        if (current == "telegram")
            ok = QProcess::startDetached("telegram-desktop", {});
        if (!ok)
            ok = QDesktopServices::openUrl(QUrl(links[current]));
        if (QStringList{"whatsapp", "discord", "telegram"}.contains(current) && ok) {
            message = "External session / unverified · sign in or log out in the official client.";
            emit changed();
            return;
        }
    } else if (action == "link" && Accounts::allowedLink(QUrl(target)))
        ok = QDesktopServices::openUrl(QUrl(target));
    else if (action == "pair" && current == "phone")
        ok = QProcess::startDetached("kdeconnect-app", {});
    else if (action == "editor" && current == "projects" &&
             model["projects"].toStringList().contains(target) &&
             QFileInfo(target).canonicalFilePath() == target) {
        auto editor = model["editor"].toString();
        if (QStringList{"kate", "kdevelop", "code", "konsole"}.contains(editor))
            ok = QProcess::startDetached(editor, editor == "konsole" ? QStringList{"--workdir", target}
                                                                     : QStringList{target});
    }
    message = ok ? "" : "Application or link unavailable";
    emit changed();
}
void Hub::inspect(QString op, QString device, QString file) {
    if (busy() || disabled(current))
        return;
    if (current != "projects" && (current != "phone" || !unlocked()))
        return;
    reading = generation;
    stop = std::make_shared<std::atomic_bool>(false);
    message = "Checking…";
    if (current == "phone")
        reader.setFuture(QtConcurrent::run(&Hub::devices, op, device, file, stop));
    else
        reader.setFuture(QtConcurrent::run(&Hub::projects, model["projects"].toStringList(), stop));
    emit changed();
}
Hub::Map Hub::projects(QStringList paths, std::shared_ptr<std::atomic_bool> cancelled) {
    QVariantList rows;
    for (const auto &dir : paths.mid(0, 20)) {
        if (cancelled->load())
            break;
        QString detail = "Unavailable";
        if (QFileInfo(dir).canonicalFilePath() == dir && QFileInfo::exists(dir + "/.git")) {
            QProcess git;
            QProcessEnvironment env;
            env.insert("PATH", "/usr/bin:/bin");
            env.insert("GIT_CONFIG_NOSYSTEM", "1");
            env.insert("GIT_CONFIG_GLOBAL", "/dev/null");
            env.insert("GIT_TERMINAL_PROMPT", "0");
            env.insert("GIT_NO_LAZY_FETCH", "1");
            env.insert("LC_ALL", "C");
            git.setProcessEnvironment(env);
            git.setStandardErrorFile(QProcess::nullDevice());
            git.start("/usr/bin/git", {"--no-optional-locks", "-C", dir, "-c", "core.fsmonitor=false", "-c",
                                       "core.hooksPath=/dev/null", "status", "--porcelain=v1", "--branch",
                                       "--ignore-submodules=all", "--untracked-files=normal"});
            QElapsedTimer elapsed;
            elapsed.start();
            while (!git.waitForFinished(80) && git.state() != QProcess::NotRunning) {
                if (cancelled->load() || elapsed.elapsed() > 3500 || git.bytesAvailable() > 524288) {
                    git.kill();
                    git.waitForFinished();
                    break;
                }
            }
            if (git.error() == QProcess::FailedToStart)
                detail = "Git unavailable";
            else if (git.exitStatus() == QProcess::NormalExit && git.exitCode() == 0) {
                auto first = git.readLine(512).trimmed();
                if (first.startsWith("## "))
                    detail = QString::fromUtf8(first.mid(3)) +
                             (git.bytesAvailable() ? " · changes" : " · clean");
            }
        }
        rows << Map{{"path", dir}, {"detail", detail}};
    }
    return {{"rows", rows}};
}
Hub::Map Hub::devices(QString operation, QString target, QString file,
                      std::shared_ptr<std::atomic_bool> cancelled) {
    auto bus = QDBusConnection::sessionBus();
    auto call = [&](QString p, QString i, QString method, QVariantList args = {}) -> QVariant {
        if (cancelled->load())
            return {};
        auto msg = QDBusMessage::createMethodCall(phone, p, i, method);
        msg.setAutoStartService(false);
        msg.setArguments(args);
        auto reply = bus.call(msg, QDBus::Block, 1500);
        if (reply.type() != QDBusMessage::ReplyMessage)
            return {};
        return reply.arguments().isEmpty() ? QVariant(true) : reply.arguments().first();
    };
    auto prop = [&](QString p, QString i, QString key) {
        return call(p, "org.freedesktop.DBus.Properties", "Get", {i, key}).value<QDBusVariant>().variant();
    };
    auto devices = call(path, phone + ".daemon", "devices", {false, true});
    if (!devices.isValid())
        return {{"message", "KDE Connect unavailable · open the native app"}};
    QVariantList rows;
    QString status = operation.isEmpty() ? "" : "Device or permission unavailable";
    for (auto id : devices.toStringList().mid(0, 16)) {
        if (cancelled->load() || !QRegularExpression("^[A-Za-z0-9_]{1,128}$").match(id).hasMatch())
            continue;
        auto device = path + "/devices/" + id;
        if (!prop(device, iface, "isPaired").toBool())
            continue;
        bool online = prop(device, iface, "isReachable").toBool();
        Map row{{"id", id}, {"name", prop(device, iface, "name").toString().left(100)}, {"online", online}};
        if (online) {
            auto has = [&](QString plugin) {
                return call(device, iface, "hasPlugin", {"kdeconnect_" + plugin}).toBool();
            };
            if (has("battery")) {
                auto value = prop(device + "/battery", iface + ".battery", "charge");
                if (value.isValid() && value.toInt() >= 0)
                    row["charge"] = value;
            }
            if (has("notifications")) {
                auto events =
                    call(device + "/notifications", iface + ".notifications", "activeNotifications");
                if (events.isValid())
                    row["count"] = events.toStringList().size();
            }
            for (auto plugin : {"findmyphone", "ping", "clipboard", "share"})
                row[plugin] = has(plugin);
            if (id == target && !operation.isEmpty() && row[operation].toBool() &&
                prop(device, iface, "isPaired").toBool() && prop(device, iface, "isReachable").toBool()) {
                auto lock = QDBusMessage::createMethodCall("org.freedesktop.ScreenSaver", "/ScreenSaver",
                                                           "org.freedesktop.ScreenSaver", "GetActive");
                QDBusReply<bool> locked = bus.call(lock, QDBus::Block, 1000);
                if (locked.isValid() && !locked.value()) {
                    auto method = QMap<QString, QString>{{"ping", "sendPing"},
                                                         {"findmyphone", "ring"},
                                                         {"clipboard", "sendClipboard"},
                                                         {"share", "shareUrls"}}
                                      .value(operation);
                    QVariantList args;
                    if (operation == "share") {
                        if (!QFileInfo(file).isFile() || !QFileInfo(file).isAbsolute())
                            continue;
                        args << QVariant(
                            QStringList{QUrl::fromLocalFile(file).toString(QUrl::FullyEncoded)});
                    }
                    if (!method.isEmpty() &&
                        call(device + "/" + operation, iface + "." + operation, method, args).isValid())
                        status = "Requested through KDE Connect";
                }
            }
        }
        rows << row;
    }
    if (rows.isEmpty() && status.isEmpty())
        status = "No paired devices reported";
    return {{"rows", rows}, {"message", status}};
}
