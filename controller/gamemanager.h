/* ----------------------------------------------
//		文件名：		gamemanager.h
//		创建者：		ouxinyu
//		创建时间：	    2026-4-7
//		功能描述：	    游戏控制层：负责流程调度与模式切换
// ----------------------------------------------*/
#ifndef _TYPEGAME_GAMEMANAGER_H
#define _TYPEGAME_GAMEMANAGER_H

#include "commandparser.h"

namespace controller {

    class GameManager {
    public:
        explicit GameManager();
        ~GameManager();

        // 禁用拷贝构造与赋值 (符合规范 11、13)
        GameManager(const GameManager&) = delete;
        GameManager& operator=(const GameManager&) = delete;

        /**
         * @brief 执行无UI自动化测试逻辑
         * @param result 包含输入输出路径及游戏名的解析结果
         */
        static void runTestMode(const controller::ParserResult& result);

        /**
         * @brief 启动主界面进入常规游戏
         */
        static void runUIMode();

    private:
        int m_iCurrentGameType;
    };

} // namespace controller

#endif // _TYPEGAME_GAMEMANAGER_H