#pragma once
#include <QPointer>
#include <QQuickView>
#include <QTimer>

class Dashboard final : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString page READ page NOTIFY changed)
    Q_PROPERTY(bool opened READ opened NOTIFY changed)
    Q_PROPERTY(QVariantMap session READ session NOTIFY ticked)
    Q_PROPERTY(QDateTime now READ now NOTIFY ticked)
  public:
    ~Dashboard() override;
    explicit Dashboard(QQuickView *bar);
    void configure(const QVariantMap &layout, QString edge, bool seconds, bool media);
    QString toggle(QString requested = {});
    Q_INVOKABLE void select(QString id);
    Q_INVOKABLE void dismiss();
    QString page() const { return current; }
    bool opened() const { return view && view->isVisible(); }
    QVariantMap session() const { return info; }
    QDateTime now() const { return stamp; }
    static QRect bounds(QRect screen, QRect bar, QString edge, QSize preferred);
  signals:
    void changed();
    void ticked();

  private:
    bool eventFilter(QObject *, QEvent *) override;
    void arrange();
    void tick();
    QQuickView *origin;
    QPointer<QQuickView> view;
    QPointer<QWindow> previous;
    QTimer timer;
    QDateTime stamp;
    QVariantMap info, layout;
    QString current, edge;
    bool seconds = false, allowMedia = false;
};
