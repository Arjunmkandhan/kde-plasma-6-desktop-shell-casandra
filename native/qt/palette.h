#pragma once
#include <QLocalSocket>
#include <QJsonObject>
#include <QTimer>

class Palette final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)
    Q_PROPERTY(QVariantMap roles READ roles NOTIFY colorsChanged)
  public:
    Palette();
    void enable(bool active);
    Q_INVOKABLE void refresh();
    QString status() const { return message; }
    QVariantMap roles() const { return colors; }
  signals:
    void statusChanged();
    void colorsChanged();
  private:
    friend class PaletteTest;
    void connectFeed();
    void prepareSocket();
    void closeFeed();
    void fail();
    void read();
    void step(QString kind, QJsonObject frame = {});
    void report(QString text);
    QLocalSocket *socket = nullptr;
    QTimer retry, deadline, debounce;
    int attempts = 0;
    bool enabled = false;
    QVariantMap colors;
    QString message = "Using fixed colors";
};
