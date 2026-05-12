/* ----------------------------------------------
//		文件名：		audiomanager.cpp
//		创建者：		ouxinyu
//		创建时间：	2026-4-15
//		功能描述：	应用多线程技术实现音频功能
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

// ================== CAudioManager 实现 (主线程存活) ==================

CAudioManager* CAudioManager::s_pInstance = nullptr;

auto CAudioManager::getInstance() -> CAudioManager* {
    if (s_pInstance == nullptr) {
        // 将 Mutex 定义为局部静态变量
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

    // 1. 初始化并在主线程预加载所有音频实体，完美避开底层多媒体句柄死锁
    initPreload();

    // 2. 建立多线程结构
    m_pWorker->moveToThread(m_pThread);
    connect(m_pThread, &QThread::finished, m_pWorker, &QObject::deleteLater);

    // 3. 建立“主界面点击” -> “子逻辑过滤处理”的单向通信
    connect(this, &CAudioManager::sigWorkerPlay, m_pWorker, &CAudioWorker::onPlay);
    connect(this, &CAudioManager::sigWorkerStop, m_pWorker, &CAudioWorker::onStop);

    // 4. 建立“子逻辑处理完毕” -> “主媒体执行发声”的反向通信 (QueuedConnection 会自动保证跨线程安全)
    connect(m_pWorker, &CAudioWorker::sigDoPlay, this, &CAudioManager::executePlay);
    connect(m_pWorker, &CAudioWorker::sigDoStop, this, &CAudioManager::executeStop);

    // 启动负责后台运算的调度线程
    m_pThread->start();
}

CAudioManager::~CAudioManager() {
    m_pThread->quit();
    m_pThread->wait();

    for (auto* pEffect : m_mapEffects.values()) {
        if (pEffect!=nullptr) {
            pEffect->stop();
            delete pEffect;
        }
    }
    m_mapEffects.clear();
}

void CAudioManager::initPreload() {
    QMap<common::SoundType, QString> mapPaths = {
        { common::SoundType::SoundTypeAppleBg, "qrc:/assets/Apple/Sounds/APPLE_BG.wav" },
        { common::SoundType::SoundTypeAppleIn, "qrc:/assets/Apple/Sounds/APPLE_IN.wav" },
        { common::SoundType::SoundTypeAnibtnClick, "qrc:/assets/Common/Sounds/ANIBTN_CLICK.wav" },
        { common::SoundType::SoundTypeAnibtnEnter, "qrc:/assets/Common/Sounds/ANIBTN_ENTER.wav" },
        { common::SoundType::SoundTypeBtnClick, "qrc:/assets/Common/Sounds/BTN_CLICK.wav" },
        { common::SoundType::SoundTypeGlide, "qrc:/assets/Common/Sounds/GLIDE.wav" },
        { common::SoundType::SoundTypeType, "qrc:/assets/Common/Sounds/TYPE.wav" }
    };

    for (auto it = mapPaths.constBegin(); it != mapPaths.constEnd(); ++it) {
        auto* pEffect = new QSoundEffect(this);
        pEffect->setVolume(1.0F);
        pEffect->setMuted(false);
        pEffect->setProperty("pendingPlay", false);
        pEffect->setProperty("pendingLoop", false);

        const QString &currentPath = it.value();

        connect(pEffect, &QSoundEffect::statusChanged, this, [pEffect, currentPath]()->void {
            if (pEffect->status() == QSoundEffect::Ready) {
                if (pEffect->property("pendingPlay").toBool()) {
                    bool bLoop = pEffect->property("pendingLoop").toBool();
                    pEffect->setLoopCount(bLoop ? QSoundEffect::Infinite : 1);
                    pEffect->play();
                    pEffect->setProperty("pendingPlay", false);
                }
            }
            });

        pEffect->setSource(QUrl(currentPath));
        m_mapEffects.insert(it.key(), pEffect);
    }
}

void CAudioManager::play(common::SoundType soundType, bool bLoop) {
    // 收到主窗口指令，自身非阻塞，把运算丢进多线程调度池
    emit sigWorkerPlay(soundType, bLoop);
}

void CAudioManager::stop(common::SoundType soundType) {
    emit sigWorkerStop(soundType);
}

void CAudioManager::executePlay(common::SoundType soundType, bool bLoop) {
    // 接收到了子线程过滤后的最终指令，安全操作硬件对象
    if (!m_mapEffects.contains(soundType))
    {
        return;
    }

    auto* pEffect = m_mapEffects.value(soundType);

    if (pEffect->status() == QSoundEffect::Ready) {
        pEffect->setMuted(false);
        pEffect->setVolume(1.0F);
        pEffect->setLoopCount(bLoop ? QSoundEffect::Infinite : 1);
        pEffect->play();
    }
    else {
        // 如果资源因为太卡还在加载，记账延后播放
        pEffect->setProperty("pendingPlay", true);
        pEffect->setProperty("pendingLoop", bLoop);
    }
}

void CAudioManager::executeStop(common::SoundType soundType) {
    if (m_mapEffects.contains(soundType)) {
        m_mapEffects.value(soundType)->stop();
    }
}