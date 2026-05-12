/* ----------------------------------------------
//		文件名：		commandparser.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-10
//		功能描述：	命令行参数解析器
// ----------------------------------------------*/

#include "commandparser.h"
#include <iostream>

namespace controller {

    ParserResult CommandParser::parse(int argc, char* argv[]) {
        ParserResult result;

        for (int i = 1; i < argc; ++i) {
            QString strArg = QString::fromLocal8Bit(argv[i]);

            if (strArg == "--test") {
                result.bIsTestMode = true;
            }
            else if (strArg == "--input") {
                if (i + 1 < argc) {
                    result.strInputFile = QString::fromLocal8Bit(argv[++i]);
                }
                else {
                    std::cerr << "[Error] --input 选项缺少路径参数。" << std::endl;
                }
            }
            else if (strArg == "--output") {
                if (i + 1 < argc) {
                    result.strOutputFile = QString::fromLocal8Bit(argv[++i]);
                }
                else {
                    std::cerr << "[Error] --output 选项缺少路径参数。" << std::endl;
                }
            }
            else {
                // 处理非选项参数，通常第一个非选项参数视为游戏名称
                if (result.strGameName.isEmpty() && !strArg.startsWith("--")) {
                    result.strGameName = strArg;
                }
            }
        }

        // 基础合法性校验提示
        if (result.bIsTestMode) {
            if (result.strInputFile.isEmpty()) {
                std::cerr << "[Warning] 测试模式已开启，但未提供 --input 配置文件。" << std::endl;
            }
            if (result.strOutputFile.isEmpty()) {
                std::cerr << "[Warning] 测试模式已开启，但未提供 --output 结果输出路径。" << std::endl;
            }
        }

        return result;
    }

} // namespace controller