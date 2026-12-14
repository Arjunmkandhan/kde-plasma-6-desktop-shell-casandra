#pragma once
#include <QDateTime>
#include <QFutureWatcher>
#include <QJsonObject>
#include <QPointer>
#include <QQuickView>
#include <QTimer>

QJsonObject request(QJsonObject command);
inline constexpr auto service = "io.github.casandra.Shell";
class Tray;

class Host final : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.casandra.Shell")
    Q_PROPERTY(QVariantMap widgets READ widgets CONSTANT)
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
    Q_PROPERTY(QDateTime now READ now NOTIFY clockChanged)
    Q_PROPERTY(bool panel READ panel CONSTANT)
    Q_PROPERTY(bool saving READ saving NOTIFY savingChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(bool trayBuilt READ trayBuilt CONSTANT)
    Q_PROPERTY(QVariantList items READ items NOTIFY trayChanged)
    Q_PROPERTY(QString trayState READ trayState NOTIFY trayChanged)
  public:
    Host(bool panel, QJsonObject initial);
    ~Host() override;
    bool start();
    QVariantMap widgets() const { return snapshot["widgets"].toObject().toVariantMap(); }
    QVariantMap state() const { return snapshot.toVariantMap(); }
    QDateTime now() const { return current; }
    bool panel() const { return isPanel; }
    bool saving() const { return pending; }
    QString error() const { return failure; }
    bool trayBuilt() const {
#ifdef CASANDRA_TRAY
        return true;
#else
        return false;
#endif
    }
    QVariantList items() const;
    QString trayState() const;
    Q_INVOKABLE void preview(QVariantMap config);
    Q_INVOKABLE void save();
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void defaults();
    Q_INVOKABLE void closeSettings();
    Q_INVOKABLE void trayAction(const QString &id, bool menu);
    Q_INVOKABLE void updateMask(const QRectF &rect);
    Q_INVOKABLE QString action(const QString &id);
  public slots:
    Q_SCRIPTABLE QString Invoke(const QString &id);
  signals:
    void changed();
    void savingChanged();
    void errorChanged();
    void clockChanged();
    void trayChanged();

  private:
    bool eventFilter(QObject *, QEvent *) override;
    void apply(QJsonObject);
    void arrange();
    void tick();
    void openSettings();
    void showError(QString);
    QJsonObject snapshot;
    QDateTime current;
    bool isPanel;
    bool pending = false;
    QString failure;
    QQuickView bar;
    QPointer<QQuickView> settings;
    QFutureWatcher<QJsonObject> writer;
    QTimer timer;
    Tray *tray = nullptr;
};
