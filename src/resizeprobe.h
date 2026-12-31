#pragma once
// QA only. Watch submitted frames without calling grabWindow(), which would
// itself cause extra draws in the middle of a resize.
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QElapsedTimer>
#include <QMutex>
#include <QVector>
#include <memory>
#include <QAbstractNativeEventFilter>

// Count native changes separately from rendered frames. The old fullscreen
// path could change the surface before any frame was available for sampling.
class ResizeEvents final : public QAbstractNativeEventFilter {
    WId window;
public:
    explicit ResizeEvents(QQuickWindow *w):window(w->winId()) {
        QCoreApplication::instance()->installNativeEventFilter(this);
    }
    ~ResizeEvents() override {QCoreApplication::instance()->removeNativeEventFilter(this);}
    int styles=0,sizes=0,erases=0,visibility=0,frameChanges=0;
    void reset(){styles=sizes=erases=visibility=frameChanges=0;}
    bool nativeEventFilter(const QByteArray &,void *message,qintptr *) override {
#ifdef Q_OS_WIN
        const auto m=static_cast<const MSG *>(message);
        if(m->hwnd==reinterpret_cast<HWND>(window)){
            switch(m->message){
            case WM_STYLECHANGED: ++styles;break;
            case WM_SIZE: ++sizes;break;
            case WM_ERASEBKGND: ++erases;break;
            case WM_SHOWWINDOW: ++visibility;break;
            case WM_WINDOWPOSCHANGED:
                if(reinterpret_cast<const WINDOWPOS *>(m->lParam)->flags & SWP_FRAMECHANGED)++frameChanges;
                break;
            }
        }
#endif
        return false;
    }
};

// On a taskbar-free monitor the two rectangles can be identical. Inspect
// the OS placement and the actual controls, not only Qt's visibility enum.
static bool maximizedWithControls(QQuickWindow *w) {
    const bool ui=w->property("maximized").toBool() && !w->property("full").toBool()
                && w->property("controls").toBool();
#ifdef Q_OS_WIN
    const auto hwnd=reinterpret_cast<HWND>(w->winId());
    MONITORINFO info{};info.cbSize=sizeof(info);
    RECT client{};
    POINT origin{};
    if(!GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&info) ||
       !GetClientRect(hwnd,&client) || !ClientToScreen(hwnd,&origin))return false;
    OffsetRect(&client,origin.x,origin.y);
    // Qt 6.8 uses MoveWindow(rcWork) for a frameless maximize. IsZoomed
    // tests SW_MAXIMIZE and cannot validate that operation.
    const bool state=w->visibility()==QWindow::Maximized ||
        (w->visibility()==QWindow::FullScreen && EqualRect(&info.rcWork,&info.rcMonitor));
    const bool fills=EqualRect(&client,&info.rcWork);
    qInfo()<<"maximize check"<<w->visibility()<<"work area filled"<<fills<<"controls"<<ui;
    return ui && state && fills;
#else
    return ui && w->visibility()==QWindow::Maximized;
#endif
}
static bool checkWindowTransitions(QQuickWindow *w, Player *player) {
    ResizeEvents events(w);
    const bool escape=qEnvironmentVariableIsSet("LITTER_ESCAPE_PROBE");
    struct Frame { qint64 ms; QSize pixels; int light; int alpha; };
    struct Probe {
        QElapsedTimer clock;
        QMutex mutex;
        QVector<Frame> frames;
    };
    auto data=std::make_shared<Probe>();
    data->clock.start();
    const bool inspect=!qEnvironmentVariableIsSet("LITTER_LATENCY_ONLY");
    const auto observe=QObject::connect(w,&QQuickWindow::afterRendering,w,[data,w,inspect]{
        w->beginExternalCommands();
        auto context=QOpenGLContext::currentContext();
        if(context){
            auto f=context->functions();
            GLint view[4]={};
            f->glGetIntegerv(GL_VIEWPORT,view);
            unsigned char pixel[4]={};
            if(inspect)f->glReadPixels(view[2]/2,view[3]/2,1,1,GL_RGBA,GL_UNSIGNED_BYTE,pixel);
            QMutexLocker lock(&data->mutex);
            data->frames.append({data->clock.elapsed(),QSize(view[2],view[3]),
                                 (pixel[0]+pixel[1]+pixel[2])/3,pixel[3]});
        }
        w->endExternalCommands();
    },Qt::DirectConnection);
    bool ok=true;
    player->setAutoHide(false);
    const auto normal=w->geometry();
    auto transition=[&](const char *name,auto action){
        {
            QMutexLocker lock(&data->mutex);
            data->frames.clear();
        }
        QSignalSpy controls(w,SIGNAL(controlsChanged()));
        QSignalSpy full(w,SIGNAL(fullChanged()));
        events.reset();
        const auto start=data->clock.elapsed();
        action();
        const auto returned=data->clock.elapsed();
        QTest::qWait(540);
        const QSize target=w->size()*w->devicePixelRatio();
        QVector<Frame> frames;
        {
            QMutexLocker lock(&data->mutex);
            frames=data->frames;
        }
        QString trace;
        int blanks=0,wrongSize=0;
        qint64 first=-1;
        for(auto frame:frames){
            if(frame.ms<start)continue;
            if(frame.pixels==target){
                if(first<0)first=frame.ms-start;
            }else if(first>=0)++wrongSize;
            if(inspect && (frame.light<24 || frame.light>250 || frame.alpha<240))++blanks;
            if(trace.size()<285)trace+=QString(" %1:%2x%3/%4,%5").arg(frame.ms-start)
                .arg(frame.pixels.width()).arg(frame.pixels.height()).arg(frame.light).arg(frame.alpha);
        }
        qInfo().noquote()<<"transition"<<name<<"input"<<returned-start<<"target"<<target
                         <<"draw"<<first<<"frames"<<frames.size()<<"blank"<<blanks<<"reversed"<<wrongSize<<trace;
        qInfo()<<"native"<<name<<"style"<<events.styles<<"frame"<<events.frameChanges
               <<"size"<<events.sizes<<"erase"<<events.erases<<"show"<<events.visibility
               <<"full"<<full.count()<<"controls"<<controls.count();
        ok &= first>=0 && !blanks && !wrongSize;
        if(escape){
            ok &= full.isValid() && full.count()==1 && controls.isValid() && controls.count()<=1;
#ifdef Q_OS_WIN
            ok &= events.styles==0 && events.frameChanges==0 && events.visibility==0 &&
                  events.sizes==1 && events.erases==0;
#endif
        }
    };
    auto click=[&](const char *id){
        for(auto *button:w->findChildren<QQuickItem *>(id)){
            if(!button->isVisible() || !button->isEnabled())continue;
            auto at=button->mapToScene(button->boundingRect().center()).toPoint();
            QTest::mouseClick(w,Qt::LeftButton,Qt::NoModifier,at);
            return;
        }
        qInfo()<<"No visible button"<<id;
        ok=false;
    };
    if(escape){
        for(int i=0;i<6;++i){
            if(i==1 && player->paused()){player->toggle();QTest::qWait(400);}
            transition("enter",[&]{
                if(i%2==0)click("fullscreenButton");
                else QTest::keyClick(w,Qt::Key_F11);
            });
            ok &= w->property("full").toBool();
            if(i==2 || i==4){
                QTest::mouseClick(w,Qt::LeftButton,Qt::NoModifier,QPoint(w->width()/2,w->height()/2));
                QTest::qWait(260);
            }
            transition("escape",[&]{QTest::keyClick(w,Qt::Key_Escape);});
            ok &= !w->property("full").toBool() && w->geometry()==normal &&
                w->visibility()==QWindow::Windowed && w->property("controls").toBool();
        }
        QObject::disconnect(observe);
        return ok;
    }
    for(int pass=0;pass<3;++pass){
        if(pass==1 && player->paused()){player->toggle();QTest::qWait(400);}
        qInfo()<<"pass"<<pass<<"paused"<<player->paused();
        transition("fullscreen",[&]{click("fullscreenButton");});
        ok &= w->visibility()==QWindow::FullScreen;
        QTest::mouseClick(w,Qt::LeftButton,Qt::NoModifier,QPoint(w->width()/2,w->height()/2));
        QTest::qWait(320);
        transition("exit-full",[&]{click("fullscreenButton");});
        ok &= w->visibility()==QWindow::Windowed && w->geometry()==normal;
        QSignalSpy changes(w,SIGNAL(controlsChanged()));
        transition("maximize",[&]{click("maximizeWindowButton");});
        ok &= maximizedWithControls(w);
        transition("restore",[&]{click("maximizeWindowButton");});
        qInfo()<<"chrome changes during maximize and restore"<<changes.count();
        ok &= changes.isValid() && changes.isEmpty() &&
              w->visibility()==QWindow::Windowed && w->geometry()==normal;
    }
    QObject::disconnect(observe);
    return ok;
}
