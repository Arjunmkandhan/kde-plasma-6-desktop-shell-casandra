#include "dashboard.h"
#include <QDir>
#include <QEvent>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QScreen>
#include <QSysInfo>
#include <QTimeZone>
#include <time.h>

Dashboard::~Dashboard() {
    if (view) {
        view->disconnect(this);
        delete view.data();
    }
}

Dashboard::Dashboard(QQuickView *bar) : origin(bar) {
    timer.setSingleShot(true);
    timer.setTimerType(Qt::PreciseTimer);
    connect(&timer, &QTimer::timeout, this, &Dashboard::tick);
    connect(bar, &QWindow::screenChanged, this, [this](QScreen *screen) {
        dismiss();
        if (!view || !screen)
            return;
        view->setScreen(screen);
        connect(screen, &QScreen::availableGeometryChanged, this, &Dashboard::arrange,
                Qt::UniqueConnection);
    });
}

void Dashboard::configure(const QVariantMap &options, QString side, bool showSeconds, bool media) {
    layout = options;
    edge = options["placement"] == "auto" ? side : options["placement"].toString();
    seconds = showSeconds;
    allowMedia = media;
    if (!opened())
        return;
    if (!layout["enabled"].toBool()) {
        dismiss();
        return;
    }
    if ((!allowMedia && current == "media") || !layout["tabs"].toStringList().contains(current))
        select("home");
    arrange();
    tick();
}

QRect Dashboard::bounds(QRect screen, QRect bar, QString side, QSize preferred) {
    const QRect area = screen.adjusted(8, 8, -8, -8);
    auto size = preferred.boundedTo(area.size());
    QRect box(QPoint(), size);
    box.moveCenter(bar.center());
    if (side == "top")
        box.moveTop(bar.bottom() + 7);
    if (side == "bottom")
        box.moveBottom(bar.top() - 7);
    if (side == "left")
        box.moveLeft(bar.right() + 7);
    if (side == "right")
        box.moveRight(bar.left() - 7);
    box.moveLeft(qBound(area.left(), box.left(), area.right() - size.width() + 1));
    box.moveTop(qBound(area.top(), box.top(), area.bottom() - size.height() + 1));
    return box;
}
void Dashboard::arrange() {
    if (!view || !origin->screen())
        return;
    const auto screen = origin->screen()->availableGeometry();
    auto anchor = origin->geometry();
    if (layout["placement"] != "auto") {
        anchor = QRect(screen.center(), QSize(1, 1));
        if (edge == "left")
            anchor.moveLeft(screen.left());
        if (edge == "right")
            anchor.moveLeft(screen.right());
        if (edge == "top")
            anchor.moveTop(screen.top());
        if (edge == "bottom")
            anchor.moveTop(screen.bottom());
    }
    view->setGeometry(bounds(screen, anchor, edge, {layout["width"].toInt(), layout["height"].toInt()}));
}

void Dashboard::tick() {
    stamp = QDateTime::currentDateTime();
    struct timespec ts{};
    if (clock_gettime(CLOCK_BOOTTIME, &ts) == 0)
        info["uptime"] = QString("%1 h %2 min").arg(ts.tv_sec / 3600).arg(ts.tv_sec / 60 % 60);
    info["zone"] = stamp.timeZoneAbbreviation();
    emit ticked();
    const int step = seconds ? 1000 : 60000;
    timer.start(step - stamp.toMSecsSinceEpoch() % step + 1);
}

void Dashboard::select(QString id) {
    if (!layout["tabs"].toStringList().contains(id) || (id == "media" && !allowMedia))
        return;
    if (current != id) {
        current = id;
        emit changed();
    }
}

QString Dashboard::toggle(QString requested) {
    if (!layout["enabled"].toBool())
        return "error: dashboard disabled";
    if (!requested.isEmpty() && !layout["tabs"].toStringList().contains(requested))
        return "error: unknown dashboard tab";
    if (requested == "media" && !allowMedia)
        return "error: media disabled";
    if (opened()) {
        if (requested.isEmpty() || requested == current) {
            dismiss();
            return "closed";
        }
        select(requested);
        return "opened";
    }
    auto tabs = layout["tabs"].toStringList();
    if (!allowMedia)
        tabs.removeAll("media");
    current = requested.isEmpty() ? tabs.value(0, "home") : requested;
    previous = QGuiApplication::focusWindow();
    if (!view) {
        // Share the bar's engine, design tokens and action handlers. Only the visible
        // drawer owns a loaded page. The compositor controls final popup placement.
        view = new QQuickView(origin->engine(), nullptr);
        view->QObject::setParent(this);
        view->setTransientParent(origin);
        view->setTitle("Casandra · Dashboard");
        view->setFlags(Qt::Popup | Qt::FramelessWindowHint);
        view->setResizeMode(QQuickView::SizeRootObjectToView);
        view->setColor(Qt::transparent);
        view->installEventFilter(this);
        connect(view, &QWindow::visibleChanged, this, [this](bool visible) {
            if (!visible) {
                timer.stop();
                info.clear();
                if (previous && !QGuiApplication::focusWindow() && previous->isVisible())
                    previous->requestActivate();
                previous.clear();
            }
            emit changed();
        });
    }
    if (auto output = origin->screen()) {
        view->setScreen(output);
        connect(output, &QScreen::availableGeometryChanged, this, &Dashboard::arrange,
                Qt::UniqueConnection);
    }
    info = {{"user", qEnvironmentVariable("USER", QDir::home().dirName())},
            {"system", QSysInfo::prettyProductName()},
            {"desktop", qEnvironmentVariable("XDG_CURRENT_DESKTOP", QGuiApplication::platformName())},
            {"session", qEnvironmentVariable("XDG_SESSION_TYPE", QGuiApplication::platformName())}};
    const auto avatar = QDir::home().filePath(".face.icon");
    if (QFileInfo(avatar).isFile())
        info["avatar"] = QUrl::fromLocalFile(avatar);
    tick();
    arrange();
    if (!view->rootObject())
        view->setSource(QUrl("qrc:/Dashboard.qml"));
    if (!view->rootObject()) {
        timer.stop();
        return "error: dashboard unavailable";
    }
    view->show();
    view->requestActivate();
    return "opened";
}

void Dashboard::dismiss() {
    if (view)
        view->hide();
}

bool Dashboard::eventFilter(QObject *object, QEvent *event) {
    if (object == view && opened() && event->type() == QEvent::KeyPress &&
        static_cast<QKeyEvent *>(event)->key() == Qt::Key_Escape) {
        dismiss();
        return true;
    }
    if (object == view && event->type() == QEvent::WindowDeactivate && opened())
        dismiss();
    return QObject::eventFilter(object, event);
}
