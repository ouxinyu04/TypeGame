#include <gtest/gtest.h>
#include "model/score.h"
#include <iostream>

using namespace typegame;

// 这是一个全局构造函数验证，如果这个文件被编译了，启动时一定会打印
struct DiagnosticConfig {
    DiagnosticConfig() {
        std::cout << "--- [Diagnostic] test_score.cpp is loaded! ---" << std::endl;
    }
} g_diagnostic;

TEST(ScoreTest, InitialStatus) {
    Score s;
    EXPECT_EQ(s.getCurrentScore(), 0);
    EXPECT_EQ(s.getHighScore(), 0);
}

TEST(ScoreTest, AddPoints) {
    Score s;
    s.addScore(10);
    EXPECT_EQ(s.getCurrentScore(), 10);
}