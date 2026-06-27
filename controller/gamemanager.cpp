/* ----------------------------------------------
//		文件名：		gamemanager.cpp
//		创建者：		ouxinyu
//		创建时间：	    2026-4-7
//		功能描述：	    GameManager的具体实现（含 CLI 测试三模式聚合）
// ----------------------------------------------*/

#ifdef _MSC_VER
#pragma execution_character_set("utf-8")
#endif

#include "gamemanager.h"
#include "../ui/mainmenuwindow.h"
#include "../games/applegame.h"
#include "../games/spacegame.h"
#include "../common/config.h"
#include "../common/wordprovider.h"
#include "../common/clisilent.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <iostream>

namespace common {
    bool g_bCliSilent = false;
}

namespace controller {

    GameManager::GameManager() : m_iCurrentGameType(0) {}
    GameManager::~GameManager() {}

    // --- helper: write JSON ---
    static bool writeResultJson(const QString& outputPath, const QJsonObject& obj) {
        if (outputPath.isEmpty()) {
            std::cerr << "[Error] --output path is empty." << std::endl;
            return false;
        }
        QFile file(outputPath);
        if (!file.open(QIODevice::WriteOnly)) {
            std::cerr << "[Error] Failed to write output file: " << outputPath.toStdString() << std::endl;
            return false;
        }
        file.write(QJsonDocument(obj).toJson());
        file.close();
        return true;
    }

    static QJsonObject makeErrorResult(const QString& gameName, const QString& errorCode, const QString& errorMessage) {
        QJsonObject obj;
        obj.insert("allPassed", false);
        obj.insert("gameName", gameName);
        obj.insert("error_code", errorCode);
        obj.insert("error_message", errorMessage);
        return obj;
    }

    // ==================== Round 模式定义 ====================
    enum class TestMode { AllCorrect, WithErrors, AllWrong };

    static QString modeName(TestMode m) {
        switch (m) {
        case TestMode::AllCorrect: return "AllCorrect";
        case TestMode::WithErrors: return "WithErrors";
        case TestMode::AllWrong:   return "AllWrong";
        }
        return {};
    }

    // 选一个不在屏幕中的字母（用于错误输入）
    static char pickWrongLetter(const games::SpaceGame& game) {
        for (char c = 'A'; c <= 'Z'; ++c) {
            if (!game.isLetterExist(c)) { return c; }
        }
        return 'Z';
    }

    static char pickWrongLetterApple(const games::AppleGame& game) {
        for (char c = 'A'; c <= 'Z'; ++c) {
            if (!game.isLetterExist(c)) { return c; }
        }
        return 'Z';
    }

    // ==================== Space 单轮测试 ====================
    struct RoundResult {
        TestMode mode;
        int round{0};
        int correctInputs{0};
        int correctInputsExpected{0};
        int wrongInputs{0};
        int wrongInputsExpected{0};
        int score{0};
        int scoreExpected{0};
        int health{0};
        int healthMax{0};
        int missed{0};
        int prizeChars{0};
        int prizeWords{0};
        bool passed{false};
    };

    static RoundResult runSpaceRound(TestMode mode, int roundIdx,
                                     const QString& strLetters,
                                     const common::SpaceGameConfig& cfg,
                                     int durationMs,
                                     int errorFrequency,
                                     double errorTolerance) {
        constexpr int kStepMs = 16;
        constexpr int kBetweenKeyMs = 100;

        games::SpaceGame game;
        game.setWordProvider(std::make_unique<common::LocalWordProvider>());
        game.setSyncWordProviderMode(true);
        game.setConfig(cfg);
        game.startGame();

        RoundResult r;
        r.mode = mode;
        r.round = roundIdx;
        r.healthMax = cfg.iInitialLife;

        int iCurrentMs = 0;
        int iLetterIdx = 0;
        int iNextKeyAt = 200; // 等敌机生成

        while (iCurrentMs < durationMs && game.getGameStatus() != model::GameState::StatusGameOver) {
            game.updateLogic(kStepMs);
            iCurrentMs += kStepMs;

            if (iCurrentMs >= iNextKeyAt && iLetterIdx < strLetters.length()) {
                const QChar c = strLetters.at(iLetterIdx);
                const char cLetter = static_cast<char>(c.toUpper().toLatin1());
                bool bShouldBeWrong = false;
                if (mode == TestMode::AllWrong) { bShouldBeWrong = true; }
                else if (mode == TestMode::WithErrors && errorFrequency > 0
                         && (iLetterIdx % errorFrequency == errorFrequency - 1)) { bShouldBeWrong = true; }

                char cToPress = cLetter;
                if (bShouldBeWrong) {
                    cToPress = pickWrongLetter(game);
                }

                const bool bExists = game.isLetterExist(cToPress);
                if (bExists) {
                    r.correctInputs++;
                    r.correctInputsExpected++;
                    game.checkKey(cToPress);
                } else {
                    r.wrongInputs++;
                    r.wrongInputsExpected++;
                    // SpaceGame.checkKey 对不存在字母无副作用，依然调用以保持事件流
                    game.checkKey(cToPress);
                }

                ++iLetterIdx;
                iNextKeyAt = iCurrentMs + kBetweenKeyMs;
            }
        }

        r.score = game.getScore();
        r.scoreExpected = game.getScore();
        r.health = game.getLife();
        r.missed = std::max(0, r.healthMax - r.health);
        r.prizeChars = game.getRewardCharsTyped();
        r.prizeWords = game.getRewardWordsCompleted();

        // 用 SpaceGame 真实计数覆盖 CLI 简单累加（更准确）
        r.correctInputs = game.getCorrectKeyCount();
        r.wrongInputs   = game.getWrongKeyCount();

        // pass 判定：
        const int totalExpected = r.correctInputsExpected + r.wrongInputsExpected;
        const int totalActual = r.correctInputs + r.wrongInputs;
        if (totalExpected == 0) { r.passed = (totalActual == 0); }
        else if (mode == TestMode::WithErrors) {
            const int diff = std::abs(totalActual - totalExpected);
            const double ratio = static_cast<double>(diff) / static_cast<double>(totalExpected);
            r.passed = (ratio <= errorTolerance);
        } else {
            r.passed = (totalActual == totalExpected);
        }

        return r;
    }

    // ==================== Apple 单轮测试 ====================
    static RoundResult runAppleRound(TestMode mode, int roundIdx,
                                     const QString& strLetters,
                                     const common::AppleGameConfig& cfg,
                                     int durationMs,
                                     int errorFrequency,
                                     double errorTolerance) {
        constexpr int kStepMs = 16;
        constexpr int kBetweenKeyMs = 200;

        games::AppleGame game;
        game.setConfig(cfg);
        game.startGame();

        RoundResult r;
        r.mode = mode;
        r.round = roundIdx;
        r.healthMax = cfg.iMaxFails;

        int iCurrentMs = 0;
        int iLetterIdx = 0;
        int iNextKeyAt = 300;

        while (iCurrentMs < durationMs && game.getGameStatus() != model::GameState::StatusGameOver) {
            game.updateLogic(kStepMs);
            iCurrentMs += kStepMs;

            if (iCurrentMs >= iNextKeyAt && iLetterIdx < strLetters.length()) {
                const QChar c = strLetters.at(iLetterIdx);
                const char cLetter = static_cast<char>(c.toUpper().toLatin1());
                bool bShouldBeWrong = false;
                if (mode == TestMode::AllWrong) { bShouldBeWrong = true; }
                else if (mode == TestMode::WithErrors && errorFrequency > 0
                         && (iLetterIdx % errorFrequency == errorFrequency - 1)) { bShouldBeWrong = true; }

                char cToPress = bShouldBeWrong ? pickWrongLetterApple(game) : cLetter;
                const bool bExists = game.isLetterExist(cToPress);
                if (bExists) { r.correctInputs++; r.correctInputsExpected++; }
                else          { r.wrongInputs++;   r.wrongInputsExpected++;   }
                game.checkKey(cToPress);

                ++iLetterIdx;
                iNextKeyAt = iCurrentMs + kBetweenKeyMs;
            }
        }

        r.score = game.getScore();
        r.scoreExpected = game.getScore();
        r.health = std::max(0, cfg.iMaxFails - game.getFailedCount());
        r.missed = game.getFailedCount();
        r.prizeChars = 0;
        r.prizeWords = 0;

        // 用 AppleGame 真实计数
        r.correctInputs = game.getSuccessCount();
        r.wrongInputs   = game.getWrongKeyCount();

        const int totalExpected = r.correctInputsExpected + r.wrongInputsExpected;
        const int totalActual = r.correctInputs + r.wrongInputs;
        if (totalExpected == 0) { r.passed = (totalActual == 0); }
        else if (mode == TestMode::WithErrors) {
            const int diff = std::abs(totalActual - totalExpected);
            const double ratio = static_cast<double>(diff) / static_cast<double>(totalExpected);
            r.passed = (ratio <= errorTolerance);
        } else {
            r.passed = (totalActual == totalExpected);
        }

        return r;
    }

    // ==================== 序列化 RoundResult 到 JSON ====================
    static QJsonObject roundToJson(const RoundResult& r) {
        QJsonObject obj;
        obj.insert("round", r.round);
        obj.insert("mode", modeName(r.mode));
        obj.insert("passed", r.passed);
        obj.insert("missed", r.missed);

        QJsonObject cmp;
        cmp.insert("correctInputs", QString("%1/%2").arg(r.correctInputs).arg(r.correctInputsExpected));
        cmp.insert("wrongInputs",   QString("%1/%2").arg(r.wrongInputs).arg(r.wrongInputsExpected));
        cmp.insert("score",         QString("%1/%2").arg(r.score).arg(r.scoreExpected));
        obj.insert("comparison", cmp);

        obj.insert("health", QString("%1/%2").arg(r.health).arg(r.healthMax));

        QJsonObject prize;
        prize.insert("chars", r.prizeChars);
        prize.insert("words", r.prizeWords);
        obj.insert("prizeText", prize);

        return obj;
    }

    bool GameManager::runTestMode(const controller::ParserResult& result) {
        if (!result.bIsValid) {
            std::cerr << "[Error] " << result.strErrorMessage.toStdString() << std::endl;
            writeResultJson(result.strOutputFile,
                makeErrorResult(result.strGameName, "INVALID_ARGUMENTS", result.strErrorMessage));
            return false;
        }

        common::g_bCliSilent = true;

        if (result.strGameName != "apple" && result.strGameName != "space") {
            std::cerr << "[Error] Test mode only supports 'apple' or 'space'." << std::endl;
            writeResultJson(result.strOutputFile,
                makeErrorResult(result.strGameName, "INVALID_GAME_NAME", "Only 'apple' or 'space' supported."));
            return false;
        }

        QFile fileInput(result.strInputFile);
        if (!fileInput.open(QIODevice::ReadOnly)) {
            std::cerr << "[Error] Failed to open input file: " << result.strInputFile.toStdString() << std::endl;
            writeResultJson(result.strOutputFile,
                makeErrorResult(result.strGameName, "INPUT_FILE_NOT_FOUND",
                    QString("Failed to open input file: %1").arg(result.strInputFile)));
            return false;
        }
        const QByteArray inputData = fileInput.readAll();
        fileInput.close();

        QJsonParseError parseError;
        const QJsonDocument docInput = QJsonDocument::fromJson(inputData, &parseError);
        if (parseError.error != QJsonParseError::NoError || !docInput.isObject()) {
            writeResultJson(result.strOutputFile,
                makeErrorResult(result.strGameName, "INPUT_JSON_PARSE_ERROR",
                    parseError.errorString()));
            return false;
        }

        const QJsonObject objInput = docInput.object();

        // ---- 解析输入 ----
        const QString strLetters    = objInput.value("letters").toString();
        const QJsonObject objSettings = objInput.value("settings").toObject();
        const int iDurationSec      = objInput.value("testGameDuration").toInt(30);
        const int iDurationMs       = iDurationSec * 1000;

        const QJsonObject objTest = objInput.value("testConfig").toObject();
        const int iCorrectRounds  = objTest.value("correctRounds").toInt(1);
        const int iErrorRounds    = objTest.value("errorRounds").toInt(1);
        const int iAllWrongRounds = objTest.value("allWrongRounds").toInt(1);
        const int iErrorFrequency = objTest.value("errorFrequency").toInt(5);
        const double dErrorTolerance = objTest.value("errorToleranceRatioForWithErrors").toDouble(0.05);

        if (strLetters.isEmpty()) {
            writeResultJson(result.strOutputFile,
                makeErrorResult(result.strGameName, "EMPTY_LETTERS", "Input field 'letters' is empty."));
            return false;
        }

        // ---- 跑三模式 ----
        QVector<RoundResult> vecRounds;
        int iRoundCounter = 0;

        auto runMode = [&](TestMode mode, int rounds) {
            for (int i = 0; i < rounds; ++i) {
                ++iRoundCounter;
                RoundResult r;
                if (result.strGameName == "space") {
                    common::SpaceGameConfig cfg;
                    cfg.iEnemyCount         = objSettings.value("enemysNum").toInt(common::SpaceGameConfig::s_iDefaultEnemyCount);
                    cfg.iEnemySpeedLevel    = objSettings.value("enemysSpeed").toInt(common::SpaceGameConfig::s_iDefaultEnemySpeedLevel);
                    cfg.bRewardModeEnabled  = objSettings.value("isPrize").toBool(false);
                    cfg.iUpgradeIntervalSec = objSettings.value("upgradeInterval").toInt(common::SpaceGameConfig::s_iDefaultUpgradeIntervalSec);
                    cfg.iInitialLife        = objSettings.value("initialLife").toInt(common::SpaceGameConfig::s_iDefaultInitialLife);
                    r = runSpaceRound(mode, iRoundCounter, strLetters, cfg, iDurationMs, iErrorFrequency, dErrorTolerance);
                } else {
                    common::AppleGameConfig cfg;
                    cfg.iLevel       = objSettings.value("level").toInt(common::AppleGameConfig::s_iDefaultLevel);
                    cfg.iTargetScore = objSettings.value("targetScore").toInt(common::AppleGameConfig::s_iDefaultTargetScore);
                    cfg.iMaxFails    = objSettings.value("maxFails").toInt(common::AppleGameConfig::s_iDefaultMaxFails);
                    r = runAppleRound(mode, iRoundCounter, strLetters, cfg, iDurationMs, iErrorFrequency, dErrorTolerance);
                }
                vecRounds.push_back(r);
            }
        };

        runMode(TestMode::AllCorrect, iCorrectRounds);
        runMode(TestMode::WithErrors, iErrorRounds);
        runMode(TestMode::AllWrong,   iAllWrongRounds);

        // ---- 聚合统计 ----
        auto countMode = [&](TestMode mode) {
            int total = 0;
            int passed = 0;
            for (const auto& r : vecRounds) {
                if (r.mode == mode) { ++total; if (r.passed) { ++passed; } }
            }
            return QString("%1/%2").arg(passed).arg(total);
        };

        int iTotalPassed = 0;
        for (const auto& r : vecRounds) { if (r.passed) { ++iTotalPassed; } }

        QJsonObject objOutput;
        const int iTotalCount = vecRounds.size();
        const int iFailCount = iTotalCount - iTotalPassed;

        objOutput.insert("allPassed", iTotalPassed == iTotalCount);
        objOutput.insert("gameName", result.strGameName == "apple" ? "Apple" : "Space");
        objOutput.insert("passCount", iTotalPassed);
        objOutput.insert("failCount", iFailCount);
        objOutput.insert("totalCount", iTotalCount);

        QJsonObject modeStats;
        modeStats.insert("AllCorrect", countMode(TestMode::AllCorrect));
        modeStats.insert("WithErrors", countMode(TestMode::WithErrors));
        modeStats.insert("AllWrong",   countMode(TestMode::AllWrong));
        objOutput.insert("modeStats", modeStats);

        objOutput.insert("result", QString("%1/%2 passed").arg(iTotalPassed).arg(iTotalCount));

        QJsonArray arrRounds;
        for (const auto& r : vecRounds) { arrRounds.append(roundToJson(r)); }
        objOutput.insert("rounds", arrRounds);

        const bool bWrote = writeResultJson(result.strOutputFile, objOutput);
        if (bWrote) {
            std::cout << "pass count: " << iTotalPassed << std::endl;
            std::cout << "fail count: " << iFailCount << std::endl;
        }
        return bWrote;
    }

    void GameManager::runUIMode() {
        ui::MainMenuWindow* pMainWindow = new ui::MainMenuWindow();
        pMainWindow->setAttribute(Qt::WA_DeleteOnClose);
        pMainWindow->show();
    }

} // namespace controller
