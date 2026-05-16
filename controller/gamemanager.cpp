/* ----------------------------------------------
//		文件名：		gamemanager.cpp
//		创建者：		ouxinyu
//		创建时间：	    2026-4-7
//		功能描述：	    GameManager的具体实现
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

    GameManager::GameManager() : m_iCurrentGameType(0) {
    }

    GameManager::~GameManager() {
    }

    // --- helper: write result JSON to output path (returns false if path empty or unwritable) ---
    static bool writeResultJson(const QString& outputPath, const QJsonObject& obj) {
        if (outputPath.isEmpty()) {
            std::cerr << "[Error] --output path is empty, cannot write result JSON." << std::endl;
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

    // --- helper: build a minimal failure result object ---
    static QJsonObject makeErrorResult(const QString& gameName, const QString& errorCode, const QString& errorMessage) {
        QJsonObject obj;
        obj.insert("success", false);
        obj.insert("game_name", gameName);
        obj.insert("error_code", errorCode);
        obj.insert("error_message", errorMessage);
        obj.insert("final_status", -1);
        obj.insert("elapsed_time_ms", 0);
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
            std::cerr << "[Error] Test mode only supports 'apple' or 'space' game." << std::endl;
            writeResultJson(result.strOutputFile,
                makeErrorResult(result.strGameName, "INVALID_GAME_NAME",
                    "Test mode only supports 'apple' or 'space' game."));
            return false;
        }

        if (result.strInputFile.isEmpty()) {
            std::cerr << "[Error] --input file path is empty." << std::endl;
            writeResultJson(result.strOutputFile,
                makeErrorResult(result.strGameName, "MISSING_INPUT_PATH",
                    "--input file path is empty."));
            return false;
        }

        // 1. 读取配置文件
        QFile fileInput(result.strInputFile);
        if (!fileInput.open(QIODevice::ReadOnly)) {
            std::cerr << "[Error] Failed to open input file: " << result.strInputFile.toStdString() << std::endl;
            writeResultJson(result.strOutputFile,
                makeErrorResult(result.strGameName, "INPUT_FILE_NOT_FOUND",
                    QString("Failed to open input file: %1").arg(result.strInputFile)));
            return false;
        }

        QByteArray inputData = fileInput.readAll();
        fileInput.close();

        QJsonParseError parseError;
        QJsonDocument docInput = QJsonDocument::fromJson(inputData, &parseError);
        if (parseError.error != QJsonParseError::NoError) {
            std::cerr << "[Error] Failed to parse input JSON: " << parseError.errorString().toStdString() << std::endl;
            writeResultJson(result.strOutputFile,
                makeErrorResult(result.strGameName, "INPUT_JSON_PARSE_ERROR",
                    QString("Failed to parse input JSON: %1").arg(parseError.errorString())));
            return false;
        }

        if (!docInput.isObject()) {
            std::cerr << "[Error] Input JSON root must be an object." << std::endl;
            writeResultJson(result.strOutputFile,
                makeErrorResult(result.strGameName, "INPUT_JSON_PARSE_ERROR",
                    "Input JSON root must be an object."));
            return false;
        }

        QJsonObject objInput = docInput.object();

        int iDurationMs = objInput.value("test_duration_ms").toInt(5000);
        QJsonArray arrKeyEvents = objInput.value("key_events").toArray();
        const int iStepMs = 16;
        int iCurrentTimeMs = 0;
        int iEventIdx = 0;

        // --- Apple 分支 ---
        if (result.strGameName == "apple") {
            common::AppleGameConfig objConfig;
            objConfig.iLevel = objInput.value("level").toInt(3);
            objConfig.iTargetScore = objInput.value("target_score").toInt(100);
            objConfig.iMaxFails = objInput.value("max_fails").toInt(10);

            games::AppleGame objGame;
            objGame.setConfig(objConfig);
            objGame.startGame();

            while (iCurrentTimeMs < iDurationMs) {
                while (iEventIdx < arrKeyEvents.size()) {
                    QJsonObject objEvent = arrKeyEvents[iEventIdx].toObject();
                    int iEventTime = objEvent.value("time_ms").toInt();
                    if (iEventTime <= iCurrentTimeMs) {
                        QString strKey = objEvent.value("key").toString();
                        if (!strKey.isEmpty()) {
                            if (!common::g_bCliSilent) {
                                std::cout << "[Test Log] Time: " << iCurrentTimeMs
                                    << "ms | Simulating Key Press: '" << strKey.at(0).toLatin1() << "'" << std::endl;
                            }
                            objGame.checkKey(strKey.at(0).toLatin1());
                        }
                        iEventIdx++;
                    } else { break; }
                }
                objGame.updateLogic(iStepMs);
                if (objGame.getGameStatus() == model::GameState::StatusGameOver) { break; }
                iCurrentTimeMs += iStepMs;
            }

            QJsonObject objOutput;
            objOutput.insert("success", true);
            objOutput.insert("game_name", result.strGameName);
            objOutput.insert("success_count", objGame.getSuccessCount());
            objOutput.insert("failed_count", objGame.getFailedCount());
            objOutput.insert("score", objGame.getScore());
            objOutput.insert("level", objGame.getLevel());
            objOutput.insert("final_status", static_cast<int>(objGame.getGameStatus()));
            objOutput.insert("elapsed_time_ms", iCurrentTimeMs);

            bool bWrote = writeResultJson(result.strOutputFile, objOutput);
            if (bWrote) {
                std::cout << "[Success] Test report generated: " << result.strOutputFile.toStdString() << std::endl;
            }
            return bWrote;
        }

        // --- Space 分支 ---
        if (result.strGameName == "space") {
            common::SpaceGameConfig objConfig;
            objConfig.iEnemyCount = objInput.value("enemy_count").toInt(5);
            objConfig.iEnemySpeedLevel = objInput.value("enemy_speed_level").toInt(3);
            objConfig.iUpgradeIntervalSec = objInput.value("upgrade_interval_sec").toInt(30);
            objConfig.bRewardModeEnabled = objInput.value("reward_mode_enabled").toBool(false);
            objConfig.iInitialLife = objInput.value("initial_life").toInt(18);

            games::SpaceGame objGame;
            objGame.setWordProvider(std::make_unique<common::LocalWordProvider>());
            objGame.setSyncWordProviderMode(true);
            qDebug() << "[API LOG] CLI mode bypass remote API, using local provider";
            objGame.setConfig(objConfig);
            objGame.startGame();

            while (iCurrentTimeMs < iDurationMs) {
                while (iEventIdx < arrKeyEvents.size()) {
                    QJsonObject objEvent = arrKeyEvents[iEventIdx].toObject();
                    int iEventTime = objEvent.value("time_ms").toInt();
                    if (iEventTime <= iCurrentTimeMs) {
                        QString strKey = objEvent.value("key").toString();
                        if (!strKey.isEmpty()) {
                            if (!common::g_bCliSilent) {
                                std::cout << "[Test Log] Time: " << iCurrentTimeMs
                                    << "ms | Simulating Key Press: '" << strKey.at(0).toLatin1() << "'" << std::endl;
                            }
                            objGame.checkKey(strKey.at(0).toLatin1());
                        }
                        iEventIdx++;
                    } else { break; }
                }
                objGame.updateLogic(iStepMs);
                if (objGame.getGameStatus() == model::GameState::StatusGameOver) { break; }
                iCurrentTimeMs += iStepMs;
            }

            QJsonObject objOutput;
            objOutput.insert("success", true);
            objOutput.insert("game_name", result.strGameName);
            objOutput.insert("life", objGame.getLife());
            objOutput.insert("score", objGame.getScore());
            objOutput.insert("final_status", static_cast<int>(objGame.getGameStatus()));
            objOutput.insert("elapsed_time_ms", iCurrentTimeMs);
            objOutput.insert("meteor_destroyed_count", objGame.getMeteorDestroyedCount());

            bool bWrote = writeResultJson(result.strOutputFile, objOutput);
            if (bWrote) {
                std::cout << "[Success] Test report generated: " << result.strOutputFile.toStdString() << std::endl;
            }
            return bWrote;
        }

        return false; // unreachable, but silences compiler warning
    }

    void GameManager::runUIMode() {
        ui::MainMenuWindow* pMainWindow = new ui::MainMenuWindow();
        pMainWindow->setAttribute(Qt::WA_DeleteOnClose);
        pMainWindow->show();
    }

} // namespace controller
