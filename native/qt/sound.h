#pragma once
#include <QTimer>
#include <QVariantMap>
#include <memory>

class Sound final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList rows READ rows NOTIFY changed)
    Q_PROPERTY(QVariantList levels READ levels NOTIFY frame)
    Q_PROPERTY(QString status READ status NOTIFY changed)
  public:
    Sound();
    ~Sound() override;
    void configure(bool mixer, QString mode);
    QVariantList rows() const;
    QVariantList levels() const { return samples; }
    QString status() const { return message; }
    Q_INVOKABLE void apply(QString key, QString operation, int value = 0);
  signals:
    void changed();
    void frame();

  private:
    struct Impl;
    std::unique_ptr<Impl> engine;
    QString message, mode;
    QVariantList samples;
    bool mixer = false;
};
