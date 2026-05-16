/* ----------------------------------------------
//		文件名：		commandparser.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-10
//		功能描述：	命令行参数解析
// ----------------------------------------------*/

#include "commandparser.h"
#include <iostream>
#include <QDir>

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
                    std::cerr << "[Error] --input option missing path argument." << std::endl;
                }
            }
            else if (strArg == "--output") {
                if (i + 1 < argc) {
                    result.strOutputFile = QString::fromLocal8Bit(argv[++i]);
                }
                else {
                    std::cerr << "[Error] --output option missing path argument." << std::endl;
                }
            }
            else {
                if (result.strGameName.isEmpty() && !strArg.startsWith("--")) {
                    result.strGameName = strArg;
                }
            }
        }

        // strict validation for test mode
        if (result.bIsTestMode) {
            if (result.strGameName.isEmpty()) {
                result.bIsValid = false;
                result.strErrorMessage = "Missing <game_name>. Required: typegame.exe <game_name> --test --input <config> --output <result>";
            } else if (result.strGameName != "apple" && result.strGameName != "space") {
                result.bIsValid = false;
                result.strErrorMessage = QString("Invalid game_name \"%1\". Only 'apple' or 'space' supported.").arg(result.strGameName);
            } else if (result.strInputFile.isEmpty()) {
                result.bIsValid = false;
                result.strErrorMessage = "Missing --input <config_file> path.";
            } else if (result.strOutputFile.isEmpty()) {
                result.bIsValid = false;
                result.strErrorMessage = "Missing --output <result_file> path.";
            }
            if (!result.bIsValid) {
                std::cerr << "[Error] " << result.strErrorMessage.toStdString() << std::endl;
            }
        }

        return result;
    }

} // namespace controller
