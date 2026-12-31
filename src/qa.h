#include <QDesktopServices>
#include <QOperatingSystemVersion>
#include <QScreen>
#include "resizeprobe.h"
#include "coldprobe.h"
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif
static void logTest(QtMsgType, const QMessageLogContext &, const QString &msg) {
    QFile f("build-qa/qa.log");
    if(f.open(QIODevice::Append)) f.write(msg.toUtf8()+"\n");
}
static void testPlayer(QQuickWindow *w, Player *p) {
    QObject::connect(p,&Player::message,w,[](const QString &s){qInfo()<<"message"<<s;});
    if(qEnvironmentVariableIsSet("LITTER_COLD_SWITCH")){
        auto *video=w->findChild<Video *>();
        if(!video){QCoreApplication::exit(3);return;}
        QObject::connect(video,&Video::firstFramePresented,w,[w]{
            const bool result=probeFirstSwitch(w);
            qInfo()<<(result?"PASS":"FAIL")<<"first-frame mode changes";
            QCoreApplication::exit(result?0:4);
        },Qt::ConnectionType(Qt::QueuedConnection|Qt::SingleShotConnection));
        QTimer::singleShot(14000,w,[]{QCoreApplication::exit(7);});
        return;
    }
    QTimer::singleShot(qEnvironmentVariableIsSet("LITTER_DELAYED_FIRST_FRAME")?4100:1800,w,[=]{
        bool ok=true;
        auto check=[&](bool result,const char *label){
            qInfo()<<(result?"PASS":"FAIL")<<label<<p->position()<<p->duration()<<p->paused();
            if(!result)ok=false;
        };
        if(qEnvironmentVariableIsSet("LITTER_TEST_FORMATS")){
            const QStringList all=p->formats();
            check(!all.isEmpty() && QSet<QString>(all.begin(),all.end()).size()==all.size(),"unique extensions");
            p->setAutoNext(false);
            p->setResume(false);
            w->resize(640,360);
            w->setProperty("filmOnly",true);
            QTest::qWait(220);
            const auto sampleRoot=QDir::currentPath()+"/build-qa/video-samples";
            for(const auto &ext:all){
                const auto name=QStringLiteral("视频测试.")+ext;
                p->open(sampleRoot+"/"+name);
                const bool advancing=QTest::qWaitFor([&]{
                    return p->ready() && (p->demo() || (p->position()>=.16 && !p->paused()));
                },2400);
                const auto frame=w->grabWindow();
                int red=0,green=0,blue=0;
                for(int y=frame.height()/5;y<frame.height()*4/5;y+=16) {
                    for(int x=8;x<frame.width();x+=16){
                        auto c=frame.pixelColor(x,y);
                        if(c.red()>160 && c.green()<90 && c.blue()<90) ++red;
                        if(c.green()>160 && c.red()<90 && c.blue()<90) ++green;
                        if(c.blue()>160 && c.red()<90 && c.green()<90) ++blue;
                    }
                }
                char *path=mpv_get_property_string(p->handle(),"path");
                const auto current=QString::fromUtf8(path);
                mpv_free(path);
                const bool opened=p->ready() && !p->demo() && !p->details().isEmpty() && QFileInfo(current).fileName()==name;
                const bool inFolder=p->playlist().size()==all.size() && p->playlist().value(p->currentIndex())==name;
                const bool rendered=red>5 && green>5 && blue>5;
                check(opened && inFolder && advancing && rendered,qPrintable("decode "+ext));
                if(ext=="h264" && opened && p->duration()<=0){
                    w->setProperty("filmOnly",false);
                    const bool ticked=QTest::qWaitFor([&]{return p->position()>=1;},1500);
                    const auto elapsed=w->findChild<QQuickItem *>("elapsedLabel");
                    check(ticked && elapsed && elapsed->property("text").toString()!="00:00","raw stream elapsed time without timeline");
                    const bool reachedEnd=QTest::qWaitFor([&]{return p->ended();},2000);
                    p->toggle();
                    check(reachedEnd && QTest::qWaitFor([&]{return p->ready() && !p->paused() && p->position()>.08;},1500),
                          "raw stream reopens on replay");
                    w->setProperty("filmOnly",true);
                }
                if(!opened || !inFolder || !rendered || !advancing) {
                    qInfo()<<"file/queue/motion/colours"<<opened<<inFolder<<advancing<<red<<green<<blue;
                    frame.save("build-qa/diagnostic-"+ext+".png");
                }
            }
            QCoreApplication::exit(ok?0:4);
            return;
        }
        auto shot=[&](QString name){
            QTest::qWait(300);
            auto frame=w->grabWindow();
            frame.scaledToWidth(qMin(1280,frame.width()),Qt::SmoothTransformation).save("build-qa/"+name+".png");
        };
        auto itemFor=[&](auto&& self, QQuickItem *root,const QString &name)->QQuickItem*{
            if(root->objectName()==name)return root;
            for(auto *child:root->childItems()) if(auto *match=self(self,child,name))return match;
            return nullptr;
        };
        auto click=[&](const char *name, double pct=0.5){
            auto item=w->findChild<QQuickItem *>(name);
            if(!item)item=itemFor(itemFor,w->contentItem(),name);
            if(!item){check(false,name);return;}
            auto pt=item->mapToScene(QPointF(item->width()*pct,item->height()*.5)).toPoint();
            QTest::mouseClick(w,Qt::LeftButton,Qt::NoModifier,pt);
            QTest::qWait(300);
        };
        auto hoverAction=[&](const char *name,const char *glyph,const char *capture){
            auto row=itemFor(itemFor,w->contentItem(),name);
            auto icon=row?itemFor(itemFor,row,QString("settingIcon-")+glyph):nullptr;
            if(!icon || !icon->isVisible()){check(false,glyph);return;}
            // Compare settled hit areas; the sheet itself scales as it opens.
            const auto settled=QTest::qWaitFor([&]{
                for(auto *ancestor=row->parentItem();ancestor;ancestor=ancestor->parentItem())
                    if(!qFuzzyCompare(ancestor->scale(),1.))return false;
                return true;
            },1000);
            const auto rect=row->mapRectToScene(row->boundingRect());
            QTest::mouseMove(w,row->mapToScene(QPointF(row->width()*.76,row->height()*.5)).toPoint());
            // Observe an actual intermediate frame, even if the first paint
            // of a newly opened page takes longer than one refresh period.
            const auto intermediate=QTest::qWaitFor([&]{
                const auto heat=icon->property("progress").toDouble();
                return !p->motion() || (heat>0 && heat<1);
            },245);
            check(intermediate,qPrintable(QString("animated row ")+glyph));
            const bool finished=!p->motion() || QTest::qWaitFor([&]{
                return icon->property("progress").toDouble()>.99;
            },750);
            if(capture)shot(capture);
            const auto glass=itemFor(itemFor,row,"rowHighlight");
            check(glass && glass->isVisible() && glass->opacity()>.75 &&
                  glass->property("transmission").toDouble()>.65 &&
                  glass->property("surface").value<QObject*>()!=nullptr,
                  qPrintable(QString("live glass ")+glyph));
            if(glass && row->property("toggleRow").isValid() && !row->property("toggleRow").toBool()){
                auto *card=row->parentItem()->parentItem();
                const auto face=glass->mapRectToScene(glass->boundingRect());
                auto expected=card->mapRectToScene(card->boundingRect());
                if(row->property("sectionHeader").toBool()){
                    const auto divider=itemFor(itemFor,card,"formatsDivider");
                    if(!divider){check(false,"default formats divider");return;}
                    expected.setBottom(divider->mapToScene(QPointF()).y());
                }
                check(face==expected && rect==expected &&
                      qFuzzyCompare(glass->property("radius").toDouble(),card->property("radius").toDouble()),
                      qPrintable(QString("edge-to-edge rounded action ")+glyph));
            }
            check(settled && finished && row->mapRectToScene(row->boundingRect())==rect,
                  qPrintable(QString("stable hit area ")+glyph));
        };
        auto fillsDisplay=[&] {
            // Compare physical client pixels, including the taskbar area.
            // Window.FullScreen alone can survive an incorrect geometry change.
#ifdef Q_OS_WIN
            auto hwnd=reinterpret_cast<HWND>(w->winId());
            MONITORINFO monitor{};
            monitor.cbSize=sizeof(monitor);
            RECT client{};
            POINT origin{};
            if(!GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&monitor)
               || !GetClientRect(hwnd,&client) || !ClientToScreen(hwnd,&origin))return false;
            OffsetRect(&client,origin.x,origin.y);
            const auto &screen=monitor.rcMonitor;
            qInfo()<<"Fullscreen pixels"<<client.left<<client.top<<client.right<<client.bottom
                   <<"monitor"<<screen.left<<screen.top<<screen.right<<screen.bottom;
            const bool covered=EqualRect(&client,&screen);
#else
            const bool covered=w->geometry()==w->screen()->geometry();
#endif
            return covered && w->visibility()==QWindow::FullScreen && w->property("full").toBool();
        };
        if(qEnvironmentVariableIsSet("LITTER_FIT_PROBE")){
            for(const auto &test:QList<QPair<QString,double>>{{"wide",800./336},{"tall",9./16},
                        {"sar",4./3},{"normal",16./9},{"rotate",9./16}}){
                p->open("build-qa/fit/"+test.first+".mp4");
                QTest::qWait(640);
                if(!p->paused())p->toggle();
                const auto allocations=Video::allocations.load();
                for(int step=0;step<3;++step){
                    if(step)QTest::keyClick(w,step==1?Qt::Key_F11:Qt::Key_Escape);
                    w->setProperty("filmOnly",true);
                    QTest::qWait(330);
                    const auto picture=w->grabWindow();
                    const int width=picture.width(),height=picture.height();
                    if(!width || !height){check(false,"empty capture");continue;}
                    int columns=0,rows=0;
                    for(int x=0;x<width;++x)columns+=qGray(picture.pixel(x,height/2))>90;
                    for(int y=0;y<height;++y)rows+=qGray(picture.pixel(width/2,y))>90;
                    const double expected=qMin(double(width),height*test.second);
                    qInfo()<<"fit"<<test.first<<step<<picture.size()<<"area"<<columns<<rows<<"aspect"<<p->pictureAspect();
                    check(qAbs(columns-expected)<4 && qAbs(rows-expected/test.second)<4 &&
                          Video::allocations.load()==allocations,
                          qPrintable("preserved fit and texture "+test.first));
                }
            }
            QCoreApplication::exit(ok?0:4);return;
        }
        if(qEnvironmentVariableIsSet("LITTER_PRESENT_PROBE")){
            p->setAutoHide(false);
            const bool passed=PresentationProbe::instance().run(w);
            check(passed,"startup and fullscreen comparison");
            QCoreApplication::exit(ok?0:4);return;
        }
        if(qEnvironmentVariableIsSet("LITTER_RESIZE_PROBE")){
            const bool result=checkWindowTransitions(w,p);
            check(result,"continuous resize output");
            QCoreApplication::exit(ok?0:4);return;
        }
        if(qEnvironmentVariableIsSet("LITTER_SCREEN_ONLY")){
            const QSize target(1440,900);
            w->resize(target);QTest::qWait(500);
            qInfo()<<"16:10 request"<<target<<"actual"<<w->size()<<"DPR"<<w->devicePixelRatio();
            check(w->size()==target,"16:10 client height retained");
            shot("screen-16x10");
            w->resize(960,600);QTest::qWait(320);
            const QRect normal=w->geometry();
            click("fullscreenButton");QTest::qWait(300);
            check(fillsDisplay(),"button covers current monitor");
            shot("screen-full");
            QTest::mouseClick(w,Qt::LeftButton,Qt::NoModifier,QPoint(w->width()/2,w->height()/2));
            shot("screen-full-ui");
            check(fillsDisplay() && w->property("controls").toBool(),"controls overlay stays full screen");
            QTest::keyClick(w,Qt::Key_Escape);QTest::qWait(450);
            check(w->visibility()==QWindow::Windowed && w->geometry()==normal,"Esc restores previous geometry");
            QTest::keyClick(w,Qt::Key_F11);QTest::qWait(440);
            check(fillsDisplay(),"F11 covers current monitor");
            QTest::keyClick(w,Qt::Key_F11);QTest::qWait(440);
            check(w->visibility()==QWindow::Windowed && w->geometry()==normal,"F11 restores previous geometry");
            click("maximizeWindowButton");QTest::qWait(400);
            qInfo()<<"Maximized window"<<w->geometry()<<"work area"<<w->screen()->availableGeometry();
            check(maximizedWithControls(w) && w->height()>=w->screen()->availableGeometry().height()-1,
                  "maximize fills work area");
            QTest::keyClick(w,Qt::Key_F);QTest::qWait(450);
            check(fillsDisplay(),"maximized to full screen");
            QTest::keyClick(w,Qt::Key_Escape);QTest::qWait(450);
            check(maximizedWithControls(w),"Esc restores maximized state");
            click("maximizeWindowButton");QTest::qWait(320);
            qInfo()<<"window restored after maximize and full screen"<<w->geometry()<<"expected"<<normal;
            check(w->visibility()==QWindow::Windowed && w->geometry()==normal,"restore after nested full screen");
            QTest::keyClick(w,Qt::Key_F11);
            QTest::keyClick(w,Qt::Key_Escape);
            QTest::qWait(600);
            check(!w->property("switchingMode").toBool() && !w->property("full").toBool() &&
                  w->geometry()==normal && w->property("chrome").toReal()==1.,
                  "immediate Esc returns to the settled window");
            QCoreApplication::exit(ok?0:4);return;
        }
        auto testVolume=[&](bool capture) {
            auto find=[&](const char *name){return itemFor(itemFor,w->contentItem(),name);};
            auto *button=find("volumeButton"),*popup=find("volumePopup"),*slider=find("volumeRail");
            auto *tip=find("volumeTip"),*seek=find("timeline"),*knob=find("volumeThumb");
            if(!button || !popup || !slider || !tip || !seek || !knob){check(false,"volume controls present");return;}
            auto rect=[](QQuickItem *it){return it->mapRectToScene(it->boundingRect());};
            const auto level=p->volume();
            const auto position=p->position();
            const QString suffix=QString::number(w->width());
            const QPoint away(w->width()/2,w->height()/2);
            QTest::mouseMove(w,rect(button).center().toPoint());
            QTest::qWait(240);
            auto thick=[&]{return slider->property("thickness").toReal();};
            auto size=[&]{return knob->width()*knob->scale();};
            auto flush=[&]{return qFuzzyCompare(size(),thick()) && qFuzzyCompare(thick(),4.);};
            check(flush(),"volume knob flush with idle rail");
            const auto box=rect(popup);
            const QRectF safe(6,6,w->width()-12,w->height()-12);
            qInfo()<<"Volume bounds"<<w->size()<<w->devicePixelRatio()<<box;
            if(capture)shot("volume-"+suffix);
            check(popup->isVisible() && safe.contains(box) && box.bottom()<=rect(seek).top()-6,
                  "volume glass clears window edges and timeline");
            if(!safe.contains(box)){QTest::mouseMove(w,away);return;}
            auto at=[&](int x){return slider->mapToScene(QPointF(x,slider->height()/2)).toPoint();};
            const auto middle=at(qRound(slider->width()/2));
            QTest::mouseMove(w,middle);
            check(!p->motion() || QTest::qWaitFor([&]{return thick()>4 && thick()<6 && size()>4 && size()<12;},200),
                  "synchronized volume hover animation");
            QTest::qWait(240);
            check(qFuzzyCompare(thick(),6.) && qFuzzyCompare(size(),12.),"volume hover sizes");
            QTest::mousePress(w,Qt::LeftButton,Qt::NoModifier,middle);
            check(p->volume()==50,"volume midpoint");
            for(const int end:{0,100}){
                const auto dest=at(end==0?-7:qRound(slider->width())+7);
                QTest::mouseMove(w,dest);QTest::qWait(230);
                check(p->volume()==end && tip->isVisible() && safe.contains(rect(tip))
                      && box.contains(rect(knob)),end==0?"volume reaches zero":"volume reaches maximum");
                if(capture)shot("volume-"+suffix+"-"+QString::number(end));
            }
            QTest::mouseRelease(w,Qt::LeftButton,Qt::NoModifier,at(qRound(slider->width())+7));
            check(p->volume()==100 && qAbs(p->position()-position)<.05 && w->property("controls").toBool(),
                  "volume drag keeps playback position and controls");
            p->setVolume(level);
            QTest::mouseMove(w,rect(button).center().toPoint());QTest::qWait(205);
            check(flush() && popup->isVisible(),"volume knob settles while popup stays open");
            QTest::mouseMove(w,away);QTest::qWait(615);
            check(popup->isVisible() && popup->property("expanded").toBool(),"retain volume after adjustment");
            check(QTest::qWaitFor([&]{return !popup->isVisible();},2250),"volume fades after hold");
        };
        if(qEnvironmentVariableIsSet("LITTER_VOLUME_TIME")){
            auto *button=itemFor(itemFor,w->contentItem(),"volumeButton");
            auto *popup=itemFor(itemFor,w->contentItem(),"volumePopup");
            auto *slider=itemFor(itemFor,w->contentItem(),"volumeRail");
            if(!button || !popup || !slider){QCoreApplication::exit(4);return;}
            const QPoint away(w->width()/2,w->height()/2);
            const auto speaker=button->mapToScene(button->boundingRect().center()).toPoint();
            auto level=[&](double pct){return slider->mapToScene(QPointF(slider->width()*pct,slider->height()/2)).toPoint();};
            auto open=[&]{return popup->isVisible() && popup->property("expanded").toBool() && w->property("controls").toBool();};
            QElapsedTimer elapsed;
            auto verifyHold=[&](const char *what){
                QTest::qWait(1250);
                check(open(),"volume visible before timeout");
                const bool closed=QTest::qWaitFor([&]{return !popup->property("expanded").toBool();},1100);
                const auto ms=elapsed.elapsed();
                qInfo()<<what<<"hold (ms)"<<ms;
                check(closed && ms>=1420 && ms<1850,what);
                check(QTest::qWaitFor([&]{return !popup->isVisible();},500),"volume fade completes");
            };
            QTest::mouseMove(w,speaker);QTest::qWait(220);
            QTest::mouseMove(w,away);QTest::qWait(630);
            check(!popup->isVisible(),"plain hover closes quickly");
            p->setAutoHide(true);
            if(p->paused())p->toggle();
            QTest::mouseMove(w,speaker);QTest::qWait(200);
            QTest::mouseClick(w,Qt::LeftButton,Qt::NoModifier,speaker);elapsed.start();
            QTest::mouseMove(w,away);
            check(p->muted(),"speaker click still mutes");
            verifyHold("speaker click during playback");
            QTest::mouseMove(w,speaker);QTest::qWait(240);
            QTest::mouseClick(w,Qt::LeftButton,Qt::NoModifier,level(.25));
            QTest::qWait(930);
            QTest::mouseClick(w,Qt::LeftButton,Qt::NoModifier,level(.75));elapsed.start();
            check(!p->muted() && p->volume()>=74 && p->volume()<=76,"last edit applied");
            verifyHold("second slider click resets timeout");
            QTest::mouseMove(w,away);QTest::qWait(100);
            QTest::mouseMove(w,speaker);QTest::qWait(220);
            QTest::mouseMove(w,level(.5));QTest::mousePress(w,Qt::LeftButton,Qt::NoModifier,level(.5));
            QTest::qWait(3220);
            check(open() && slider->property("dragging").toBool(),"long drag keeps popup");
            QTest::mouseMove(w,level(.9));QTest::mouseRelease(w,Qt::LeftButton,Qt::NoModifier,level(.9));elapsed.start();
            QTest::mouseMove(w,away);
            verifyHold("drag release resets timeout");
            QCoreApplication::exit(ok?0:4);return;
        }
        if(qEnvironmentVariableIsSet("LITTER_VOLUME_ONLY")){
            for(const int width:{1120,640,849,850}){
                w->resize(width,qRound(width*9./16));QTest::qWait(260);
                testVolume(width==640 || width==1120);
            }
            QTest::keyClick(w,Qt::Key_F);QTest::qWait(380);
            QTest::mouseClick(w,Qt::LeftButton,Qt::NoModifier,QPoint(w->width()/2,w->height()/2));
            QTest::qWait(300);
            check(w->visibility()==QWindow::FullScreen && w->property("controls").toBool(),"full screen volume test");
            testVolume(false);
            QCoreApplication::exit(ok?0:4);return;
        }
        if(qEnvironmentVariableIsSet("LITTER_GLASS_ONLY")){
            QTest::mouseMove(w,QPoint(350,180));
            click("moreButton");
            hoverAction("historyButton","history","glass-menu");
            hoverAction("settingsButton","menuSettings","glass-gear");
            click("settingsButton");
            hoverAction("resumeSwitch","resume","glass-settings");
            click("backButton");
            p->open("build-qa/queue/片段 1.mp4");QTest::qWait(650);
            QTest::keyClick(w,Qt::Key_Comma,Qt::ControlModifier);QTest::qWait(350);
            click("settingsTab2");
            hoverAction("demoAction","film","glass-demo");
            hoverAction("folderAction","folder","glass-folder");
            hoverAction("defaultAppsRow","player","glass-about");
            QCoreApplication::exit(ok?0:4);return;
        }
        auto testWindowHover=[&](bool settings) {
            auto visible=[&](const char *name)->QQuickItem*{
                for(auto *item:w->findChildren<QQuickItem*>(name))
                    if(item->isVisible())return item;
                return nullptr;
            };
            auto centre=[](QQuickItem *item){
                return item->mapToScene(item->boundingRect().center()).toPoint();
            };
            const auto away=QPoint(w->width()/2,w->height()/2);
            const auto left=visible(settings?"minimizeWindowButton":"moreButton");
            const auto minimize=visible("minimizeWindowButton");
            const auto maximize=visible("maximizeWindowButton");
            const auto close=visible("closeWindowButton");
            if(!left||!minimize||!maximize||!close){check(false,"window buttons are visible");return;}
            QTest::mouseMove(w,centre(left));QTest::qWait(260);
            auto *lens=visible("titleHoverGlass");
            check(lens && (centre(lens)-centre(left)).manhattanLength()<=1,
                  settings?"settings initial hover":"player initial hover");
            if(!lens)return;
            bool continuous=true;
            bool tracked=true;
            auto sweep=[&](QQuickItem *item){
                QTest::mouseMove(w,centre(item));
                QTest::qWait(45);
                continuous &= lens->isVisible() && lens->opacity()>.80;
                tracked &= lens->parentItem()->property("current").value<QQuickItem *>()==item;
            };
            if(!settings){
                QTest::mouseMove(w,(centre(left)+centre(minimize))/2);
                QTest::qWait(20);
                sweep(minimize);
            }
            sweep(maximize);
            sweep(close);
            QTest::qWait(200);
            check(continuous && (centre(lens)-centre(close)).manhattanLength()<=1,
                  settings?"settings fast sweep to close":"player fast sweep across divider to close");
            sweep(maximize);sweep(minimize);
            QTest::qWait(205);
            check(continuous && (centre(lens)-centre(minimize)).manhattanLength()<=1,
                  "reverse sweep to minimize");
            sweep(maximize);QTest::qWait(200);
            check(continuous && (centre(lens)-centre(maximize)).manhattanLength()<=1,
                  "same highlight lands on maximize");
            check(tracked,"active target follows every pointer crossing");
            QTest::mouseMove(w,away);
            QTest::qWait(265);
            check(!lens->isVisible(),"hover fades after pointer leaves");
        };
        if (qEnvironmentVariableIsSet("LITTER_HOVER_ONLY")) {
            testWindowHover(false);
            w->setProperty("inSettings",true);QTest::qWait(300);
            testWindowHover(true);
            QCoreApplication::exit(ok?0:4);return;
        }
        if (qEnvironmentVariableIsSet("LITTER_RESTART_CASE")) {
            const auto stage=qEnvironmentVariable("LITTER_RESTART_CASE");
            const auto recent=p->history();
            const auto record=recent.isEmpty()?QVariantMap():recent.first().toMap();
            qInfo()<<"startup"<<stage<<"index"<<p->currentIndex()<<"demo"<<p->demo()
                   <<"position"<<p->position()<<"records"<<recent.size()<<"saved"<<record.value("time").toDouble();
            if(stage=="watch") {
                check(p->demo() && p->resume() && recent.isEmpty(),"fresh profile");
                p->openUrl(QUrl::fromLocalFile(QDir::currentPath()+"/build-qa/queue/片段 2.mp4"));
                check(QTest::qWaitFor([&]{return p->ready()&&!p->demo()&&!p->paused();},3000),"open course");
                p->seek(7.5);
                check(QTest::qWaitFor([&]{return p->position()>=7.45;},2500) &&
                      p->currentIndex()==1 && p->playlist().size()==3,"middle of course");
            } else if(stage=="reopen") {
                check(QCoreApplication::arguments().size()==1,"normal no-file launch");
                check(!recent.isEmpty() && p->title()=="片段 2" && p->ready() && !p->demo(),"restore last file");
                check(p->currentIndex()==1 && p->playlist().size()==3 && p->playlist().last()=="片段 10.mp4","restore folder queue");
                check(p->position()>=7.35 && p->position()<13 && !p->paused(),"continue saved time");
                shot("restart");
            } else if(stage=="pause") {
                check(p->currentIndex()==1 && p->position()>8,"second restart advances checkpoint");
                if(!p->paused())p->toggle();
                check(QTest::qWaitFor([&]{return p->paused();},1500),"pause before closing");
                p->seek(1.25);
                check(QTest::qWaitFor([&]{return qAbs(p->position()-1.25)<.08;},2000),"seek inside first two seconds");
            } else if(stage=="short") {
                const auto saved=record.value("time").toDouble();
                check(p->currentIndex()==1 && qAbs(saved-1.25)<.2 &&
                      p->position()>=saved && !p->paused(),"resume early paused position");
            } else if(stage=="explicit") {
                check(QCoreApplication::arguments().size()==2 && p->title()=="片段 10" && p->currentIndex()==2,"explicit file takes precedence");
                p->setResume(false);
            } else if(stage=="disabled"){
                check(p->demo() && p->paused() && !p->resume() && recent.size()>=1,"disabled starts preview without erasing history");
                p->setResume(true);
            } else if(stage=="finish") {
                check(p->resume() && p->title()=="片段 10","reenabling preserves last course");
                p->seek(23.5);
                check(QTest::qWaitFor([&]{return p->ended();},2500),"finish the last video");
            } else if(stage=="completed") {
                check(p->demo() && p->paused() && recent.size()>=2 &&
                      record.value("time").toDouble()==0,"completed video does not replay or open an older one");
                const auto file=QFileInfo(QSettings().fileName()).absolutePath()+"/临时课程.mp4";
                check(QFile::copy("build-qa/queue/片段 2.mp4",file),"create removable fixture");
                p->open(file);
                check(QTest::qWaitFor([&]{return p->ready() && !p->demo() && p->position()>.6;},3000),"watch removable fixture");
            } else if(stage=="missing") {
                check(p->paused() && p->demo() && record.value("time").toDouble()>.5 &&
                      record.value("name")=="临时课程","missing file falls back without losing its progress");
            } else {
                check(false,"unknown restart case");
            }
            QQuickItem *close=nullptr;
            for(auto *button:w->findChildren<QQuickItem *>("closeWindowButton"))
                if(button->isVisible() && button->isEnabled()){close=button;break;}
            check(close!=nullptr,"visible title-bar close");
            if(!ok){QCoreApplication::exit(4);return;}
            const auto pos=close->mapToScene(QPointF(close->width()/2,close->height()/2)).toPoint();
            QTimer::singleShot(3500,qApp,[]{QCoreApplication::exit(6);});
            QTest::mouseClick(w,Qt::LeftButton,Qt::NoModifier,pos);
            return;
        }
        check(p->ready() && p->demo() && p->paused() && p->duration()==24,"sample");
        auto enabled=[&](const char *n){auto item=w->findChild<QQuickItem *>(n);return item&&item->isEnabled();};
        const auto rail=w->findChild<QQuickItem *>("timeline");
        const auto thumb=w->findChild<QQuickItem *>("seekThumb");
        if(!rail || !thumb){qWarning()<<"Missing timeline"; QCoreApplication::exit(4); return;}
        const auto tall=[&]{return rail->property("thickness").toReal();};
        const auto dot=[&]{return thumb->height()*thumb->scale();};
        const QPoint away(315,190);
        const QPoint above=rail->mapToScene(QPointF(.35*rail->width(),rail->height()/2)).toPoint();
        QTest::mouseMove(w,away);
        shot("first");
        testVolume(false);
        testWindowHover(false);
        if(qEnvironmentVariableIsSet("LITTER_SETTINGS_CAPTURE") && p->demo()){
            // Only our own fixtures are shown. Capture the rendered UI using the
            // same pointer path and icon layers as normal playback.
            const QString mode=qEnvironmentVariable("LITTER_SETTINGS_CAPTURE");
            const bool more=mode=="more", about=mode=="about",volume=mode=="volume";
            QTest::mouseMove(w,away);
            w->resize(about?960:820,about?560:470);
            QTest::qWait(240);
            if(about){
                p->open("build-qa/queue/片段 1.mp4");
                QTest::qWait(650);
                if(p->demo()){QCoreApplication::exit(3);return;}
            }
            if(more)click("moreButton");
            else if(!volume){
                QTest::keyClick(w,Qt::Key_Comma,Qt::ControlModifier);
                QTest::qWait(400);
                if(about)click("settingsTab2");
            }
            QTest::mouseMove(w,QPoint(340,20));
            QTest::qWait(360);
            const char *anchor=volume?"volumeButton":more?"historyButton":about?"demoAction":"resumeSwitch";
            auto *row=itemFor(itemFor,w->contentItem(),anchor);
            if(!row || !row->isVisible()){QCoreApplication::exit(3);return;}
            const auto origin=row->mapToScene(QPointF(0,0));
            const double dpr=w->devicePixelRatio();
            QRectF view(0,origin.y()-53,origin.x()+277,row->height()*4+85);
            QList<QPoint> stops;
            if(more)view=QRectF(origin.x()-26,origin.y()-81,row->width()+52,row->height()*4+107);
            if(volume){
                view=QRectF(0,w->height()-192,240,192);
                const auto speaker=row->mapToScene(row->boundingRect().center()).toPoint();
                auto *bar=itemFor(itemFor,w->contentItem(),"volumeRail");
                const auto handle=bar->mapToScene(QPointF(bar->width()*p->volume()/100.,bar->height()/2)).toPoint();
                stops<<speaker<<handle<<speaker;
            }else if(about){
                view=QRectF(origin.x()-15,origin.y()-17,w->width()-origin.x()+3,220);
                for(const auto name:{"demoAction","folderAction","defaultAppsRow"}){
                    auto button=itemFor(itemFor,w->contentItem(),name);
                    if(!button || !button->isVisible()){QCoreApplication::exit(3);return;}
                    stops<<button->mapToScene(button->boundingRect().center()).toPoint();
                }
            }else{
                for(int i=0;i<4;++i)
                    stops<<(origin+QPointF(130,row->height()/2+i*(row->height()+(more?0:1)))).toPoint();
            }
            const QRect bounds=QRectF(view.topLeft()*dpr,view.size()*dpr).toAlignedRect();
            QDir().mkpath("build-qa/icons");
            QList<QPair<qint64,QImage>> frames;
            QElapsedTimer clock;clock.start();
            int state=-2;
            while(clock.elapsed()<stops.size()*650+840){
                const int i=static_cast<int>((clock.elapsed()+380)/650)-1;
                if(state!=i){
                    state=i;
                    QTest::mouseMove(w,stops.value(i,QPoint(340,20)));
                }
                QTest::qWait(13);
                frames.append({clock.elapsed(),w->grabWindow().copy(bounds)});
            }
            QFile file("build-qa/icons/frames.txt");
            file.open(QFile::WriteOnly);
            QTextStream out(&file);
            for(int i=0;i<frames.size();i++){
                const auto frame=QString("hover-%1.png").arg(i,4,10,QLatin1Char('0'));
                frames[i].second.save("build-qa/icons/"+frame);
                out<<"file '"<<frame<<"'\n";
                if(i+1<frames.size())out<<"duration "<<(frames[i+1].first-frames[i].first)/1000.0<<"\n";
            }
            qInfo()<<"icon animation frames"<<frames.size();
            QCoreApplication::exit(0);
            return;
        }
        const auto isTop=[&](){
#ifdef Q_OS_WIN
            return (GetWindowLongPtrW(reinterpret_cast<HWND>(w->winId()),GWL_EXSTYLE)&WS_EX_TOPMOST)!=0;
#else
            return w->flags().testFlag(Qt::WindowStaysOnTopHint);
#endif
        };
        const auto pin=w->findChild<QQuickItem*>("pinButton");
        const QRect initial=w->geometry();
        check(pin && pin->isVisible() && !isTop(),"pin initially inactive");
        if(!pin){QCoreApplication::exit(4);return;}
        const auto pinPt=pin->mapToScene(QPointF(pin->width()/2,pin->height()/2)).toPoint();
        // Optional capture is restricted to the built-in test clip and the toolbar.
        if(qEnvironmentVariableIsSet("LITTER_CAPTURE") && p->demo()){
            QDir().mkpath("build-qa/motion");
            QList<QPair<qint64,QImage>> frames;
            const double dpr=w->devicePixelRatio();
            const bool sweep=qEnvironmentVariable("LITTER_CAPTURE")=="toolbar";
            QList<QPoint> stops;
            if(sweep) {
                for(auto id:{"openButton","queueButton","pinButton","moreButton",
                             "minimizeWindowButton","maximizeWindowButton","closeWindowButton"}) {
                    for(auto *btn:w->findChildren<QQuickItem *>(id)) {
                        if(btn->isVisible()) {
                            stops<<btn->mapToScene(btn->boundingRect().center()).toPoint();
                            break;
                        }
                    }
                }
                if(stops.size()!=7){QCoreApplication::exit(4);return;}
                stops<<away;
            }
            const int startX=pinPt.x()-120;
            const QRect bounds=QRectF(startX*dpr,0,(sweep?w->width()-startX:190)*dpr,78*dpr).toAlignedRect();
            QElapsedTimer clock;clock.start();
            int event=0;
            const QList<int> times=sweep
                ? QList<int>{120,370,550,735,848,958,1068,1440,1550,1660,1950,2110,2310,2570}
                : QList<int>{130,430,730,1000,1130,1490,1760,2080,2200,2510};
            const int path[]={0,1,2,3,4,5,6,5,4,3,4,5,6,7};
            while(clock.elapsed()<2930) {
                if(event<times.size() && clock.elapsed()>=times[event]){
                    if(sweep)QTest::mouseMove(w,stops.at(path[event++]));
                    else switch(event++){
                    case 0:QTest::mouseMove(w,pinPt-QPoint(80,0));break;
                    case 1:QTest::mouseMove(w,pinPt-QPoint(40,0));break;
                    case 2:case 6:QTest::mouseMove(w,pinPt);break;
                    case 3:case 7:QTest::mousePress(w,Qt::LeftButton,Qt::NoModifier,pinPt);break;
                    case 4:case 8:QTest::mouseRelease(w,Qt::LeftButton,Qt::NoModifier,pinPt);break;
                    case 5:case 9:QTest::mouseMove(w,away);break;
                    }
                }
                QTest::qWait(8);
                frames.append({clock.elapsed(),w->grabWindow().copy(bounds)});
            }
            QFile sequence("build-qa/motion/frames.txt");
            sequence.open(QFile::WriteOnly);
            QTextStream out(&sequence);
            for(int i=0;i<frames.size();++i){
                auto name=QString("pin-%1.png").arg(i,4,10,QLatin1Char('0'));
                frames[i].second.save("build-qa/motion/"+name);
                out<<"file '"<<name<<"'\n";
                if(i+1<frames.size())out<<"duration "<<(frames[i+1].first-frames[i].first)/500.0<<"\n";
            }
            qInfo()<<"Motion frames"<<frames.size();
            QCoreApplication::exit(isTop()?4:0);
            return;
        }
        QTest::mouseMove(w,pinPt);QTest::qWait(160);
        QTest::mousePress(w,Qt::LeftButton,Qt::NoModifier,pinPt);
        QTest::qWait(85);
        const double peak=pin->property("ripple").toDouble();
        QTest::mouseRelease(w,Qt::LeftButton,Qt::NoModifier,pinPt);
        double rebound=0;
        for(int frame=0;frame<35;++frame){
            QTest::qWait(10);
            rebound=qMin(rebound,pin->property("ripple").toDouble());
        }
        qInfo()<<"ripple peak, recoil, settled"<<peak<<rebound<<pin->property("ripple").toDouble();
        if(p->motion())check(peak>.55 && rebound<-.01 && qAbs(pin->property("ripple").toDouble())<.01,"glass expands and rebounds");
        check(pin->property("lit").toBool() && pin->property("glyph")=="pin"
             && w->property("pinned").toBool() && isTop(),"native topmost and highlighted pin");
        QTest::mouseMove(w,away);shot("pinned");
        click("pinButton");
        check(!w->property("pinned").toBool() && !isTop() && w->geometry()==initial,"unpin native without moving");
        const auto pinBounds=pin->mapRectToScene(pin->boundingRect());
        for(int i=0;i<4;i++){
            QTest::mouseClick(w,Qt::LeftButton,Qt::NoModifier,pinPt);
            QTest::qWait(55);
        }
        QTest::qWait(410);
        check(!isTop() && pinBounds==pin->mapRectToScene(pin->boundingRect()) &&
              qAbs(pin->property("ripple").toReal())<.01,"rapid pin toggles keep stable target");
        auto clickImage=[&](){
            QTest::mouseClick(w,Qt::LeftButton,Qt::NoModifier,QPoint(w->width()/2,w->height()/2));
            QTest::qWait(400);
        };
        const auto header=w->findChild<QQuickItem *>("headerBar");
        const auto footer=w->findChild<QQuickItem *>("footerBar");
        auto filmOnly=[&](){return w->visibility()==QWindow::Windowed && w->geometry()==initial && !w->property("controls").toBool()
                && header && footer && !header->isVisible() && !footer->isVisible() && !enabled("playButton");};
        p->setAutoHide(false);
        clickImage();
        check(filmOnly()&&p->paused(),"single click goes to video only, still paused");
        QTest::mouseMove(w,QPoint(350,182));shot("film-only");
        check(filmOnly(),"motion alone keeps the window unobstructed");
        auto pointerShown=[&](){
            const auto area=itemFor(itemFor,w->contentItem(),"videoClicks");
            return area && area->property("cursorShape").toInt()==Qt::ArrowCursor &&
                   w->cursor().shape()!=Qt::BlankCursor;
        };
        check(pointerShown(),"arrow remains after manual hide");
        QTest::keyClick(w,Qt::Key_Space);QTest::qWait(420);
        check(filmOnly()&&!p->paused()&&p->position()>0,"space starts without tools");
        QTest::keyClick(w,Qt::Key_Space);QTest::qWait(200);
        check(filmOnly()&&p->paused(),"space pauses without tools");
        clickImage();
        check(w->visibility()==QWindow::Windowed&&w->geometry()==initial&&enabled("playButton")&&p->paused(),"second click reveals controls");
        shot("film-controls");
        clickImage();
        check(filmOnly()&&p->paused(),"third click hides controls");
        clickImage();click("fullscreenButton");
        check(fillsDisplay(),"dedicated full screen action");
        clickImage();click("fullscreenButton");
        check(w->visibility()==QWindow::Windowed && w->property("controls").toBool() && p->paused(),"full screen button restores window");
        p->setAutoHide(true);
        QTest::mouseMove(w,away);QTest::qWait(200);
        check(!enabled("previousButton")&&!enabled("nextButton"),"disabled sample ends");
        click("queueButton");shot("single");
        QTest::keyClick(w,Qt::Key_Escape);QTest::qWait(250);
        check(qFuzzyCompare(tall(),4.) && qFuzzyCompare(dot(),tall()),"thumb flush at idle");
        QTest::mouseMove(w,above);
        QTest::qWait(48);
        if(p->motion())check(tall()>4 && tall()<6,"hover transition intermediate");
        shot("hover");
        check(qFuzzyCompare(tall(),6.) && qFuzzyCompare(dot(),12.),"hover sizes");
        QTest::mouseMove(w,away);QTest::qWait(55);
        QTest::mouseMove(w,above);QTest::qWait(240);
        check(qFuzzyCompare(tall(),6.),"reverse hover during exit");
        QTest::mouseMove(w,away);QTest::qWait(230);
        check(qFuzzyCompare(dot(),tall()) && qFuzzyCompare(tall(),4.),"restore thin track");
        QTest::keyClick(w,Qt::Key_H,Qt::ControlModifier);
        shot("empty");
        check(w->property("pane").toString()=="history" && p->history().isEmpty(),"recent empty");
        QTest::keyClick(w,Qt::Key_Escape);QTest::qWait(250);
        click("moreButton");shot("more");
        auto *heading=itemFor(itemFor,w->contentItem(),"panelHeading");
        auto *line=itemFor(itemFor,w->contentItem(),"panelDivider");
        auto *firstAction=itemFor(itemFor,w->contentItem(),"historyButton");
        auto *lastAction=itemFor(itemFor,w->contentItem(),"settingsButton");
        if(heading && line && firstAction && lastAction){
            const double dpr=w->devicePixelRatio();
            const auto pic=w->grabWindow();
            const auto panel=heading->parentItem();
            const auto origin=panel->mapToScene(QPointF());
            const int top=qRound(origin.y()*dpr);
            const int end=qRound((origin.y()+line->y())*dpr);
            int first=end,last=top;
            for(int y=top;y<end;++y){
                for(int x=qRound((origin.x()+16)*dpr);x<qRound((origin.x()+70)*dpr);++x){
                    const auto px=pic.pixelColor(x,y);
                    if(qMin(px.red(),qMin(px.green(),px.blue()))>=180){
                        first=qMin(first,y);
                        last=qMax(last,y);
                    }
                }
            }
            qInfo()<<"More title padding (px)"<<first-top<<end-last-1;
            check(first<=last && qAbs((first-top)-(end-last-1))<=qCeil(dpr),"visible menu title optically centered");
            const auto upper=firstAction->mapToItem(panel,QPointF()).y()-line->y()-line->height();
            const auto lower=panel->height()-lastAction->mapToItem(panel,QPointF(0,lastAction->height())).y();
            check(qFuzzyCompare(upper,lower) && upper>0,"identical menu insets");
        }else check(false,"visible menu layout");
        hoverAction("historyButton","history","more-hover");
        hoverAction("cameraButton","camera",nullptr);
        hoverAction("tracksButton","tracks",nullptr);
        hoverAction("settingsButton","menuSettings","more-gear");
        click("settingsButton");QTest::mouseMove(w,QPoint(350,29));shot("settings");
        check(w->property("inSettings").toBool(),"full settings page");
        auto page=w->findChild<QQuickItem*>("settingsPage");
        if(page) {
            testWindowHover(true);
            check(itemFor(itemFor,w->contentItem(),"settingsBackdrop")!=nullptr,"settings use video glass");
            auto *row=itemFor(itemFor,w->contentItem(),"resumeSwitch");
            auto *symbol=itemFor(itemFor,w->contentItem(),"settingIcon-resume");
            if(row&&symbol) {
                auto before=symbol->mapRectToScene(symbol->boundingRect());
                auto inside=row->mapToScene(QPointF(row->width()*.64,row->height()*.5)).toPoint();
                QTest::mouseMove(w,inside);QTest::qWait(65);
                auto t=symbol->property("progress").toReal();
                check(!p->motion() || (t>0&&t<1),"row hover animates line icon");
                shot("settings-hover");
                check((!p->motion()||symbol->property("progress").toReal()>.99) &&
                       symbol->mapRectToScene(symbol->boundingRect())==before,"fixed hover geometry");
                QTest::mouseMove(w,QPoint(340,24));QTest::qWait(290);
                check(qFuzzyIsNull(symbol->property("progress").toReal()),"icon settles on exit");
            }else check(false,"settings artwork found");
            click("settingsTab1");shot("keys");
            check(page->property("tab").toInt()==1,"settings tab navigation");
            qInfo()<<"Windows registration"<<p->registered();
            click("settingsTab2");shot("about");
            check(!itemFor(itemFor,w->contentItem(),"settingsTab3") && enabled("defaultAppsRow"),"formats moved under About");
            check(page->property("activeFormats").toStringList()==p->defaultFormats(),"current handler counts");
            auto *ver=itemFor(itemFor,w->contentItem(),"versionLabel");
            check(ver && ver->property("font").value<QFont>().pixelSize()==13,"smaller version label");
            check(!itemFor(itemFor,w->contentItem(),"defaultAppsButton"),"no redundant default button");
            auto associationRow=itemFor(itemFor,w->contentItem(),"defaultAppsRow");
            check(associationRow && associationRow->property("label")=="默认播放器" &&
                  !associationRow->property("toggleRow").toBool(),"single default player action");
            hoverAction("defaultAppsRow","player","about-hover");
            auto mark=itemFor(itemFor,w->contentItem(),"settingIcon-player");
            check(mark && mark->property("symbol")=="player" && !itemFor(itemFor,w->contentItem(),"defaultPlayerIcon"),
                  "default label has a generic player glyph");
            // Intercept the scheme at the OS boundary, leaving the real click path intact.
            QDesktopServices::setUrlHandler("ms-settings",p,"captureSettingsPage");
            QSignalSpy settingsUrls(p,&Player::settingsRequested);
            click("defaultAppsRow",.47);
            click("defaultAppsRow",.96);
            check(settingsUrls.size()==1,"rapid clicks produce one Settings request");
            const QString expected=p->registered() && QOperatingSystemVersion::current().microVersion()>=22621
                ? "ms-settings:defaultapps?registeredAppUser=LitterPlayer" : "ms-settings:defaultapps";
            check(!settingsUrls.isEmpty()&&settingsUrls.first().first().toUrl()==QUrl(expected),"correct Settings URI");
            QMetaObject::invokeMethod(page,"refreshFormats");
            click("moreFormats");
            check(page->property("expanded").toBool(),"expand supported formats");
            shot("formats");
            click("moreFormats");
            QTest::qWait(750);
            check(!page->property("expanded").toBool() && settingsUrls.size()==1,"refresh and collapse never relaunch Settings");
            click("defaultAppsRow",.04);
            check(settingsUrls.size()==2,"a later deliberate click can reopen Settings");
            QDesktopServices::unsetUrlHandler("ms-settings");
            click("settingsTab0");
            click("autoNextSwitch");check(!p->autoNext(),"folder playback preference off");
            click("autoNextSwitch");check(p->autoNext(),"folder playback preference on");
        }
        QTest::keyClick(w,Qt::Key_Escape);
        QTest::qWait(240);
        check(!w->property("inSettings").toBool() && w->property("pane").toString().isEmpty(),"close panel");
        QTest::keyClick(w,Qt::Key_F);QTest::qWait(480);
        check(fillsDisplay(),"full screen");
        QTest::keyClick(w,Qt::Key_Escape);QTest::qWait(480);
        check(w->visibility()==QWindow::Windowed,"restore");
        check(p->metaObject()->indexOfProperty("reduce")==-1,"removed motion override");
        QTest::mouseMove(w,QPoint(350,240));
        click("playButton");QTest::qWait(400);
        check(!p->paused() && p->position()>0,"play");
        clickImage();check(filmOnly()&&!p->paused(),"single click keeps playing");
        clickImage();check(enabled("playButton")&&w->visibility()==QWindow::Windowed && w->geometry()==initial&&!p->paused(),"show tools keeps playing");
        QTest::keyClick(w,Qt::Key_Escape);QTest::qWait(280);
        QTest::mouseMove(w,QPoint(w->width()/2,w->height()/2));
        QTest::qWait(2650);
        check(!w->property("controls").toBool(),"auto-hide");
        check(pointerShown(),"arrow remains after auto-hide");
        QTest::mouseMove(w,QPoint(320,230));
        QTest::qWait(230);
        check(w->property("controls").toBool(),"wake on hover");
        QTest::keyClick(w,Qt::Key_Space);QTest::qWait(230);
        check(p->paused(),"pause");
        click("timeline",0.42);
        check(qAbs(p->position()-10.08)<.15,"seek");
        QTest::mouseMove(w,away);shot("position");
        check(qFuzzyCompare(dot(),tall()) && p->position()>0,"thumb flush mid-video");
        QTest::mousePress(w,Qt::LeftButton,Qt::NoModifier,above);
        QTest::mouseMove(w,above-QPoint(28,56));QTest::qWait(220);
        check(rail->property("dragging").toBool() && qFuzzyCompare(tall(),6.),"drag outside retains emphasis");
        QTest::mouseRelease(w,Qt::LeftButton,Qt::NoModifier,above-QPoint(28,56));
        QTest::qWait(260);
        check(qFuzzyCompare(dot(),4.) && !rail->property("dragging").toBool(),"outside release collapses");
        auto pos=p->position();
        QTest::keyClick(w,Qt::Key_Period);QTest::qWait(200);
        check(p->position()>pos && p->paused(),"frame");
        QTest::keyClick(w,Qt::Key_Comma);QTest::qWait(260);
        check(qAbs(p->position()-pos)<.03,"back frame");
        QTest::keyClick(w,Qt::Key_M);QTest::qWait(80);
        check(p->muted(),"mute");p->setMuted(false);
        w->resize(640,360);shot("small");
        testVolume(false);
        if(!QTest::qWaitForWindowActive(w,2500)) qWarning()<<"window not active for shortcut";
        QTest::keyClick(w,Qt::Key_Comma,Qt::ControlModifier);shot("settings-small");
        check(w->property("inSettings").toBool(),"settings shortcut");
        click("settingsTab2");shot("about-small");click("settingsTab0");
        click("backButton");
        check(!w->property("inSettings").toBool() && p->paused(),"settings back keeps pause");
        click("speedButton");shot("speed");
        QTest::keyClick(w,Qt::Key_Escape);
        QTest::qWait(200);
        w->resize(1040,585);
        p->open("build-qa/中文 测试.mkv");QTest::qWait(950);
        check(p->ready() && !p->demo() && p->tracks().size()==3,"local+tracks");
        w->setProperty("pane","tracks");shot("tracks");
        w->setProperty("pane","");QTest::qWait(180);
        QTest::keyClick(w,Qt::Key_Comma,Qt::ControlModifier);QTest::qWait(260);
        click("settingsTab2");shot("about-video");
        hoverAction("demoAction","film","about-film");
        hoverAction("folderAction","folder","about-folder");
        hoverAction("defaultAppsRow","player","about-video-hover");
        click("settingsTab0");click("backButton");
        p->track("sub",1); QTest::qWait(300);
        check(p->tracks().size()==3&&p->tracks().last().toMap()["selected"].toBool(),"subtitles");
        p->track("audio",2);QTest::qWait(350);
        auto tracks=p->tracks();
        check(tracks.size()==3 && tracks.at(1).toMap()["selected"].toBool(),"select audio");
        p->setSpeed(1.5);
        p->seek(6);QTest::qWait(650);
        if(!p->paused())p->toggle();
        QTest::qWait(250);shot("local");
        check(p->speed()==1.5 && p->position()>6,"speed");
        auto last=p->position();
        p->open("");QTest::qWait(500);
        click("moreButton");click("historyButton");shot("history");
        check(p->history().size()==1,"history");
        QTest::keyClick(w,Qt::Key_Escape);
        p->open("build-qa/中文 测试.mkv");QTest::qWait(500);
        check(p->position()>=last-.2 && p->position()<last+1.2,"resume");
        p->remove(0);p->save();
        check(p->history().isEmpty(),"remove");
        p->open("build-qa/queue/片段 2.mp4");QTest::qWait(700);
        check(p->currentIndex()==1 && p->playlist().size()==3 && p->playlist().last()=="片段 10.mp4","natural ordering");
        check(enabled("nextButton") && enabled("previousButton"),"both directions");
        click("queueButton");shot("playlist");
        QTest::keyClick(w,Qt::Key_Escape);QTest::qWait(180);
        QTest::keyClick(w,Qt::Key_Comma,Qt::ControlModifier);
        QTest::qWait(320);
        check(p->paused() && w->property("inSettings").toBool(),"settings pauses playback");
        QTest::keyClick(w,Qt::Key_Escape);QTest::qWait(330);
        check(!p->paused() && !w->property("inSettings").toBool(),"settings resumes playback");
        click("previousButton");QTest::qWait(500);
        check(p->currentIndex()==0 && !enabled("previousButton") && enabled("nextButton"),"previous to first");
        auto firstPos=p->position();
        click("previousButton");
        check(p->position()>firstPos && p->currentIndex()==0 && !p->paused(),"disabled click ignored");
        p->seek(22.9);QTest::qWait(1800);
        check(p->currentIndex()==1 && !p->paused() && p->ready(),"automatic advance");
        click("nextButton");QTest::qWait(500);
        check(p->currentIndex()==2 && !enabled("nextButton") && enabled("previousButton"),"next to last");
        p->seek(23.4);QTest::qWait(1350);
        check(p->currentIndex()==2 && p->ended(),"stop at last");
        click("queueButton");
        click("queueRow0");QTest::qWait(650);
        check(p->currentIndex()==0 && p->ready() && !p->paused() && w->property("pane").toString().isEmpty(),"choose first entry from list");
        p->setAutoNext(false);p->seek(23.4);QTest::qWait(1500);
        check(p->currentIndex()==0 && p->ended(),"auto-next off stops at EOF");
        p->setAutoNext(true);
        while(!p->history().isEmpty())p->remove(0);
        if(QFileInfo::exists("build-qa/white/screen.mp4")){
            p->open("build-qa/white/screen.mp4");QTest::qWait(700);
            if(!p->paused())p->toggle();
            shot("bright");
            // Compare the unplayed track with the video directly above and
            // below it, averaging across the grid in the white video fixture.
            const auto bright=w->grabWindow();
            const double ratio=w->devicePixelRatio();
            const int mid=qRound(rail->mapToScene(rail->boundingRect().center()).y()*ratio);
            const int step=qRound(6*ratio);
            auto luma=[&](int y){
                double sum=0;
                const int from=bright.width()/2,to=bright.width()*4/5;
                for(int x=from;x<to;++x)sum+=qGray(bright.pixel(x,y));
                return sum/(to-from);
            };
            const double separation=luma(mid)-.5*(luma(mid-step)+luma(mid+step));
            qInfo()<<"Unplayed track brightness delta"<<separation;
            check(separation>18,"unplayed rail visible on white video");
            click("moreButton");
            hoverAction("historyButton","history","bright-more");
            QTest::keyClick(w,Qt::Key_Escape);QTest::qWait(220);
            QTest::keyClick(w,Qt::Key_Comma,Qt::ControlModifier);
            QTest::mouseMove(w,QPoint(340,25));
            shot("bright-settings");
            click("settingsTab2");
            hoverAction("defaultAppsRow","player","bright-about");
            click("backButton");
            if(p->history().size())p->remove(0);
        }
        p->open("build-qa/broken.mp4");QTest::qWait(800);
        check(p->demo() && p->ready(),"invalid recovery");
        QCoreApplication::exit(ok?0:4);
    });
}
