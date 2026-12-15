#pragma once
#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusServiceWatcher>
#include <QElapsedTimer>
#include <QTimer>

class Notices final : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.NotificationWatcher")
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(QVariantList items READ items NOTIFY changed)
    Q_PROPERTY(bool unlocked READ unlocked NOTIFY lockChanged)
  public:
    Notices();
    ~Notices() override;
    void configure(bool history, bool guard, int minutes);
    QString status() const { return message; }
    bool unlocked() const { return clearSession; }
    QVariantList items() const { return events; }
    Q_INVOKABLE void forget(uint id);
    Q_INVOKABLE void invoke(uint id, QString key);
  public slots:
    Q_SCRIPTABLE void Notify(uint id, QString app, uint replaces, QString icon, QString title, QString body,
                             QStringList actions, QVariantMap hints, int timeout);
    Q_SCRIPTABLE void CloseNotification(uint id);
  signals:
    void changed();
    void lockChanged();
  private slots:
    void active(bool locked);
    void closed(uint id, uint reason);

  private:
    friend class NoticeTest;
    void record(uint id, QString app, uint replaces, QString title, QString body, QStringList actions,
                int timeout);
    void expire();
    void reset();
    void detach();
    void report(QString text);
    QDBusConnection bus = QDBusConnection::sessionBus();
    QDBusServiceWatcher owners;
    QString owner, message = "Native only · use Plasma for earlier notifications.";
    QTimer expiry;
    QElapsedTimer clock;
    QVariantList events;
    quint64 epoch = 0;
    bool clearSession = false, enabled = false, needed = false, registered = false, exported = false;
    int retention = 30;
};
