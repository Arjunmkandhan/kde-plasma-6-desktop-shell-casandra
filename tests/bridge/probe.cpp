// Throwaway transport benchmark. Blocking calls here are test instrumentation only.
#include <QFileInfo>
#include <QDBusMessage>
#include <QGuiApplication>
#include <QQuickView>
#include <QQuickItem>
#include <QProcess>
#include <QElapsedTimer>
#include <QTimer>
#include <QFile>
#include <QDBusConnection>
#include <QDBusReply>
#include <QDBusVariant>
#include <QDateTime>
#include <LayerShellQt/Window>
#include <LayerShellQt/Shell>
extern "C" quint64 clock_sample(quint64);
int pss(qint64 pid) {
    QFile file(QString("/proc/%1/smaps_rollup").arg(pid));
    if (!file.open(QIODevice::ReadOnly)) return -1;
    for (auto line : file.readAll().split('\n'))
        if (line.startsWith("Pss:")) return line.simplified().split(' ').value(1).toInt();
    return -1;
}
int main(int argc, char **argv) {
    QElapsedTimer startup;
    startup.start();
    bool panel = qEnvironmentVariableIsSet("PROBE_PANEL");
    if (panel) LayerShellQt::Shell::useLayerShell();
    QGuiApplication app(argc, argv);
    QProcess service;
    if (argc == 2) {
        service.start(argv[1], {});
        if (!service.waitForStarted()) return 2;
    }
    QQuickView ui;
    if (panel) {
        auto w = LayerShellQt::Window::get(&ui);
        w->setAnchors(LayerShellQt::Window::AnchorTop);
        w->setExclusiveZone(48);
        w->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
    }
    QString desk = "unavailable";
    if (qEnvironmentVariableIsSet("DBUS_SESSION_BUS_ADDRESS")) {
        auto m = QDBusMessage::createMethodCall("org.kde.KWin", "/VirtualDesktopManager",
            "org.freedesktop.DBus.Properties", "Get");
        m << "org.kde.KWin.VirtualDesktopManager" << "current";
        QDBusReply<QDBusVariant> r = QDBusConnection::sessionBus().call(m);
        if (r.isValid()) desk = r.value().variant().toString();
    }
    ui.setSource(QUrl::fromLocalFile(QFileInfo("tests/bridge/Probe.qml").absoluteFilePath()));
    if (!ui.rootObject()) return 3;
    ui.rootObject()->setProperty("desktop",desk);
    if (qEnvironmentVariableIsSet("PROBE_MAX")) ui.showMaximized();
    else ui.show();
    auto ready = startup.elapsed();
    QTimer::singleShot(panel ? 30000 : 450,&app,[&] {
        QElapsedTimer t;
        t.start();
        for (quint64 i=0;i<1000;++i) {
            quint64 reply;
            if (argc==2) {
                service.write(reinterpret_cast<const char*>(&i),8);
                if (!service.waitForReadyRead(2000) ||
                    service.read(reinterpret_cast<char*>(&reply),8)!=8) qFatal("pipe");
            } else reply = clock_sample(i);
            if ((reply >> 32)!=i) qFatal("sequence");
            ui.rootObject()->setProperty("seconds",int(reply & 0xffffffff));
            ui.rootObject()->setProperty("row",int(i%100));
        }
        auto us=t.nsecsElapsed()/1000;
        qInfo() << "client" << ui.size() << "active" << ui.isActive();
        qInfo("show_ms=%lld burst_us=%lld pss_kib=%d child_kib=%d desktop=%d",
              ready,us,pss(app.applicationPid()),argc==2?pss(service.processId()):0,desk!="unavailable");
        service.closeWriteChannel();
        if (argc==2) service.waitForFinished();
        app.quit();
    });
    return app.exec();
}
