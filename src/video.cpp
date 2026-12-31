#include "video.h"
#include "player.h"
#include <QOpenGLFramebufferObject>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QQuickWindow>
#ifdef PLAYER_QA
#include <QTimer>
#endif
#include <QScreen>
#include <QQuickOpenGLUtils>
#include <mpv/render_gl.h>

Player *Video::player = nullptr;
namespace {
void *resolve(void *, const char *name) {
    return reinterpret_cast<void *>(QOpenGLContext::currentContext()->getProcAddress(name));
}
class Renderer final : public QQuickFramebufferObject::Renderer {
    mpv_render_context *context=nullptr;
    Video *item=nullptr;
    QQuickWindow *surface=nullptr;
    bool tried=false, waitingForPicture=true, fresh=true;
    QSize output;
    static void clearTarget() {
        auto gl=QOpenGLContext::currentContext()->functions();
        gl->glDisable(GL_SCISSOR_TEST);
        gl->glColorMask(GL_TRUE,GL_TRUE,GL_TRUE,GL_TRUE);
        gl->glClearColor(7.f/255,8.f/255,16.f/255,1.f);
        gl->glClear(GL_COLOR_BUFFER_BIT);
    }
public:
    ~Renderer() override {
        if (context) {
            mpv_render_context_set_update_callback(context,nullptr,nullptr);
            mpv_render_context_free(context);
        }
    }
    QOpenGLFramebufferObject *createFramebufferObject(const QSize &requested) override {
        const QSize size=output.isEmpty()?requested:output;
#ifdef PLAYER_QA
        ++Video::allocations;
        qInfo()<<"Video FBO created"<<size;
#endif
        fresh=true;
        return QQuickFramebufferObject::Renderer::createFramebufferObject(size);
    }
    void synchronize(QQuickFramebufferObject *source) override {
        item=static_cast<Video *>(source);
        surface=item->window();
        if(!surface || !surface->screen() || source->height()<=0 || source->width()<=0)return;
        // synchronize() runs while GUI state is stable. Bound the texture by
        // both the movie and the display, independently of window geometry.
        const QSize limit=surface->screen()->size()*surface->effectiveDevicePixelRatio();
        const QSize picture=Video::player->pictureSize();
        const QSize next=(picture.width()>limit.width() || picture.height()>limit.height())
            ? picture.scaled(limit,Qt::KeepAspectRatio).expandedTo(QSize(1,1)) : picture;
        if(next!=output){
            output=next;
            if(framebufferObject())invalidateFramebufferObject();
        }
    }
    void render() override {
        QQuickOpenGLUtils::resetOpenGLState();
        const bool allocated=fresh;
        if(fresh){clearTarget();fresh=false;}
        if (!tried) {
            tried=true;
            mpv_opengl_init_params gl{resolve,nullptr};
            mpv_render_param args[]={{MPV_RENDER_PARAM_API_TYPE,const_cast<char *>(MPV_RENDER_API_TYPE_OPENGL)},
                                     {MPV_RENDER_PARAM_OPENGL_INIT_PARAMS,&gl},{}};
            int err=mpv_render_context_create(&context,Video::player->handle(),args);
            if (err<0) {
                qWarning("mpv renderer: %s",mpv_error_string(err));
                emit Video::player->message("无法初始化 OpenGL，请检查显卡驱动");
                return;
            }
            mpv_render_context_set_update_callback(context,[](void *data) {
                QMetaObject::invokeMethod(static_cast<Video *>(data),"update",Qt::QueuedConnection);
            },item);
#ifdef PLAYER_QA
            if(qEnvironmentVariableIsSet("LITTER_DELAYED_FIRST_FRAME"))
                QTimer::singleShot(2400,Video::player,&Player::start);
            else
#endif
                QMetaObject::invokeMethod(Video::player,&Player::start,Qt::QueuedConnection);
        }
        if (!context) return;
        auto f=framebufferObject();
        mpv_opengl_fbo fb{int(f->handle()),f->width(),f->height(),0};
        int flip=0,block=0;
        mpv_render_param args[]={{MPV_RENDER_PARAM_OPENGL_FBO,&fb},{MPV_RENDER_PARAM_FLIP_Y,&flip},
                                 {MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME,&block},{}};
        const auto flags=mpv_render_context_update(context);
        // A layout-only update can reuse the valid pixels of a paused clip.
        // Newly allocated surfaces always need a redraw, even while paused.
        if(!allocated && !waitingForPicture && !(flags & MPV_RENDER_UPDATE_FRAME))return;
        mpv_render_frame_info info{};
        if(waitingForPicture)
            mpv_render_context_get_info(context,{MPV_RENDER_PARAM_NEXT_FRAME_INFO,&info});
        const int result=mpv_render_context_render(context,args);
        QQuickOpenGLUtils::resetOpenGLState();
        if(waitingForPicture){
            const bool picture=(info.flags & MPV_RENDER_FRAME_INFO_PRESENT) &&
                    !(info.flags & (MPV_RENDER_FRAME_INFO_REDRAW|MPV_RENDER_FRAME_INFO_REPEAT));
            if(result>=0 && picture && surface){
                waitingForPicture=false;
                // Opening a file only reads headers. Expose the window after
                // the composition containing the first decoded frame swaps.
                QObject::connect(surface,&QQuickWindow::frameSwapped,item,&Video::firstFramePresented,
                    Qt::ConnectionType(Qt::QueuedConnection|Qt::SingleShotConnection));
            }
        }
    }
};
}
QQuickFramebufferObject::Renderer *Video::createRenderer() const { return new ::Renderer; }
