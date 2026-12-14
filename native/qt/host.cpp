#include "host.h"
#include <LayerShellQt/Window>
#include <QJsonArray>
#include <QApplication>
#include <QCloseEvent>
#include <QDBusConnection>
#include <QJsonDocument>
#include <QQmlContext>
#include <QScreen>
#include <QtConcurrentRun>
#ifdef CASANDRA_TRAY
#include "tray.h"
#endif

extern "C" char *casandra_request(const char *);
extern "C" void casandra_free(char *);
extern "C" int casandra_tick(qint64, bool);
QJsonObject request(QJsonObject command) {
    const auto bytes = QJsonDocument(command).toJson(QJsonDocument::Compact);
    char *reply = casandra_request(bytes.constData());
    auto result = QJsonDocument::fromJson(QByteArray(reply)).object();
    casandra_free(reply);
    return result;
}
Host::Host(bool panel, QJsonObject initial) : snapshot(initial), isPanel(panel) {
    timer.setSingleShot(true);
    timer.setTimerType(Qt::PreciseTimer);
    connect(&timer, &QTimer::timeout, this, &Host::tick);
    connect(&writer, &QFutureWatcher<QJsonObject>::finished, this, [this] {
        pending = false;
        apply(writer.result());
        emit savingChanged();
    });
}
Host::~Host() {
    writer.waitForFinished();
    delete settings.data();
}
bool Host::start() {
    bar.setTitle(isPanel ? "Casandra" : "Casandra · Preview");
    bar.setResizeMode(QQuickView::SizeRootObjectToView);
    bar.setColor(isPanel ? Qt::transparent : QColor("#e6dcd4"));
    bar.installEventFilter(this);
    if (isPanel) {
        bar.setFlags(Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
        auto layer = LayerShellQt::Window::get(&bar);
        layer->setScope("casandra");
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        layer->setLayer(LayerShellQt::Window::LayerTop);
        layer->setCloseOnDismissed(true);
    }
    connect(bar.screen(), &QScreen::geometryChanged, this, &Host::arrange);
    connect(&bar, &QWindow::screenChanged, this, [this](QScreen *screen) {
        if (screen)
            connect(screen, &QScreen::geometryChanged, this, &Host::arrange, Qt::UniqueConnection);
        arrange();
    });
    apply(snapshot);
    bar.rootContext()->setContextProperty("shell", this);
    bar.setSource(QUrl("qrc:/Bar.qml"));
    if (!bar.rootObject())
        return false;
    arrange();
    bar.show();
    return true;
}
void Host::arrange() {
    if (!bar.screen())
        return;
    using L = LayerShellQt::Window;
    auto c = snapshot["config"].toObject();
    auto edge = c["edge"].toString();
    bool vertical = edge == "left" || edge == "right";
    int span = c["thickness"].toInt() + (c["floating"].toBool() ? 16 : 0);
    QSize area = bar.screen()->size();
    if (isPanel) {
        auto w = L::get(&bar);
        auto anchor = edge == "top"      ? L::AnchorTop
                      : edge == "bottom" ? L::AnchorBottom
                      : edge == "left"   ? L::AnchorLeft
                                         : L::AnchorRight;
        L::Anchors anchors = anchor;
        if (vertical)
            anchors |= L::Anchors(L::AnchorTop) | L::AnchorBottom;
        else
            anchors |= L::Anchors(L::AnchorLeft) | L::AnchorRight;
        w->setAnchors(anchors);
        w->setExclusiveZone(span);
        bar.resize(vertical ? QSize(span, area.height()) : QSize(area.width(), span));
    } else {
        bar.resize(vertical ? QSize(span + 64, qMin(720, area.height() - 90))
                            : QSize(qMin(1000, area.width() - 40), span + 64));
    }
}
void Host::updateMask(const QRectF &r) {
    if (isPanel && r.isValid())
        bar.setMask(QRegion(r.toAlignedRect()));
}
bool Host::eventFilter(QObject *o, QEvent *event) {
    if (event->type() == QEvent::Close) {
        if (o == &bar)
            QCoreApplication::quit();
        if (o == settings) {
            if (pending) {
                event->ignore();
                return true;
            }
            cancel();
            settings->deleteLater();
            settings = nullptr;
        }
    }
    return QObject::eventFilter(o, event);
}
void Host::tick() {
    auto c = snapshot["config"].toObject();
    current = QDateTime::currentDateTime();
    emit clockChanged();
    if (snapshot["time"].toBool()) {
        const bool seconds = c["seconds"].toBool() && !c["disabled"].toArray().contains("clock");
        timer.start(casandra_tick(current.toMSecsSinceEpoch(), seconds));
    }
}
void Host::showError(QString text) {
    if (failure == text)
        return;
    failure = text;
    emit errorChanged();
}
void Host::apply(QJsonObject next) {
    showError(next["error"].toString());
    if (!next.contains("config"))
        return;
    snapshot = next;
    timer.stop();
    tick();
#ifdef CASANDRA_TRAY
    if (snapshot["tray"].toBool() && !tray) {
        tray = new Tray(this);
        connect(tray, &Tray::changed, this, &Host::trayChanged);
    } else if (!snapshot["tray"].toBool() && tray) {
        delete tray;
        tray = nullptr;
    }
#endif
    emit trayChanged();
    emit changed();
    arrange();
}
void Host::preview(QVariantMap config) {
    if (!pending)
        apply(request({{"op", "preview"},
                       {"revision", snapshot["revision"]},
                       {"config", QJsonObject::fromVariantMap(config)}}));
}
void Host::cancel() {
    if (!pending)
        apply(request({{"op", "cancel"}}));
}
void Host::defaults() {
    if (!pending)
        preview(request({{"op", "defaults"}})["defaults"].toObject().toVariantMap());
}
void Host::save() {
    if (pending || snapshot["readOnly"].toBool())
        return;
    pending = true;
    emit savingChanged();
    writer.setFuture(QtConcurrent::run([s = snapshot] {
        return request({{"op", "save"}, {"revision", s["revision"]}, {"config", s["config"]}});
    }));
}
void Host::openSettings() {
    if (!settings) {
        settings = new QQuickView();
        settings->setTitle("Casandra · Settings");
        settings->setResizeMode(QQuickView::SizeRootObjectToView);
        settings->setMinimumSize({390, 380});
        settings->resize(QSize(620, 680).boundedTo(settings->screen()->availableSize() - QSize(32, 64)));
        settings->rootContext()->setContextProperty("shell", this);
        settings->setSource(QUrl("qrc:/Settings.qml"));
        if (!settings->rootObject()) {
            delete settings.data();
            showError("Unable to open settings");
            return;
        }
        settings->installEventFilter(this);
    }
    settings->showNormal();
    settings->requestActivate();
}
void Host::closeSettings() {
    if (settings)
        settings->close();
}
QString Host::action(const QString &id) {
    if (pending)
        return "error: saving";
    if (!request({{"op", "action"}, {"id", id}}).contains("action"))
        return "error: unknown action";
    if (id == "settings.open") {
        openSettings();
        return settings ? "opened" : "error: settings unavailable";
    }
    if (id == "shell.disable") {
        QTimer::singleShot(0, qApp, &QCoreApplication::quit);
        return "stopping";
    }
    return QString("%1 · %2").arg(isPanel ? "panel" : "preview", trayState());
}
QString Host::Invoke(const QString &id) { return action(id); }
QVariantList Host::items() const {
#ifdef CASANDRA_TRAY
    if (tray)
        return tray->items();
#endif
    return {};
}
QString Host::trayState() const {
#ifdef CASANDRA_TRAY
    return tray ? tray->status() : "Tray disabled";
#else
    return "Use Plasma tray · optional host not built";
#endif
}
void Host::trayAction(const QString &id, bool menu) {
#ifdef CASANDRA_TRAY
    if (tray)
        tray->activate(id, menu);
#endif
}
