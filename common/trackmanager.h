/* ----------------------------------------------
//		文件名：		trackmanager.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-27
//		功能描述：	数据埋点追踪与日志记录
// ----------------------------------------------*/

#ifndef TYPING_TRACKMANAGER_H
#define TYPING_TRACKMANAGER_H

#include <QObject>
#include <QString>
#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <queue>
#include <cstdint>

/**
 * @brief 专用的后台埋点写盘线程
 */
class CTrackThread : public QThread {
    Q_OBJECT
public:
    explicit CTrackThread(QObject* pParent = nullptr);
    ~CTrackThread() override;

    void enqueueTrack(const QString& strJsonData);
    void stopThread();

protected:
    void run() override;

private:
    void initDirectory();

    std::queue<QString> m_queueTracks;
    QMutex m_mutexQueue;
    QWaitCondition m_waitCondition;

    bool m_bRunning{true};
    QString m_strTrackPath;
};

/**
 * @brief 埋点数据结构体
 */
struct TrackInfo {
    QString strModule;
    QString strAction;
    QString strDetail;
};

/**
 * @brief 埋点管理单例类
 */
class CTrackManager final: public QObject {
    Q_OBJECT
public:
    static auto getInstance()-> CTrackManager*;

    CTrackManager(const CTrackManager&) = delete;
    auto operator=(const CTrackManager&) ->CTrackManager& = delete;

    void track(const TrackInfo& info);

    void track(const QString& mod, const QString& act, const QString& det)
    { 
        track(TrackInfo{ mod, act, det });
    }

private:
    explicit CTrackManager(QObject* pParent = nullptr);
    ~CTrackManager() override;

    static CTrackManager* s_pInstance;

    CTrackThread* m_pTrackThread{ nullptr };
};

#endif // TYPING_TRACKMANAGER_H