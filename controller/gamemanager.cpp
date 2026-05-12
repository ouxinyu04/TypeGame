/* ----------------------------------------------
//		文件名：		gamemanager.cpp
//		创建者：		ouxinyu
//		创建时间：	    2026-4-7
//		功能描述：	    GameManager的具体实现
// ----------------------------------------------*/

#ifdef _MSC_VER
#pragma execution_character_set("utf-8") // 专治 MSVC 中文注释导致的报错！
#endif

#include "gamemanager.h"
#include "../ui/mainwindow.h"
#include "../games/applegame.h"
#include "../common/config.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <iostream>

namespace controller {

    GameManager::GameManager() : m_iCurrentGameType(0) {
    }

    GameManager::~GameManager() {
    }

    void GameManager::runTestMode(const controller::ParserResult& result) {
        // 仅支持 apple 游戏的模拟
        if (result.strGameName != "apple") {
            std::cerr << "[Error] Test mode currently only supports 'apple' game." << std::endl;
            return;
        }

        // 1. 读取配置文件
        QFile fileInput(result.strInputFile);
        if (!fileInput.open(QIODevice::ReadOnly)) {
            std::cerr << "[Error] Failed to open input file: " << result.strInputFile.toStdString() << std::endl;
            return;
        }

        QJsonDocument docInput = QJsonDocument::fromJson(fileInput.readAll());
        fileInput.close();
        QJsonObject objInput = docInput.object();

        // 2. 配置初始化
        common::AppleGameConfig objConfig;
        objConfig.iLevel = objInput.value("level").toInt(3);
        objConfig.iTargetScore = objInput.value("target_score").toInt(100);
        objConfig.iMaxFails = objInput.value("max_fails").toInt(10);

        int iDurationMs = objInput.value("test_duration_ms").toInt(5000);
        QJsonArray arrKeyEvents = objInput.value("key_events").toArray();

        // 3. 实例化游戏并应用配置
        games::AppleGame objGame;
        objGame.setConfig(objConfig);
        objGame.startGame();

        // 4. 模拟主逻辑循环
        int iCurrentTimeMs = 0;
        const int iStepMs = 16; // 模拟 60FPS
        int iEventIdx = 0;

        while (iCurrentTimeMs < iDurationMs) {
            // 模拟按键匹配
            while (iEventIdx < arrKeyEvents.size()) {
                QJsonObject objEvent = arrKeyEvents[iEventIdx].toObject();
                int iEventTime = objEvent.value("time_ms").toInt();

                if (iEventTime <= iCurrentTimeMs) {
                    QString strKey = objEvent.value("key").toString();
                    if (!strKey.isEmpty()) {
                        char keyChar = strKey.at(0).toLatin1();
                        std::cout << "[Test Log] Time: " << iCurrentTimeMs
                            << "ms | Simulating Key Press: '" << keyChar << "'" << std::endl;
                        objGame.checkKey(strKey.at(0).toLatin1());
                    }
                    iEventIdx++;
                }
                else {
                    break;
                }
            }

            // 更新 Model 逻辑
            objGame.updateLogic(iStepMs);

            // 检查终止状态（严格使用 model::GameState 的真实枚举！）
            model::GameState eStatus = objGame.getGameStatus();
            if (eStatus == model::GameState::StatusGameOver) {
                break;
            }

            iCurrentTimeMs += iStepMs;
        }

        // 5. 收集结果并写入文件 (调用的是真实的接口)
        QJsonObject objOutput;
        objOutput.insert("success_count", objGame.getSuccessCount());
        objOutput.insert("failed_count", objGame.getFailedCount());
        objOutput.insert("score", objGame.getScore());
        objOutput.insert("level", objGame.getLevel());
        objOutput.insert("final_status", static_cast<int>(objGame.getGameStatus()));
        objOutput.insert("elapsed_time_ms", iCurrentTimeMs);

        QFile fileOutput(result.strOutputFile);
        if (fileOutput.open(QIODevice::WriteOnly)) {
            fileOutput.write(QJsonDocument(objOutput).toJson());
            fileOutput.close();
            std::cout << "[Success] Test report generated: " << result.strOutputFile.toStdString() << std::endl;
        }
        else {
            std::cerr << "[Error] Failed to write output file." << std::endl;
        }
    }

    void GameManager::runUIMode() {
        // 创建主窗口 (Controller调用UI渲染层)
        ui::MainWindow* pMainWindow = new ui::MainWindow();
        pMainWindow->setAttribute(Qt::WA_DeleteOnClose);
        pMainWindow->show();
    }

} // namespace controller