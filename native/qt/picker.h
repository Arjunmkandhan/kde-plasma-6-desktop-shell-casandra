#pragma once
#include <QProcess>
#include <QVariantMap>

class Picker final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
  public:
    Q_INVOKABLE QVariantMap inspect() const;
    Q_INVOKABLE QString profile(QString id);
    QString dispatch(QString id, QString profile = {});
    QString status() const { return message; }
    bool busy() const { return worker != nullptr; }
    void reset();
  signals:
    void changed();
  private:
    void run(QString program, QStringList args, bool probe);
    void finish(QString result);
    QString message;
    QProcess *worker = nullptr;
};
