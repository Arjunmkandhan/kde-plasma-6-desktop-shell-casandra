#pragma once
#include <QObject>
#include <QTimer>
#include <QVariantMap>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QTcpServer>
#include <functional>

QVariantMap hubRequest(QVariantMap input);

class Accounts final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap view READ view NOTIFY changed)
  public:
    Accounts();
    ~Accounts() override;
    QVariantMap view() const;
    void select(QString id);
    void start(QString operation, QString client = {}, QString mode = {});
    void fetch(QString widget, QString value = {});
    void cancel();
    void clear();
    bool committing() const { return saving; }
    static bool allowedLink(QUrl);
  signals:
    void changed();

  private:
    friend class HubTest;
    using Map = QVariantMap;
    using Done = std::function<void(Map)>;
    struct Cache {
        QVariantList rows;
        QByteArray etag;
        qint64 time = 0;
    };
    QHash<QString, Cache> cache;
    QHash<QString, qint64> limits;
    QNetworkAccessManager network;
    QNetworkAccessManager *transport = &network;
    QPointer<QNetworkReply> live;
    QTcpServer listener;
    QTimer poll, expiry;
    QString provider, status, identity, code, verifier, state, redirect, device, key, mode, subject;
    qint64 synced = 0, expires = 0, deadline = 0;
    int interval = 0;
    bool busy = false, saving = false, verified = false;
    quint64 serial = 0;
    Map token;
    void finish(QString);
    void resetFlow();
    void request(QUrl, QByteArray, bool, Done, QByteArray etag = {});
    void wallet(QString, Done, QString file = {});
    void authorize();
    void devicePoll();
    void accept();
    void exchange(QString authCode = {});
    void verify(bool save);
    void commit();
    void readWidget(QString, QString);
    void display(QString, Map, QByteArray);
    static Map vault(QString, QString, Map, QString);
    static QString callback(QByteArray, QString, QString);
};
