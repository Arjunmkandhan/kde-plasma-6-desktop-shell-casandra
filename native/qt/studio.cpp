#include "studio.h"
#include "host.h"
#include <LayerShellQt/Window>
#include <QApplication>
#include <QClipboard>
#include <QDBusConnection>
#include <QDBusPendingReply>
#include <QDesktopServices>
#include <QFileDialog>
#include <QJsonDocument>
#include <QQmlEngine>
#include <QQuickItem>
#include <QProcess>
#include <QScreen>
#include <QtConcurrentRun>
#include <sys/sysinfo.h>

extern "C" char *casandra_search(const char *, quint64);
extern "C" quint64 casandra_cancel_search();
extern "C" void casandra_free(char *);
namespace {
using L = LayerShellQt::Window;
const QString powerService = "org.freedesktop.UPower", powerPath = "/org/freedesktop/UPower",
              properties = "org.freedesktop.DBus.Properties";
const QString klipper = "org.kde.klipper.klipper";
QVariantMap lookup(QByteArray request, quint64 epoch) {
    auto reply = casandra_search(request.constData(), epoch);
    auto result = QJsonDocument::fromJson(reply).object().toVariantMap();
    casandra_free(reply);
    return result;
}
} // namespace
Studio::Studio(QQuickView *origin) : bar(origin) {
    refresh.setSingleShot(true);
    connect(&refresh, &QTimer::timeout, this, &Studio::rebuild);
    connect(qApp, &QGuiApplication::screenAdded, this, &Studio::attach);
    connect(qApp, &QGuiApplication::screenRemoved, this, [this](QScreen *removed) {
        for (auto surface : surfaces)
            if (surface->screen() == removed)
                surface->hide();
        queue();
    });
    connect(&powerOwner, &QDBusServiceWatcher::serviceOwnerChanged, this, &Studio::power);
    connect(qApp, &QGuiApplication::primaryScreenChanged, this, &Studio::queue);
    for (auto screen : qApp->screens())
        attach(screen);
    connect(&sampling, &QTimer::timeout, this, &Studio::sample);
    debounce.setSingleShot(true);
    connect(&debounce, &QTimer::timeout, this, &Studio::run);
    connect(&worker, &QFutureWatcher<QVariantMap>::finished, this, [this] {
        running = false;
        if (started == revision && searching) {
            answer = worker.result();
            emit resultsChanged();
        } else if (!debounce.isActive())
            run();
    });
}
Studio::~Studio() {
    stopQuery();
    qDeleteAll(surfaces);
}
void Studio::attach(QScreen *screen) {
    connect(screen, &QScreen::geometryChanged, this, &Studio::queue);
    connect(screen, &QScreen::availableGeometryChanged, this, &Studio::queue);
    connect(screen, &QScreen::logicalDotsPerInchChanged, this, &Studio::queue);
    queue();
}
void Studio::queue() {
    refresh.start(85);
}
void Studio::configure(QVariantMap next, bool panel) {
    if (config == next && panel == live)
        return;
    stopQuery();
    config = next;
    live = panel;
    emit providersChanged();
    bool watch = config["visible"].toBool() &&
                 (!config["battery"].toString().isEmpty() || !config["ac"].toString().isEmpty());
    if (watch != powerWatch) {
        powerWatch = watch;
        battery = -1;
        ++powerEpoch;
        auto bus = QDBusConnection::systemBus();
        powerOwner.setWatchedServices(watch ? QStringList{powerService} : QStringList{});
        if (watch) {
            powerOwner.setConnection(bus);
            bus.connect(powerService, powerPath, properties, "PropertiesChanged", this, SLOT(power()));
            power();
        } else
            bus.disconnect(powerService, powerPath, properties, "PropertiesChanged", this, SLOT(power()));
    }
    queue();
}
void Studio::power() {
    if (!powerWatch)
        return;
    auto m = QDBusMessage::createMethodCall(powerService, powerPath, properties, "Get");
    m.setAutoStartService(false);
    m << powerService << QString("OnBattery");
    auto call = new QDBusPendingCallWatcher(QDBusConnection::systemBus().asyncCall(m, 2000), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [this, call, g = ++powerEpoch] {
        QDBusPendingReply<QDBusVariant> reply = *call;
        call->deleteLater();
        if (g != powerEpoch)
            return;
        auto state = reply.isValid() ? reply.value().variant() : QVariant();
        int next = state.typeId() == QMetaType::Bool ? int(state.toBool()) : -1;
        if (next != battery) {
            battery = next;
            queue();
        }
    });
}
QRect Studio::cell(QSize area, QVariantMap item) {
    int x = item["x"].toInt(), y = item["y"].toInt();
    return {x * area.width() / 24, y * area.height() / 16,
            (x + item["w"].toInt()) * area.width() / 24 - x * area.width() / 24,
            (y + item["h"].toInt()) * area.height() / 16 - y * area.height() / 16};
}
void Studio::sample() {
    struct sysinfo i{};
    if (sysinfo(&i) == 0 && i.totalram)
        ram = tr("%1% RAM free").arg(qRound(100. * i.freeram / i.totalram));
    else
        ram = tr("Unavailable");
    emit sampled();
}
void Studio::rebuild() {
    // Never let a Wayland surface migrate to a different output on unplug.
    qDeleteAll(surfaces);
    surfaces.clear();
    auto previous = sources;
    sources.clear();
    names.clear();
    for (auto screen : qApp->screens())
        if (!screen->name().isEmpty() && !names.contains(screen->name()))
            names << screen->name();
    auto rule = battery < 0 ? QString() : config[battery ? "battery" : "ac"].toString();
    active = rule.isEmpty() ? config["selected"].toString() : rule;
    why = rule.isEmpty() ? (powerWatch && battery < 0 ? tr("Power unknown · manual") : tr("Manual"))
                         : (battery ? tr("On battery") : tr("AC power"));
    QVariantMap packages;
    for (auto value : config["packages"].toList()) {
        auto p = value.toMap(), m = p["manifest"].toMap();
        if (p["enabled"].toBool())
            packages[m["id"].toString()] = m;
    }
    QVariantList layout;
    int sampleMs = 5000;
    for (auto value : config["layouts"].toList())
        if (value.toMap()["name"] == active) {
            layout = value.toMap()["items"].toList();
            sampleMs = 1000 * value.toMap()["memory_seconds"].toInt();
            break;
        }
    if (live && config["visible"].toBool())
        for (auto screen : qApp->screens()) {
            QVariantList rows;
            QRect bounds;
            QSet<QString> required;
            for (auto entry : layout) {
                auto item = entry.toMap();
                auto output = item["output"].toString();
                if (output == "@primary" ? screen != qApp->primaryScreen() : output != screen->name())
                    continue;
                auto m = packages.value(item["id"].toString()).toMap();
                if (m.isEmpty())
                    continue;
                auto area = cell(screen->size(), item);
                bounds = bounds.united(area);
                item["manifest"] = m;
                item["area"] = area;
                rows << item;
                required << m["kind"].toString();
            }
            if (rows.isEmpty() || bounds.isEmpty())
                continue;
            // KWin 6.3's software compositor can fail painting an unaligned
            // layer in a virtual session. Pad only the transparent backing
            // surface. DesktopBoard subtracts its origin from each unchanged tile.
            constexpr int alignment = 16;
            bounds.setLeft(bounds.left() / alignment * alignment);
            const int end = (bounds.right() + alignment) / alignment * alignment;
            bounds.setRight(qMin(end, screen->size().width()) - 1);
            auto v = new QQuickView(bar->engine(), nullptr);
            v->setScreen(screen);
            v->setColor(Qt::transparent);
            v->setFlags(Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus |
                        Qt::WindowTransparentForInput);
            auto layer = L::get(v);
            layer->setScope("casandra-widgets");
            layer->setLayer(L::LayerBottom);
            layer->setKeyboardInteractivity(L::KeyboardInteractivityNone);
            layer->setAnchors(L::Anchors(L::AnchorTop) | L::AnchorLeft);
            layer->setMargins({bounds.x(), bounds.y(), 0, 0});
            layer->setExclusiveZone(-1);
            v->setResizeMode(QQuickView::SizeRootObjectToView);
            v->resize(bounds.size());
            v->setInitialProperties({{"cards", rows}, {"origin", bounds.topLeft()}});
            v->setSource(QUrl("qrc:/DesktopBoard.qml"));
            if (!v->rootObject()) {
                delete v;
                emit error(tr("Widget surface unavailable"));
                continue;
            }
            // A null mask restores full input. A nonempty region wholly outside the surface passes it
            // through.
            v->setMask(QRegion(-2, -2, 1, 1));
            v->show();
            surfaces << v;
            sources.unite(required);
        }
    if (uses("memory")) {
        sample();
        sampling.start(sampleMs);
    } else
        sampling.stop();
    emit changed();
    if (previous != sources)
        emit demandChanged();
}
QVariantMap Studio::inspect(QString document) const {
    return request({{"op", "manifest"}, {"document", document}}).toVariantMap();
}
QString Studio::folder() {
    auto path = QFileDialog::getExistingDirectory(nullptr, tr("Choose a folder for filename search"));
    if (path.isEmpty())
        return {};
    auto canonical = QFileInfo(path).canonicalFilePath();
    if (canonical == QFileInfo(QDir::homePath()).canonicalFilePath()) {
        emit error(tr("Select a smaller folder than Home."));
        return {};
    }
    return canonical;
}
void Studio::searchEnabled(bool enabled) {
    if (searching == enabled)
        return;
    searching = enabled;
    if (!enabled)
        stopQuery();
}
void Studio::stopQuery() {
    revision = casandra_cancel_search();
    debounce.stop();
    term.clear();
    if (!answer.isEmpty()) {
        answer.clear();
        emit resultsChanged();
    }
}
void Studio::query(QString text) {
    stopQuery();
    if (!searching || text.isEmpty() || config["search"].toMap()["enabled"].toList().isEmpty())
        return;
    term = text.left(96);
    debounce.start(term.startsWith("f ", Qt::CaseInsensitive) ? 120 : 30);
}
void Studio::run() {
    if (!searching || term.isEmpty() || running)
        return;
    running = true;
    started = revision;
    auto input = QJsonDocument::fromVariant(QVariantMap{{"prefs", config["search"]}, {"text", term}})
                     .toJson(QJsonDocument::Compact);
    worker.setFuture(QtConcurrent::run(lookup, input, started));
}
bool Studio::execute(int index) {
    if (!searching || started != revision)
        return false;
    auto row = answer["rows"].toList().value(index).toMap();
    auto op = row["op"].toString(), target = row["target"].toString();
    bool ok = false;
    if (op == "copy") {
        qApp->clipboard()->setText(target);
        return true;
    }
    if (op == "web")
        ok = QDesktopServices::openUrl(
            QUrl::fromEncoded("https://duckduckgo.com/?q=" + QUrl::toPercentEncoding(target)));
    if (op == "link") {
        QUrl url(target, QUrl::StrictMode);
        if (url.isValid() && url.scheme() == "https" && !url.host().isEmpty() && url.userInfo().isEmpty())
            ok = QDesktopServices::openUrl(url);
    }
    if (op == "file" && QDir::isAbsolutePath(target))
        ok = QProcess::startDetached("/usr/bin/dolphin", {"--select", target});
    if (op == "developer" && row["args"].isValid())
        ok = QProcess::startDetached("/usr/bin/konsole", row["args"].toStringList());
    if (!ok)
        emit error(tr("Action unavailable. Check the installed application and selected path."));
    return ok;
}
void Studio::clearClipboard() {
    if (!config["search"].toMap()["enabled"].toStringList().contains("clipboard")) {
        emit error(tr("Save the Klipper provider before clearing history."));
        return;
    }
    auto msg =
        QDBusMessage::createMethodCall("org.kde.klipper", "/klipper", klipper, "clearClipboardHistory");
    msg.setAutoStartService(false);
    auto reply = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg, 2000), this);
    connect(reply, &QDBusPendingCallWatcher::finished, this, [this, reply] {
        if (reply->isError())
            emit error(tr("Klipper history unavailable. Use Plasma clipboard settings."));
        reply->deleteLater();
    });
}
