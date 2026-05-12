/* ----------------------------------------------
//		文件名：		config.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-10
//		功能描述：	全局与各游戏配置数据结构
// ----------------------------------------------*/
#ifndef TYPEGAME_COMMON_CONFIG_H
#define TYPEGAME_COMMON_CONFIG_H

namespace common
{
    // 苹果游戏专用配置
    struct AppleGameConfig
    {
        static constexpr int s_iDefaultLevel = 3;
        static constexpr int s_iDefaultTargetScore = 100;
        static constexpr int s_iDefaultMaxFails = 10;

        int iLevel = s_iDefaultLevel;         // 游戏等级（范围 0~9，默认 3）
        int iTargetScore = s_iDefaultTargetScore; // 过关苹果数量（范围 100~900，默认 100）
        int iMaxFails = s_iDefaultMaxFails;     // 失败苹果数量（范围 5~50，默认 10）
    };
}

#endif //TYPEGAME_COMMON_CONFIG_H