#pragma once
#include "art.h"
#include "hub.h"
#include "dashboard.h"
#include "desktops.h"
#include "dock.h"
#include "media.h"
#include "notices.h"
#include "palette.h"
#include "picker.h"
#include "services.h"
#include "shortcuts.h"
#include "sound.h"
#include "studio.h"
#include "weather.h"
#include "windows.h"
#include <QDateTime>
#include <QFutureWatcher>
#include <QJsonObject>
#include <QPointer>
#include <QQuickView>
#include <QTimer>
#include <QGuiApplication>

QJsonObject request(QJsonObject command);
inline constexpr auto service = "io.github.casandra.Shell";
class Tray;

class Host final : public QObject {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "io.github.casandra.Shell")
    Q_PROPERTY(bool rightToLeft READ rightToLeft CONSTANT)
    Q_PROPERTY(Studio *studio READ studio CONSTANT)
    Q_PROPERTY(Desktops *desks READ desktops CONSTANT)
    Q_PROPERTY(WindowFeed *windows READ windows CONSTANT)
    Q_PROPERTY(Shortcuts *keys READ keys CONSTANT)
    Q_PROPERTY(Palette *paletteFeed READ paletteFeed CONSTANT)
    Q_PROPERTY(Picker *picker READ picker CONSTANT)
    Q_PROPERTY(Dock *launcher READ launcher CONSTANT)
    Q_PROPERTY(Artwork *art READ art CONSTANT)
    Q_PROPERTY(Sound *sound READ sound CONSTANT)
    Q_PROPERTY(Services *services READ services CONSTANT)
    Q_PROPERTY(Notices *notices READ notices CONSTANT)
    Q_PROPERTY(QStringList extraTabs READ extraTabs NOTIFY changed)
    Q_PROPERTY(QString controlPage READ controlPage NOTIFY controlChanged)
    Q_PROPERTY(QStringList actionIds READ actionIds CONSTANT)
    Q_PROPERTY(Dashboard *dashboard READ dashboard CONSTANT)
    Q_PROPERTY(Weather *weather READ weather CONSTANT)
    Q_PROPERTY(Media *media READ media CONSTANT)
    Q_PROPERTY(Dock *dock READ dock CONSTANT)
    Q_PROPERTY(bool editing READ editing NOTIFY editingChanged)
    Q_PROPERTY(bool bindingsDirty READ bindingsDirty NOTIFY changed)
    Q_PROPERTY(QVariantMap widgets READ widgets CONSTANT)
    Q_PROPERTY(QVariantMap motion READ motion NOTIFY motionChanged)
    Q_PROPERTY(QVariantMap design READ design NOTIFY designChanged)
    Q_PROPERTY(QVariantMap tokens READ tokens NOTIFY tokensChanged)
    Q_PROPERTY(QString theme READ theme NOTIFY colorsChanged)
    Q_PROPERTY(bool motionPaused READ motionPaused NOTIFY motionChanged)
    Q_PROPERTY(bool reducedMotion READ reducedMotion NOTIFY colorsChanged)
    Q_PROPERTY(QVariantMap state READ state NOTIFY changed)
    Q_PROPERTY(QDateTime now READ now NOTIFY clockChanged)
    Q_PROPERTY(bool panel READ panel CONSTANT)
    Q_PROPERTY(bool saving READ saving NOTIFY savingChanged)
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
    Q_PROPERTY(bool trayBuilt READ trayBuilt CONSTANT)
    Q_PROPERTY(QVariantList items READ items NOTIFY trayChanged)
    Q_PROPERTY(QString trayState READ trayState NOTIFY trayChanged)
  public:
    bool rightToLeft() const { return QGuiApplication::isRightToLeft(); }
    Studio *studio() { return &extensions; }
    Desktops *desktops() { return &model; }
    WindowFeed *windows() { return &feed; }
    Shortcuts *keys() { return &bindings; }
    Palette *paletteFeed() { return &palette; }
    Picker *picker() { return &wall; }
    Dock *launcher() { return &apps; }
    Notices *notices() { return &inbox; }
    Artwork *art() { return &cover; }
    Sound *sound() { return &audio; }
    Services *services() { return &systemPage; }
    QStringList extraTabs() const { return extra; }
    QString controlPage() const { return control; }
    QStringList actionIds() const {
        return request({{"op", "actions"}})["actions"].toVariant().toStringList();
    }
    Q_INVOKABLE void chooseControl(QString id);
    Q_INVOKABLE void chooseLayout(QString name);
    Q_INVOKABLE void favorite(QString id);
    Dashboard *dashboard() { return &drawer; }
    Weather *weather() { return &forecast; }
    Media *media() { return &players; }
    Dock *dock() { return &tasks; }
    bool editing() const { return !settings.isNull(); }
    bool bindingsDirty() const { return snapshot["config"].toObject()["shortcuts"] != savedKeys; }
    Q_INVOKABLE void workspaceMenu();
    Q_INVOKABLE void openHub(QString page);
    Q_INVOKABLE void section(QString filter);
    Q_INVOKABLE void windowAction(QString id, QString op, QString target);
    Host(bool panel, QJsonObject initial);
    ~Host() override;
    bool start();
    QVariantMap widgets() const { return snapshot["widgets"].toObject().toVariantMap(); }
    QVariantMap state() const { return viewState; }
    QVariantMap motion() const { return transitions; }
    QVariantMap design() const { return appearance; }
    QVariantMap tokens() const { return styles; }
    Q_INVOKABLE void importStyle(QString document);
    QString theme() const { return snapshot["config"].toObject()["theme"].toString(); }
    bool motionPaused() const { return paused; }
    bool reducedMotion() const { return snapshot["config"].toObject()["reduced_motion"].toBool(); }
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
    Q_INVOKABLE void confirmSave();
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void defaults();
    Q_INVOKABLE void closeSettings();
    Q_INVOKABLE void trayAction(const QString &id, bool menu);
    Q_INVOKABLE void updateMask(const QRectF &rect);
    Q_INVOKABLE QString action(const QString &id);
  public slots:
    Q_SCRIPTABLE QString Invoke(const QString &id);
  signals:
    void controlChanged();
    void motionChanged();
    void designChanged();
    void tokensChanged();
    void colorsChanged();
    void changed();
    void editingChanged();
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
    void updateStyles();
    bool loadView(QQuickView *view, const QString &url);
    QVariantMap styles, appearance, transitions;
    void persist();
    Desktops model;
    WindowFeed feed;
    Shortcuts bindings;
    Dock tasks;
    Picker wall;
    Palette palette;
    QJsonValue savedKeys;
    QVariantMap rollback;
    QVariantMap viewState;
    QJsonObject snapshot;
    QDateTime current;
    bool isPanel;
    bool paused = false;
    bool pending = false;
    QString failure;
    QQuickView bar;
    Weather forecast;
    Media players;
    bool searching = false;
    Dock apps;
    Services systemPage;
    Sound audio;
    Artwork cover;
    Notices inbox;
    QVariantMap savedServices;
    QStringList extra;
    QString control;
    void syncPlayback();
    Studio extensions{&bar};
    Dashboard drawer{&bar};
    QVariantMap savedWeather;
    void updateConsumers();
    Hub *hub = nullptr;
    void watchOutput(QScreen *screen);
    void fitEditors();
    QPointer<QQuickView> hubView;
    QPointer<QQuickView> settings;
    QFutureWatcher<QJsonObject> writer;
    QTimer timer;
    Tray *tray = nullptr;
};
