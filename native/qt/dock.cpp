#include <gio/gdesktopappinfo.h>
#include "dock.h"
#include <QIcon>
#include <QtConcurrentRun>
#include <QRegularExpression>
#include <map>
namespace {
QString normalize(QString id) {
    if (id.endsWith(".desktop"))
        id.chop(8);
    static const QRegularExpression safe("^[A-Za-z0-9_+-][A-Za-z0-9._+-]{0,191}$");
    return safe.match(id).hasMatch() ? id : QString();
}
QVariantMap applications() {
    QVariantMap result;
    auto apps = g_app_info_get_all();
    for (auto node = apps; node; node = node->next) {
        auto app = G_APP_INFO(node->data);
        if (!G_IS_DESKTOP_APP_INFO(app) || !g_app_info_should_show(app))
            continue;
        auto info = G_DESKTOP_APP_INFO(app);
        auto id = normalize(QString::fromUtf8(g_app_info_get_id(app)));
        if (id.isEmpty())
            continue;
        QString icon;
        if (auto g = g_app_info_get_icon(app); g && G_IS_THEMED_ICON(g))
            icon = QString::fromUtf8(g_themed_icon_get_names(G_THEMED_ICON(g))[0]);
        QVariantList actions;
        auto list = g_desktop_app_info_list_actions(info);
        for (int i = 0; list && list[i] && i < 32; i++) {
            auto label = g_desktop_app_info_get_action_name(info, list[i]);
            actions << QVariantMap{{"id", QString::fromUtf8(list[i])},
                                   {"name", QString::fromUtf8(label)}};
            g_free(label);
        }
        result[id] = QVariantMap{
            {"id", id},
            {"name", QString::fromUtf8(g_app_info_get_display_name(app))},
            {"icon", icon},
            {"categories", QString::fromUtf8(g_desktop_app_info_get_categories(info)).left(200)},
            {"actions", actions}};
    }
    g_list_free_full(apps, g_object_unref);
    return result;
}
} // namespace
Dock::Dock(QObject *parent) : QObject(parent) {
    connect(&loader, &QFutureWatcher<QVariantMap>::finished, this, [this] {
        if (active) {
            catalog = loader.result();
            message.clear();
            rebuild();
        }
    });
}
void Dock::configure(bool enabled, QStringList next) {
    if (active == enabled && next == pins)
        return;
    active = enabled;
    pins = next;
    show = false;
    if (!active) {
        catalog.clear();
        windows.clear();
        message.clear();
    } else if (!pins.isEmpty() && catalog.isEmpty())
        scan();
    rebuild();
}
void Dock::scan() {
    if (!active || loader.isRunning())
        return;
    message = "Reading installed applications…";
    emit changed();
    loader.setFuture(QtConcurrent::run(applications));
}
void Dock::updateWindows(const QVariantList &rows) {
    if (!active || rows == windows)
        return;
    windows = rows;
    if (!windows.isEmpty() && catalog.isEmpty() && message.isEmpty())
        scan();
    rebuild();
}
bool Dock::toggle() {
    if (!active)
        return false;
    show = !show;
    emit changed();
    return true;
}
QVariantList Dock::search(QString text) const {
    QVariantList results;
    if (text.trimmed().isEmpty())
        return results;
    for (auto i = catalog.begin(); i != catalog.end() && results.size() < 10; ++i)
        if (i.key().contains(text, Qt::CaseInsensitive) ||
            i.value().toMap()["name"].toString().contains(text, Qt::CaseInsensitive))
            results << i.value();
    return results;
}
void Dock::rebuild() {
    entries.clear();
    if (!active) {
        emit changed();
        return;
    }
    QMap<QString, QVariantList> groups;
    QStringList order = pins;
    for (const auto &w : windows) {
        const auto row = w.toMap();
        QString id = normalize(row["app"].toString());
        if (id.isEmpty())
            id = "@" + row["id"].toString();
        if (!groups.contains(id) && !pins.contains(id))
            order << id;
        groups[id] << w;
    }
    for (auto id : order) {
        auto info = catalog.value(id).toMap();
        const auto rows = groups.value(id);
        info["launchable"] = !info.isEmpty();
        info["pinned"] = pins.contains(id);
        info["id"] = id;
        info["windows"] = rows;
        bool focused = false, attention = false;
        for (const auto &v : rows) {
            const auto w = v.toMap();
            focused |= w["active"].toBool();
            attention |= w["attention"].toBool();
            if (info["icon"].toString().isEmpty())
                info["icon"] = w["icon"];
            if (info["name"].toString().isEmpty())
                info["name"] = w["title"];
        }
        auto icon = info["icon"].toString();
        if (icon.contains('/') || icon.contains(':'))
            icon.clear();
        info["icon"] = icon;
        if (info["name"].toString().isEmpty())
            info["name"] = id;
        info["active"] = focused;
        info["attention"] = attention;
        entries << info;
    }
    emit changed();
}
bool Dock::launch(QString id, QString action) {
    if (id.isEmpty() || id != normalize(id))
        return false;
    if (id != "io.github.Arjunmkandhan.DynamicDesktops" && (!active || !catalog.contains(id)))
        return false;
    auto info = g_desktop_app_info_new((id + ".desktop").toUtf8().constData());
    bool ok = false;
    if (info && !g_desktop_app_info_get_is_hidden(info)) {
        if (action.isEmpty())
            ok = g_app_info_launch(G_APP_INFO(info), nullptr, nullptr, nullptr);
        else if (auto names = g_desktop_app_info_list_actions(info);
                 names && g_strv_contains(names, action.toUtf8().constData())) {
            g_desktop_app_info_launch_action(info, action.toUtf8().constData(), nullptr);
            ok = true;
        }
    }
    if (info)
        g_object_unref(info);
    message = ok ? "" : "Application or action unavailable. Check its desktop entry.";
    if (ok) {
        recent.removeAll(id);
        recent.prepend(id);
        if (recent.size() > 12)
            recent.removeLast();
    }
    emit changed();
    return ok;
}

bool Dock::hasIcon(const QString &name) const {
    static const QRegularExpression safe("^[A-Za-z0-9_+-][A-Za-z0-9._+-]{0,191}$");
    return safe.match(name).hasMatch() && QIcon::hasThemeIcon(name);
}

QVariantList Dock::find(QString query) const {
    return rank(catalog, query, pins, recent);
}
QVariantList Dock::rank(const QVariantMap &catalog, QString query, const QStringList &favorites,
                        const QStringList &recent) {
    query = query.trimmed().toCaseFolded().left(96);
    // Preserve the old newest-first ordering on equal scores. Visiting IDs in
    // reverse lets us discard ties past the cutoff without allocating a node.
    std::multimap<int, const QVariant *> best;
    for (auto it = catalog.cend(); it != catalog.cbegin();) {
        --it;
        int score = 0;
        if (!query.isEmpty()) {
            const auto entry = it.value().toMap();
            const auto title = entry["name"].toString().toCaseFolded();
            if (title.startsWith(query))
                score = 0;
            else if (title.contains(query))
                score = 5;
            else if (it.key().contains(query, Qt::CaseInsensitive) ||
                     entry["categories"].toString().contains(query, Qt::CaseInsensitive))
                score = 10;
            else {
                int i = 0;
                for (auto ch : title)
                    if (ch == query[i] && ++i == query.size())
                        break;
                if (i != query.size())
                    continue;
                score = 20;
            }
        }
        if (favorites.contains(it.key()))
            score -= 30;
        else if (recent.contains(it.key()))
            score -= 15 - recent.indexOf(it.key());
        if (best.size() == 24) {
            auto worst = std::prev(best.end());
            if (score >= worst->first)
                continue;
            best.erase(worst);
        }
        best.emplace(score, &it.value());
    }
    QVariantList out;
    out.reserve(best.size());
    for (const auto &row : best)
        out.append(*row.second);
    return out;
}
