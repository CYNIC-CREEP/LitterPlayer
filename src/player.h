#pragma once
#include <QObject>
#include <QVariant>
#include <QSettings>
#include <QSize>
#include <QUrl>
#include <QElapsedTimer>
#include <mpv/client.h>

class Player : public QObject {
    Q_OBJECT
    Q_PROPERTY(double position READ position NOTIFY positionChanged)
    Q_PROPERTY(double duration READ duration NOTIFY mediaChanged)
    Q_PROPERTY(bool paused READ paused NOTIFY statusChanged)
    Q_PROPERTY(bool ended READ ended NOTIFY statusChanged)
    Q_PROPERTY(bool ready READ ready NOTIFY mediaChanged)
    Q_PROPERTY(bool demo READ demo NOTIFY mediaChanged)
    Q_PROPERTY(QString title READ title NOTIFY mediaChanged)
    Q_PROPERTY(QString details READ details NOTIFY mediaChanged)
    Q_PROPERTY(QSize pictureSize READ pictureSize NOTIFY pictureSizeChanged)
    Q_PROPERTY(QStringList playlist READ playlist NOTIFY queueChanged)
    Q_PROPERTY(int currentIndex READ currentIndex NOTIFY queueChanged)
    Q_PROPERTY(bool autoNext READ autoNext WRITE setAutoNext NOTIFY optionsChanged)
    Q_PROPERTY(QStringList formats READ formats CONSTANT)
    Q_PROPERTY(bool registered READ registered NOTIFY optionsChanged)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(int volume READ volume WRITE setVolume NOTIFY statusChanged)
    Q_PROPERTY(bool muted READ muted WRITE setMuted NOTIFY statusChanged)
    Q_PROPERTY(double speed READ speed WRITE setSpeed NOTIFY statusChanged)
    Q_PROPERTY(bool looping READ looping WRITE setLooping NOTIFY statusChanged)
    Q_PROPERTY(bool resume READ resume WRITE setResume NOTIFY optionsChanged)
    Q_PROPERTY(bool autoHide READ autoHide WRITE setAutoHide NOTIFY optionsChanged)
    Q_PROPERTY(bool motion READ motion NOTIFY optionsChanged)
    Q_PROPERTY(QVariantList history READ history NOTIFY historyChanged)
    Q_PROPERTY(QVariantList tracks READ tracks NOTIFY tracksChanged)
public:
    explicit Player(QObject *parent=nullptr);
    ~Player() override;
    mpv_handle *handle() const { return core; }
    double position() const { return at; }
    double duration() const { return length; }
    bool paused() const { return stopped; }
    bool ready() const { return loaded; }
    bool ended() const { return eof; }
    bool demo() const { return path==sample; }
    QString title() const;
    QString details() const { return info; }
    QSize pictureSize() const { return displaySize; }
    double pictureAspect() const { return double(displaySize.width())/displaySize.height(); }
    QString version() const;
    QStringList formats() const;
    const QStringList &playlist() const { return queue; }
    int currentIndex() const { return index; }
    bool autoNext() const { return advance; }
    void setAutoNext(bool enabled);
    Q_INVOKABLE void playAt(int row);
    Q_INVOKABLE void readFolder();
    bool registered() const;
    Q_INVOKABLE void defaultApps();
#ifdef PLAYER_QA
    Q_INVOKABLE void captureSettingsPage(const QUrl &url) { emit settingsRequested(url); }
#endif
    Q_INVOKABLE QStringList defaultFormats() const;
    Q_INVOKABLE void pauseForSettings(bool pause);
    int volume() const { return vol; }
    bool muted() const { return silent; }
    double speed() const { return rate; }
    bool looping() const { return repeat; }
    bool resume() const { return remember; }
    bool autoHide() const { return hide; }
    bool motion() const;
    QVariantList history() const { return recent; }
    QVariantList tracks() const { return streams; }
    void setVolume(int value);
    void setMuted(bool value);
    void setSpeed(double value);
    void setLooping(bool value);
    void setResume(bool value);
    void setAutoHide(bool value);
    Q_INVOKABLE void open(const QString &filename);
    Q_INVOKABLE void openUrl(const QUrl &file);
    Q_INVOKABLE void toggle();
    Q_INVOKABLE void seek(double seconds);
    Q_INVOKABLE void step(bool forward);
    Q_INVOKABLE void screenshot();
    Q_INVOKABLE void track(const QString &type, int id);
    Q_INVOKABLE void remove(int index);
    Q_INVOKABLE void showFolder();
    Q_INVOKABLE void updateMotion() { emit optionsChanged(); }
    void start();
    void save();
signals:
    void positionChanged();
    void mediaChanged();
    void pictureSizeChanged();
    void statusChanged();
    void optionsChanged();
#ifdef PLAYER_QA
    void settingsRequested(const QUrl &url);
#endif
    void historyChanged();
    void tracksChanged();
    void queueChanged();
    void message(const QString &text);
private:
    void process();
    void refreshTracks();
    void refreshPictureSize();
    void loadVideo(const QString &file, bool automatic);
    void loadFailed(const QString &reason);
    void advanceVideo();
    void rememberFile();
    void command(const QStringList &args, quint64 tag=0);
    QString str(const char *key);
    mpv_handle *core = nullptr;
    QSettings settings;
    QElapsedTimer lastSettingsRequest;
    QString sample,path,info,shot;
    QStringList queue;
    int index=-1;
    bool advance=true, advancing=false;
    double at=0,length=0,rate=1;
    QSize displaySize{1920,1080}; // initial surface for the bundled clip
    int vol=70;
    bool silent=false,repeat=false,stopped=true,eof=false,loaded=false;
    bool hide=true,remember=true,forgotten=false,started=false;
    bool restoring=false;
    QVariantList recent,streams;
};
