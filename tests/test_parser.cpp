#include <gtest/gtest.h>
#include "controller/commandparser.h"
#include <iostream>

using namespace controller;

// 强制诊断：如果编译了此文件，启动测试程序时会在控制台看到这行字
struct ParserTestDiag {
    ParserTestDiag() {
        std::cout << "\n[DEBUG] test_parser.cpp is linked and running!\n" << std::endl;
    }
} g_parser_diag;

// 测试用例 1：完整参数解析
TEST(ParserTest, FullArguments) {
    char* argv[] = {
        (char*)"TypeGame.exe",
        (char*)"--test",
        (char*)"apple",
        (char*)"--input",
        (char*)"input_config.json",
        (char*)"--output",
        (char*)"output_result.json"
    };
    int argc = 7;

    ParserResult result = CommandParser::parse(argc, argv);

    EXPECT_TRUE(result.bIsTestMode);
    EXPECT_EQ(result.strGameName.toStdString(), "apple");
    EXPECT_EQ(result.strInputFile.toStdString(), "input_config.json");
    EXPECT_EQ(result.strOutputFile.toStdString(), "output_result.json");
}

// 测试用例 2：仅解析游戏名称 (普通模式)
TEST(ParserTest, GameNameOnly) {
    char* argv[] = {
        (char*)"TypeGame.exe",
        (char*)"space"
    };
    int argc = 2;

    ParserResult result = CommandParser::parse(argc, argv);

    EXPECT_FALSE(result.bIsTestMode);
    EXPECT_EQ(result.strGameName.toStdString(), "space");
    EXPECT_TRUE(result.strInputFile.isEmpty());
}

// 测试用例 3：参数缺失边界测试
TEST(ParserTest, MissingParameters) {
    char* argv[] = {
        (char*)"TypeGame.exe",
        (char*)"--test",
        (char*)"--input"  // 后面缺参数
    };
    int argc = 3;

    // 这一行可能会在控制台触发 std::cerr 输出
    ParserResult result = CommandParser::parse(argc, argv);

    EXPECT_TRUE(result.bIsTestMode);
    EXPECT_TRUE(result.strInputFile.isEmpty()); // 应该解析不到输入文件
}

// 测试用例 4：乱序解析测试
TEST(ParserTest, ShuffledArguments) {
    char* argv[] = {
        (char*)"TypeGame.exe",
        (char*)"--output",
        (char*)"out.json",
        (char*)"space",
        (char*)"--test"
    };
    int argc = 5;

    ParserResult result = CommandParser::parse(argc, argv);

    EXPECT_TRUE(result.bIsTestMode);
    EXPECT_EQ(result.strGameName.toStdString(), "space");
    EXPECT_EQ(result.strOutputFile.toStdString(), "out.json");
}