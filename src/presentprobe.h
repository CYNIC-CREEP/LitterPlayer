#pragma once
// Test-only scan lines from the actual OpenGL target. Install before show(),
// not in the delayed integration runner. Use the paused built-in clip so
// every target size has a deterministic, settled reference.
#include <QElapsedTimer>
#include <QOpenGLFunctions>
#include <QOpenGLContext>
#include <QQuickWindow>
#include <QTest>
#include <QMutex>
#include <array>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <dwmapi.h>
#endif

class PresentationProbe {
    static constexpr int cols=67,rows=17;
    bool motion=false;
    struct Frame {
        QSize size;
        qint64 ms=0;
        bool cloaked=false;
        std::array<QRgb,cols*rows> points;
        int runs=0,bright=0,blend=0,centre=0;
    };
    QElapsedTimer timer;
    QMutex mutex;
    QVector<Frame> captures;
    QMetaObject::Connection hook;
    void capture(QQuickWindow *window,WId id){
        Frame image;
        image.ms=timer.elapsed();
#ifdef Q_OS_WIN
        DWORD cloak=0;
        DwmGetWindowAttribute(reinterpret_cast<HWND>(id),DWMWA_CLOAKED,&cloak,sizeof(cloak));
        image.cloaked=(cloak & DWM_CLOAKED_APP)!=0;
#endif
        window->beginExternalCommands();
        auto *context=QOpenGLContext::currentContext();
        if(context){
            auto gl=context->functions();
            GLint rect[4]={};
            gl->glGetIntegerv(GL_VIEWPORT,rect);
            const int width=rect[2],height=rect[3];
            image.size=QSize(width,height);
            if(width>0 && height>0){
                QVector<QRgb> line(width);
                for(int y=0;y<rows;++y){
                    gl->glReadPixels(0,(2*y+1)*height/(2*rows),width,1,GL_RGBA,GL_UNSIGNED_BYTE,line.data());
                    if(motion && y==rows/2){
                        bool inside=false;
                        for(int x=0;x<width;++x){
                            const int l=qGray(line.at(x));
                            if(l>=180){
                                if(!inside)++image.runs;
                                ++image.bright;
                                image.centre=x;
                            }
                            if(l>64 && l<180)++image.blend;
                            inside=l>=180;
                        }
                    }
                    for(int x=0;x<cols;++x)
                        image.points[y*cols+x]=line[(2*x+1)*width/(2*cols)];
                }
                QMutexLocker lock(&mutex);
                captures<<image;
            }
        }
        window->endExternalCommands();
    }
    bool examine(const char *name,const QSize &target,bool controls){
        QMutexLocker lock(&mutex);
        if(captures.isEmpty())return false;
        const auto &last=captures.last();
        int inspected=0,stale=0,edges=0,hidden=0,badSize=0,first=-1;
        bool reached=false;
        int moved=0,prior=-1;
        for(const Frame &frame:captures){
            if(frame.cloaked){++hidden;continue;}
            if(first<0)first=int(frame.ms);
            if(frame.size!=target){if(reached)++badSize;continue;}
            reached=true;
            ++inspected;
            if(motion){
                if(prior>=0 && prior!=frame.centre)++moved;
                prior=frame.centre;
                // A second image, a partial old frame, or a black frame
                // changes the count, width, or edge profile of this one bar.
                if(frame.runs!=1 || qAbs(frame.bright-qRound(target.width()*.075))>4 || frame.blend>10){
                    ++stale;
                    qInfo()<<"bar mismatch"<<frame.ms<<frame.runs<<frame.bright<<frame.blend;
                }
                continue;
            }
            int scene=0,chrome=0;
            for(int i=0;i<cols*rows;++i){
                const auto a=frame.points[i],b=last.points[i];
                const auto delta=qAbs(qRed(a)-qRed(b))+qAbs(qGreen(a)-qGreen(b))+qAbs(qBlue(a)-qBlue(b));
                if(delta>18 || qAlpha(a)<245){
                    if(i<2*cols || i>=(rows-2)*cols)++chrome;else ++scene;
                }
            }
            if(scene>0)++stale;
            if(chrome>0)++edges;
            if(scene || chrome)qInfo()<<"transient"<<name<<frame.ms<<scene<<chrome;
        }
        const bool video=motion ? moved>0 : qGray(last.points[(cols*rows)/2])>50;
        qInfo()<<"scan"<<name<<"target"<<target<<"first"<<first<<"visible"<<inspected
               <<"hidden"<<hidden<<"scene"<<stale<<"edges"<<edges<<"reversal"<<badSize<<"moves"<<moved;
        captures.clear();
        return reached && video && !stale && !edges && !badSize && controls;
    }
public:
    static PresentationProbe &instance(){static PresentationProbe p;return p;}
    void watch(QQuickWindow *w){
        if(!qEnvironmentVariableIsSet("LITTER_PRESENT_PROBE"))return;
        motion=qEnvironmentVariable("LITTER_PRESENT_PROBE")=="motion";
        timer.start();
        hook=QObject::connect(w,&QQuickWindow::afterRendering,w,[this,w,id=w->winId()]{capture(w,id);},Qt::DirectConnection);
    }
    bool run(QQuickWindow *w){
        auto check=[&](const char *name,bool visible){
            w->update();
            QTest::qWait(320);
            return examine(name,w->size()*w->devicePixelRatio(),w->property("controls").toBool()==visible);
        };
        const bool expected=w->property("controls").toBool();
        bool ok=check("startup",expected);
        const auto geometry=w->geometry();
        const QPoint centre(geometry.width()/2,geometry.height()/2);
        QTest::mouseMove(w,centre);
        for(int i=0;i<3;++i){
            if(i==0){
                auto *b=w->findChild<QQuickItem *>("fullscreenButton");
                if(!b)return false;
                auto at=b->mapToScene(b->boundingRect().center()).toPoint();
                QTest::mouseMove(w,at);QTest::qWait(230);
                QTest::mouseClick(w,Qt::LeftButton,Qt::NoModifier,at);
            }else QTest::keyClick(w,Qt::Key_F11);
            ok &= check("enter",false);
            if(i==2){
                QTest::mouseClick(w,Qt::LeftButton,Qt::NoModifier,centre);
                QTest::qWait(260);
            }
            QTest::keyClick(w,Qt::Key_Escape);
            ok &= check("escape",true);
            ok &= w->geometry()==geometry;
        }
        QObject::disconnect(hook);
        return ok;
    }
};
