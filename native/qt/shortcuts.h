#pragma once
#include <QObject>
#include <functional>
#include <QAction>
#include <QVariantMap>
class Shortcuts final : public QObject {
    Q_OBJECT
  public:
    explicit Shortcuts(QObject *parent = nullptr);
    ~Shortcuts();
    static QString commitChanges(const QVariantMap &before, const QVariantMap &after,
                                 const std::function<bool(QString, QStringList)> &write);
    QString replace(const QVariantMap &bindings, bool apply);
    QVariantMap current() const;
    Q_INVOKABLE QString capture(int key, int modifiers) const;
    Q_INVOKABLE QString check(const QVariantMap &bindings);
    Q_INVOKABLE QStringList nativeKeys(const QString &name) const;
    Q_INVOKABLE QString exportKeys(const QVariantMap &bindings) const;
    Q_INVOKABLE QVariantMap importKeys(const QString &text);
  signals:
    void triggered(QString id);

  private:
    QMap<QString, QAction *> actions;
    QVariantMap installed;
    bool set(const QString &id, const QStringList &keys);
};
