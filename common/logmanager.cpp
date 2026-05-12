/* ----------------------------------------------
//		文件名：		logmanager.cpp
//		创建者：		ouxinyu
//		创建时间：	2026-4-15
//		功能描述：	应用多线程技术实现异步日志写入
// ----------------------------------------------*/

#include "logmanager.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QMutexLocker>

// ================== CLogThread 实现 ==================

CLogThread::CLogThread(QObject* pParent)
    : QThread(pParent)
{
    initDirectory();
}

CLogThread::~CLogThread() {
    stopThread();
}

void CLogThread::initDirectory() {
    QString strAppPath = QCoreApplication::applicationDirPath();
    QString strLogDir = strAppPath + "/logs";

    QDir dir(strLogDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    m_strLogPath = strLogDir + "/game_log.txt";
}

void CLogThread::enqueueLog(const QString& strLog) {
    QMutexLocker locker(&m_mutexQueue);
    m_queueLogs.push(strLog);
    m_waitCondition.wakeOne(); // 唤醒后台死循环线程
}

void CLogThread::stopThread() {
    {
        QMutexLocker locker(&m_mutexQueue);
        m_bRunning = false;
    }
    m_waitCondition.wakeAll();
    wait(); // 阻塞等待线程安全结束
}

// cppcheck-suppress unusedFunction
void CLogThread::run() {
    while (true) {
        QString strData;
        {
            // 互斥锁保护，等待数据或停止信号
            QMutexLocker locker(&m_mutexQueue);
            while (m_queueLogs.empty() && m_bRunning) {
                m_waitCondition.wait(&m_mutexQueue);
            }

            // 若要求停止运行且队列已空，则退出死循环
            if (!m_bRunning && m_queueLogs.empty()) {
                break;
            }

            strData = m_queueLogs.front();
            m_queueLogs.pop();
        }

        // 文件 I/O 操作在无锁状态下进行，防止阻塞生产者
        if (!strData.isEmpty()) {
            QFile file(m_strLogPath);
            if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
                QTextStream out(&file);
                out.setCodec("UTF-8");
                out << strData << "\n";
                file.close();
            }
        }
    }
}

// ================== CLogManager 实现 ==================

CLogManager* CLogManager::s_pInstance = nullptr;

auto CLogManager::getInstance() ->CLogManager* {
    if (s_pInstance == nullptr) {
        static QMutex s_mutexInstance;
        QMutexLocker locker(&s_mutexInstance);
        if (s_pInstance == nullptr) {
            s_pInstance = new CLogManager();
        }
    }
    return s_pInstance;
}

CLogManager::CLogManager(QObject* pParent)
    : QObject(pParent)
    , m_pLogThread(new CLogThread(this))
{
    m_pLogThread->start(); // 立即启动死循环等待
}

CLogManager::~CLogManager() {
    if (m_pLogThread != nullptr) {
        m_pLogThread->stopThread();
    }
}

// cppcheck-suppress unusedFunction
void CLogManager::log(const QString& strMessage) {
    QString strTime = QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss");
    QString strFormatted = QString("[%1] [LOG] %2").arg(strTime, strMessage);

    // 直接推入队列（生产者操作），交由线程异步处理
    m_pLogThread->enqueueLog(strFormatted);
}