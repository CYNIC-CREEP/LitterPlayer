#include "player.h"
#include "version.h"
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QDateTime>
#include <QFileInfo>
#include <QFile>
#include <QOperatingSystemVersion>
#include <QStandardPaths>
#include <QTimer>
#include <QCollator>
#include <algorithm>
#include <cmath>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#include <shlwapi.h>
#endif

namespace {
double resumeOffset(const QVariantMap &record) {
    const double position=record.value("time").toDouble();
    const double duration=record.value("duration").toDouble();
    // A completed file is stored at zero. Never seek a stream without a duration.
    if(!std::isfinite(position) || !std::isfinite(duration) ||
       position<=0 || position>=duration) return 0;
    return position;
}
}

Player::Player(QObject *parent):QObject(parent) {
    sample=QCoreApplication::applicationDirPath()+"/Sundown.mp4";
    vol=qBound(0,settings.value("volume",70).toInt(),100);
    hide=settings.value("autoHide",true).toBool();
    advance=settings.value("autoNext",true).toBool();
    remember=settings.value("resume",true).toBool();
    recent=settings.value("recent").toList();
    core=mpv_create();
    if (!core) qFatal("mpv_create failed");
    for (auto [key,value] : std::initializer_list<std::pair<const char*,const char*>>{
        {"config","no"},{"vo","libmpv"},{"hwdec","auto-safe"},{"keep-open","yes"},
        {"input-default-bindings","no"},{"osd-level","0"},{"osc","no"},{"idle","yes"},
        {"screenshot-format","png"},{"load-scripts","no"},{"sub-auto","fuzzy"},
        {"audio-display","no"},{"volume-max","100"},{"pause","yes"}})
        if (mpv_set_option_string(core,key,value)<0) qWarning("Unsupported mpv option %s",key);
    mpv_set_option_string(core,"volume",QByteArray::number(vol).constData());
    if (mpv_initialize(core)<0) qFatal("mpv_initialize failed");
    mpv_observe_property(core,1,"time-pos",MPV_FORMAT_DOUBLE);
    mpv_observe_property(core,2,"duration",MPV_FORMAT_DOUBLE);
    mpv_observe_property(core,3,"pause",MPV_FORMAT_FLAG);
    mpv_observe_property(core,4,"eof-reached",MPV_FORMAT_FLAG);
    mpv_observe_property(core,5,"track-list",MPV_FORMAT_NONE);
    mpv_set_wakeup_callback(core,[](void *p) {
        auto self=static_cast<Player *>(p);
        QMetaObject::invokeMethod(self,&Player::process,Qt::QueuedConnection);
    },this);
    auto checkpoint=new QTimer(this);
    connect(checkpoint,&QTimer::timeout,this,[this] { if (!stopped && !demo()) save(); });
    checkpoint->start(15000);
}
Player::~Player() {
    mpv_set_wakeup_callback(core,nullptr,nullptr);
    mpv_terminate_destroy(core);
}
void Player::start() {
    if (started) return;
    started=true;
    const auto args=QCoreApplication::arguments();
    if(args.size()>1) {
        open(args.at(1));
        return;
    }
    // Recent items are newest first. Reuse the normal open path so the folder
    // queue is rebuilt and an unavailable file never starts an unrelated video.
    if(remember && !recent.isEmpty()) {
        const auto last=recent.constFirst().toMap();
        const auto filename=last.value("path").toString();
        if(resumeOffset(last)>0 && QFileInfo(filename).isAbsolute() && filename!=sample) {
            open(filename);
            return;
        }
    }
    open(sample);
}
QString Player::str(const char *key) {
    char *s=mpv_get_property_string(core,key);
    QString result=QString::fromUtf8(s);mpv_free(s);
    return result;
}
QString Player::title() const { return demo()?"落日航线":QFileInfo(path).completeBaseName(); }
QString Player::version() const { return DISPLAY_VERSION; }
QStringList Player::formats() const {
    QFile list(":/src/formats.txt");
    if(!list.open(QIODevice::ReadOnly | QIODevice::Text)) return {};
    return QString::fromLatin1(list.readAll()).split('\n',Qt::SkipEmptyParts);
}
bool Player::registered() const {
#ifdef Q_OS_WIN
    const auto read=[](const QString &key,const QString &name) {
        QSettings reg("HKEY_CURRENT_USER\\Software\\"+key,QSettings::NativeFormat);
        return reg.value(name).toString();
    };
    const auto caps=read("RegisteredApplications","LitterPlayer");
    if(caps.compare("Software\\LitterPlayer\\Capabilities",Qt::CaseInsensitive)!=0) return false;
    const QString cmd=read("Classes\\LitterPlayer.Video\\shell\\open\\command",".");
    return cmd.startsWith('"') && cmd.endsWith("\" \"%1\"") &&
        QFileInfo(cmd.section('"',1,1)).isFile() &&
        read("LitterPlayer\\Capabilities\\FileAssociations",".mp4")=="LitterPlayer.Video";
#else
    return false;
#endif
}
QStringList Player::defaultFormats() const {
    QStringList active;
#ifdef Q_OS_WIN
    const auto extensions=formats();
    wchar_t program[32768];
    for (const QString &extension:extensions) {
        const auto suffix=("."+extension).toStdWString();
        DWORD length=DWORD(std::size(program));
        if (AssocQueryStringW(ASSOCF_INIT_IGNOREUNKNOWN,ASSOCSTR_EXECUTABLE,
                              suffix.c_str(),L"open",program,&length)==S_OK &&
            QFileInfo(QString::fromWCharArray(program)).fileName().compare(
                "LitterPlayer.exe",Qt::CaseInsensitive)==0)
            active.append(extension);
    }
#endif
    return active;
}
void Player::defaultApps() {
#ifdef Q_OS_WIN
    // One explicit click hands control to Windows. Never open a file-type picker.
    if(lastSettingsRequest.isValid() && lastSettingsRequest.elapsed()<1500)return;
    lastSettingsRequest.start();
    const bool direct=registered() && QOperatingSystemVersion::current().microVersion()>=22621;
    const QUrl page(direct ? "ms-settings:defaultapps?registeredAppUser=LitterPlayer" :
                             "ms-settings:defaultapps");
    if(!QDesktopServices::openUrl(page)){
        lastSettingsRequest.invalidate();
        emit message("无法打开系统设置，请在 Windows 中搜索默认应用");
    }
#endif
}
void Player::pauseForSettings(bool pause) {
    if(loaded && !eof) command({"set","pause",pause?"yes":"no"});
}
bool Player::motion() const {
#ifdef Q_OS_WIN
    BOOL enabled=TRUE;
    SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&enabled,0);
    return enabled;
#else
    return true;
#endif
}
void Player::command(const QStringList &args,quint64 tag) {
    QList<QByteArray> store;
    for (const auto &s:args) store<<s.toUtf8();
    QList<const char *> values;
    for (const auto &s:store) values<<s.constData();
    values<<nullptr;
    if (mpv_command_async(core,tag,values.data())<0) emit message("播放器无法执行该操作");
}
void Player::setVolume(int value) {
    vol=qBound(0,value,100);
    command({"set","volume",QString::number(vol)});
    if(silent && vol>0) setMuted(false);
    emit statusChanged();
}
void Player::setMuted(bool value) { silent=value; command({"set","mute",value?"yes":"no"});emit statusChanged(); }
void Player::setSpeed(double value) { rate=qBound(0.25,value,4.0);command({"set","speed",QString::number(rate)});emit statusChanged(); }
void Player::setLooping(bool value) { repeat=value;command({"set","loop-file",value?"inf":"no"});emit statusChanged(); }
void Player::setResume(bool value) { remember=value;settings.setValue("resume",value);emit optionsChanged(); }
void Player::setAutoNext(bool value) { advance=value;settings.setValue("autoNext",value);emit optionsChanged(); }
void Player::setAutoHide(bool value) { hide=value;settings.setValue("autoHide",value);emit optionsChanged(); }
void Player::toggle() {
    if (!loaded) return;
    if(eof && length<=0) {loadVideo(path,false);return;}
    if (eof) {seek(0);command({"set","pause","no"});}
    else command({"cycle","pause"});
}
void Player::seek(double seconds) {
    if (loaded && length>0) command({"seek",QString::number(qBound(0.,seconds,length)),"absolute+exact"});
}
void Player::step(bool forward) {
    if (loaded) command({forward?"frame-step":"frame-back-step"});
}
void Player::showFolder() {
    QDesktopServices::openUrl(QUrl::fromLocalFile(QFileInfo(path).absolutePath()));
}
void Player::screenshot() {
    if (!loaded) return;
    QString folder=QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)+"/LitterPlayer";
    if(!QDir().mkpath(folder)){emit message("无法创建截图文件夹");return;}
    shot=folder+"/"+QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss-zzz")+".png";
    command({"screenshot-to-file",shot,"video"},11);
}
void Player::save() {
    settings.setValue("volume",vol);
    rememberFile();
    settings.sync();
}
void Player::remove(int index) {
    if(index<0 || index>=recent.size())return;
    if(recent.at(index).toMap()["path"]==path) forgotten=true;
    recent.removeAt(index);
    settings.setValue("recent",recent);
    emit historyChanged();
}
void Player::rememberFile(){
    if(!loaded || demo() || forgotten || restoring) return;
    for(int i=recent.size()-1;i>=0;--i) if(recent.at(i).toMap()["path"]==path)recent.removeAt(i);
    recent.prepend(QVariantMap{{"name",title()},{"path",path},{"time",eof?0:at},{"duration",length}});
    if(recent.size()>24)recent.removeLast();
    settings.setValue("recent",recent);
    emit historyChanged();
}
void Player::openUrl(const QUrl &file) {
    if(file.isLocalFile())open(file.toLocalFile());
    else emit message("请拖入本地视频文件");
}
void Player::open(const QString &filename) {
    auto file=QFileInfo(filename.isEmpty()?sample:filename);
    if(!file.isFile()){
        if(path.isEmpty() && filename!=sample) open(sample);
        emit message("找不到视频文件");
        return;
    }
    rememberFile();
    path=file.absoluteFilePath();
    readFolder();
    loadVideo(path,false);
}
void Player::readFolder() {
    if (path.isEmpty()) return;
    const QFileInfo media(path);
    QStringList names;
    if (demo()) {
        names << title();
    } else {
        const QStringList supported=formats();
        const auto files=media.dir().entryList(QDir::Files|QDir::NoSymLinks,QDir::NoSort);
        for (const auto &name:files) {
            if(supported.contains(QFileInfo(name).suffix().toLower())) names << name;
        }
#ifdef Q_OS_WIN
        names.removeIf([&](const QString &name){return name.compare(media.fileName(),Qt::CaseInsensitive)==0;});
#else
        names.removeAll(media.fileName());
#endif
        names<<media.fileName();
        QCollator order(QLocale("zh_CN"));
        order.setNumericMode(true);
        order.setCaseSensitivity(Qt::CaseInsensitive);
        std::sort(names.begin(),names.end(),[&](const QString &a,const QString &b){
            const int n=order.compare(a,b);
            return n<0 || (n==0 && a<b);
        });
    }
    queue=names;
    index=demo()?0:queue.indexOf(media.fileName());
    emit queueChanged();
}
void Player::playAt(int row) {
    if(row<0 || row>=queue.size()) return;
    if(row==index){
        if(stopped || eof)toggle();
        return;
    }
    const auto next=QFileInfo(path).dir().absoluteFilePath(queue.at(row));
    if(!QFileInfo(next).isFile()){
        readFolder();
        emit message("文件已移动，请从列表重新选择");
        return;
    }
    rememberFile();
    index=row;
    loadVideo(next,false);
}
void Player::advanceVideo() {
    const auto folder=QFileInfo(path).dir();
    for(int row=index+1;row<queue.size();++row) {
        const auto next=folder.absoluteFilePath(queue.at(row));
        if(!QFileInfo(next).isFile())continue;
        rememberFile();
        index=row;
        loadVideo(next,true);
        return;
    }
}
void Player::loadFailed(const QString &reason) {
    if(advancing) {
        const int last=index;
        advanceVideo();
        if(index!=last){emit message("已跳过无法播放的文件");return;}
    }
    if(!demo()) open(sample);
    emit message(reason);
}
void Player::loadVideo(const QString &file, bool automatic) {
    path=file; forgotten=false;advancing=automatic;
    emit queueChanged();
    at=length=0;loaded=eof=false;info.clear();streams.clear();
    double startAt=0;
    if(remember && !automatic && !demo()) {
        for(const auto &entry:recent) {
            const auto record=entry.toMap();
            if(record.value("path")==path) {
                startAt=resumeOffset(record);
                break;
            }
        }
    }
    restoring=startAt>0;
    command({"set","pause",demo()?"yes":"no"});
    // Explicit start=0 is a seek. Elementary streams without an index can land at EOF.
    QStringList args{"loadfile",path,"replace"};
    QStringList options;
    if(startAt>0)options<<"start="+QString::number(startAt);
    // Otherwise the JPEG image demuxer may take only the first frame.
    if(QFileInfo(path).suffix().compare("mjpeg",Qt::CaseInsensitive)==0)
        options<<"demuxer-lavf-format=mjpeg";
    if(!options.isEmpty())args<<"-1"<<options.join(',');
    command(args,10);
    emit mediaChanged();emit statusChanged();emit positionChanged();emit tracksChanged();
}
void Player::refreshTracks(){
    streams.clear();
    int count=str("track-list/count").toInt();
    for(int i=0;i<count;i++){
        auto get=[this,i](QString key){return str(("track-list/"+QString::number(i)+"/"+key).toUtf8().constData());};
        QString type=get("type");
        if(type!="audio" && type!="sub")continue;
        int id=get("id").toInt();
        QString text=get("title");
        if(text.isEmpty()) text=(type=="audio"?QString("音轨 "):QString("字幕 "))+QString::number(id);
        if(auto lang=get("lang"); !lang.isEmpty())text+=" ("+lang+")";
        streams<<QVariant(QVariantMap{{"id",id},{"type",type},{"name",text},{"selected",get("selected")=="yes"}});
    }
    emit tracksChanged();
}
void Player::track(const QString &type,int id) {
    command({"set",type=="audio"?"aid":"sid",id?QString::number(id):"no"},12);
}
void Player::refreshPictureSize() {
    // Display dimensions include pixel aspect ratio, before the final
    // output rotation. Never reset to a guessed size during a seek.
    int w=str("dwidth").toInt(),h=str("dheight").toInt();
    if(w<=0 || h<=0)return;
    if(qAbs(str("video-out-params/rotate").toInt())%180==90)qSwap(w,h);
    const QSize next(w,h);
    if(next!=displaySize){
        displaySize=next;
        emit pictureSizeChanged();
    }
}
void Player::process() {
    while(true) {
        auto event=mpv_wait_event(core,0);
        if (event->event_id==MPV_EVENT_NONE) break;
        if (event->event_id==MPV_EVENT_PROPERTY_CHANGE){
            auto p=static_cast<mpv_event_property *>(event->data);
            if(event->reply_userdata==5){if(loaded)refreshTracks();continue;}
            if(!p->data)continue;
            switch(event->reply_userdata) {
            case 1: at=*static_cast<double*>(p->data);emit positionChanged();break;
            case 2: length=*static_cast<double*>(p->data);emit mediaChanged();break;
            case 3: stopped=*static_cast<int*>(p->data);emit statusChanged();break;
            case 4:
                eof=*static_cast<int*>(p->data);
                emit statusChanged();
                if (eof && loaded && advance && !repeat && !demo()) advanceVideo();
                break;
            }
        } else if(event->event_id==MPV_EVENT_FILE_LOADED) {
            if(QDir::fromNativeSeparators(str("path"))!=path)continue;
            // FILE_LOADED only guarantees stream headers. Some decoders, including
            // MPEG-4 in 3GP, publish dimensions when the first frame is configured.
            if(str("vid")=="no"){
                loadFailed("该文件没有可用的视频画面");
                continue;
            }
            loaded=true;advancing=false;
            refreshPictureSize();
            const auto width=str("width"),height=str("height");
            if(width.toInt()>0 && height.toInt()>0)info=width+" × "+height;
            length=str("duration").toDouble();at=str("time-pos").toDouble();
            refreshTracks();rememberFile();
            emit mediaChanged();emit positionChanged();
        } else if(loaded && (event->event_id==MPV_EVENT_VIDEO_RECONFIG ||
                           event->event_id==MPV_EVENT_PLAYBACK_RESTART)){
            refreshPictureSize();
            // FILE_LOADED can precede the initial seek. Keep the previous checkpoint
            // until mpv has actually resumed, even on an immediate second close.
            if(restoring && event->event_id==MPV_EVENT_PLAYBACK_RESTART) {
                restoring=false;
                at=str("time-pos").toDouble();
                rememberFile();
                emit positionChanged();
            }
            const auto width=str("width"),height=str("height");
            if(width.toInt()>0 && height.toInt()>0) {
                const auto dimensions=width+" × "+height;
                if(info!=dimensions){info=dimensions;emit mediaChanged();}
            } else if(event->event_id==MPV_EVENT_PLAYBACK_RESTART && str("vid")=="no"){
                loadFailed("该文件没有可用的视频画面");
            }
        } else if(event->event_id==MPV_EVENT_END_FILE){
            auto end=static_cast<mpv_event_end_file *>(event->data);
            if(end->reason==MPV_END_FILE_REASON_ERROR) {
                loadFailed("无法播放，请检查文件或编码格式");
            }
        } else if(event->event_id==MPV_EVENT_COMMAND_REPLY){
            if(event->reply_userdata==11)emit message(event->error<0?"截图失败":"截图已存至 图片 / LitterPlayer");
            if(event->reply_userdata==12)refreshTracks();
            if(event->reply_userdata==10 && event->error<0) emit message("视频打开失败");
        }
    }
}
