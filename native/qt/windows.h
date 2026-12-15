#pragma once
#include <QTimer>
#include <QVariantList>
#include <memory>
class WindowFeed final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList list READ list NOTIFY changed)
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(QStringList outputs READ outputs NOTIFY changed)
  public:
    explicit WindowFeed(QObject *parent = nullptr);
    ~WindowFeed();
    void enable(bool on);
    bool available() const;
    QVariantList list() const { return rows; }
    QStringList outputs() const;
    bool act(const QString &id, const QString &action, const QString &target = {});
  signals:
    void changed();

  private:
    struct Impl;
    std::unique_ptr<Impl> impl;
    QTimer flush;
    QVariantList rows;
    bool lastAvailable = false;
    QStringList lastScreens;
};
