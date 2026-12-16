#pragma once
#include "accounts.h"
#include "notices.h"
#include <QFutureWatcher>

class Hub final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap data READ data NOTIFY changed)
    Q_PROPERTY(QVariantMap account READ account NOTIFY accountChanged)
    Q_PROPERTY(QString page READ page NOTIFY pageChanged)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed)
    Q_PROPERTY(bool unlocked READ unlocked NOTIFY changed)
  public:
    explicit Hub(QObject *parent = nullptr);
    ~Hub() override;
    QVariantMap data() const { return model; }
    QVariantMap account() const { return accounts.view(); }
    QString page() const { return current; }
    QString status() const { return message; }
    bool busy() const { return writer.isRunning() || reader.isRunning(); }
    QVariantList rows() const { return list; }
    bool unlocked() const { return guard.unlocked(); }
    Q_INVOKABLE void show(QString id);
    Q_INVOKABLE void edit(QString op, QString text = {}, qint64 value = 0);
    Q_INVOKABLE void connectAccount(QString operation, QString client = {}, QString mode = {});
    Q_INVOKABLE void fetch(QString widget, QString value = {});
    Q_INVOKABLE void open(QString action, QString target = {});
    Q_INVOKABLE void inspect(QString operation = {}, QString device = {}, QString file = {});
    Q_INVOKABLE QString choose(QString type);
  signals:
    void changed();
    void accountChanged();
    void pageChanged();
  private slots:
    void refreshPhone();

  private:
    friend class HubTest;
    using Map = QVariantMap;
    QString current, message;
    Map model;
    QVariantList list;
    Accounts accounts;
    Notices guard;
    QFutureWatcher<Map> writer, reader;
    QTimer refresh, alarm;
    quint64 generation = 0, reading = 0;
    std::shared_ptr<std::atomic_bool> stop;
    bool disabled(const QString &id) const;
    static Map devices(QString operation, QString device, QString file, std::shared_ptr<std::atomic_bool>);
    static Map projects(QStringList paths, std::shared_ptr<std::atomic_bool>);
    void schedule();
};
