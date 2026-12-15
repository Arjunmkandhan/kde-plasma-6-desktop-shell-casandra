#pragma once
#include <QFutureWatcher>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>

class Artwork final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap data READ data NOTIFY changed)
  public:
    Artwork();
    void select(QVariantMap track, bool remote, bool lyrics);
    QVariantMap data() const { return result; }
    static QVariantMap decode(QByteArray bytes);
  signals:
    void changed();

  private:
    void fetch();
    void render(QByteArray bytes);
    QFutureWatcher<QVariantMap> worker;
    QVariantMap key, result;
    QTimer delay;
    QNetworkAccessManager *network = nullptr;
    QNetworkReply *job = nullptr;
    quint64 epoch = 0, started = 0;
};
