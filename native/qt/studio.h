#pragma once
#include <QDBusMessage>
#include <QDBusServiceWatcher>
#include <QFutureWatcher>
#include <QQuickView>
#include <QTimer>
#include <QSet>

class Studio final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QStringList providers READ providers NOTIFY providersChanged)
    Q_PROPERTY(QStringList outputs READ outputs NOTIFY changed)
    Q_PROPERTY(QString profile READ profile NOTIFY changed)
    Q_PROPERTY(QString reason READ reason NOTIFY changed)
    Q_PROPERTY(QString memory READ memory NOTIFY sampled)
    Q_PROPERTY(QVariantMap result READ result NOTIFY resultsChanged)
  public:
    explicit Studio(QQuickView *origin);
    ~Studio() override;
    void configure(QVariantMap next, bool panel);
    void searchEnabled(bool);
    QStringList providers() const { return config.value("search").toMap().value("enabled").toStringList(); }
    QStringList outputs() const { return names; }
    QString profile() const { return active; }
    QString reason() const { return why; }
    QString memory() const { return ram; }
    bool uses(QString source) const { return sources.contains(source); }
    QVariantMap result() const { return answer; }
    Q_INVOKABLE QVariantMap inspect(QString document) const;
    Q_INVOKABLE QString folder();
    Q_INVOKABLE void query(QString text);
    Q_INVOKABLE bool execute(int index);
    Q_INVOKABLE void clearClipboard();
    static QRect cell(QSize area, QVariantMap item);
  signals:
    void providersChanged();
    void changed();
    void sampled();
    void resultsChanged();
    void demandChanged();
    void error(QString message);
  private slots:
    void power();
    void rebuild();
    void queue();

  private:
    void sample();
    void run();
    void attach(QScreen *);
    void stopQuery();
    QQuickView *bar;
    QList<QQuickView *> surfaces;
    QStringList names;
    QVariantMap config, answer;
    QString active, why, ram, term;
    QSet<QString> sources;
    QDBusServiceWatcher powerOwner;
    QTimer debounce, refresh, sampling;
    QFutureWatcher<QVariantMap> worker;
    bool live = false, searching = false, powerWatch = false, running = false;
    int battery = -1;
    quint64 revision = 0, started = 0, powerEpoch = 0;
};
