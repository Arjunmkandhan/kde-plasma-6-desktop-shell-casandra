#include "host.h"
#include <QJsonArray>
#include <QApplication>
#include <QLibraryInfo>
#include <QTranslator>
#include <QDBusConnection>
#include <QDBusReply>
#include <QDBusMessage>
#include <QDir>
#include <QLockFile>
#include <QStandardPaths>
#include <QTextStream>
#include <unistd.h>

static int command(const QStringList &args) {
    QTextStream out(stdout);
    if (args == QStringList{"check-config"}) {
        const auto root = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
        if (root.isEmpty())
            return 1;
        const auto result = request({{"op", "init"}, {"safe", false},
                                     {"path", root + "/casandra/config.toml"}});
        if (!result.contains("config") || result["readOnly"].toBool()) {
            out << "Profile rejected. Original preserved. Check safe-mode before upgrading." << Qt::endl;
            return 1;
        }
        out << "Profile accepted" << Qt::endl;
        return 0;
    }
    if (args == QStringList{"actions"}) {
        for (auto id : request({{"op", "actions"}})["actions"].toArray())
            out << id.toString() << Qt::endl;
        return 0;
    }
    if (args == QStringList{"--help"} || args == QStringList{"help"}) {
        out << "casandra [preview | panel | safe-mode | settings | status | disable | diagnose | "
               "check-config | actions | action ID]\n";
        return 0;
    }
    if (args == QStringList{"diagnose"}) {
        out << "Qt " << qVersion() << "\nSession bus "
            << (QDBusConnection::sessionBus().isConnected() ? "available" : "unavailable")
            << "\nSession " << qEnvironmentVariable("XDG_SESSION_TYPE", "unknown") << "\n";
#ifdef CASANDRA_TRAY
        out << "SNI support built\n";
#else
        out << "Native tray only\n";
#endif
        return 0;
    }
    const QMap<QString, QString> aliases = {
        {"settings", "settings.open"}, {"status", "shell.status"}, {"disable", "shell.disable"}};
    QString id;
    if (args.size() == 1)
        id = aliases.value(args.first());
    if (args.size() == 2 && args.first() == "action")
        id = args.last();
    if (!request({{"op", "action"}, {"id", id}}).contains("action")) {
        out << "Unknown action or arguments. See casandra help.\n";
        return 2;
    }
    auto msg = QDBusMessage::createMethodCall(service, "/Shell", service, "Invoke");
    msg.setAutoStartService(false);
    msg << id;
    QDBusReply<QString> reply = QDBusConnection::sessionBus().call(msg, QDBus::Block, 2000);
    if (!reply.isValid()) {
        out << "Casandra is not responding on the session bus.\n";
        return 1;
    }
    out << reply.value() << Qt::endl;
    return reply.value().startsWith("error") ? 1 : 0;
}
int main(int argc, char **argv) {
    QStringList args;
    for (int i = 1; i < argc; i++)
        args << QString::fromLocal8Bit(argv[i]);
    if (args.isEmpty())
        args << "preview";
    bool panel = args == QStringList{"panel"};
    bool safe = args == QStringList{"safe-mode"};
    if (!panel && !safe && args != QStringList{"preview"}) {
        QCoreApplication cli(argc, argv);
        return command(args);
    }
    if (geteuid() == 0) {
        qCritical("Refusing to start a root desktop session.");
        return 2;
    }
    QApplication app(argc, argv);
    QTranslator qtMessages, shellMessages;
    const QLocale locale;
    if (qtMessages.load(locale, "qtbase", "_", QLibraryInfo::path(QLibraryInfo::TranslationsPath)))
        app.installTranslator(&qtMessages);
    const auto locales = app.applicationDirPath() + "/../share/casandra/translations";
    if (shellMessages.load(locale, "casandra", "_", locales))
        app.installTranslator(&shellMessages);
    app.setLayoutDirection(locale.textDirection());
    app.setDesktopFileName("io.github.casandra.Shell");
    app.setApplicationName("Casandra");
    app.setQuitOnLastWindowClosed(false);
    if (panel &&
        (!app.platformName().startsWith("wayland") || qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY"))) {
        qCritical("Panel mode requires Wayland. Use preview.");
        return 2;
    }
    auto runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtime.isEmpty())
        return 1;
    QLockFile lock(runtime + "/casandra.lock");
    lock.setStaleLockTime(0);
    if (!lock.tryLock()) {
        qCritical("Cannot acquire Casandra lock. Check casandra status.");
        return 1;
    }
    auto bus = QDBusConnection::sessionBus();
    if (panel && !bus.isConnected()) {
        qCritical("Panel requires a session bus for recovery.");
        return 1;
    }
    if (bus.isConnected() && !bus.registerService(service)) {
        qCritical("Casandra already active.");
        return 1;
    }
    auto root = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    if (root.isEmpty())
        return 1;
    auto initial = request({{"op", "init"}, {"path", root + "/casandra/config.toml"}, {"safe", safe}});
    if (!initial.contains("config")) {
        qCritical("Could not initialize configuration.");
        return 1;
    }
    Host host(panel, initial);
    if (bus.isConnected() &&
        !bus.registerObject("/Shell", &host, QDBusConnection::ExportScriptableSlots))
        return 1;
    if (!host.start())
        return 1;
    return app.exec();
}
