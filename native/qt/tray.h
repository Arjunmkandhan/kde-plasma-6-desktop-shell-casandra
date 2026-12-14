#pragma once
#include <QDBusConnection>
#include <QDBusServiceWatcher>
#include <QMap>
#include <QVariantList>

class Entry;
// A secondary SNI host only. Never request the watcher's well-known name.
class Tray : public QObject {
    Q_OBJECT
  public:
    explicit Tray(QObject *parent);
    ~Tray() override;
    QString status() const { return message; }
    QVariantList items() const;
    void activate(const QString &id, bool menu);
  signals:
    void changed();
  private slots:
    void attach();
    void refresh();

  private:
    QDBusConnection bus = QDBusConnection::sessionBus();
    QDBusServiceWatcher watcher;
    QString hostName;
    QString message = "Use Plasma tray · watcher unavailable";
    QMap<QString, Entry *> entries;
    quint64 epoch = 0;
    bool attached = false;
    bool loading = false;
    bool again = false;
};
