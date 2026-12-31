#include "player.h"
#include "video.h"
#include "windowmode.h"
#include "version.h"
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QIcon>
#include <QFont>
#include <QSurfaceFormat>
#include <QDir>
#include <QTimer>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <QWinEventNotifier>
#endif
#ifdef PLAYER_QA
#include <QTest>
#include <QTemporaryDir>
#include <QSignalSpy>
#include <QUuid>
#include <QFile>
#include <QTextStream>
#include "qa.h"
#endif

int main(int argc,char **argv) {
    qputenv("QT_QUICK_CONTROLS_STYLE","Basic");
#ifdef Q_OS_WIN
    // Serialize OpenGL presentation and native resizes. An in-flight render
    // thread can otherwise present an old viewport after the client shrinks.
    if(qEnvironmentVariableIsEmpty("QSG_RENDER_LOOP"))qputenv("QSG_RENDER_LOOP","basic");
#endif
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);
    QSurfaceFormat fmt;
    fmt.setVersion(3,2);
    fmt.setProfile(QSurfaceFormat::CoreProfile);
    fmt.setSwapInterval(1);
    QSurfaceFormat::setDefaultFormat(fmt);
    QGuiApplication app(argc,argv);
    app.setApplicationName("LitterPlayer");
    app.setOrganizationName("LitterPlayer");
    app.setApplicationVersion(APP_VERSION);
    app.setWindowIcon(QIcon(":/assets/app.png"));
    QSettings::setDefaultFormat(QSettings::IniFormat);
#ifdef Q_OS_WIN
    app.setFont(QFont("Microsoft YaHei UI"));
#endif
#ifdef PLAYER_QA
    const bool closeTest=qEnvironmentVariableIsSet("LITTER_TEST_EXIT");
    // A UI recording can leave a valid resume point. Only restart and update
    // tests deliberately share settings between processes.
    QTemporaryDir testSettings(QDir::currentPath()+"/build-qa/isolated-XXXXXX");
    if(!testSettings.isValid())return 5;
    QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,
        closeTest?QCoreApplication::applicationDirPath()+"/test-config":testSettings.path());
    if(qEnvironmentVariableIsSet("LITTER_RESTART_CASE")){
        const auto run=QUuid(qEnvironmentVariable("LITTER_RESTART_ID"));
        if(run.isNull())return 5;
        QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,QDir::currentPath()+
                           "/build-qa/restarts/"+run.toString(QUuid::WithoutBraces));
    }
    qInstallMessageHandler(logTest);
#endif
#ifdef Q_OS_WIN
    // The setup program validates the executable path and session before signalling.
    // Leave through the normal Qt event loop so aboutToQuit persists playback state.
    const auto eventName=QStringLiteral("Local\\LitterPlayer.Update.Exit.%1").arg(app.applicationPid());
    const HANDLE exitEvent=CreateEventW(nullptr,FALSE,FALSE,eventName.toStdWString().c_str());
    QWinEventNotifier updateNotifier;
    if(exitEvent){
        updateNotifier.setHandle(exitEvent);
        QObject::connect(&updateNotifier,&QWinEventNotifier::activated,&app,[&app] {app.quit();});
        updateNotifier.setEnabled(true);
    }
#endif
    Player player;
    Video::player=&player;
    qmlRegisterType<Video>("Litter",1,0,"VideoSurface");
    WindowMode windowMode;
    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("windowMode",&windowMode);
    engine.rootContext()->setContextProperty("player",&player);
#ifdef PLAYER_QA
    if(qEnvironmentVariableIsSet("LITTER_QML_FROM_DISK"))
        engine.load(QUrl::fromLocalFile(QDir::currentPath()+"/ui/Main.qml"));
    else
#endif
        engine.load(QUrl("qrc:/ui/Main.qml"));
    if(engine.rootObjects().isEmpty())return 2;
    QObject::connect(&app,&QCoreApplication::aboutToQuit,&player,&Player::save);
#ifdef PLAYER_QA
    if(closeTest){
        player.setVolume(57);
        QTimer::singleShot(900,&app,[]{
            QFile ready(QCoreApplication::applicationDirPath()+"/test-config/ready");
            ready.open(QIODevice::WriteOnly);
        });
        QTimer::singleShot(35000,&app,&QCoreApplication::quit);
    } else testPlayer(qobject_cast<QQuickWindow *>(engine.rootObjects().first()),&player);
#endif
    const int result=app.exec();
#ifdef Q_OS_WIN
    if(exitEvent){updateNotifier.setEnabled(false);CloseHandle(exitEvent);}
#endif
    return result;
}
