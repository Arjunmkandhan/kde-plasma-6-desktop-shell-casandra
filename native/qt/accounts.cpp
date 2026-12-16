#include "accounts.h"
#include <QCryptographicHash>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDesktopServices>
#include <QFile>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QTcpSocket>
#include <QUrlQuery>
#include <QtConcurrentRun>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

namespace {
using Map = QVariantMap;
const QString github = "github", spotify = "spotify", google = "https://www.googleapis.com/auth/";
const QString api = "https://api.github.com", login = "https://github.com/login/";
qint64 now() {
    return QDateTime::currentSecsSinceEpoch();
}
QString base64(QByteArray bytes) {
    return QString::fromLatin1(
        bytes.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals));
}
QString randomKey() {
    QByteArray bytes(32, Qt::Uninitialized);
    for (char &byte : bytes)
        byte = char(QRandomGenerator::system()->generate());
    return base64(bytes);
}
QByteArray form(const Map &data) {
    QByteArray result;
    for (auto i = data.cbegin(); i != data.cend(); ++i) {
        if (!result.isEmpty())
            result += "&";
        result += QUrl::toPercentEncoding(i.key()) + "=" + QUrl::toPercentEncoding(i.value().toString());
    }
    return result;
}
QString scopes(QString id, QString mode) {
    if (id == github)
        return mode == "notifications" ? "notifications" : "";
    if (id == spotify)
        return "user-read-private user-library-read user-read-playback-state";
    return "openid email " + google + (id == "mail" ? "gmail.metadata" : "calendar.events.readonly");
}
bool googleAccount(QString id) {
    return id == "calendar" || id == "mail";
}
bool loginProvider(QString id) {
    return googleAccount(id) || id == github || id == spotify;
}
const QRegularExpression repo("^[a-zA-Z0-9_-][a-zA-Z0-9_.-]{0,99}/[a-zA-Z0-9_.-]{1,100}$");
} // namespace
Accounts::Accounts() {
    poll.setSingleShot(true);
    expiry.setSingleShot(true);
    connect(&expiry, &QTimer::timeout, this, [this] { finish("Login expired · retry"); });
    connect(&poll, &QTimer::timeout, this, &Accounts::devicePoll);
    connect(&listener, &QTcpServer::newConnection, this, &Accounts::accept);
}
Accounts::~Accounts() {
    resetFlow();
}
void Accounts::resetFlow() {
    ++serial;
    expiry.stop();
    poll.stop();
    listener.close();
    for (auto sock : listener.findChildren<QTcpSocket *>()) {
        sock->disconnect(this);
        sock->deleteLater();
    }
    if (live) {
        live->disconnect(this);
        live->abort();
        live->deleteLater();
        live = nullptr;
    }
    code.clear();
    device.clear();
    state.clear();
    verifier.clear();
    redirect.clear();
    deadline = 0;
    busy = false;
    token.clear();
}
void Accounts::finish(QString message) {
    resetFlow();
    status = message;
    emit changed();
}
void Accounts::cancel() {
    if (!saving && busy)
        finish("Cancelled");
}
void Accounts::clear() {
    cache.clear();
    key.clear();
    emit changed();
}
void Accounts::select(QString id) {
    if (saving || id == provider)
        return;
    resetFlow();
    provider = id;
    identity.clear();
    subject.clear();
    mode.clear();
    expires = synced = 0;
    verified = false;
    cache.clear();
    key.clear();
    status = "Not connected";
    emit changed();
}
QVariantMap Accounts::view() const {
    auto entry = cache.value(key);
    return {{"id", provider},       {"status", status},
            {"identity", identity}, {"verified", verified},
            {"busy", busy},         {"saving", saving},
            {"code", code},         {"deadline", deadline},
            {"expires", expires},   {"synced", synced},
            {"rows", entry.rows},   {"updated", entry.time},
            {"mode", mode},         {"widget", key.section(':', 0, 0)}};
}
// KWallet calls run off the UI thread, pinned to one daemon owner. Never open a locked wallet.
Map Accounts::vault(QString id, QString op, Map record, QString file) {
    const Map denied{
        {"error", "KWallet unavailable, locked or access denied. Unlock the network wallet and retry."}};
    if (!loginProvider(id))
        return denied;
    auto bus = QDBusConnection::sessionBus();
    if (!bus.isConnected())
        return denied;
    auto name = bus.interface()->serviceOwner("org.kde.kwalletd6");
    if (!name.isValid() || name.value().isEmpty())
        return denied;
    auto call = [&](QString method, QVariantList args = {}) -> QVariant {
        auto msg =
            QDBusMessage::createMethodCall(name.value(), "/modules/kwalletd6", "org.kde.KWallet", method);
        msg.setArguments(args);
        auto reply = bus.call(msg, QDBus::Block, 10000);
        return reply.type() == QDBusMessage::ReplyMessage ? reply.arguments().value(0) : QVariant{};
    };
    const QString app = "Casandra", folder = "Casandra";
    auto wallet = call("networkWallet").toString();
    if (wallet.isEmpty() || !call("isOpen", {wallet}).toBool())
        return denied;
    auto handle = call("open", {wallet, qlonglong(0), app});
    if (!handle.isValid() || handle.toInt() < 0)
        return denied;
    auto access = [&]() -> Map {
        if (op == "prepare") {
            if (!file.isEmpty()) {
                Map invalid{
                    {"error", "Choose a private, user-owned Google Desktop client JSON (chmod 600)."}};
                QFile input;
                int fd = open(QFile::encodeName(file).constData(),
                              O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK);
                if (fd < 0)
                    return invalid;
                struct stat st{};
                if (fstat(fd, &st) || !S_ISREG(st.st_mode) || st.st_uid != getuid() || (st.st_mode & 077) ||
                    st.st_size > 32768 ||
                    !input.open(fd, QIODevice::ReadOnly, QFileDevice::AutoCloseHandle)) {
                    close(fd);
                    return invalid;
                }
                auto obj = QJsonDocument::fromJson(input.read(32769)).object()["installed"].toObject();
                auto client = obj["client_id"].toString(), secret = obj["client_secret"].toString();
                if (!client.endsWith(".apps.googleusercontent.com") || secret.isEmpty())
                    return invalid;
                // Google revokes grants at the project level. Keep the two authorizations independent.
                auto other = id == "calendar" ? "mail" : "calendar";
                auto found = call("hasEntry", {handle, folder, other, app});
                if (!found.isValid())
                    return denied;
                if (found.toBool()) {
                    auto saved = call("readPassword", {handle, folder, other, app}).toString();
                    auto previous =
                        QJsonDocument::fromJson(saved.toUtf8()).object()["client_id"].toString();
                    if (previous.isEmpty())
                        return denied;
                    if (previous.section('-', 0, 0) == client.section('-', 0, 0))
                        return {{"error", "Use a separate Google Cloud project for each grant."}};
                }
                record["client_id"] = client;
                record["client_secret"] = secret;
            }
            return record;
        }
        auto exists = call("hasEntry", {handle, folder, id, app});
        if (!exists.isValid())
            return denied;
        if (op == "read") {
            if (!exists.toBool())
                return {{"error", "Not connected · no saved grant"}};
            auto data =
                QJsonDocument::fromJson(call("readPassword", {handle, folder, id, app}).toString().toUtf8())
                    .object()
                    .toVariantMap();
            return data["access_token"].toString().isEmpty() || data["provider"] != id ||
                           data["subject"].toString().isEmpty()
                       ? denied
                       : data;
        }
        QVariant result;
        if (op == "remove") {
            if (!exists.toBool())
                return {};
            result = call("removeEntry", {handle, folder, id, app});
        } else if (op == "save") {
            if (!call("hasFolder", {handle, folder, app}).toBool() &&
                !call("createFolder", {handle, folder, app}).toBool())
                return denied;
            result =
                call("writePassword",
                     {handle, folder, id,
                      QString::fromUtf8(QJsonDocument::fromVariant(record).toJson(QJsonDocument::Compact)),
                      app});
        }
        if (!result.isValid() || result.toInt() != 0)
            return denied;
        return {};
    };
    auto output = access();
    call("close", {handle, false, app});
    return output;
}
void Accounts::wallet(QString op, Done done, QString file) {
    auto worker = new QFutureWatcher<Map>(this);
    saving = op == "save" || op == "remove";
    status = saving ? "Updating KWallet…" : "Checking KWallet…";
    emit changed();
    connect(worker, &QFutureWatcher<Map>::finished, this, [this, worker, done, g = serial] {
        worker->deleteLater();
        if (g != serial)
            return;
        saving = false;
        auto result = worker->result();
        if (result.contains("error")) {
            verified = false;
            finish(result["error"].toString());
            return;
        }
        done(result);
    });
    worker->setFuture(QtConcurrent::run(&Accounts::vault, provider, op, token, file));
}
void Accounts::start(QString operation, QString client, QString option) {
    if (busy || !loginProvider(provider))
        return;
    resetFlow();
    busy = true;
    verified = false;
    if (operation == "remove") {
        clear();
        wallet("remove", [this](Map) {
            identity.clear();
            subject.clear();
            expires = synced = 0;
            mode.clear();
            finish("Disconnected locally · review the grant with the provider");
        });
        return;
    }
    if (operation == "sync") {
        wallet("read", [this](Map data) {
            token = data;
            mode = data["mode"].toString();
            expires = data["expires"].toLongLong();
            if (subject != data["subject"].toString()) {
                clear();
                identity.clear();
                synced = 0;
            }
            subject = data["subject"].toString();
            if (expires && expires <= now() + 60)
                exchange();
            else
                verify(false);
        });
        return;
    }
    if (operation != "connect" || client.isEmpty()) {
        finish("Provide the registered desktop client first.");
        return;
    }
    if (!googleAccount(provider) &&
        !QRegularExpression("^[A-Za-z0-9_-]{5,150}$").match(client).hasMatch()) {
        finish("Invalid public client ID.");
        return;
    }
    if (provider != github || !(option == "private" || option == "notifications"))
        option = "public";
    clear();
    identity.clear();
    subject.clear();
    synced = expires = 0;
    mode = option;
    token = {{"provider", provider}, {"mode", mode}, {"client_id", client}};
    wallet(
        "prepare",
        [this](Map data) {
            token = data;
            authorize();
        },
        googleAccount(provider) ? client : QString());
}
void Accounts::request(QUrl url, QByteArray payload, bool auth, Done callback, QByteArray etag) {
    auto host = url.host();
    if (limits.value(host) > now()) {
        finish("Rate limited · retry in " + QString::number(limits[host] - now()) + " s");
        return;
    }
    QNetworkRequest req(url);
    req.setTransferTimeout(15000);
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::ManualRedirectPolicy);
    req.setAttribute(QNetworkRequest::CookieSaveControlAttribute, QNetworkRequest::Manual);
    req.setAttribute(QNetworkRequest::CookieLoadControlAttribute, QNetworkRequest::Manual);
    req.setRawHeader("User-Agent", "Casandra-desktop");
    req.setRawHeader("Accept", "application/json");
    if (!etag.isEmpty())
        req.setRawHeader("If-None-Match", etag);
    if (auth)
        req.setRawHeader("Authorization", "Bearer " + token["access_token"].toByteArray());
    if (!payload.isEmpty())
        req.setHeader(QNetworkRequest::ContentTypeHeader,
                      auth ? "application/json" : "application/x-www-form-urlencoded");
    auto reply = payload.isEmpty() ? transport->get(req) : transport->post(req, payload);
    live = reply;
    reply->setReadBufferSize(2097153);
    connect(reply, &QNetworkReply::readyRead, reply, [reply] {
        if (reply->bytesAvailable() > 2097152)
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, host, callback, g = serial] {
        reply->deleteLater();
        if (g != serial)
            return;
        live = nullptr;
        int http = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        auto bytes = reply->readAll();
        if (bytes.size() > 2097152) {
            finish("Response too large.");
            return;
        }
        if (http == 304 && cache.contains(key)) {
            cache[key].time = now();
            finish("Up to date");
            return;
        }
        if (http == 429 || reply->rawHeader("X-RateLimit-Remaining") == "0" ||
            reply->hasRawHeader("Retry-After"))
            limits[host] = qMax(now() + qMax(60, reply->rawHeader("Retry-After").toInt()),
                                reply->rawHeader("X-RateLimit-Reset").toLongLong());
        auto json = QJsonDocument::fromJson(bytes);
        auto obj = json.object().toVariantMap();
        if (http == 401 || obj.value("error") == "invalid_grant") {
            verified = false;
            finish("Needs reauth · connect again");
            return;
        }
        if (http == 429 || (http == 403 && limits[host] > now())) {
            finish("Rate limited · wait before retrying");
            return;
        }
        if (http == 403) {
            finish("Permission or account eligibility denied");
            return;
        }
        if (http == 400 && host == "github.com" && obj.contains("error")) {
            callback(obj);
            return;
        }
        if (!http) {
            finish("Offline or connection failed · showing any cached data");
            return;
        }
        if (http < 200 || http >= 300 || reply->error() != QNetworkReply::NoError ||
            (json.isNull() && http != 204)) {
            finish("Request failed · check registration, permissions or service availability");
            return;
        }
        if (json.isArray())
            obj["items"] = json.toVariant();
        obj["_etag"] = reply->rawHeader("ETag");
        callback(obj);
    });
}
void Accounts::authorize() {
    status = "Waiting for login";
    deadline = now() + 300;
    expiry.start(300000);
    emit changed();
    auto client = token["client_id"].toString();
    if (provider == github) {
        Map params{{"client_id", client}};
        if (mode == "notifications")
            params["scope"] = "notifications";
        request(QUrl(login + "device/code"), form(params), false, [this](Map data) {
            code = data["user_code"].toString();
            device = data["device_code"].toString();
            if (code.isEmpty() || device.isEmpty() || data["verification_uri"] != login + "device") {
                finish("Device login unavailable · check registration");
                return;
            }
            interval = qBound(5, data["interval"].toInt(), 900);
            int life = qBound(1, data["expires_in"].toInt(), 900);
            expiry.start(life * 1000);
            deadline = now() + life;
            if (!QDesktopServices::openUrl(QUrl(login + "device"))) {
                finish("Browser unavailable");
                return;
            }
            poll.start(interval * 1000);
            emit changed();
        });
        return;
    }
    if (!listener.listen(QHostAddress::LocalHost, 0)) {
        finish("Loopback unavailable");
        return;
    }
    redirect = "http://127.0.0.1:" + QString::number(listener.serverPort()) + "/callback";
    state = randomKey();
    verifier = randomKey();
    Map params{{"client_id", client},
               {"response_type", "code"},
               {"redirect_uri", redirect},
               {"scope", scopes(provider, mode)},
               {"state", state},
               {"code_challenge",
                base64(QCryptographicHash::hash(verifier.toLatin1(), QCryptographicHash::Sha256))},
               {"code_challenge_method", "S256"}};
    if (googleAccount(provider)) {
        params["access_type"] = "offline";
        params["prompt"] = "consent";
    }
    auto base = provider == spotify ? "https://accounts.spotify.com/authorize?"
                                    : "https://accounts.google.com/o/oauth2/v2/auth?";
    if (!QDesktopServices::openUrl(QUrl::fromEncoded(base + form(params))))
        finish("Browser unavailable");
}
void Accounts::devicePoll() {
    request(QUrl(login + "oauth/access_token"),
            form({{"client_id", token["client_id"]},
                  {"device_code", device},
                  {"grant_type", "urn:ietf:params:oauth:grant-type:device_code"}}),
            false, [this](Map data) {
                auto error = data["error"].toString();
                if (error == "authorization_pending" || error == "slow_down") {
                    if (error == "slow_down")
                        interval = qMax(interval + 5, data["interval"].toInt());
                    poll.start(qMin(900, interval) * 1000);
                    return;
                }
                if (data["access_token"].toString().isEmpty()) {
                    finish("Device login denied or expired");
                    return;
                }
                auto scope =
                    data["scope"].toString().split(QRegularExpression("[, ]+"), Qt::SkipEmptyParts);
                for (auto &grant : scope)
                    if (grant != "notifications" || mode != "notifications") {
                        finish("Unexpected GitHub permissions · revoke the old grant");
                        return;
                    }
                if (mode == "private" && !data["access_token"].toString().startsWith("ghu_")) {
                    finish("Use a GitHub App for selected repositories");
                    return;
                }
                token["access_token"] = data["access_token"];
                token["expires"] = data.contains("expires_in") ? now() + data["expires_in"].toInt() : 0;
                verify(true);
            });
}
QString Accounts::callback(QByteArray header, QString expected, QString nonce) {
    auto lines = header.split('\n');
    auto parts = lines.value(0).trimmed().split(' ');
    if (parts.size() != 3 || parts[0] != "GET" || !parts[1].startsWith("/callback?") || nonce.isEmpty())
        return {};
    auto endpoint = QUrl(expected);
    int hosts = 0;
    for (auto line : lines)
        if (line.toLower().startsWith("host:")) {
            ++hosts;
            if (line.mid(5).trimmed() != endpoint.authority().toUtf8())
                return {};
        }
    QUrl url = QUrl::fromEncoded(parts[1], QUrl::StrictMode);
    QUrlQuery query(url);
    if (hosts != 1 || !url.isValid() || url.path() != endpoint.path() || url.hasFragment() ||
        query.allQueryItemValues("state") != QStringList{nonce})
        return {};
    if (query.hasQueryItem("error"))
        return "denied";
    auto codes = query.allQueryItemValues("code", QUrl::FullyDecoded);
    return codes.size() == 1 ? codes.first() : QString();
}
void Accounts::accept() {
    while (auto sock = listener.nextPendingConnection()) {
        sock->setReadBufferSize(8192);
        QTimer::singleShot(4000, sock, &QObject::deleteLater);
        connect(sock, &QTcpSocket::readyRead, this, [this, sock, g = serial] {
            if (g != serial || !listener.isListening())
                return;
            auto raw = sock->peek(8192);
            if (!raw.contains("\r\n\r\n") && raw.size() < 8192)
                return;
            if (!raw.contains("\r\n\r\n") || raw.contains('\0')) {
                sock->abort();
                return;
            }
            auto value = callback(raw.left(raw.indexOf("\r\n\r\n")), redirect, state);
            sock->write(
                "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nCache-Control: no-store\r\nConnection: "
                "close\r\n\r\nReturn to Casandra to check your connection.");
            sock->disconnectFromHost();
            if (value.isEmpty())
                return;
            listener.close();
            state.clear();
            if (value == "denied") {
                finish("Permission denied");
                return;
            }
            exchange(value);
        });
    }
}
void Accounts::exchange(QString authCode) {
    if (provider == github || (authCode.isEmpty() && token["refresh_token"].toString().isEmpty())) {
        verified = false;
        finish("Needs reauth · connect again");
        return;
    }
    Map params{{"client_id", token["client_id"]}};
    if (googleAccount(provider))
        params["client_secret"] = token["client_secret"];
    if (authCode.isEmpty()) {
        params["grant_type"] = "refresh_token";
        params["refresh_token"] = token["refresh_token"];
    } else {
        params["grant_type"] = "authorization_code";
        params["code"] = authCode;
        params["redirect_uri"] = redirect;
        params["code_verifier"] = verifier;
    }
    request(QUrl(provider == spotify ? "https://accounts.spotify.com/api/token"
                                     : "https://oauth2.googleapis.com/token"),
            form(params), false, [this](Map data) {
                if (data["access_token"].toString().isEmpty()) {
                    finish("Authorization denied");
                    return;
                }
                auto grants = data["scope"].toString().split(' ', Qt::SkipEmptyParts);
                if (!grants.isEmpty()) {
                    for (const auto &scope : scopes(provider, mode).split(' ')) {
                        if (!grants.contains(scope) &&
                            !(scope == "email" && grants.contains(google + "userinfo.email"))) {
                            verified = false;
                            finish("Required permission declined · reconnect to retry");
                            return;
                        }
                    }
                }
                token["access_token"] = data["access_token"];
                token["expires"] = now() + data["expires_in"].toInt();
                if (!data["refresh_token"].toString().isEmpty())
                    token["refresh_token"] = data["refresh_token"];
                verify(true);
            });
}
void Accounts::verify(bool save) {
    expiry.stop();
    code.clear();
    deadline = 0;
    status = "Checking identity…";
    emit changed();
    request(QUrl(provider == github    ? api + "/user"
                 : provider == spotify ? "https://api.spotify.com/v1/me"
                                       : "https://openidconnect.googleapis.com/v1/userinfo"),
            {}, true, [this, save](Map data) {
                auto id = data[googleAccount(provider) ? "sub" : "id"].toString();
                auto label = data[provider == github    ? "login"
                                  : provider == spotify ? "display_name"
                                                        : "email"]
                                 .toString();
                if (id.isEmpty() || (!subject.isEmpty() && subject != id)) {
                    verified = false;
                    clear();
                    finish("Identity unavailable or changed · reconnect");
                    return;
                }
                token["subject"] = id;
                token["label"] = label.isEmpty() ? id : label.left(160);
                if (save)
                    wallet("save", [this](Map) { commit(); });
                else
                    commit();
            });
}
void Accounts::commit() {
    subject = token["subject"].toString();
    identity = token["label"].toString();
    synced = now();
    expires = token["expires"].toLongLong();
    verified = true;
    finish("Connected");
}
bool Accounts::allowedLink(QUrl url) {
    return url.isValid() && url.scheme() == "https" && url.userInfo().isEmpty() && url.port(443) == 443 &&
           QStringList{"github.com",      "calendar.google.com", "www.google.com",
                       "mail.google.com", "open.spotify.com",    "codeforces.com"}
               .contains(url.host());
}
void Accounts::fetch(QString widget, QString value) {
    if (busy)
        return;
    if (provider != "codeforces" && (!verified || !loginProvider(provider)))
        return;
    if (provider == "codeforces" &&
        (widget != "codeforces" || !QRegularExpression("^[a-zA-Z0-9_.-]{2,24}$").match(value).hasMatch())) {
        finish("Enter a valid Codeforces handle.");
        return;
    }
    key = widget + ":" + value;
    if (cache.contains(key) && now() - cache[key].time < 60) {
        finish("Using recent result");
        return;
    }
    busy = true;
    status = "Refreshing…";
    emit changed();
    if (provider == "codeforces") {
        readWidget(widget, value);
        return;
    }
    wallet("read", [this, widget, value](Map record) {
        if (record["subject"] != subject || record["mode"] != mode) {
            verified = false;
            clear();
            finish("Account changed · test connection");
            return;
        }
        token = record;
        expires = record["expires"].toLongLong();
        if (expires && expires <= now() + 30) {
            verified = false;
            finish("Session expired · use Test / sync");
            return;
        }
        readWidget(widget, value);
    });
}
void Accounts::readWidget(QString widget, QString value) {
    QString url;
    QByteArray post;
    QString parser = widget;
    if (provider == github) {
        if (widget == "graph") {
            url = api + "/graphql";
            post =
                R"({"query":"query { viewer { contributionsCollection { contributionCalendar { totalContributions weeks { contributionDays { contributionCount } } } } } }"})";
        }
        if (widget == "repos")
            url = api + (mode == "private"
                             ? "/user/repos?per_page=50&sort=updated"
                             : "/user/repos?visibility=public&affiliation=owner&per_page=50&sort=updated");
        if (widget == "notifications" && mode == "notifications")
            url = api + "/notifications?per_page=30";
        if (QStringList{"reviews", "issues", "pulls"}.contains(widget)) {
            auto filter = widget == "reviews" ? "is:pr review-requested:@me"
                          : widget == "pulls" ? "is:pr author:@me"
                                              : "is:issue assignee:@me";
            url = api + "/search/issues?per_page=30&q=" +
                  QUrl::toPercentEncoding(QString("is:open ") + filter +
                                          (mode == "private" ? "" : " is:public"));
        }
        if (repo.match(value).hasMatch() && !value.endsWith("/..") && !value.endsWith("/.")) {
            if (widget == "runs")
                url = api + "/repos/" + value + "/actions/runs?per_page=10";
            if (widget == "releases")
                url = api + "/repos/" + value + "/releases?per_page=10";
        }
    } else if (provider == spotify) {
        if (widget == "library")
            url = "https://api.spotify.com/v1/me/tracks?limit=20";
        if (widget == "playback")
            url = "https://api.spotify.com/v1/me/player";
    } else if (provider == "mail" && widget == "mail")
        url = "https://gmail.googleapis.com/gmail/v1/users/me/labels/INBOX?fields=messagesUnread";
    else if (provider == "calendar" && widget == "agenda") {
        auto from = QDateTime::currentDateTimeUtc();
        url = "https://www.googleapis.com/calendar/v3/calendars/primary/"
              "events?singleEvents=true&orderBy=startTime&maxResults=500&fields=items(summary,start,"
              "htmlLink,status)&timeMin=" +
              from.toString(Qt::ISODate) + "&timeMax=" + from.addDays(30).toString(Qt::ISODate);
    } else if (provider == "codeforces" && widget == "codeforces") {
        url = "https://codeforces.com/api/user.info?handles=" + value;
    }
    if (url.isEmpty()) {
        finish("Unsupported for this grant");
        return;
    }
    if (provider == "codeforces") {
        if (limits["cf"] > now()) {
            finish("Wait three seconds between public requests");
            return;
        }
        limits["cf"] = now() + 3;
    }
    request(
        QUrl(url), post, provider != "codeforces",
        [this, parser](Map data) {
            auto etag = data.take("_etag").toByteArray();
            display(parser, data, etag);
        },
        post.isEmpty() && widget != "agenda" ? cache.value(key).etag : QByteArray());
}
void Accounts::display(QString widget, Map data, QByteArray etag) {
    auto job = new QFutureWatcher<Map>(this);
    connect(job, &QFutureWatcher<Map>::finished, this, [this, job, etag, widget, g = serial] {
        job->deleteLater();
        if (serial != g)
            return;
        auto result = job->result();
        if (result.contains("error")) {
            finish(result["error"].toString());
            return;
        }
        auto rows = result["rows"].toList();
        if (widget == "agenda")
            for (auto &r : rows) {
                auto m = r.toMap();
                auto date = m["detail"].toString();
                if (date.size() > 10) {
                    auto d = QDateTime::fromString(date, Qt::ISODate);
                    if (d.isValid())
                        m["detail"] = d.toLocalTime().toString("ddd d MMM · HH:mm t");
                }
                r = m;
            }
        if (cache.size() >= 32 && !cache.contains(key))
            cache.clear();
        cache[key] = {rows, etag, now()};
        synced = now();
        finish(rows.isEmpty() ? "No current results" : "Updated");
    });
    QVariant body = data;
    if (QStringList{"repos", "runs", "releases", "notifications"}.contains(widget) &&
        data.contains("items"))
        body = data["items"];
    job->setFuture(QtConcurrent::run(hubRequest, Map{{"widget", widget}, {"data", body}}));
}
