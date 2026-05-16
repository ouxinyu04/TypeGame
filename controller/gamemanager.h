/* ----------------------------------------------
//		�ļ�����		gamemanager.h
//		�����ߣ�		ouxinyu
//		����ʱ�䣺	    2026-4-7
//		����������	    ��Ϸ���Ʋ㣺�������̵�����ģʽ�л�
// ----------------------------------------------*/
#ifndef _TYPEGAME_GAMEMANAGER_H
#define _TYPEGAME_GAMEMANAGER_H

#include "commandparser.h"

namespace controller {

    class GameManager {
    public:
        explicit GameManager();
        ~GameManager();

        // ���ÿ��������븳ֵ (���Ϲ淶 11��13)
        GameManager(const GameManager&) = delete;
        GameManager& operator=(const GameManager&) = delete;

        /**
         * @brief ִ����UI�Զ��������߼�
         * @param result �����������·������Ϸ���Ľ������
         */
        static bool runTestMode(const controller::ParserResult& result);

        /**
         * @brief ������������볣����Ϸ
         */
        static void runUIMode();

    private:
        int m_iCurrentGameType;
    };

} // namespace controller

#endif // _TYPEGAME_GAMEMANAGER_H