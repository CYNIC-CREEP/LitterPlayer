#pragma once
#include <QQuickFramebufferObject>
#ifdef PLAYER_QA
#include <atomic>
#endif
class Player;
class Video : public QQuickFramebufferObject {
    Q_OBJECT
public:
    static Player *player;
#ifdef PLAYER_QA
    inline static std::atomic<int> allocations{0};
#endif
    Renderer *createRenderer() const override;
signals:
    void firstFramePresented();
};
