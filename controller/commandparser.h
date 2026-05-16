/* ----------------------------------------------
//		�ļ�����		commandparser.h
//		�����ߣ�		ouxinyu
//		����ʱ�䣺	2026-4-10
//		����������	�����в���������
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
        bool bIsValid;
        QString strErrorMessage;

        ParserResult()
            : bIsTestMode(false), bIsValid(true) {
        }
    };

    class CommandParser {
    public:
        CommandParser() = delete;
        CommandParser(const CommandParser&) = delete;
        CommandParser& operator=(const CommandParser&) = delete;

        /**
         * @brief ���������в���
         * @param argc ��������
         * @param argv �����б�
         * @return ParserResult ��������ṹ��
         */
        static ParserResult parse(int argc, char* argv[]);
    };

} // namespace controller

#endif // _TYPEGAME_COMMANDPARSER_H