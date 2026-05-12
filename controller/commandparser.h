/* ----------------------------------------------
//		文件名：		commandparser.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-10
//		功能描述：	命令行参数解析器
// ----------------------------------------------*/

#ifndef _TYPEGAME_COMMANDPARSER_H
#define _TYPEGAME_COMMANDPARSER_H

#include <QString>
#include <QStringList>

namespace controller {

    struct ParserResult {
        QString strGameName;
        bool bIsTestMode;
        QString strInputFile;
        QString strOutputFile;

        ParserResult()
            : bIsTestMode(false) {
        }
    };

    class CommandParser {
    public:
        CommandParser() = delete;
        CommandParser(const CommandParser&) = delete;
        CommandParser& operator=(const CommandParser&) = delete;

        /**
         * @brief 解析命令行参数
         * @param argc 参数个数
         * @param argv 参数列表
         * @return ParserResult 解析结果结构体
         */
        static ParserResult parse(int argc, char* argv[]);
    };

} // namespace controller

#endif // _TYPEGAME_COMMANDPARSER_H