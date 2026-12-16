#pragma once
#include <QDBusConnection>
#include <QDBusMessage>
#include <QElapsedTimer>
#include <QTimer>
#include <QVariantMap>

class Media final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList players READ players NOTIFY changed)
    Q_PROPERTY(QVariantMap current READ current NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(double position READ position NOTIFY moved)
    Q_PROPERTY(QString selection READ selection NOTIFY changed)
  public:
    explicit Media(QDBusConnection connection = QDBusConnection::sessionBus());
    void configure(bool enabled, QString preferred);
    void show(bool visible, bool metadata = false);
    QVariantList players() const;
    QVariantMap current() const;
    QString status() const { return message; }
    double position() const;
    QString selection() const { return manual; }
    Q_INVOKABLE void select(QString id);
    Q_INVOKABLE QString control(QString op, double value = 0, QString track = {});
  signals:
    void changed();
    void moved();
  private slots:
    void ownerChanged(QString name, QString oldOwner, QString newOwner);
    void properties(QString iface, QVariantMap changes, QStringList invalidated,
                    const QDBusMessage &signal);
    void seeked(qlonglong position, const QDBusMessage &signal);

  private:
    struct Player {
        QString owner, identity, icon;
        QVariantMap data;
        QElapsedTimer sampled;
        bool loading = false, dirty = false;
        quint64 version = 0;
    };
    void start();
    void stop();
    void lookup(QString name);
    void add(QString name, QString owner);
    void refresh(QString id);
    void reconcile();
    void updateTimer();
    void settle();
    QDBusConnection bus;
    QMap<QString, Player> entries;
    QString preferred, manual, active, message, queued, rejected;
    QTimer ticker, timeout;
    quint64 generation = 0, serial = 0;
    int pending = 0;
    bool progress = false;
    bool enabled = false, visible = false, listening = false, command = false;
};
