#pragma once
#include <QDBusMessage>
#include <QFutureWatcher>
#include <QProcess>
#include <QTimer>
#include <atomic>
#include <functional>
#include <memory>

struct ServiceResult {
    QVariantList rows;
    QList<std::function<bool(int)>> commands;
    QString error;
};
class Services final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
  public:
    Services();
    ~Services() override;
    void select(QString page, QVariantMap prefs);
    QVariantList rows() const { return state.rows; }
    QString status() const { return message; }
    bool busy() const { return performing; }
    Q_INVOKABLE void run(int command, int value = 0);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void native(QString id);
    static QVariantList indicators(const QMap<int, QVariantMap> &nodes);
  signals:
    void changed();
    void handoff();
  private slots:
    void dirty();
    void portalResponse(uint status, QVariantMap results, const QDBusMessage &message);

  private:
    void watch(bool attach);
    void perform(std::function<bool(int)> command = {}, int value = 0);
    void privacy();
    void screenshot();
    void report(QString text);
    void readGraph();
    QMap<int, QVariantMap> graph;
    QByteArray input;
    QProcess *pipe = nullptr;
    int depth = 0, offset = 0;
    bool quoted = false, escaped = false;
    QString current, message, portal;
    QTimer timer, portalTimeout;
    QVariantMap settings;
    bool fresh = true, performing = false, repeat = false, running = false;
    ServiceResult state;
    std::shared_ptr<std::atomic_bool> cancelled;
    QFutureWatcher<ServiceResult> worker;
    quint64 epoch = 0, started = 0;
};
