/* ----------------------------------------------
//		文件名：		audiomanager.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-15
//		功能描述：	应用多线程技术实现音频功能
// ----------------------------------------------*/

#ifndef TYPING_AUDIOMANAGER_H
#define TYPING_AUDIOMANAGER_H

#include <QObject>
#include <QMap>
#include <QSoundEffect>
#include <QMediaPlayer>
#include <QMediaPlaylist>
#include <QMutex>
#include <QThread>
#include <cstdint>

namespace common {
    /**
     * @brief 音频类型枚举
     */
    enum class SoundType :std::uint8_t{
        SoundTypeAppleIn,
        SoundTypeAnibtnClick,
        SoundTypeAnibtnEnter,
        SoundTypeBtnClick,
        SoundTypeType,
        SoundTypeGlide,
        SoundTypeAppleBg,
        SoundTypeSpaceBg,
        SoundTypeSpaceShoot,
        SoundTypeSpaceWordOut,
        SoundTypeSpacePlaneOut,
        SoundTypeSpaceBlast,
        SoundTypeUpgrade
    };
}

/**
 * @brief 音频逻辑调度 Worker，实现指令过滤与日志隔离
 */
class CAudioWorker : public QObject {
    Q_OBJECT
public:
    explicit CAudioWorker(QObject* pParent = nullptr);
    ~CAudioWorker() override=default;

    void onPlay(common::SoundType soundType, bool bLoop);
    void onStop(common::SoundType soundType);
    void onPause(common::SoundType soundType);
    void onResume(common::SoundType soundType);

signals:

    void sigDoPlay(common::SoundType soundType, bool bLoop);
    void sigDoStop(common::SoundType soundType);
    void sigDoPause(common::SoundType soundType);
    void sigDoResume(common::SoundType soundType);
};

/**
 * @brief 音频管理单例类
 */
class CAudioManager : public QObject {
    Q_OBJECT
public:
    static auto getInstance()-> CAudioManager*;

    CAudioManager(const CAudioManager&) = delete;
    auto operator=(const CAudioManager&)->CAudioManager& = delete;

    void play(common::SoundType soundType, bool bLoop = false);
    void stop(common::SoundType soundType);
    void pause(common::SoundType soundType);
    void resume(common::SoundType soundType);

    // 按游戏类别按需加载音频资源
    void ensureCommonSoundsLoaded();
    void ensureAppleSoundsLoaded();
    void ensureSpaceSoundsLoaded();

signals:
    // 跨线程信号，用于驱动 Worker 的异步逻辑运算
    void sigWorkerPlay(common::SoundType soundType, bool bLoop);
    void sigWorkerStop(common::SoundType soundType);
    void sigWorkerPause(common::SoundType soundType);
    void sigWorkerResume(common::SoundType soundType);

private:
    explicit CAudioManager(QObject* pParent = nullptr);
    ~CAudioManager() override;

    // 槽函数
    void executePlay(common::SoundType soundType, bool bLoop);
    void executeStop(common::SoundType soundType);
    void executePause(common::SoundType soundType);
    void executeResume(common::SoundType soundType);
    void initPreload();
    void registerSound(common::SoundType soundType);
    [[nodiscard]] static auto getSoundPath(common::SoundType soundType) -> QString;

    static CAudioManager* s_pInstance;

    QThread* m_pThread{ nullptr };
    CAudioWorker* m_pWorker{ nullptr };
    QMap<common::SoundType, QSoundEffect*> m_mapEffects;          // 短音效（一次性按键音）
    QMap<common::SoundType, QMediaPlayer*> m_mapBgmPlayers;       // 长 BGM（流式播放）
    [[nodiscard]] static auto isBgmType(common::SoundType t) -> bool;
};

#endif // TYPING_AUDIOMANAGER_H