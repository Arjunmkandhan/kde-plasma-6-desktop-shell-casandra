#pragma once
#include <QObject>
#include <QFutureWatcher>
#include <QVariantMap>

class Dock final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList groups READ groups NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool revealed READ revealed NOTIFY changed)
  public:
    explicit Dock(QObject *parent = nullptr);
    void configure(bool enabled, QStringList pins);
    void updateWindows(const QVariantList &rows);
    QVariantList groups() const { return entries; }
    QString status() const { return message; }
    bool revealed() const { return show; }
    bool toggle();
    Q_INVOKABLE bool hasIcon(const QString &name) const;
    Q_INVOKABLE void scan();
    Q_INVOKABLE void clearHistory() {
        recent.clear();
        emit changed();
    }
    Q_INVOKABLE QVariantList find(QString query) const;
    static QVariantList rank(const QVariantMap &catalog, QString query, const QStringList &favorites,
                             const QStringList &recent);
    Q_INVOKABLE QVariantList search(QString text) const;
    Q_INVOKABLE bool launch(QString id, QString action);
  signals:
    void changed();

  private:
    void rebuild();
    bool active = false, show = false;
    QString message;
    QStringList pins, recent;
    QVariantList windows, entries;
    QVariantMap catalog;
    QFutureWatcher<QVariantMap> loader;
};
