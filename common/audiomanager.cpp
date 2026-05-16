/* ----------------------------------------------
//              文件名：          audiomanager.cpp
//              创建者：          ouxinyu
//              创建时间：        2026-4-15
//              功能描述：        应用多线程技术实现音频功能
//              修改说明：        改为按游戏类别按需加载音频资源
// ----------------------------------------------*/

#include "audiomanager.h"
#include "logmanager.h"
#include <QUrl>
#include <QDebug>
#include <QMetaType>
#include <QFile>
#include <QMutexLocker>

CAudioWorker::CAudioWorker(QObject* pParent) : QObject(pParent) {
}

void CAudioWorker::onPlay(common::SoundType soundType, bool bLoop) {
    CLogManager::getInstance()->log(QString("CAudioWorker (Thread ID: %1): Processing play request for soundType: %2")
        .arg(reinterpret_cast<quintptr>(QThread::currentThreadId()))
        .arg(static_cast<int>(soundType)));

    emit sigDoPlay(soundType, bLoop);
}

void CAudioWorker::onStop(common::SoundType soundType) {
    CLogManager::getInstance()->log(QString("CAudioWorker: Processing stop request for soundType: %1").arg(static_cast<int>(soundType)));
    emit sigDoStop(soundType);
}

void CAudioWorker::onPause(common::SoundType soundType) {
    CLogManager::getInstance()->log(QString("CAudioWorker: Processing pause request for soundType: %1").arg(static_cast<int>(soundType)));
    emit sigDoPause(soundType);
}

void CAudioWorker::onResume(common::SoundType soundType) {
    CLogManager::getInstance()->log(QString("CAudioWorker: Processing resume request for soundType: %1").arg(static_cast<int>(soundType)));
    emit sigDoResume(soundType);
}

// ================== CAudioManager 实现 (多线程模式) ==================

CAudioManager* CAudioManager::s_pInstance = nullptr;

auto CAudioManager::getInstance() -> CAudioManager* {
    if (s_pInstance == nullptr) {
        static QMutex s_mutexInstance;
        QMutexLocker locker(&s_mutexInstance);
        if (s_pInstance == nullptr) {
            s_pInstance = new CAudioManager();
        }
    }
    return s_pInstance;
}

CAudioManager::CAudioManager(QObject* pParent)
    : QObject(pParent)
    , m_pThread(new QThread(this))
    , m_pWorker(new CAudioWorker())
{
    qRegisterMetaType<common::SoundType>("common::SoundType");

    // 仅预加载通用按钮音效，Apple/Space 游戏专属音频按需加载
    initPreload();

    // 建立工作线程结构
    m_pWorker->moveToThread(m_pThread);
    connect(m_pThread, &QThread::finished, m_pWorker, &QObject::deleteLater);

    // 主线程信号 -> Worker 逻辑
    connect(this, &CAudioManager::sigWorkerPlay, m_pWorker, &CAudioWorker::onPlay);
    connect(this, &CAudioManager::sigWorkerStop, m_pWorker, &CAudioWorker::onStop);
    connect(this, &CAudioManager::sigWorkerPause, m_pWorker, &CAudioWorker::onPause);
    connect(this, &CAudioManager::sigWorkerResume, m_pWorker, &CAudioWorker::onResume);

    // Worker 信号 -> 主线程执行 (QueuedConnection 保证线程安全)
    connect(m_pWorker, &CAudioWorker::sigDoPlay, this, &CAudioManager::executePlay);
    connect(m_pWorker, &CAudioWorker::sigDoStop, this, &CAudioManager::executeStop);
    connect(m_pWorker, &CAudioWorker::sigDoPause, this, &CAudioManager::executePause);
    connect(m_pWorker, &CAudioWorker::sigDoResume, this, &CAudioManager::executeResume);

    // 启动工作线程
    m_pThread->start();
}

CAudioManager::~CAudioManager() {
    m_pThread->quit();
    m_pThread->wait();

    for (auto* pEffect : m_mapEffects.values()) {
        if (pEffect != nullptr) {
            pEffect->stop();
            delete pEffect;
        }
    }
    m_mapEffects.clear();
}

auto CAudioManager::getSoundPath(common::SoundType soundType) -> QString
{
    static const QMap<common::SoundType, QString> s_mapPaths = {
        { common::SoundType::SoundTypeAppleBg,       "qrc:/assets/Apple/Sounds/APPLE_BG.wav" },
        { common::SoundType::SoundTypeAppleIn,       "qrc:/assets/Apple/Sounds/APPLE_IN.wav" },
        { common::SoundType::SoundTypeAnibtnClick,   "qrc:/assets/Common/Sounds/ANIBTN_CLICK.wav" },
        { common::SoundType::SoundTypeAnibtnEnter,    "qrc:/assets/Common/Sounds/ANIBTN_ENTER.wav" },
        { common::SoundType::SoundTypeBtnClick,      "qrc:/assets/Common/Sounds/BTN_CLICK.wav" },
        { common::SoundType::SoundTypeGlide,         "qrc:/assets/Common/Sounds/GLIDE.wav" },
        { common::SoundType::SoundTypeType,          "qrc:/assets/Common/Sounds/TYPE.wav" },
        { common::SoundType::SoundTypeSpaceBg,       "qrc:/assets/Space/Sounds/SPACE_BG.wav" },
        { common::SoundType::SoundTypeSpaceShoot,    "qrc:/assets/Space/Sounds/SPACE_SHOOT.wav" },
        { common::SoundType::SoundTypeSpaceWordOut,  "qrc:/assets/Space/Sounds/SPACE_WORDOUT.wav" },
        { common::SoundType::SoundTypeSpacePlaneOut, "qrc:/assets/Space/Sounds/SPACE_PLANEOUT.wav" },
        { common::SoundType::SoundTypeSpaceBlast,    "qrc:/assets/Space/Sounds/SPACE_BLAST.wav" },
        { common::SoundType::SoundTypeUpgrade,       "qrc:/assets/Space/Sounds/UPGRADE.wav" }
    };
    return s_mapPaths.value(soundType, QString());
}

void CAudioManager::initPreload()
{
    // 仅加载通用按钮音效，程序启动不依赖游戏专属音频
    ensureCommonSoundsLoaded();
}

void CAudioManager::registerSound(common::SoundType soundType)
{
    if (m_mapEffects.contains(soundType)) { return; }

    const QString strPath = getSoundPath(soundType);
    if (strPath.isEmpty()) { return; }

    auto* pEffect = new QSoundEffect(this);
    pEffect->setVolume(1.0F);
    pEffect->setMuted(false);
    pEffect->setProperty("pendingPlay", false);
    pEffect->setProperty("pendingLoop", false);

    pEffect->setSource(QUrl(strPath));

    connect(pEffect, &QSoundEffect::statusChanged, this, [pEffect]()->void {
        if (pEffect->status() == QSoundEffect::Ready) {
            if (pEffect->property("pendingPlay").toBool()) {
                bool bLoop = pEffect->property("pendingLoop").toBool();
                pEffect->setLoopCount(bLoop ? QSoundEffect::Infinite : 1);
                pEffect->play();
                pEffect->setProperty("pendingPlay", false);
            }
        }
        });

    m_mapEffects.insert(soundType, pEffect);
}

void CAudioManager::ensureCommonSoundsLoaded()
{
    static const common::SoundType arrCommon[] = {
        common::SoundType::SoundTypeAnibtnClick,
        common::SoundType::SoundTypeAnibtnEnter,
        common::SoundType::SoundTypeBtnClick,
        common::SoundType::SoundTypeGlide,
        common::SoundType::SoundTypeType
    };
    for (const auto eType : arrCommon) {
        registerSound(eType);
    }
}

void CAudioManager::ensureAppleSoundsLoaded()
{
    static const common::SoundType arrApple[] = {
        common::SoundType::SoundTypeAppleBg,
        common::SoundType::SoundTypeAppleIn
    };
    for (const auto eType : arrApple) {
        registerSound(eType);
    }
}

void CAudioManager::ensureSpaceSoundsLoaded()
{
    static const common::SoundType arrSpace[] = {
        common::SoundType::SoundTypeSpaceBg,
        common::SoundType::SoundTypeSpaceShoot,
        common::SoundType::SoundTypeSpaceWordOut,
        common::SoundType::SoundTypeSpacePlaneOut,
        common::SoundType::SoundTypeSpaceBlast,
        common::SoundType::SoundTypeUpgrade
    };
    for (const auto eType : arrSpace) {
        registerSound(eType);
    }
}

void CAudioManager::play(common::SoundType soundType, bool bLoop) {
    // 发射信号到工作线程做逻辑过滤，再调度回主线程执行
    emit sigWorkerPlay(soundType, bLoop);
}

void CAudioManager::stop(common::SoundType soundType) {
    emit sigWorkerStop(soundType);
}

void CAudioManager::pause(common::SoundType soundType) {
    emit sigWorkerPause(soundType);
}

void CAudioManager::resume(common::SoundType soundType) {
    emit sigWorkerResume(soundType);
}

void CAudioManager::executePlay(common::SoundType soundType, bool bLoop) {
    // 按需注册：首次播放该类型音频时自动加载对应资源
    if (!m_mapEffects.contains(soundType)) {
        registerSound(soundType);
        if (!m_mapEffects.contains(soundType)) {
            return; // 注册失败（未知的 soundType）
        }
    }

    auto* pEffect = m_mapEffects.value(soundType);

    if (pEffect->status() == QSoundEffect::Ready) {
        pEffect->setMuted(false);
        pEffect->setVolume(1.0F);
        pEffect->setLoopCount(bLoop ? QSoundEffect::Infinite : 1);
        pEffect->play();
    }
    else {
        // 资源仍在解码中，标记 pending 待 statusChanged 时自动播放
        pEffect->setProperty("pendingPlay", true);
        pEffect->setProperty("pendingLoop", bLoop);
    }
}

void CAudioManager::executeStop(common::SoundType soundType) {
    if (m_mapEffects.contains(soundType)) {
        m_mapEffects.value(soundType)->stop();
    }
}

void CAudioManager::executePause(common::SoundType soundType) {
    // 暂停: 静音但不停止播放，保证 resume 时从原位继续
    if (m_mapEffects.contains(soundType)) {
        m_mapEffects.value(soundType)->setMuted(true);
    }
}

void CAudioManager::executeResume(common::SoundType soundType) {
    // 恢复: 取消静音，从暂停位置继续播放
    if (m_mapEffects.contains(soundType)) {
        m_mapEffects.value(soundType)->setMuted(false);
    }
}
