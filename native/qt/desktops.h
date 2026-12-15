#pragma once
#include <QDBusConnection>
#include <QDBusServiceWatcher>
#include <QJsonObject>
#include <QJsonArray>
#include <QDBusMessage>
#include <QTimer>
#include <functional>

class Desktops final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList list READ list NOTIFY changed)
    Q_PROPERTY(QString current READ current NOTIFY changed)
    Q_PROPERTY(QStringList actions READ actions NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
  public:
    explicit Desktops(QObject *parent = nullptr);
    void enable(bool on);
    QVariantList list() const { return state["desks"].toArray().toVariantList(); }
    QString current() const { return state["current"].toString(); }
    QStringList actions() const { return names; }
    QString status() const { return message; }
    bool busy() const { return pending; }
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void perform(QString op, QString target);
  signals:
    void changed();
  private slots:
    void reset();
    void invalidate();
    void resume(bool sleeping);

  private:
    QDBusConnection bus = QDBusConnection::sessionBus();
    QDBusServiceWatcher watcher;
    QTimer debounce;
    quint64 epoch = 0;
    bool enabled = false, pending = false, reading = false, again = false;
    QStringList names;
    QString message;
    QJsonObject state;
    using Read = std::function<void(QJsonObject)>;
    void read(Read done);
    void discover(std::function<void(QStringList)> done);
    void finish(QString result);
    void call(QDBusMessage msg, std::function<void(QDBusMessage)> done);
};
