/* ----------------------------------------------
//		文件名：		test_gamemanager.cpp
//		创建者：		ouxinyu
//		创建时间：	2026-4-15
//		功能描述：	GameManager 集成测试（CLI 模式）
//		注：原"旧 CLI JSON 字段"的两个测试随 runTestMode
//		    重写为三模式聚合后已不兼容，整体注释保留作历史参考。
//		    新增 RunTestModeNewSchema 验证当前输出 schema。
// ----------------------------------------------*/
#include <gtest/gtest.h>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDir>
#include "controller/gamemanager.h"
#include "controller/commandparser.h"

using namespace controller;

class GameManagerTest : public ::testing::Test {
protected:
    void SetUp() override {
        inputPath = "test_input.json";
        outputPath = "test_output.json";
        QFile::remove(inputPath);
        QFile::remove(outputPath);
    }
    void TearDown() override {
        QFile::remove(inputPath);
        QFile::remove(outputPath);
    }
    QString inputPath;
    QString outputPath;
};

// 验证新 CLI 输出 schema：allPassed/gameName/modeStats/result/rounds 必须存在
TEST_F(GameManagerTest, RunTestModeNewSchema) {
    QJsonObject root;
    root.insert("letters", "ABCDEFGHIJKL");
    QJsonObject settings;
    settings.insert("enemysNum", 3);
    settings.insert("enemysSpeed", 2);
    settings.insert("isPrize", false);
    settings.insert("upgradeInterval", 60);
    root.insert("settings", settings);
    root.insert("testGameDuration", 2);
    QJsonObject testCfg;
    testCfg.insert("correctRounds", 1);
    testCfg.insert("errorRounds", 0);
    testCfg.insert("allWrongRounds", 0);
    testCfg.insert("errorFrequency", 5);
    testCfg.insert("errorToleranceRatioForWithErrors", 0.05);
    root.insert("testConfig", testCfg);

    QFile file(inputPath);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write(QJsonDocument(root).toJson());
    file.close();

    ParserResult res;
    res.strGameName = "space";
    res.strInputFile = inputPath;
    res.strOutputFile = outputPath;
    res.bIsTestMode = true;
    res.bIsValid = true;

    const bool bOk = GameManager::runTestMode(res);
    EXPECT_TRUE(bOk);
    ASSERT_TRUE(QFile::exists(outputPath));

    QFile out(outputPath);
    ASSERT_TRUE(out.open(QIODevice::ReadOnly));
    const QJsonObject obj = QJsonDocument::fromJson(out.readAll()).object();

    EXPECT_TRUE(obj.contains("allPassed"));
    EXPECT_TRUE(obj.contains("gameName"));
    EXPECT_TRUE(obj.contains("modeStats"));
    EXPECT_TRUE(obj.contains("result"));
    EXPECT_TRUE(obj.contains("passCount"));
    EXPECT_TRUE(obj.contains("failCount"));
    EXPECT_TRUE(obj.contains("totalCount"));
    EXPECT_TRUE(obj.contains("rounds"));
    EXPECT_EQ(obj.value("passCount").toInt() + obj.value("failCount").toInt(),
              obj.value("totalCount").toInt());
}

// 非法 game_name 不崩溃
TEST_F(GameManagerTest, HandleInvalidGameName) {
    ParserResult res;
    res.strGameName = "invalid_game";
    res.strInputFile = "none.json";
    res.strOutputFile = "none_out.json";
    res.bIsTestMode = true;
    res.bIsValid = true;
    EXPECT_NO_THROW(GameManager::runTestMode(res));
    QFile::remove("none_out.json");
}

/*
// ===== 旧测试（基于旧 schema：success_count / failed_count），保留作参考 =====
TEST_F(GameManagerTest, RunTestModeWithAppleGame_LEGACY) {
    QJsonObject root;
    root.insert("level", 1);
    root.insert("target_score", 10);
    root.insert("max_fails", 3);
    root.insert("test_duration_ms", 1000);
    QJsonArray events;
    QJsonObject event;
    event.insert("time_ms", 100);
    event.insert("key", "A");
    events.append(event);
    root.insert("key_events", events);
    // ...
}
*/
