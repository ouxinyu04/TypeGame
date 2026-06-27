#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include "games/applegame.h"   // 确保路径正确
#include "games/spacegame.h"
#include "model/entity.h"
#include <memory>

using namespace games;
using namespace model;

class AppleGameTest : public ::testing::Test {
protected:
    void SetUp() override {
        game = std::make_unique<AppleGame>();

        common::AppleGameConfig config;
        config.iLevel = 1;
        config.iMaxFails = 3;
        config.iTargetScore = 2; // 设置小一点方便测试过关
        game->setConfig(config);
    }

    std::unique_ptr<AppleGame> game;
};

// 测试 1：初始化状态
TEST_F(AppleGameTest, TestInitialStatus) {
    EXPECT_EQ(game->getGameStatus(), GameState::StatusReady);
}

// 测试 2：启动与配置生效
TEST_F(AppleGameTest, TestStartGame) {
    game->startGame();
    EXPECT_EQ(game->getGameStatus(), GameState::StatusRunning);
    EXPECT_EQ(game->getLevel(), 1);
}

// 测试 3：模拟苹果下落并触发失败
TEST_F(AppleGameTest, TestAppleFallingToFailure) {
    game->startGame();
    game->spawnApple();

    auto& apples = game->getApples();
    ASSERT_FALSE(apples.empty());

    // 强制把苹果移到地面以下
    apples[0]->m_fPosY = AppleGame::s_fGroundY + 10.0f;

    // 触发逻辑更新，deltaTime 传入 16ms
    game->updateLogic(16);

    EXPECT_EQ(game->getFailedCount(), 1);
    EXPECT_TRUE(apples[0]->m_bIsBad);
}

// 测试 4：模拟正确击中按键
TEST_F(AppleGameTest, TestCorrectKeyHit) {
    game->startGame();
    game->spawnApple();

    auto& apples = game->getApples();
    char neededKey = apples[0]->m_cLetter;

    game->checkKey(neededKey); // 模拟按键

    EXPECT_EQ(game->getSuccessCount(), 1);
    EXPECT_TRUE(apples[0]->m_bFlyingToBasket || apples[0]->m_bInBasket);
}

// 测试 5：测试游戏暂停逻辑
TEST_F(AppleGameTest, TestPauseResume) {
    game->startGame();
    game->pauseGame();
    EXPECT_EQ(game->getGameStatus(), GameState::StatusPaused);

    game->resumeGame();
    EXPECT_EQ(game->getGameStatus(), GameState::StatusRunning);
}

class SpaceGameTest : public ::testing::Test {
protected:
    void SetUp() override {
        game = std::make_unique<SpaceGame>();

        common::SpaceGameConfig config;
        config.iEnemyCount = 3;
        config.iEnemySpeedLevel = 2;
        config.iInitialLife = 5;
        config.bRewardModeEnabled = true;
        config.iUpgradeIntervalSec = 60;
        game->setConfig(config);
    }

    std::unique_ptr<SpaceGame> game;
};

// 测试 Space 启动配置生效
TEST_F(SpaceGameTest, TestStartConfig) {
    game->startGame();

    EXPECT_EQ(game->getGameStatus(), GameState::StatusRunning);
    EXPECT_EQ(game->getLife(), 5);
}

// 测试 Space 错误输入计数
TEST_F(SpaceGameTest, TestWrongInputCount) {
    game->startGame();

    game->checkKey('Z');

    EXPECT_EQ(game->getWrongKeyCount(), 1);
}

// 测试奖励词回放输入
TEST_F(SpaceGameTest, TestRewardWordReplay) {
    game->startGame();
    game->queueRewardWord("STAR");
    for (int i = 0; i < 100; ++i) {
        game->updateLogic(100);
    }

    game->checkKey('S');
    game->checkKey('T');
    game->checkKey('A');
    game->checkKey('R');

    EXPECT_EQ(game->getRewardCharsTyped(), 4);
    EXPECT_EQ(game->getRewardWordsCompleted(), 1);
}
