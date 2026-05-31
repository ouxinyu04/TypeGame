/* ----------------------------------------------
//		文件名：		entity.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-7
//		功能描述：	游戏实体数据结构定义
// ----------------------------------------------*/

#ifndef TYPEGAME_ENTITY_H
#define TYPEGAME_ENTITY_H

#include <cstdint>
#include <QString>

namespace model {

// 子弹目标类型
enum class BulletTargetType : std::uint8_t {
	Enemy,
	Meteor
};

// --- 苹果游戏实体 ---

enum class AppleType : std::uint8_t {
	Normal,
	Small
};

struct Position {
	float x;
	float y;
};

struct AppleEntity {
	static constexpr int   s_iDefaultScore = 1;
	static constexpr int   s_iSmallAppleScore = 3;
	static constexpr float s_fDefaultSpeedMult = 1.0F;
	static constexpr float s_fSmallAppleSpeedMult = 1.5F;

	char  m_cLetter;
	float m_fPosX;
	float m_fPosY;
	bool  m_bIsDead{ false };
	AppleType m_eType{ AppleType::Normal };
	bool  m_bIsBad{ false };
	int   m_iBadTimer{ 0 };
	int   m_iScoreValue{ s_iDefaultScore };
	float m_fSpeedMult{ s_fDefaultSpeedMult };

	// 飞向篮子：被击中后逐帧追踪篮子位置，到达后转为篮内驻留
	bool  m_bFlyingToBasket{ false };
	bool  m_bInBasket{ false };       // 已在篮内驻留，随篮子移动
	float m_fTargetBasketX{ 0.0F };
	float m_fTargetBasketY{ 0.0F };

	explicit AppleEntity(char cLetter, Position pos, AppleType eType = AppleType::Normal)
		: m_cLetter(cLetter), m_fPosX(pos.x), m_fPosY(pos.y), m_eType(eType)
	{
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
	static constexpr int   s_iDefaultScore = 1500;

	char  m_cLetter;                       // 字母标识
	int   m_iEnemyId;                      // 唯一ID
	float m_fPosX;                         // 当前X坐标
	float m_fPosY;                         // 当前Y坐标
	float m_fStartX;                       // 生成时X坐标
	float m_fTimeAlive{0.0F};              // 存活时间(ms)
	float m_fSpeed{s_fDefaultSpeed};       // 下落速度
	float m_fWaveFrequency{0.3F};          // 正弦波频率
	float m_fWaveAmplitude{40.0F};         // 正弦波振幅
	float m_fDriftSpeedX{0.0F};            // 水平漂移速度
	bool  m_bIsDead{false};                // 是否死亡
	int   m_iScoreValue{s_iDefaultScore};  // 击毁得分

	explicit SpaceEnemyEntity(char cLetter, int iEnemyId, float fPosX, float fPosY, float fSpeed = s_fDefaultSpeed)
		: m_cLetter(cLetter), m_iEnemyId(iEnemyId)
		, m_fPosX(fPosX), m_fStartX(fPosX), m_fPosY(fPosY), m_fSpeed(fSpeed) {}
};

// 子弹实体
struct SpaceBulletEntity {
	static constexpr float s_fDefaultSpeed = 10.0F;

	float m_fPosX;
	float m_fPosY;
	float m_fSpeed{s_fDefaultSpeed};
	bool  m_bIsDead{false};
	int   m_iTargetId{-1};                          // 目标ID (敌机或陨石)
	BulletTargetType m_eTargetType{BulletTargetType::Enemy};

	explicit SpaceBulletEntity(float fPosX, float fPosY, int iTargetId, float fSpeed = s_fDefaultSpeed)
		: m_fPosX(fPosX), m_fPosY(fPosY), m_fSpeed(fSpeed), m_iTargetId(iTargetId) {}
};

// 奖励词实体
struct RewardWordEntity {
	static constexpr int   s_iDefaultDuration = 3000; // 显示时长(ms)
	static constexpr float s_fDefaultSpeedX = 25.5F;  // 左移速度

	QString m_strWord;                       // 完整单词
	float   m_fPosX;                         // X坐标
	float   m_fPosY;                         // Y坐标
	float   m_fSpeedX{s_fDefaultSpeedX};     // 左移速度
	int     m_iTypedCount{0};                // 已正确输入字符数
	bool    m_bRewardGranted{false};         // 是否已发放奖励
	bool    m_bIsDead{false};                // 是否死亡
	int     m_iTimer{0};                     // 存活计时(ms)

	explicit RewardWordEntity(const QString& strWord, float fPosX, float fPosY)
		: m_strWord(strWord), m_fPosX(fPosX), m_fPosY(fPosY) {}
};

// 爆炸效果实体
struct ExplosionEntity {
	static constexpr int s_iDuration = 600;  // 爆炸持续时长(ms)

	float m_fPosX;
	float m_fPosY;
	int   m_iTimer{0};
	bool  m_bIsDead{false};
	bool  m_bIsMeteorExplosion{false};   // 陨石爆炸使用不同精灵动画

	explicit ExplosionEntity(float fPosX, float fPosY)
		: m_fPosX(fPosX), m_fPosY(fPosY) {}
};

// 陨石实体 (特殊敌机)
struct SpaceMeteorEntity {
	static constexpr int   s_iDefaultScore = 1500; // 固定分数

	char  m_cLetter;                       // 字母标识
	int   m_iMeteorId;                     // 唯一ID
	float m_fPosX;                         // X坐标
	float m_fPosY;                         // Y坐标
	float m_fSpeedY;                       // 竖直下落速度
	bool  m_bIsDead{false};                // 是否死亡
	int   m_iScoreValue{s_iDefaultScore};  // 击毁得分

	explicit SpaceMeteorEntity(char cLetter, int iMeteorId, float fPosX, float fPosY, float fSpeedY)
		: m_cLetter(cLetter), m_iMeteorId(iMeteorId)
		, m_fPosX(fPosX), m_fPosY(fPosY), m_fSpeedY(fSpeedY) {}
};

// 玩家飞船状态
struct PlayerShipState {
	static constexpr float s_fDefaultX = 400.0F;
	static constexpr float s_fDefaultY = 500.0F;
	static constexpr float s_fDefaultSpeedX = 10.0F;
	static constexpr int   s_iDefaultLife = 18;
	static constexpr float s_fLeftBound = 50.0F;
	static constexpr float s_fRightBound = 750.0F;

	float m_fPosX{s_fDefaultX};
	float m_fPosY{s_fDefaultY};
	float m_fMoveSpeedX{s_fDefaultSpeedX};
	int   m_iMoveDirection{1};
	int   m_iLife{s_iDefaultLife};
	bool  m_bAlive{true};
};

} // namespace model

#endif //TYPEGAME_ENTITY_H
