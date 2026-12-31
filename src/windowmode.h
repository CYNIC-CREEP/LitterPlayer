#pragma once
#include <QQuickWindow>
#include <QQuickItem>
#include <QPointer>
#include <QTimer>
#include <QEvent>
#include "video.h"
#ifdef PLAYER_QA
#include "presentprobe.h"
#endif
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <dwmapi.h>
#endif

// Keep the video and controls on one stable scene graph when the native
// window changes size. The compositor can clip the entire surface on Win11.
class WindowMode final : public QObject {
    Q_OBJECT
#ifdef Q_OS_WIN
    RECT normal{};
    bool cloaked=false;
    void reveal(QQuickWindow *window,bool timeout) {
        if(!cloaked || !window)return;
        const auto hwnd=reinterpret_cast<HWND>(window->winId());
        const BOOL off=FALSE;
        if(FAILED(DwmSetWindowAttribute(hwnd,DWMWA_CLOAK,&off,sizeof(off)))){
            window->setVisible(false);
            window->destroy();
            window->show();
        }
        cloaked=false;
#ifdef PLAYER_QA
        qInfo()<<"startup reveal"<<(timeout?"fallback":"video swap");
#else
        Q_UNUSED(timeout);
#endif
        window->update();
    }
    // The window is already borderless. Changing WS_* flags or calling
    // ShowWindow during full-screen exit exposes the background mid-resize.
    bool place(QQuickWindow *window,QWindow::Visibility mode) {
        const auto hwnd=reinterpret_cast<HWND>(window->winId());
        MONITORINFO monitor{};
        monitor.cbSize=sizeof(monitor);
        RECT current{};
        if(!GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&monitor)
           || !GetWindowRect(hwnd,&current))return false;
        if(currentMode==QWindow::Windowed)normal=current;
        RECT target=mode==QWindow::FullScreen?monitor.rcMonitor:
                    mode==QWindow::Maximized?monitor.rcWork:normal;
        if(mode==QWindow::Windowed && !MonitorFromRect(&target,MONITOR_DEFAULTTONULL)){
            // The original display was unplugged while playing.
            const auto work=monitor.rcWork;
            const LONG width=qMin(target.right-target.left,work.right-work.left);
            const LONG height=qMin(target.bottom-target.top,work.bottom-work.top);
            target.left=work.left+(work.right-work.left-width)/2;
            target.top=work.top+(work.bottom-work.top-height)/2;
            target.right=target.left+width;
            target.bottom=target.top+height;
        }
        if(EqualRect(&target,&current))return true;
        // Let Qt consume the new geometry before Windows asks for a paint.
        // Do not clear or synchronously paint the client area at its old size.
        const int width=target.right-target.left;
        const int height=target.bottom-target.top;
        const auto flags=SWP_NOACTIVATE|SWP_NOZORDER|SWP_NOOWNERZORDER|SWP_NOREDRAW|SWP_NOCOPYBITS;
        if(!SetWindowPos(hwnd,nullptr,target.left,target.top,width,height,flags))return false;
        // Qt may deliver the resize event after the next update request. Lay
        // out the root now, so the new back buffer never draws the old video
        // rectangle in one corner. The later resize confirms the same size.
        const auto ratio=window->devicePixelRatio();
        window->contentItem()->setSize(QSizeF(qRound(width/ratio),qRound(height/ratio)));
        return true;
    }
#endif
    QWindow::Visibility currentMode=QWindow::Windowed;
    QWindow::Visibility pending=QWindow::Hidden;
    bool changing=false;
    quint64 changeId=0;
    QMetaObject::Connection swap;
    QTimer watchdog;
    QPointer<QQuickWindow> active;
    // A resize invalidates the client pixels. Keep the old, complete frame
    // on screen until the Qt Quick render loop is ready for the next paint.
    bool eventFilter(QObject *obj,QEvent *event) override {
#ifdef Q_OS_WIN
        if(obj==active && event->type()==QEvent::UpdateRequest && pending!=QWindow::Hidden)
            commit();
#endif
        return false; // Qt must still process this very same update.
    }
    void commit() {
        if(!active || pending==QWindow::Hidden)return;
        auto *window=active.data();
        const auto mode=pending;
        pending=QWindow::Hidden; // before native calls can send another event
        const auto id=++changeId;
        swap=connect(window,&QQuickWindow::frameSwapped,this,[this,id]{
            if(changing && changeId==id && active && active->size()==active->contentItem()->size().toSize())
                finish();
        },Qt::QueuedConnection);
#ifdef Q_OS_WIN
        if(!place(window,mode)){
            window->setProperty("displayMode",int(currentMode));
            finish();
            return;
        }
#else
        window->setVisibility(mode);
#endif
        currentMode=mode;
        watchdog.start(400);
    }
    void finish() {
        if(!changing)return;
        QObject::disconnect(swap);
        watchdog.stop();
        changing=false;
        if(active)active->setProperty("switchingMode",false);
    }
public:
    WindowMode(){
        watchdog.setSingleShot(true);
        connect(&watchdog,&QTimer::timeout,this,[this]{
            if(pending!=QWindow::Hidden && active){
                // Occluded windows can stop receiving UpdateRequest.
                commit();
                if(active)active->update();
            }else finish();
        });
    }
    Q_INVOKABLE void open(QQuickWindow *window,Video *video) {
        active=window;
#ifdef Q_OS_WIN
        window->installEventFilter(this);
        const auto original=window->format();
        auto opaque=original;
        opaque.setAlphaBufferSize(0);
        window->setProperty("nativeCorners",true);
        window->setFormat(opaque);
        const auto hwnd=reinterpret_cast<HWND>(window->winId());
        const DWM_WINDOW_CORNER_PREFERENCE preference=DWMWCP_ROUND;
        if(FAILED(DwmSetWindowAttribute(hwnd,DWMWA_WINDOW_CORNER_PREFERENCE,
                                        &preference,sizeof(preference)))){
            // Unsupported on older desktops. Switch back before the first
            // exposure, while there is no graphics context to invalidate.
            window->destroy();
            window->setProperty("nativeCorners",false);
            window->setFormat(original);
        }
        const auto handle=reinterpret_cast<HWND>(window->winId());
        const BOOL on=TRUE;
        DwmSetWindowAttribute(handle,DWMWA_TRANSITIONS_FORCEDISABLED,&on,sizeof(on));
        cloaked=video && SUCCEEDED(DwmSetWindowAttribute(handle,DWMWA_CLOAK,&on,sizeof(on)));
        if(cloaked){
            connect(video,&Video::firstFramePresented,this,[this]{reveal(active,false);});
            // Slow driver initialization is not a decoded picture. At the old
            // timeout request another paint, without exposing an empty surface.
            QTimer::singleShot(1800,this,[this]{
                if(cloaked && active)active->update();
            });
            // Backstop for a broken renderer, missing clip or stalled I/O.
            QTimer::singleShot(6000,this,[this]{reveal(active,true);});
        }
#else
        Q_UNUSED(video);
#endif
#ifdef PLAYER_QA
        PresentationProbe::instance().watch(window);
#endif
        window->show();
    }

    Q_INVOKABLE bool change(QQuickWindow *window,int requested) {
        const auto mode=static_cast<QWindow::Visibility>(requested);
        if(!window || changing || (mode!=QWindow::FullScreen && mode!=QWindow::Maximized &&
                                  mode!=QWindow::Windowed))return false;
        if(currentMode==mode)return false;
        changing=true;
        pending=mode;
#ifdef Q_OS_WIN
        watchdog.start(80);
#else
        commit();
#endif
        window->update();
        return true;
    }
};
