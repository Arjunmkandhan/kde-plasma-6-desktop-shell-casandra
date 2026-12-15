#include "windows.h"
#include <QGuiApplication>
#include <QScreen>
#include <algorithm>
#ifdef CASANDRA_WINDOWS
#include <QtGui/qguiapplication_platform.h>
#include <QtGui/qscreen_platform.h>
#include <wayland-client.h>
#include "plasma-window.h"
static QString outputLabel(QScreen *screen) {
    auto screens = qGuiApp->screens();
    const auto name = screen->name();
    if (!name.isEmpty() &&
        std::count_if(screens.begin(), screens.end(), [&](auto s) { return s->name() == name; }) == 1)
        return name;
    return QString("Output %1").arg(screens.indexOf(screen) + 1);
}
using Manager = org_kde_plasma_window_management;
using Handle = org_kde_plasma_window;
#define FLAG(name) ORG_KDE_PLASMA_WINDOW_MANAGEMENT_STATE_##name
struct WindowFeed::Impl {
    struct Item {
        Impl *owner;
        Handle *handle;
        QString id, app, title, icon, resource, joining, leaving;
        QStringList desks;
        uint32_t flags = 0, pid = 0;
        QRect geometry;
        bool ready = false;
        ~Item() { org_kde_plasma_window_destroy(handle); }
        bool has(uint32_t flag) const { return flags & flag; }
        void update() {
            if (ready)
                owner->publish();
        }
        QVariantMap view() const {
            QString output;
            int best = 0;
            for (auto s : qGuiApp->screens()) {
                const auto overlap = s->geometry().intersected(geometry);
                int area = overlap.width() * overlap.height();
                if (area > best) {
                    best = area;
                    output = outputLabel(s);
                }
            }
            return {{"id", id},
                    {"app", app.isEmpty() ? resource : app},
                    {"title", title},
                    {"icon", icon},
                    {"desks", desks},
                    {"output", output},
                    {"active", has(FLAG(ACTIVE))},
                    {"sticky", has(FLAG(ON_ALL_DESKTOPS))},
                    {"attention", has(FLAG(DEMANDS_ATTENTION))},
                    {"minimized", has(FLAG(MINIMIZED))},
                    {"maximized", has(FLAG(MAXIMIZED))},
                    {"fullscreen", has(FLAG(FULLSCREEN))},
                    {"canMinimize", has(FLAG(MINIMIZABLE))},
                    {"canMaximize", has(FLAG(MAXIMIZABLE))},
                    {"canClose", has(FLAG(CLOSEABLE))},
                    {"canMove", has(FLAG(VIRTUAL_DESKTOP_CHANGEABLE)) && !has(FLAG(ON_ALL_DESKTOPS)) &&
                                    desks.size() == 1},
                    {"canSend", wl_proxy_get_version(reinterpret_cast<wl_proxy *>(handle)) >= 15}};
        }
    };
    WindowFeed *feed;
    wl_registry *registry = nullptr;
    Manager *manager = nullptr;
    uint32_t global = 0;
    QMap<QString, Item *> items;
    void publish() {
        if (!feed->flush.isActive())
            feed->flush.start(8);
    }
    void clear() {
        qDeleteAll(items);
        items.clear();
        if (manager)
            org_kde_plasma_window_management_destroy(manager);
        manager = nullptr;
        global = 0;
    }
    ~Impl() {
        clear();
        if (registry)
            wl_registry_destroy(registry);
    }
    static Item *item(void *p) { return static_cast<Item *>(p); }
    static void mapped(void *p, Manager *m, uint32_t, const char *uuid) {
        auto self = static_cast<Impl *>(p);
        const auto id = QString::fromUtf8(uuid);
        if (id.isEmpty() || self->items.contains(id))
            return;
        auto it = new Item{self, org_kde_plasma_window_management_get_window_by_uuid(m, uuid), id};
        self->items.insert(id, it);
        // Bind through v16. Ignore unrelated events, including deprecated numeric IDs.
        static const auto listener = [] {
            org_kde_plasma_window_listener l{};
            l.title_changed = [](void *p, Handle *, const char *s) {
                item(p)->title = QString::fromUtf8(s).left(256);
                item(p)->update();
            };
            l.app_id_changed = [](void *p, Handle *, const char *s) {
                item(p)->app = QString::fromUtf8(s).left(256);
                item(p)->update();
            };
            l.state_changed = [](void *p, Handle *, uint32_t flags) {
                item(p)->flags = flags;
                item(p)->update();
            };
            l.virtual_desktop_changed = [](void *, Handle *, int32_t) {};
            l.themed_icon_name_changed = [](void *p, Handle *, const char *s) {
                item(p)->icon = QString::fromUtf8(s).left(160);
                item(p)->update();
            };
            l.unmapped = [](void *p, Handle *) {
                auto it = item(p);
                it->owner->items.remove(it->id);
                it->owner->publish();
                delete it;
            };
            l.initial_state = [](void *p, Handle *) {
                item(p)->ready = true;
                item(p)->update();
            };
            l.parent_window = [](void *, Handle *, Handle *) {};
            l.geometry = [](void *p, Handle *, int32_t x, int32_t y, uint32_t w, uint32_t h) {
                item(p)->geometry = QRect(x, y, w, h);
                item(p)->update();
            };
            l.icon_changed = [](void *, Handle *) {};
            l.pid_changed = [](void *p, Handle *, uint32_t pid) {
                item(p)->pid = pid;
                item(p)->update();
            };
            l.virtual_desktop_entered = [](void *p, Handle *h, const char *s) {
                auto it = item(p);
                QString id = QString::fromUtf8(s);
                if (!it->desks.contains(id))
                    it->desks << id;
                // Only leave the source after KWin has confirmed entry to the destination.
                if (it->joining == id && it->desks.size() == 2 && it->desks.contains(it->leaving)) {
                    org_kde_plasma_window_request_leave_virtual_desktop(
                        h, it->leaving.toUtf8().constData());
                }
                it->joining.clear();
                it->leaving.clear();
                it->update();
            };
            l.virtual_desktop_left = [](void *p, Handle *, const char *s) {
                item(p)->desks.removeAll(QString::fromUtf8(s));
                item(p)->update();
            };
            l.application_menu = [](void *, Handle *, const char *, const char *) {};
            l.activity_entered = [](void *, Handle *, const char *) {};
            l.activity_left = [](void *, Handle *, const char *) {};
            l.resource_name_changed = [](void *p, Handle *, const char *s) {
                item(p)->resource = QString::fromUtf8(s).left(192);
                item(p)->update();
            };
            return l;
        }();
        org_kde_plasma_window_add_listener(it->handle, &listener, it);
    }
    explicit Impl(WindowFeed *feed) : feed(feed) {
        auto app = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
        if (!app || !app->display())
            return;
        registry = wl_display_get_registry(app->display());
        static const wl_registry_listener l = {
            [](void *p, wl_registry *r, uint32_t name, const char *interface, uint32_t version) {
                auto self = static_cast<Impl *>(p);
                if (self->manager || version < 13 ||
                    qstrcmp(interface, org_kde_plasma_window_management_interface.name) != 0)
                    return;
                self->manager = static_cast<Manager *>(wl_registry_bind(
                    r, name, &org_kde_plasma_window_management_interface, qMin(version, 16u)));
                self->global = name;
                static const org_kde_plasma_window_management_listener events = {
                    [](void *, Manager *, uint32_t) {}, [](void *, Manager *, uint32_t) {},
                    [](void *, Manager *, wl_array *) {}, [](void *, Manager *, const char *) {},
                    mapped};
                org_kde_plasma_window_management_add_listener(self->manager, &events, self);
                self->publish();
            },
            [](void *p, wl_registry *, uint32_t name) {
                auto self = static_cast<Impl *>(p);
                if (self->global == name) {
                    self->clear();
                    self->publish();
                }
            }};
        wl_registry_add_listener(registry, &l, this);
    }
};
#else
struct WindowFeed::Impl {};
#endif
WindowFeed::WindowFeed(QObject *parent) : QObject(parent) {
    flush.setSingleShot(true);
    auto rescan = [this] {
        if (available())
            flush.start(8);
    };
    auto watch = [this, rescan](QScreen *screen) {
        connect(screen, &QScreen::geometryChanged, this, rescan);
        rescan();
    };
    for (auto s : qGuiApp->screens())
        watch(s);
    connect(qGuiApp, &QGuiApplication::screenAdded, this, watch);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, rescan);
    connect(&flush, &QTimer::timeout, this, [this] {
        QVariantList next;
#ifdef CASANDRA_WINDOWS
        if (impl)
            for (auto it : impl->items)
                if (it->ready && !it->has(FLAG(SKIPTASKBAR)) &&
                    it->pid != QCoreApplication::applicationPid())
                    next << it->view();
#endif
        auto screens = outputs();
        if (next != rows || lastAvailable != available() || lastScreens != screens) {
            rows = std::move(next);
            lastAvailable = available();
            lastScreens = screens;
            emit changed();
        }
    });
}
WindowFeed::~WindowFeed() = default;
QStringList WindowFeed::outputs() const {
    QStringList out;
#ifdef CASANDRA_WINDOWS
    for (auto s : qGuiApp->screens())
        out << outputLabel(s);
#endif
    return out;
}
bool WindowFeed::available() const {
#ifdef CASANDRA_WINDOWS
    return impl && impl->manager;
#else
    return false;
#endif
}
void WindowFeed::enable(bool on) {
    if (on == bool(impl))
        return;
#ifdef CASANDRA_WINDOWS
    if (on)
        impl = std::make_unique<Impl>(this);
    else {
        flush.stop();
        impl.reset();
        rows.clear();
        lastAvailable = false;
        emit changed();
    }
#endif
}
bool WindowFeed::act(const QString &id, const QString &op, const QString &target) {
#ifdef CASANDRA_WINDOWS
    auto it = impl ? impl->items.value(id) : nullptr;
    if (!it || !it->ready || it->has(FLAG(SKIPTASKBAR)))
        return false;
    auto h = it->handle;
    if (op == "focus")
        org_kde_plasma_window_set_state(h, FLAG(ACTIVE), FLAG(ACTIVE));
    else if (op == "minimize" && it->has(FLAG(MINIMIZABLE)))
        org_kde_plasma_window_set_state(h, FLAG(MINIMIZED),
                                        it->has(FLAG(MINIMIZED)) ? 0 : FLAG(MINIMIZED));
    else if (op == "maximize" && it->has(FLAG(MAXIMIZABLE)))
        org_kde_plasma_window_set_state(h, FLAG(MAXIMIZED),
                                        it->has(FLAG(MAXIMIZED)) ? 0 : FLAG(MAXIMIZED));
    else if (op == "close" && it->has(FLAG(CLOSEABLE)))
        org_kde_plasma_window_close(h);
    else if (op == "move" && it->view()["canMove"].toBool() && !target.isEmpty() &&
             !it->desks.contains(target) && it->joining.isEmpty()) {
        it->leaving = it->desks.first();
        it->joining = target;
        org_kde_plasma_window_request_enter_virtual_desktop(h, target.toUtf8().constData());
        QTimer::singleShot(2000, this, [this, id, target] {
            if (auto live = impl ? impl->items.value(id) : nullptr; live && live->joining == target) {
                live->leaving.clear();
                live->joining.clear();
            }
        });
    } else if (op == "output" && it->view()["canSend"].toBool() && outputs().count(target) == 1) {
        for (auto screen : qGuiApp->screens())
            if (outputLabel(screen) == target) {
                auto native = screen->nativeInterface<QNativeInterface::QWaylandScreen>();
                if (!native || !native->output())
                    return false;
                org_kde_plasma_window_send_to_output(h, native->output());
                return true;
            }
        return false;
    } else
        return false;
    return true;
#else
    return false;
#endif
}
