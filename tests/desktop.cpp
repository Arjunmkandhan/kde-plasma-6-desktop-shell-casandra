#include "desktops.h"
#include "host.h"
#include "shortcuts.h"
#include <QApplication>
#include <QTest>
#include <QDBusReply>
#include <KGlobalAccel>
#define CHECK(condition)                                                                                \
    do {                                                                                                \
        if (!(condition)) {                                                                             \
            qCritical() << "failed" << #condition << __LINE__ << d.status() << d.actions();             \
            return 1;                                                                                   \
        }                                                                                               \
    } while (false)
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    Desktops d;
    CHECK(qEnvironmentVariable("WAYLAND_DISPLAY") == "test-casandra");
    CHECK(qEnvironmentVariable("XDG_RUNTIME_DIR") == qEnvironmentVariable("HOME") + "/run");
    d.enable(true);
    CHECK(QTest::qWaitFor(
        [&] { return d.list().size() == 1 && d.actions().contains("DynamicDesktopsCreate"); }, 8000));
    auto first = d.current();
    auto rename = QDBusMessage::createMethodCall("org.kde.KWin", "/VirtualDesktopManager",
                                                 "org.kde.KWin.VirtualDesktopManager", "setDesktopName");
    rename << first << QString("Workspace test");
    CHECK(QDBusConnection::sessionBus().call(rename).type() == QDBusMessage::ReplyMessage);
    CHECK(QTest::qWaitFor(
        [&] { return !d.list().isEmpty() && d.list().first().toMap()["name"] == "Workspace test"; }));
    d.enable(false);
    CHECK(d.list().isEmpty());
    d.enable(true);
    CHECK(QTest::qWaitFor(
        [&] { return d.current() == first && d.actions().contains("DynamicDesktopsNext"); }));
    qInfo() << "Rename and resubscribe passed";
    auto perform = [&](QString op, QString id) {
        d.perform(op, id);
        return QTest::qWaitFor([&] { return !d.busy(); }, 8000) && d.status().isEmpty();
    };
    d.perform("DynamicDesktopsRemove", "stale");
    CHECK(!d.busy() && !d.status().isEmpty() && d.current() == first);
    for (int i = 0; i < (argc > 1 ? 50 : 1); ++i) {
        CHECK(perform("DynamicDesktopsCreate", first));
        auto second = d.current();
        CHECK(second != first && d.list().size() == 2);
        CHECK(perform("DynamicDesktopsPrevious", second) && d.current() == first);
        CHECK(perform("DynamicDesktopsNext", first) && d.current() == second);
        CHECK(perform("switch", first) && d.current() == first);
        CHECK(perform("switch", second) && d.current() == second);
        // Test-only native owner invocation in the disposable session.
        auto msg = QDBusMessage::createMethodCall("org.kde.kglobalaccel", "/component/kwin",
                                                  "org.kde.kglobalaccel.Component", "invokeShortcut");
        msg << QString("DynamicDesktopsRemove");
        CHECK(QDBusConnection::sessionBus().call(msg).type() == QDBusMessage::ReplyMessage);
        CHECK(QTest::qWaitFor([&] { return d.current() == first && d.list().size() == 1; }, 5000));
        if (i % 10 == 0)
            qInfo() << "Owner cycle" << i + 1;
    }
    qInfo() << "Desktop delegation passed";
    Shortcuts shortcuts;
    QVariantMap binding{{"settings.open", QStringList{"Meta+Ctrl+F8", "Meta+Ctrl+F9"}}};
    auto result = shortcuts.replace(binding, true);
    if (!result.isEmpty())
        qWarning() << result;
    CHECK(result.isEmpty());
    auto keys = shortcuts.nativeKeys("DynamicDesktopsNext");
    CHECK(!keys.isEmpty());
    auto bad = binding;
    bad["dock.toggle"] = QStringList{"Meta+Ctrl+F10", keys.first()};
    CHECK(!shortcuts.replace(bad, true).isEmpty());
    CHECK(shortcuts.current() == binding);
    auto applied = binding;
    auto planned = binding;
    planned["settings.open"] = QStringList{"Meta+F1"};
    planned["dock.toggle"] = QStringList{"Meta+F2"};
    bool failed = false;
    const auto error = Shortcuts::commitChanges(binding, planned, [&](QString id, QStringList keys) {
        if (keys.isEmpty())
            applied.remove(id);
        else
            applied[id] = keys;
        if (!failed && id == "dock.toggle") {
            failed = true;
            return false;
        }
        return true;
    });
    CHECK(failed && !error.isEmpty() && applied == binding);
    CHECK(shortcuts.importKeys(shortcuts.exportKeys(binding)).contains("bindings"));
    CHECK(!shortcuts.check({{"settings.open", QStringList{"Meta+Shift+Return"}}}).isEmpty());
    for (int n = 0; n < (argc > 1 ? 100 : 2); ++n) {
        binding["settings.open"] = QStringList{n % 2 ? "Meta+Ctrl+F8" : "Meta+Ctrl+F9"};
        CHECK(shortcuts.replace(binding, true).isEmpty());
    }
    CHECK(shortcuts.replace({}, true).isEmpty());
    CHECK(shortcuts.nativeKeys("DynamicDesktopsNext") == keys);
    for (int i = 0; i < 500; i++)
        CHECK(request({{"op", "action"}, {"id", "dock.toggle"}}).contains("action"));
    qInfo() << "Shortcut registration passed";
    d.enable(false);
    CHECK(d.list().isEmpty());
    return 0;
}
