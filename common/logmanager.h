/* ----------------------------------------------
//		文件名：		logmanager.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-15
//		功能描述：	应用多线程技术实现异步日志写入
// ----------------------------------------------*/

#ifndef TYPING_LOGMANAGER_H
#define TYPING_LOGMANAGER_H

#include <QObject>
#include <QString>
#include <QThread>
#include <QMutex>
#include <QWaitCondition>
#include <queue>

/**
 * @brief 专用的后台写日志线程（生产者-消费者模式之消费者）
 */
class CLogThread : public QThread {
    Q_OBJECT
public:
    explicit CLogThread(QObject* pParent = nullptr);
    ~CLogThread() override;

    void enqueueLog(const QString& strLog);
    void stopThread();

protected:
    // cppcheck-suppress unusedFunction
    [[maybe_unused]] void run() override;

private:
    void initDirectory();

    std::queue<QString> m_queueLogs;
    QMutex m_mutexQueue;
    QWaitCondition m_waitCondition;

    bool m_bRunning{true};
    QString m_strLogPath;
};

/**
 * @brief 日志管理单例类
 */
class CLogManager : public QObject {
    Q_OBJECT
public:
    // cppcheck-suppress unusedFunction
    [[maybe_unused]] static auto getInstance()-> CLogManager*;

    CLogManager(const CLogManager&) = delete;
    auto operator=(const CLogManager&) ->CLogManager& = delete;

    // cppcheck-suppress unusedFunction
    [[maybe_unused]] void log(const QString& strMessage);

private:
    explicit CLogManager(QObject* pParent = nullptr);
    ~CLogManager() override;

    static CLogManager* s_pInstance;

    CLogThread* m_pLogThread;
};

#endif // TYPING_LOGMANAGER_H