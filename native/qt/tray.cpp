#include "tray.h"
#include <QApplication>
#include <QBuffer>
#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QMenu>
#include <QRegularExpression>
#include <QTimer>
#include <QtEndian>
#include <dbusmenuimporter.h>

static const QString watcherName = "org.kde.StatusNotifierWatcher";
static const QString watcherPath = "/StatusNotifierWatcher";
static const QString itemInterface = "org.kde.StatusNotifierItem";
static const QString props = "org.freedesktop.DBus.Properties";

template <class F> static void call(QObject *owner, QDBusMessage msg, F done) {
    msg.setAutoStartService(false);
    auto w = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(msg, 2500), owner);
    QObject::connect(w, &QDBusPendingCallWatcher::finished, owner, [w, done] {
        w->deleteLater();
        done(w);
    });
}

// SNI serializes ARGB32 in network byte order. Bound dimensions before allocating.
static QString iconData(const QVariant &v) {
    if (!v.canConvert<QDBusArgument>())
        return {};
    const auto a = v.value<QDBusArgument>();
    if (a.currentSignature() != "a(iiay)")
        return {};
    QImage best;
    a.beginArray();
    while (!a.atEnd()) {
        int w, h;
        QByteArray raw;
        a.beginStructure();
        a >> w >> h >> raw;
        a.endStructure();
        if (w < 1 || w > 256 || h < 1 || h > 256 || raw.size() != 4 * w * h)
            continue;
        if (!best.isNull() && qAbs(best.width() - 32) <= qAbs(w - 32))
            continue;
        best = QImage(w, h, QImage::Format_ARGB32);
        qFromBigEndian<quint32>(raw.constData(), w * h, best.bits());
    }
    a.endArray();
    if (best.isNull())
        return {};
    QBuffer out;
    out.open(QIODevice::WriteOnly);
    best.save(&out, "PNG");
    return "data:image/png;base64," + out.data().toBase64();
}

class Entry final : public QObject {
    Q_OBJECT
  public:
    Entry(QString id, Tray *host) : QObject(host), id(id), host(host) {
        name = id.section('/', 0, 0);
        path = id.contains('/') ? id.mid(name.size()) : "/StatusNotifierItem";
        auto bus = QDBusConnection::sessionBus();
        for (const auto *sig :
             {"NewIcon", "NewAttentionIcon", "NewStatus", "NewTitle", "NewToolTip", "NewMenu"})
            bus.connect(name, path, itemInterface, sig, this, SLOT(update()));
        bus.connect(name, path, props, "PropertiesChanged", this, SLOT(update()));
        update();
    }
    QVariantMap view;
    void activate(bool menu) {
        if (view.isEmpty())
            return;
        if ((menu || menuOnly) && !menuPath.isEmpty() && menuPath != "/NO_DBUSMENU") {
            if (!importer) {
                importer = new DBusMenuImporter(name, menuPath, ASYNCHRONOUS, this);
                connect(importer, &DBusMenuImporter::menuUpdated, this, [this] {
                    if (!requested)
                        return;
                    requested = false;
                    importer->menu()->popup(QCursor::pos());
                });
            }
            requested = true;
            importer->updateMenu();
            return;
        }
        auto msg = QDBusMessage::createMethodCall(name, path, itemInterface,
                                                  menu || menuOnly ? "ContextMenu" : "Activate");
        msg.setAutoStartService(false);
        msg << QCursor::pos().x() << QCursor::pos().y();
        QDBusConnection::sessionBus().call(msg, QDBus::NoBlock);
    }
  private slots:
    void update() {
        if (loading) {
            again = true;
            return;
        }
        loading = true;
        auto msg = QDBusMessage::createMethodCall(name, path, props, "GetAll");
        msg << itemInterface;
        call(this, msg, [this](auto *w) {
            loading = false;
            QDBusPendingReply<QVariantMap> reply = *w;
            auto data = reply.value();
            auto status = data.value("Status").toString();
            view.clear();
            if (reply.isValid() && !data.isEmpty() && status != "Passive") {
                bool alert = status == "NeedsAttention";
                auto icon = data.value(alert ? "AttentionIconName" : "IconName").toString();
                if (icon.isEmpty())
                    icon = data.value("IconName").toString();
                if (icon.size() > 160 || icon.contains('/') || icon.contains(':'))
                    icon.clear();
                QString image;
                if (icon.isEmpty() || !QIcon::hasThemeIcon(icon)) {
                    icon.clear();
                    image = iconData(data.value(alert ? "AttentionIconPixmap" : "IconPixmap"));
                    if (alert && image.isEmpty())
                        image = iconData(data.value("IconPixmap"));
                }
                auto title = data.value("Title").toString().left(128);
                if (title.isEmpty())
                    title = data.value("Id").toString().left(128);
                if (title.isEmpty())
                    title = "Tray item";
                menuOnly = data.value("ItemIsMenu").toBool();
                auto next = data.value("Menu").value<QDBusObjectPath>().path();
                if (next != menuPath) {
                    delete importer;
                    importer = nullptr;
                    menuPath = next;
                }
                view = {{"id", id},
                        {"title", title},
                        {"icon", icon},
                        {"image", image},
                        {"attention", alert}};
            }
            emit host->changed();
            if (again) {
                again = false;
                update();
            }
        });
    }

  private:
    QString id, name, path, menuPath;
    Tray *host;
    bool loading = false, again = false, menuOnly = false, requested = false;
    DBusMenuImporter *importer = nullptr;
};

Tray::Tray(QObject *parent)
    : QObject(parent), watcher(watcherName, bus, QDBusServiceWatcher::WatchForOwnerChange),
      hostName("org.kde.StatusNotifierHost-" + QString::number(QCoreApplication::applicationPid()) +
               "-casandra") {
    if (!bus.isConnected() || !bus.registerService(hostName))
        return;
    connect(&watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &Tray::attach);
    for (auto *sig : {"StatusNotifierItemRegistered", "StatusNotifierItemUnregistered"})
        bus.connect(watcherName, watcherPath, watcherName, sig, this, SLOT(refresh()));
    attach();
}
Tray::~Tray() {
    if (bus.isConnected())
        bus.unregisterService(hostName);
}
void Tray::attach() {
    ++epoch;
    qDeleteAll(entries);
    entries.clear();
    attached = loading = again = false;
    message = "Use Plasma tray · watcher unavailable";
    emit changed();
    auto msg = QDBusMessage::createMethodCall(watcherName, watcherPath, watcherName,
                                              "RegisterStatusNotifierHost");
    msg << hostName;
    call(this, msg, [this, token = epoch](auto *w) {
        if (token != epoch || w->isError())
            return;
        attached = true;
        refresh();
    });
}
void Tray::refresh() {
    if (!attached)
        return;
    if (loading) {
        again = true;
        return;
    }
    loading = true;
    auto msg = QDBusMessage::createMethodCall(watcherName, watcherPath, props, "Get");
    msg << watcherName << "RegisteredStatusNotifierItems";
    call(this, msg, [this, token = epoch](auto *w) {
        if (token != epoch)
            return;
        loading = false;
        QDBusPendingReply<QDBusVariant> reply = *w;
        auto value = reply.value().variant();
        const auto list = value.toStringList().mid(0, 128);
        static const QRegularExpression valid(R"(^[a-zA-Z0-9_.:-]+(?:/[A-Za-z0-9_]+)*$)");
        for (auto id : entries.keys())
            if (!list.contains(id))
                delete entries.take(id);
        for (auto id : list)
            if (id.size() <= 512 && valid.match(id).hasMatch() && !entries.contains(id))
                entries.insert(id, new Entry(id, this));
        message = reply.isValid() && value.canConvert<QStringList>()
                      ? QString("Connected · %1 registered").arg(entries.size())
                      : "Use Plasma tray · items unavailable";
        emit changed();
        if (again) {
            again = false;
            refresh();
        }
    });
}
QVariantList Tray::items() const {
    QVariantList out;
    for (auto entry : entries)
        if (!entry->view.isEmpty())
            out << entry->view;
    return out;
}
void Tray::activate(const QString &id, bool menu) {
    if (auto entry = entries.value(id))
        entry->activate(menu);
}
#include "tray.moc"
