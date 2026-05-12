/* ----------------------------------------------
//		文件名：		trackmanager.cpp
//		创建者：		ouxinyu
//		创建时间：	2026-4-27
//		功能描述：	数据埋点追踪与日志记录
// ----------------------------------------------*/

#include "trackmanager.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QJsonObject>
#include <QJsonDocument>

// ================== CTrackThread 实现 ==================

CTrackThread::CTrackThread(QObject* pParent)
    : QThread(pParent)
{
    initDirectory();
}

CTrackThread::~CTrackThread() {
    stopThread();
}

void CTrackThread::initDirectory() {
    QString strAppPath = QCoreApplication::applicationDirPath();
    QString strLogDir = strAppPath + "/logs";

    QDir dir(strLogDir);
    if (!dir.exists()) {
        dir.mkpath(".");
    }
    m_strTrackPath = strLogDir + "/game_track.json";
}

void CTrackThread::enqueueTrack(const QString& strJsonData) {
    QMutexLocker locker(&m_mutexQueue);
    m_queueTracks.push(strJsonData);
    m_waitCondition.wakeOne();
}

void CTrackThread::stopThread() {
    {
        QMutexLocker locker(&m_mutexQueue);
        m_bRunning = false;
    }
    m_waitCondition.wakeAll();
    wait();
}

void CTrackThread::run() {
    while (true) {
        QString strData;
        {
            QMutexLocker locker(&m_mutexQueue);
            while (m_queueTracks.empty() && m_bRunning) {
                m_waitCondition.wait(&m_mutexQueue);
            }

            if (!m_bRunning && m_queueTracks.empty()) {
                break;
            }

            if (!m_queueTracks.empty()) { 
                strData = m_queueTracks.front();
                m_queueTracks.pop();
            }
        }

        if (!strData.isEmpty()) {
            QFile file(m_strTrackPath);
            if (file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
                QTextStream out(&file);
                out.setCodec("UTF-8");
                out << strData << "\n";
                file.close();
            }
        }
    }
}

// ================== CTrackManager 实现 ==================

CTrackManager* CTrackManager::s_pInstance = nullptr;

auto CTrackManager::getInstance() ->CTrackManager* {
    static QMutex s_mutexInstance;

    if (s_pInstance == nullptr) {
        QMutexLocker locker(&s_mutexInstance);
        if (s_pInstance == nullptr) {
            s_pInstance = new CTrackManager();
        }
    }
    return s_pInstance;
}

CTrackManager::CTrackManager(QObject* pParent)
    : QObject(pParent)
    , m_pTrackThread(new CTrackThread(this))
{
    m_pTrackThread->start();
}

CTrackManager::~CTrackManager() {
    if (m_pTrackThread!=nullptr) {
        m_pTrackThread->stopThread();
    }
}

void CTrackManager::track(const TrackInfo& info) {
    QJsonObject jsonObj;
    jsonObj.insert("time", QDateTime::currentDateTime().toString(Qt::ISODate));
    jsonObj.insert("module", info.strModule);
    jsonObj.insert("action", info.strAction);
    jsonObj.insert("detail", info.strDetail);

    const QJsonDocument doc(jsonObj);
    const QString strJson = doc.toJson(QJsonDocument::Compact);

    if (m_pTrackThread != nullptr) {
        m_pTrackThread->enqueueTrack(strJson);
    }
}