#pragma once
// Enter from the first presented picture, without waiting for the normal
// integration harness. No grabWindow/readback in the timed interval.
#include <QElapsedTimer>
#include <QTest>
#include <QQuickWindow>
#include <atomic>
#include <memory>
#include "video.h"

static bool probeFirstSwitch(QQuickWindow *w){
    const auto initial=w->geometry();
    bool passed=true;
    struct Timing {
        QElapsedTimer clock;
        std::atomic<qint64> first{-1},resized{-1};
        std::atomic<int> shocks{0};
    };
    for(int round=0;round<4;++round){
        for(bool enter:{true,false}){
            const auto before=Video::allocations.load();
            auto sample=std::make_shared<Timing>();
            const QSize target=enter?w->screen()->size():initial.size();
            const auto resize=QObject::connect(w->contentItem(),&QQuickItem::widthChanged,w,[sample]{
                sample->resized=sample->clock.nsecsElapsed()/1000;
            });
            const auto measure=QObject::connect(w,&QQuickWindow::frameSwapped,w,[w,sample,enter,target]{
                if(w->property("full").toBool()!=enter || w->contentItem()->size().toSize()!=target)return;
                qint64 expected=-1;
                sample->first.compare_exchange_strong(expected,sample->clock.nsecsElapsed()/1000);
                if(w->property("chrome").toDouble()!=(enter?0.:1.))++sample->shocks;
            },Qt::DirectConnection);
            sample->clock.start();
            QTest::keyClick(w,enter?Qt::Key_F11:Qt::Key_Escape);
            const auto returned=sample->clock.nsecsElapsed()/1000;
            const bool done=QTest::qWaitFor([&]{
                return sample->first>=0 && !w->property("switchingMode").toBool();
            },1250);
            QTest::qWait(105);
            QObject::disconnect(measure);
            QObject::disconnect(resize);
            const int allocations=Video::allocations.load()-before;
            qInfo()<<"cold switch"<<round<<(enter?"enter":"escape")
                   <<"dispatch us"<<returned<<"swap us"<<sample->first.load()
                   <<"allocs"<<allocations<<"partial"<<sample->shocks.load()<<"resized us"<<sample->resized.load()
                   <<w->geometry();
            passed &= done && !allocations && sample->shocks==0 && (enter? w->size()==w->screen()->size():w->geometry()==initial);
        }
    }
    return passed;
}
