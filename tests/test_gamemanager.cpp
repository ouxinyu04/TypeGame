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
        // 创建测试用的临时文件名
        inputPath = "test_input.json";
        outputPath = "test_output.json";

        // 确保清理旧文件
        QFile::remove(inputPath);
        QFile::remove(outputPath);
    }

    void TearDown() override {
        QFile::remove(inputPath);
        QFile::remove(outputPath);
    }

    QString inputPath;
    QString outputPath;

    // 辅助函数：生成一个模拟配置文件
    void createMockConfigFile(int level, int targetScore, char keyToPress, int timeMs) {
        QJsonObject root;
        root.insert("level", level);
        root.insert("target_score", targetScore);
        root.insert("max_fails", 3);
        root.insert("test_duration_ms", 1000); // 运行 1 秒

        QJsonArray events;
        QJsonObject event;
        event.insert("time_ms", timeMs);
        event.insert("key", QString(keyToPress));
        events.append(event);
        root.insert("key_events", events);

        QFile file(inputPath);
        file.open(QIODevice::WriteOnly);
        file.write(QJsonDocument(root).toJson());
        file.close();
    }
};

// 测试目标：验证 GameManager 能正确读取配置，运行逻辑并输出结果
TEST_F(GameManagerTest, RunTestModeWithAppleGame) {
    // 1. 准备：创建一个配置，在 100ms 时按下 'A'
    createMockConfigFile(1, 10, 'A', 100);

    // 2. 执行：构造 ParserResult 并运行
    ParserResult res;
    res.strGameName = "apple";
    res.strInputFile = inputPath;
    res.strOutputFile = outputPath;
    res.bIsTestMode = true;

    GameManager manager;
    manager.runTestMode(res);

    // 3. 验证：检查输出文件是否存在
    ASSERT_TRUE(QFile::exists(outputPath)) << "Output file was not generated!";

    // 4. 验证数据：读取输出文件
    QFile file(outputPath);
    ASSERT_TRUE(file.open(QIODevice::ReadOnly));
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    QJsonObject obj = doc.object();

    // 只要逻辑运行了，即便没击中苹果（因为坐标随机），这些字段也应该存在
    EXPECT_TRUE(obj.contains("success_count"));
    EXPECT_TRUE(obj.contains("failed_count"));
    EXPECT_TRUE(obj.contains("final_status"));

    // 验证运行时间是否达到了预期（1000ms 左右）
    EXPECT_GE(obj.value("elapsed_time_ms").toInt(), 1000);
}

// 测试目标：非法游戏名称处理
TEST_F(GameManagerTest, HandleInvalidGameName) {
    ParserResult res;
    res.strGameName = "invalid_game";
    res.strInputFile = "none.json";
    res.strOutputFile = "none_out.json";

    GameManager manager;
    // 这里不应该崩溃，应该在 std::cerr 输出错误并安全返回
    EXPECT_NO_THROW(manager.runTestMode(res));

    EXPECT_FALSE(QFile::exists("none_out.json"));
}