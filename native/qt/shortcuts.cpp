#include "shortcuts.h"
#include <KGlobalAccel>
#include <KGlobalShortcutInfo>
#include <QDBusConnectionInterface>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
static const QString component = "io.github.casandra.Shell";
static const QStringList allowed = {"widgets.open",    "providers.open",      "settings.open",
                                    "workspaces.open", "dock.toggle",         "wallpaper.open",
                                    "wallpaper.next",  "wallpaper.previous",  "motion.open",
                                    "motion.toggle",   "dashboard.toggle",    "media.toggle",
                                    "launcher.toggle", "controls.toggle",     "notifications.toggle",
                                    "accounts.open",   "communications.open", "projects.open",
                                    "study.open"};
static bool available() {
    auto bus = QDBusConnection::sessionBus();
    return bus.isConnected() && bus.interface()->isServiceRegistered("org.kde.kglobalaccel").value();
}
static QStringList strings(QList<QKeySequence> keys) {
    QStringList out;
    for (const auto &key : keys)
        if (!key.isEmpty())
            out << key.toString(QKeySequence::PortableText);
    return out;
}
Shortcuts::Shortcuts(QObject *parent) : QObject(parent) {}
Shortcuts::~Shortcuts() {
    if (!actions.isEmpty() && available()) {
        for (auto i = actions.begin(); i != actions.end(); ++i)
            if (strings(KGlobalAccel::self()->globalShortcut(component, i.key())) ==
                installed.value(i.key()).toStringList())
                KGlobalAccel::self()->removeAllShortcuts(i.value());
    }
}
QString Shortcuts::capture(int key, int modifiers) const {
    if (key == Qt::Key_unknown || key == Qt::Key_Escape || key == Qt::Key_Shift || key == Qt::Key_Alt ||
        key == Qt::Key_Control || key == Qt::Key_Meta || key == Qt::Key_AltGr)
        return {};
    return QKeySequence(QKeyCombination(Qt::KeyboardModifiers(modifiers), Qt::Key(key)))
        .toString(QKeySequence::PortableText);
}
QVariantMap Shortcuts::current() const { return installed; }
QStringList Shortcuts::nativeKeys(const QString &name) const {
    if (!available())
        return {};
    return strings(KGlobalAccel::self()->globalShortcut("kwin", name));
}
QString Shortcuts::check(const QVariantMap &bindings) { return replace(bindings, false); }
QString Shortcuts::exportKeys(const QVariantMap &bindings) const {
    return QString::fromUtf8(
        QJsonDocument(QJsonObject::fromVariantMap(bindings)).toJson(QJsonDocument::Compact));
}
QVariantMap Shortcuts::importKeys(const QString &text) {
    auto doc = QJsonDocument::fromJson(text.left(4096).toUtf8());
    if (text.size() > 4096 || !doc.isObject())
        return {{"error", "Expected a JSON object"}};
    auto data = doc.object().toVariantMap();
    auto error = check(data);
    if (!error.isEmpty())
        return {{"error", error}};
    return {{"bindings", data}};
}
bool Shortcuts::set(const QString &id, const QStringList &keys) {
    auto accel = KGlobalAccel::self();
    auto action = actions.value(id);
    if (keys.isEmpty()) {
        if (action) {
            accel->removeAllShortcuts(action);
            delete actions.take(id);
        }
    } else {
        if (!action) {
            action = new QAction("Casandra · " + id, this);
            action->setObjectName(id);
            action->setProperty("componentName", component);
            action->setProperty("componentDisplayName", "Casandra");
            actions.insert(id, action);
            connect(action, &QAction::triggered, this, [this, id] { emit triggered(id); });
        }
        QList<QKeySequence> seq;
        for (const auto &text : keys)
            seq << QKeySequence::fromString(text, QKeySequence::PortableText);
        if (!accel->setShortcut(action, seq, KGlobalAccel::NoAutoloading))
            return false;
    }
    return strings(accel->globalShortcut(component, id)) == keys;
}
QString Shortcuts::replace(const QVariantMap &bindings, bool apply) {
    if (bindings.isEmpty() && installed.isEmpty())
        return {};
    QSet<QKeySequence> seen;
    for (auto i = bindings.begin(); i != bindings.end(); ++i) {
        const auto list = i.value().toStringList();
        if (!allowed.contains(i.key()) || list.isEmpty() || list.size() > 2 ||
            !i.value().canConvert<QVariantList>())
            return "Expected one or two shortcuts per owned action";
        for (auto text : list) {
            const auto seq = QKeySequence::fromString(text, QKeySequence::PortableText);
            if (seq.count() != 1 || seq.toString(QKeySequence::PortableText) != text ||
                !(seq[0].keyboardModifiers() &
                  (Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier)) ||
                seq[0].key() == Qt::Key_unknown || seq[0].key() == Qt::Key_Return ||
                seq[0].key() == Qt::Key_Enter || seq[0].key() == Qt::Key_Escape ||
                seq == QKeySequence("Meta+L"))
                return "Use a single Ctrl, Alt or Meta combination. Lock and picker keys are reserved.";
            if (seen.contains(seq))
                return "Duplicate shortcut · " + text;
            seen.insert(seq);
        }
    }
    if (!available())
        return "Global shortcut service unavailable";
    for (auto i = bindings.begin(); i != bindings.end(); ++i) {
        const auto wanted = i.value().toStringList();
        const auto existing = strings(KGlobalAccel::self()->globalShortcut(component, i.key()));
        if (!actions.contains(i.key()) && !existing.isEmpty() && existing != wanted)
            return "Existing Casandra remap. Review KDE shortcuts first.";
        for (const auto &text : wanted) {
            const auto seq = QKeySequence::fromString(text);
            for (auto type : {KGlobalAccel::Equal, KGlobalAccel::Shadows, KGlobalAccel::Shadowed})
                for (const auto &other : KGlobalAccel::globalShortcutsByKey(seq, type))
                    if (other.componentUniqueName() != component || other.uniqueName() != i.key())
                        return text + " is assigned to " + other.componentUniqueName() + " · " +
                               other.uniqueName();
            if (!existing.contains(text) && !KGlobalAccel::isGlobalShortcutAvailable(seq))
                return "Unavailable shortcut · " + text;
        }
    }
    for (auto i = actions.begin(); i != actions.end(); ++i)
        if (strings(KGlobalAccel::self()->globalShortcut(component, i.key())) !=
            installed.value(i.key()).toStringList())
            return "Bindings changed in KDE. Reload before editing.";
    if (!apply)
        return {};
    auto result = commitChanges(installed, bindings,
                                [this](QString id, QStringList keys) { return set(id, keys); });
    if (result.isEmpty())
        installed = bindings;
    return result;
}
// Roll back in reverse order, including the action that only partially succeeded.
QString Shortcuts::commitChanges(const QVariantMap &installed, const QVariantMap &bindings,
                                 const std::function<bool(QString, QStringList)> &write) {
    QStringList changed;
    for (const auto &id : allowed) {
        if (bindings.value(id).toStringList() == installed.value(id).toStringList())
            continue;
        changed.prepend(id);
        if (!write(id, bindings.value(id).toStringList())) {
            bool restored = true;
            for (const auto &prior : changed)
                restored = write(prior, installed.value(prior).toStringList()) && restored;
            return restored ? "KDE rejected binding. Changes rolled back."
                            : "Shortcut rollback incomplete. Review KDE shortcuts.";
        }
    }
    return {};
}
