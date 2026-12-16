#include "host.h"
#include <LayerShellQt/Window>
#include <QJsonArray>
#include <QApplication>
#include <QCloseEvent>
#include <QDBusConnection>
#include <QJsonDocument>
#include <QQuickItem>
#include <QQmlContext>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QScreen>
#include <QMenu>
#include <QtConcurrentRun>
#ifdef CASANDRA_TRAY
#include "tray.h"
#endif

extern "C" int casandra_tick(qint64, bool);
Host::Host(bool panel, QJsonObject initial) : snapshot(initial), isPanel(panel) {
    connect(&extensions, &Studio::demandChanged, this, [this] {
        timer.stop();
        tick();
        updateConsumers();
    });
    connect(qApp, &QGuiApplication::screenAdded, this, &Host::watchOutput);
    for (auto screen : qApp->screens())
        watchOutput(screen);
    connect(qApp, &QGuiApplication::screenRemoved, this, &Host::fitEditors, Qt::QueuedConnection);
    connect(&extensions, &Studio::error, this, &Host::showError);
    connect(&palette, &Palette::colorsChanged, this, &Host::updateStyles);
    savedServices = snapshot["config"].toObject()["services"].toObject().toVariantMap();
    connect(&players, &Media::changed, this, &Host::syncPlayback);
    connect(&inbox, &Notices::lockChanged, this, &Host::syncPlayback);
    connect(&systemPage, &Services::handoff, &drawer, &Dashboard::dismiss);
    savedWeather = snapshot["config"].toObject()["weather"].toObject().toVariantMap();
    connect(&drawer, &Dashboard::changed, this, &Host::updateConsumers);
    savedKeys = snapshot["config"].toObject()["shortcuts"];
    connect(&bindings, &Shortcuts::triggered, this, [this](QString id) { action(id); });
    connect(&feed, &WindowFeed::changed, this, [this] { tasks.updateWindows(feed.list()); });
    timer.setSingleShot(true);
    timer.setTimerType(Qt::PreciseTimer);
    connect(&timer, &QTimer::timeout, this, &Host::tick);
    connect(&writer, &QFutureWatcher<QJsonObject>::finished, this, [this] {
        pending = false;
        auto result = writer.result();
        if (result.contains("config"))
            savedKeys = result["config"].toObject()["shortcuts"];
        else if (isPanel && bindings.current() != rollback) {
            auto failure = bindings.replace(rollback, true);
            if (!failure.isEmpty())
                result["error"] = "Profile and shortcut rollback failed. Check KDE shortcuts.";
        }
        apply(result);
        emit savingChanged();
    });
}
Host::~Host() {
    inbox.disconnect(this);
    players.disconnect(this);
    writer.waitForFinished();
    delete hubView.data();
    delete settings.data();
}
bool Host::loadView(QQuickView *view, const QString &url) {
    auto context = view->rootContext();
    context->setContextProperty("shell", this);
    QQmlComponent component(view->engine(), QUrl("qrc:/MotionTokens.qml"));
    auto controller = component.create(context);
    if (!controller) {
        qWarning() << component.errors();
        return false;
    }
    controller->setParent(view->engine());
    context->setContextProperty("motionTokens", controller);
    view->setSource(QUrl(url));
    return view->rootObject();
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
    if (!loadView(&bar, "qrc:/Bar.qml"))
        return false;
    arrange();
    bar.show();
    if (isPanel && !snapshot["readOnly"].toBool())
        showError(bindings.replace(savedKeys.toObject().toVariantMap(), true));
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
            emit editingChanged();
        }
    }
    return QObject::eventFilter(o, event);
}
void Host::tick() {
    auto c = snapshot["config"].toObject();
    current = QDateTime::currentDateTime();
    emit clockChanged();
    if (snapshot["time"].toBool() || extensions.uses("clock") || extensions.uses("calendar")) {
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
void Host::updateConsumers() {
    const auto cfg = viewState["config"].toMap();
    const auto layout = cfg["dashboard"].toMap();
    const auto weather = cfg["weather"].toMap();
    const auto media = cfg["media"].toMap();
    const bool allowed = !viewState["readOnly"].toBool();
    // Preview never sends unsaved location edits. A revoke cancels immediately.
    const bool consent = allowed && weather["enabled"].toBool() && weather == savedWeather;
    forecast.configure(consent ? weather : QVariantMap());
    forecast.show(extensions.uses("weather") || (drawer.opened() && drawer.page() == "home" &&
                                                 !layout["collapsed"].toStringList().contains("weather")));
    players.configure(allowed && media["enabled"].toBool(), media["preferred"].toString());
    players.show(drawer.opened() && drawer.page() == "media", extensions.uses("media"));
    const auto prefs = cfg["services"].toMap();
    const auto off = prefs["disabled"].toStringList();
    const auto visible = allowed && drawer.opened() ? drawer.page() : QString();
    if (off.contains(control) || control.isEmpty()) {
        control.clear();
        for (QString id : {"audio", "network", "bluetooth", "display", "power", "privacy"})
            if (!off.contains(id)) {
                control = id;
                break;
            }
        emit controlChanged();
    }
    auto effective = prefs;
    for (auto k : {"gpu", "sensors"})
        effective[k] = prefs[k].toBool() && savedServices[k].toBool();
    systemPage.select(visible == "controls" ? control : visible, allowed ? effective : QVariantMap{});
    const bool launcherOpen = visible == "launcher";
    extensions.searchEnabled(launcherOpen);
    if (launcherOpen != searching) {
        searching = launcherOpen;
        apps.configure(launcherOpen, prefs["favorites"].toStringList());
        if (launcherOpen && prefs["favorites"].toStringList().isEmpty())
            apps.scan();
    } else if (launcherOpen)
        apps.configure(true, prefs["favorites"].toStringList());
    const bool history = allowed && layout["enabled"].toBool() && !off.contains("notifications") &&
                         prefs["history"].toBool() && savedServices["history"].toBool();
    const bool visualize = visible == "media" && !off.contains("audio") && prefs["spectrum"] != "off" &&
                           prefs["spectrum"] == savedServices["spectrum"];
    inbox.configure(history, visualize, prefs["retention"].toInt());
    syncPlayback();
}
void Host::apply(QJsonObject next) {
    showError(next["error"].toString());
    if (!next.contains("config"))
        return;
    const bool first = viewState.isEmpty();
    const auto previous = snapshot["config"].toObject();
    const bool trayChange = first || next["tray"] != snapshot["tray"];
    const bool timeChange = first || next["time"] != snapshot["time"];
    snapshot = next;
    viewState = next.toVariantMap();
    const auto config = snapshot["config"].toObject();
    if (!next["dirty"].toBool())
        extensions.configure(next["readOnly"].toBool() ? QVariantMap{}
                                                       : config["studio"].toObject().toVariantMap(),
                             isPanel);
    if (!next["dirty"].toBool())
        savedWeather = config["weather"].toObject().toVariantMap();
    const auto prefs = config["services"].toObject().toVariantMap();
    if (!next["dirty"].toBool())
        savedServices = prefs;
    const auto off = prefs["disabled"].toStringList();
    extra.clear();
    if (!next["readOnly"].toBool()) {
        for (QString id : {"audio", "network", "bluetooth", "display", "power", "privacy"})
            if (!off.contains(id)) {
                extra.append("controls");
                break;
            }
        for (QString id : {"metrics", "notifications", "launcher"})
            if (!off.contains(id))
                extra.append(id);
    }
    auto layout = config["dashboard"].toObject().toVariantMap();
    auto order = layout["tabs"].toStringList();
    if (order.size() == 3)
        order.append(extra);
    order.removeIf([&](const QString &id) {
        return !QStringList{"home", "media", "workspaces"}.contains(id) && !extra.contains(id);
    });
    layout["tabs"] = order;
    drawer.configure(layout, config["edge"].toString(), config["seconds"].toBool(),
                     !next["readOnly"].toBool() && config["media"].toObject()["enabled"].toBool());
    updateConsumers();
    const bool active = snapshot["desktops"].toBool();
    if (previous["picker"] != config["picker"])
        wall.reset();
    if (first || previous["motion"] != config["motion"]) {
        transitions = config["motion"].toObject().toVariantMap();
        emit motionChanged();
    }
    if (first || previous["design"] != config["design"]) {
        appearance = config["design"].toObject().toVariantMap();
        emit designChanged();
    }
    palette.enable(!snapshot["readOnly"].toBool() && config["follow_wallpaper"].toBool());
    if (first || previous["theme"] != config["theme"] || previous["design"] != config["design"])
        updateStyles();
    model.enable(active);
    feed.enable(active && config["window_access"].toBool());
    tasks.configure(active && !config["disabled"].toArray().contains("dock"),
                    config["pins"].toVariant().toStringList());
    tasks.updateWindows(feed.list());
    if (timeChange || previous["seconds"] != config["seconds"] ||
        previous["disabled"].toArray().contains("clock") != config["disabled"].toArray().contains("clock")) {
        timer.stop();
        tick();
    }
#ifdef CASANDRA_TRAY
    if (snapshot["tray"].toBool() && !tray) {
        tray = new Tray(this);
        connect(tray, &Tray::changed, this, &Host::trayChanged);
    } else if (!snapshot["tray"].toBool() && tray) {
        delete tray;
        tray = nullptr;
    }
#endif
    if (trayChange)
        emit trayChanged();
    if (previous["theme"] != config["theme"] || previous["reduced_motion"] != config["reduced_motion"])
        emit colorsChanged();
    emit changed();
    if (first || previous["edge"] != config["edge"] || previous["thickness"] != config["thickness"] ||
        previous["floating"] != config["floating"])
        arrange();
}
void Host::updateStyles() {
    const auto next = request({{"op", "colors"}});
    if (!next.contains("accent") || styles == next.toVariantMap())
        return;
    styles = next.toVariantMap();
    emit tokensChanged();
}
void Host::importStyle(QString document) {
    const auto style = request({{"op","preset"},{"document",document}});
    if (!style.contains("design")) {
        showError(style["error"].toString());
        return;
    }
    auto config = snapshot["config"].toObject();
    config["design"] = style["design"];
    config["theme"] = style["theme"];
    config["follow_wallpaper"] = false;
    preview(config.toVariantMap());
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
    if (bindingsDirty()) {
        showError("Review shortcuts and use Confirm and save.");
        return;
    }
    persist();
}
void Host::confirmSave() { persist(); }
void Host::persist() {
    if (pending || snapshot["readOnly"].toBool())
        return;
    rollback = bindings.current();
    if (bindingsDirty()) {
        auto problem = bindings.replace(
            snapshot["config"].toObject()["shortcuts"].toObject().toVariantMap(), isPanel);
        if (!problem.isEmpty()) {
            showError(problem);
            return;
        }
    }
    pending = true;
    emit savingChanged();
    writer.setFuture(QtConcurrent::run([s = snapshot] {
        return request({{"op", "save"}, {"revision", s["revision"]}, {"config", s["config"]}});
    }));
}
void Host::watchOutput(QScreen *screen) {
    connect(screen, &QScreen::availableGeometryChanged, this, &Host::fitEditors);
}
void Host::fitEditors() {
    for (auto view : {settings.data(), hubView.data()}) {
        if (!view || !view->screen())
            continue;
        const auto room = (view->screen()->availableSize() - QSize(24, 64)).expandedTo(QSize(1, 1));
        view->setMinimumSize(QSize(view == settings ? 390 : 360, 380).boundedTo(room));
        view->resize(view->size().boundedTo(room));
    }
}
void Host::openHub(QString page) {
    if (snapshot["readOnly"].toBool())
        return;
    drawer.dismiss();
    if (!hub)
        hub = new Hub(this);
    if (!hubView) {
        auto view = new QQuickView;
        view->setTitle("Casandra · Hub");
        view->setResizeMode(QQuickView::SizeRootObjectToView);
        view->setMinimumSize({360, 380});
        view->resize(QSize(680, 740).boundedTo(view->screen()->availableSize() - QSize(24, 64)));
        view->rootContext()->setContextProperty("deskHub", hub);
        if (!loadView(view, "qrc:/Hub.qml")) {
            delete view;
            showError("Unable to open the hub");
            return;
        }
        hubView = view;
        connect(view, &QWindow::visibleChanged, this, [this, view](bool visible) {
            if (!visible && view == hubView) {
                hubView = nullptr;
                hub->show({});
                view->deleteLater();
            }
        });
    }
    fitEditors();
    hub->show(page);
    hubView->showNormal();
    hubView->requestActivate();
}
void Host::openSettings() {
    if (!settings) {
        settings = new QQuickView();
        settings->setTitle("Casandra · Settings");
        settings->setResizeMode(QQuickView::SizeRootObjectToView);
        settings->setMinimumSize({390, 380});
        settings->resize(QSize(620, 680).boundedTo(settings->screen()->availableSize() - QSize(32, 64)));
        if (!loadView(settings, "qrc:/Settings.qml")) {
            delete settings.data();
            showError("Unable to open settings");
            return;
        }
        settings->installEventFilter(this);
    }
    model.refresh();
    fitEditors();
    settings->showNormal();
    emit editingChanged();
    settings->requestActivate();
}
void Host::workspaceMenu() {
    auto menu = new QMenu;
    menu->setAttribute(Qt::WA_DeleteOnClose);
    connect(menu, &QMenu::aboutToHide, menu, &QObject::deleteLater);
    const auto current = model.current();
    for (const auto &id : model.actions()) {
        if (id == "DynamicDesktopsRemove" || (!isPanel && id.startsWith("Window Quick Tile")))
            continue;
        auto label = id;
        label.replace("DynamicDesktops", "").replace("Window Quick Tile", "Tile");
        menu->addAction(label, this, [this, id, current] { model.perform(id, current); });
    }
    if (!menu->actions().isEmpty())
        menu->addSeparator();
    menu->addAction("Workspace settings", this, [this] { section("workspaces"); });
    menu->popup(QCursor::pos());
}
void Host::section(QString filter) {
    openSettings();
    if (settings)
        settings->rootObject()->setProperty("filter", filter);
}
void Host::windowAction(QString id, QString op, QString target) {
    if (op == "move") {
        bool known = false;
        for (auto row : model.list())
            if (row.toMap()["id"] == target)
                known = true;
        if (!known) {
            showError("Desktop is no longer available");
            return;
        }
    }
    if (!feed.act(id, op, target))
        showError("Window action unavailable. Use Plasma tasks or Grid.");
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
    static const QMap<QString, QString> pages{{"accounts.open", "github"},
                                              {"communications.open", "events"},
                                              {"projects.open", "projects"},
                                              {"study.open", "timer"}};
    if (pages.contains(id)) {
        if (snapshot["readOnly"].toBool())
            return "error: unavailable in recovery";
        openHub(pages[id]);
        return hubView ? "opened" : "error: hub unavailable";
    }
    if (id == "widgets.open" || id == "providers.open") {
        if (snapshot["readOnly"].toBool())
            return "error: unavailable in recovery";
        section(id == "widgets.open" ? "desktop widgets" : "launcher providers");
        return settings ? "opened" : "error: settings unavailable";
    }
    if (id == "dashboard.toggle") return drawer.toggle();
    if (id == "launcher.toggle" || id == "controls.toggle" || id == "notifications.toggle")
        return drawer.toggle(id.section('.', 0, 0));
    if (id == "media.toggle") return drawer.toggle("media");
    if (id.startsWith("media.")) return players.control(id.mid(6));
    if (id == "settings.open") {
        openSettings();
        return settings ? "opened" : "error: settings unavailable";
    }
    if (id == "motion.open") {
        section("motion");
        return settings ? "opened" : "error: settings unavailable";
    }
    if (id == "motion.toggle") {
        paused = !paused;
        emit motionChanged();
        return paused ? "motion paused" : "motion preference restored";
    }
    if (id == "workspaces.open") {
        section("workspaces");
        return settings ? "opened" : "error: settings unavailable";
    }
    if (id.startsWith("wallpaper."))
        return wall.dispatch(id);
    if (id == "dock.toggle") {
        return tasks.toggle() ? "toggled" : "error: dock disabled";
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

void Host::chooseControl(QString id) {
    if (!QStringList{"audio", "network", "bluetooth", "display", "power", "privacy"}.contains(id))
        return;
    control = id;
    updateConsumers();
    emit controlChanged();
}
void Host::syncPlayback() {
    auto prefs = viewState["config"].toMap()["services"].toMap();
    const auto disabled = prefs["disabled"].toStringList();
    const auto page = drawer.opened() && !viewState["readOnly"].toBool() ? drawer.page() : QString();
    auto track = page == "media" ? players.current() : QVariantMap();
    cover.select(disabled.contains("art") ? QVariantMap{} : track,
                 prefs["remote_art"].toBool() && savedServices["remote_art"].toBool(),
                 prefs["lyrics"].toBool() && savedServices["lyrics"].toBool());
    const bool capture = inbox.unlocked() && !disabled.contains("audio") &&
                         track["PlaybackStatus"] == "Playing" &&
                         prefs["spectrum"] == savedServices["spectrum"];
    audio.configure(page == "controls" && control == "audio",
                    capture ? prefs["spectrum"].toString() : "off");
}
void Host::chooseLayout(QString name) {
    if (snapshot["dirty"].toBool() || pending || snapshot["readOnly"].toBool())
        return;
    auto config = viewState["config"].toMap();
    auto studio = config["studio"].toMap();
    if (studio["selected"] == name)
        return;
    studio["selected"] = name;
    config["studio"] = studio;
    preview(config);
    if (snapshot["dirty"].toBool())
        save();
}
void Host::favorite(QString id) {
    if (snapshot["dirty"].toBool() || pending || snapshot["readOnly"].toBool()) {
        showError("Finish editing settings first.");
        return;
    }
    auto config = viewState["config"].toMap();
    auto services = config["services"].toMap();
    auto pins = services["favorites"].toStringList();
    if (!pins.removeAll(id))
        pins.append(id);
    services["favorites"] = pins;
    config["services"] = services;
    preview(config);
    if (snapshot["dirty"].toBool())
        save();
}
