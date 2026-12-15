#pragma once
#include <QElapsedTimer>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QTimer>

class Weather final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantMap current READ current NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool retryable READ retryable NOTIFY changed)
  public:
    explicit Weather(QNetworkAccessManager *transport = nullptr);
    void configure(QVariantMap options);
    void show(bool visible);
    Q_INVOKABLE void retry();
    QVariantMap current() const { return cached; }
    QString status() const { return message; }
    bool retryable() const;
  signals:
    void changed();

  private:
    friend class WeatherTest;
    void cancel();
    void check();
    void finish();
    void report(QString status);
    QNetworkAccessManager *network;
    QNetworkReply *reply = nullptr;
    QTimer wake;
    QElapsedTimer clock;
    QVariantMap config, cached;
    QString message = "Save a location to enable weather.";
    qint64 expires = 0, nextTry = 0;
    int failures = 0;
    bool visible = false;
};
