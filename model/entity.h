/* ----------------------------------------------
//		文件名：		entity.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-7
//		功能描述：	游戏实体数据结构定义
// ----------------------------------------------*/

#ifndef TYPEGAME_ENTITY_H
#define TYPEGAME_ENTITY_H

#include <cstdint>

namespace model {
	/**
	 * @brief 苹果类型定义，指定为 uint8_t 以节省空间
	 */
	enum class AppleType :std::uint8_t{
		Normal,
		Small
	};

    struct Position {
        float x;
        float y;
    };

	struct AppleEntity {
        //  --- 静态常量参数 ---
        static constexpr int   s_iDefaultScore = 1;
        static constexpr int   s_iSmallAppleScore = 3;
        static constexpr float s_fDefaultSpeedMult = 1.0F;
        static constexpr float s_fSmallAppleSpeedMult = 1.5F;

        char  m_cLetter;                // 苹果上的字母
        float m_fPosX;                  // X坐标 (原 fX)
        float m_fPosY;                  // Y坐标 (原 fY)
        bool  m_bIsDead{ false };         // 是否被消除
        AppleType m_eType{ AppleType::Normal }; // 苹果类型
        bool  m_bIsBad{ false };          // 是否是坏苹果
        int   m_iBadTimer{ 0 };           // 坏果的计时
        int   m_iScoreValue{ s_iDefaultScore }; // 分值
        float m_fSpeedMult{ s_fDefaultSpeedMult }; // 速度乘数

        /**
         * @brief 构造函数
         * @param cLetter 苹果字母
         * @param fPosX 初始X坐标
         * @param fPosY 初始Y坐标
         * @param eType 苹果类型
         */
        explicit AppleEntity(char cLetter, Position pos, AppleType eType = AppleType::Normal)
            : m_cLetter(cLetter)
            , m_fPosX(pos.x)
            , m_fPosY(pos.y)
            , m_eType(eType)
        {
            // 根据类型设置附加属性
            if (m_eType == AppleType::Small) {
                m_iScoreValue = s_iSmallAppleScore;
                m_fSpeedMult = s_fSmallAppleSpeedMult;
            }
        }
    };

    // --- 太空大战实体 ---

    // 敌机实体
    struct SpaceEnemyEntity {
        static constexpr float s_fDefaultSpeed = 1.5F;
        static constexpr int   s_iDefaultScore = 10;

        float m_fPosX;                     // X坐标
        float m_fPosY;                     // Y坐标
        float m_fSpeed{s_fDefaultSpeed};   // 下落速度
        bool  m_bIsDead{false};            // 是否死亡
        int   m_iScoreValue{s_iDefaultScore}; // 击毁得分

        explicit SpaceEnemyEntity(float fPosX, float fPosY, float fSpeed = s_fDefaultSpeed)
            : m_fPosX(fPosX), m_fPosY(fPosY), m_fSpeed(fSpeed) {}
    };

    // 子弹实体
    struct SpaceBulletEntity {
        static constexpr float s_fDefaultSpeed = 10.0F;

        float m_fPosX;                     // X坐标
        float m_fPosY;                     // Y坐标
        float m_fSpeed{s_fDefaultSpeed};   // 飞行速度
        bool  m_bIsDead{false};            // 是否死亡

        explicit SpaceBulletEntity(float fPosX, float fPosY)
            : m_fPosX(fPosX), m_fPosY(fPosY) {}
    };

    // 奖励词实体
    struct RewardWordEntity {
        static constexpr int s_iDefaultDuration = 3000; // 显示时长(ms)

        char  m_cWord;                     // 奖励字符
        float m_fPosX;                     // X坐标
        float m_fPosY;                     // Y坐标
        bool  m_bIsDead{false};            // 是否死亡
        int   m_iTimer{0};                 // 计时器(ms)

        explicit RewardWordEntity(char cWord, float fPosX, float fPosY)
            : m_cWord(cWord), m_fPosX(fPosX), m_fPosY(fPosY) {}
    };

    // 玩家飞船状态
    struct PlayerShipState {
        static constexpr float s_fDefaultX = 400.0F;
        static constexpr float s_fDefaultY = 500.0F;
        static constexpr int   s_iDefaultLife = 18;

        float m_fPosX{s_fDefaultX};        // X坐标
        float m_fPosY{s_fDefaultY};        // Y坐标
        int   m_iLife{s_iDefaultLife};     // 生命值
        bool  m_bAlive{true};              // 是否存活
    };
}

#endif //TYPEGAME_ENTITY_H
