#include "host.h"
#include <QJsonArray>

QVariantMap Picker::inspect() const { return request({{"op","picker"}}).toVariantMap(); }
QString Picker::profile(QString id) {
    if (id.trimmed().isEmpty())
        return "error: enter a profile ID";
    return dispatch("wallpaper.open", id.trimmed());
}

QString Picker::dispatch(QString id, QString profile) {
    if (busy())
        return "error: SKWD command in progress";
    QJsonObject query{{"op", "picker"}, {"id", id}};
    if (!profile.isNull())
        query["profile"] = profile;
    const auto plan = request(query);
    if (plan.contains("error"))
        return "error: " + plan["error"].toString();
    const auto program = plan["program"].toString();
    const auto args = plan["args"].toVariant().toStringList();
    if (plan["control"].toBool()) {
        run(program, args, true);
        return "queued";
    }
    // The running picker may toggle. Dispatch cannot establish a wallpaper change.
    if (!QProcess::startDetached(program, args))
        return "error: could not start SKWD-Wall Custom";
    finish("Launch request sent to SKWD.");
    return "dispatched";
}

void Picker::reset() { finish({}); }
void Picker::finish(QString result) {
    if (worker) {
        worker->disconnect(this);
        if (worker->state() != QProcess::NotRunning)
            worker->kill();
        worker->deleteLater();
        worker = nullptr;
    }
    message = result;
    emit changed();
}

// Verify the companion for each explicit command, never on startup or discovery.
void Picker::run(QString program, QStringList args, bool probe) {
    auto child = new QProcess(this);
    worker = child;
    connect(child, &QProcess::readyReadStandardOutput, this, [this, child] {
        if (child->bytesAvailable() > 128)
            finish("Unexpected SKWD version response.");
    });
    child->setStandardErrorFile(QProcess::nullDevice());
    if (!probe)
        child->setStandardOutputFile(QProcess::nullDevice());
    connect(child, &QProcess::errorOccurred, this, [this](QProcess::ProcessError) {
        finish("SKWD helper failed to run.");
    });
    connect(child, &QProcess::finished, this, [this, child, program, args, probe](int code, QProcess::ExitStatus state) {
        if (state != QProcess::NormalExit || code != 0) {
            finish(probe ? "Cannot verify skwd-helm." : args.first() == "ui" ?
                "Open the custom picker first." : code == 2 ? "No active SKWD playlist." :
                "SKWD playlist unavailable. Check the daemon.");
        } else if (probe) {
            if (child->readAllStandardOutput().trimmed() != "skwd-helm 1.0.0-beta.29") {
                finish("Controls require skwd-helm 1.0.0-beta.29.");
                return;
            }
            child->deleteLater();
            run(program, args, false);
        } else {
            finish(args.first() == "ui" ? "Settings toggle sent to the running picker." :
                                          "SKWD accepted the playlist step.");
        }
    });
    QTimer::singleShot(2500, child, [this,child] {
        if (worker == child)
            finish("SKWD command timed out. Check the picker.");
    });
    message = probe ? "Checking SKWD version…" : "Waiting for SKWD…";
    child->start(program, probe ? QStringList{"--version"} : args);
    emit changed();
}
