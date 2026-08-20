/* ----------------------------------------------
//		文件名：		wordprovider.h
//		创建者：		ouxinyu
//		创建时间：	2026-5-12
//		功能描述：	奖励词提供接口与本地降级实现（全头文件，无需 CMake 改动）
// ----------------------------------------------*/

#ifndef TYPEGAME_COMMON_WORDPROVIDER_H
#define TYPEGAME_COMMON_WORDPROVIDER_H

#include <QString>
#include <QStringList>
#include <algorithm>
#include <random>
#include <functional>

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QTimer>
#include <QSslSocket>
#include <QDebug>
#include "clisilent.h"
#include "logmanager.h"

#define API_LOG if (!common::g_bCliSilent) qDebug()
// 持久化到 logs/game_log.txt（GUI 模式下控制台没附着，文件验证更可靠）
#define API_LOG_FILE(msg) CLogManager::getInstance()->log(QStringLiteral("[API LOG] ") + (msg))

#define LLM_API_URL "https://api.siliconflow.cn/v1/chat/completions"
#define LLM_MODEL_NAME "Qwen/Qwen2.5-7B-Instruct"

namespace common {
    class WordProvider {
    public:
        virtual ~WordProvider() = default;
        virtual QString requestRewardWord(const QString& domainHint, int wordLength) = 0;
        virtual QString requestRewardWordAvoidLetters(const QString& domainHint,
                                                       const QString& forbiddenLetters);
    };

    // WordProvider 默认实现：过滤包含禁止字母的词
    inline QString WordProvider::requestRewardWordAvoidLetters(
        const QString& domainHint, const QString& forbiddenLetters)
    {
        const int iMaxRetry = 20;
        for (int i = 0; i < iMaxRetry; ++i) {
            const QString strWord = requestRewardWord(domainHint, -1);
            if (strWord.isEmpty()) { return strWord; }
            bool bConflict = false;
            for (const QChar& ch : strWord) {
                if (forbiddenLetters.contains(ch.toUpper())) {
                    bConflict = true;
                    break;
                }
            }
            if (!bConflict) { return strWord; }
        }
        // 重试耗尽，返回空
        return QString();
    }

    class LocalWordProvider : public WordProvider {
    public:
        QString requestRewardWord(const QString& domainHint, int wordLength) override
        {
            Q_UNUSED(domainHint);

            const QStringList allWords = buildWordList();
            QStringList candidates;

            if (wordLength > 0) {
                std::copy_if(allWords.begin(), allWords.end(), std::back_inserter(candidates),
                    [wordLength](const QString& w) -> bool { return w.length() == wordLength; });
            }

            if (candidates.isEmpty()) {
                candidates = allWords;
            }

            if (candidates.isEmpty()) {
                API_LOG << "[API LOG] fallback local word: STAR";
                return QStringLiteral("STAR");
            }

            static std::mt19937 rng(std::random_device{}());
            std::uniform_int_distribution<int> dist(0, candidates.size() - 1);
            const QString strResult = candidates.at(dist(rng));
            API_LOG << "[API LOG] fallback local word:" << strResult;
            return strResult;
        }

    private:
        static QStringList buildWordList()
        {
            return QStringList{
                "ACE",  "SUN",  "SKY",  "ION",
                "STAR", "MOON", "MARS", "NOVA", "VOID", "DUST", "ZETA", "LAVA", "NEXT",
                "EARTH", "VENUS", "COMET", "SPACE", "ORBIT", "LASER", "PLUTO", "SOLAR",
                "GALAXY", "ROCKET", "PLANET", "NEBULA", "SATURN", "URANUS", "COSMOS",
                "PULSAR", "QUASAR", "METEOR",
                "JUPITER", "MERCURY", "NEPTUNE", "CLUSTER", "GRAVITY",
                "ASTEROID", "SATELLITE", "TELESCOP"
            };
        }
    };

    class AsyncApiWordProvider : public QObject {
        Q_OBJECT

    public:
        explicit AsyncApiWordProvider(QObject* pParent = nullptr)
            : QObject(pParent)
            , m_pNetworkManager(new QNetworkAccessManager(this))
            , m_pTimeoutTimer(new QTimer(this))
        {
            m_pTimeoutTimer->setSingleShot(true);
            // 异步预热 SSL/网络栈：避免首次 HTTPS 请求时同步加载导致 ~1s 卡顿
            // QTimer::singleShot 0ms：让 ctor 立刻返回，加载放到事件循环空闲后
            QTimer::singleShot(0, this, []() {
                (void)QSslSocket::supportsSsl();
                (void)QSslSocket::sslLibraryBuildVersionString();
            });
        }

        using RewardCallback = std::function<void(QString)>;

        void requestRewardWordAsync(const QString& domainHint, int wordLength,
                                    RewardCallback callback,
                                    int iTimeoutMs = 5000)
        {
            Q_UNUSED(domainHint);

            API_LOG << "[API LOG] Request start";
            API_LOG_FILE(QStringLiteral("Request start, URL=%1").arg(QLatin1String(LLM_API_URL)));

            auto spFallback = std::make_shared<LocalWordProvider>();
            const QByteArray apiKey = qgetenv("SILICONFLOW_API_KEY").trimmed();
            if (apiKey.isEmpty()) {
                API_LOG << "[API LOG] SILICONFLOW_API_KEY is not set, using local fallback";
                API_LOG_FILE(QStringLiteral("SILICONFLOW_API_KEY is not set, using local fallback"));
                QTimer::singleShot(0, this, [callback, spFallback, wordLength]() {
                    const QString strFallback = spFallback->requestRewardWord(
                        QStringLiteral("space"), wordLength);
                    if (callback) { callback(strFallback); }
                });
                return;
            }

            QNetworkRequest request;
            request.setUrl(QUrl(QStringLiteral(LLM_API_URL)));
            request.setHeader(QNetworkRequest::ContentTypeHeader,
                              QStringLiteral("application/json"));
            request.setRawHeader("Authorization", QByteArrayLiteral("Bearer ") + apiKey);

            API_LOG << "[API LOG] Request target URL:" << LLM_API_URL;
            API_LOG << "[API LOG] Authorization header set";

            QJsonObject systemMsg;
            systemMsg[QStringLiteral("role")] = QStringLiteral("system");
            systemMsg[QStringLiteral("content")] = QStringLiteral(
                "You are an API serving a space game. "
                "Output exactly ONE single English word related to space or sci-fi. "
                "Length: 6-10 letters. "
                "NO punctuation. NO explanations. NO markdown. JUST THE WORD.");

            QJsonObject userMsg;
            userMsg[QStringLiteral("role")] = QStringLiteral("user");
            if (wordLength > 0) {
                userMsg[QStringLiteral("content")] = QString(
                    QStringLiteral("Give me a single space-related word with exactly %1 letters.")
                ).arg(wordLength);
            } else {
                userMsg[QStringLiteral("content")] = QStringLiteral(
                    "Give me a single space-related word with 6-10 letters.");
            }

            QJsonArray messages;
            messages.append(systemMsg);
            messages.append(userMsg);

            QJsonObject body;
            body[QStringLiteral("model")] = QStringLiteral(LLM_MODEL_NAME);
            body[QStringLiteral("messages")] = messages;

            QByteArray jsonData = QJsonDocument(body).toJson(QJsonDocument::Compact);

            QNetworkReply* pReply = m_pNetworkManager->post(request, jsonData);

            API_LOG << "[API LOG] Entering async request";

            // 超时：中止请求，finished 信号会触发 error 分支 → fallback
            connect(m_pTimeoutTimer, &QTimer::timeout, this, [pReply]() {
                API_LOG << "[API LOG] Timeout triggered, aborting request";
                pReply->abort();
            });
            m_pTimeoutTimer->start(iTimeoutMs);

            connect(pReply, &QNetworkReply::finished, this,
                    [pReply, callback, spFallback, wordLength, this]() {
                m_pTimeoutTimer->stop();
                pReply->deleteLater();

                auto doFallback = [&]() {
                    API_LOG << "[API LOG] Local fallback triggered";
                    API_LOG_FILE(QStringLiteral("Local fallback triggered"));
                    QString strFallback = spFallback->requestRewardWord(
                        QStringLiteral("space"), wordLength);
                    if (callback) { callback(strFallback); }
                };

                if (pReply->error() != QNetworkReply::NoError) {
                    API_LOG << "[API LOG] HTTP/Network failure:" << pReply->errorString();
                    API_LOG_FILE(QStringLiteral("HTTP/Network failure: %1").arg(pReply->errorString()));
                    doFallback();
                    return;
                }

                const QByteArray responseData = pReply->readAll();
                QJsonParseError parseError;
                QJsonDocument doc = QJsonDocument::fromJson(responseData, &parseError);
                if (parseError.error != QJsonParseError::NoError) {
                    API_LOG << "[API LOG] JSON parse failed:" << parseError.errorString();
                    doFallback();
                    return;
                }

                const QJsonObject obj = doc.object();
                const QJsonArray choices = obj[QStringLiteral("choices")].toArray();
                if (choices.isEmpty()) {
                    doFallback();
                    return;
                }

                const QJsonObject firstChoice = choices.first().toObject();
                const QJsonObject message = firstChoice[QStringLiteral("message")].toObject();
                const QString strRaw = message[QStringLiteral("content")].toString();

                const QString strCleaned = cleanApiWord(strRaw);
                API_LOG << "[API LOG] Cleaned word result:" << strCleaned;
                if (strCleaned.isEmpty()) {
                    doFallback();
                    return;
                }

                API_LOG << "[API LOG] Final callback word:" << strCleaned;
                API_LOG_FILE(QStringLiteral("Final callback word: %1").arg(strCleaned));
                if (callback) { callback(strCleaned); }
            });
        }

    private:
        QNetworkAccessManager* m_pNetworkManager;
        QTimer* m_pTimeoutTimer;

        static QString cleanApiWord(const QString& strRaw)
        {
            QString strResult;
            strResult.reserve(strRaw.size());
            for (const QChar& ch : strRaw) {
                const char c = ch.toLatin1();
                if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z')) {
                    strResult.append(QChar(c >= 'a' ? (c - 32) : c));
                }
            }
            return strResult;
        }
    };
}

#endif //TYPEGAME_COMMON_WORDPROVIDER_H
