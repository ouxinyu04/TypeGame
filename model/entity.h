/* ----------------------------------------------
//		文件名：		entity.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-7
//		功能描述：	游戏实体对象的数据定义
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
        //  --- 静态常量定义 ---
        static constexpr int   s_iDefaultScore = 1;
        static constexpr int   s_iSmallAppleScore = 3;
        static constexpr float s_fDefaultSpeedMult = 1.0F;
        static constexpr float s_fSmallAppleSpeedMult = 1.5F;

        char  m_cLetter;                // 苹果代表的字母
        float m_fPosX;                  // 横坐标 (原 fX)
        float m_fPosY;                  // 纵坐标 (原 fY)                                                                                            
        bool  m_bIsDead{ false };         // 被击中或落底
        AppleType m_eType{ AppleType::Normal }; // 苹果类型
        bool  m_bIsBad{ false };          // 是否是坏苹果
        int   m_iBadTimer{ 0 };           // 毫秒计时器
        int   m_iScoreValue{ s_iDefaultScore }; // 分数值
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
            // 根据类型调整特殊属性
            if (m_eType == AppleType::Small) {
                m_iScoreValue = s_iSmallAppleScore;
                m_fSpeedMult = s_fSmallAppleSpeedMult;
            }
        }
    };
}

#endif //TYPEGAME_ENTITY_H