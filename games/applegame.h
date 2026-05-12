/* ----------------------------------------------
//		文件名：		applegame.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-7
//		功能描述：	苹果游戏逻辑
// ----------------------------------------------*/

#ifndef TYPEGAME_APPLEGAME_H
#define TYPEGAME_APPLEGAME_H

#include "../model/game.h"
#include "../model/entity.h"
#include "../common/config.h"
#include <vector>
#include <memory>

namespace games {
	class AppleGame final:public model::GameBase {

	public:
		// --- 静态常量定义 ---
		static constexpr float s_fGroundY = 420.0F;
		static constexpr float s_fInitialBasketX = 700.0F;
		static constexpr float s_fBaseDropSpeed = 2.0F;
		static constexpr float s_fLevelSpeedScale = 1.5F;
		static constexpr float s_fTimeDivisor = 100.0F;

		static constexpr int   s_iBadAppleDuration = 1000;  // 坏苹果消失时间(ms)
		static constexpr int   s_iMinSpawnInterval = 500;   // 最小生成间隔
		static constexpr int   s_iRandomSpawnRange = 1000;  // 随机生成范围
		static constexpr size_t s_iMaxApplesOnScreen = 5;

		static constexpr int   s_iAlphabetSize = 26;
		static constexpr int   s_iMaxLetterRetry = 50;
		static constexpr float s_fMinSpawnX = 50.0F;
		static constexpr int   s_iSpawnXRange = 700;
		static constexpr float s_fSpawnInitialY = -50.0F;

		static constexpr int   s_iSmallAppleChance = 20;    // 20% 概率
		static constexpr int   s_iChanceDenominator = 100;
		static constexpr int   s_iMaxLevel = 10;


		explicit AppleGame();
		~AppleGame() override;

		AppleGame(const AppleGame&) = delete;
		auto operator=(const AppleGame&)-> AppleGame& = delete;

		void startGame() override;
		void updateLogic(int deltaTime) override;
		void spawnApple();
		void checkKey(char cKey);

		[[nodiscard]] auto isLetterExist(char cLetter) const -> bool;
		[[nodiscard]] auto getSuccessCount() const -> int { return m_iSuccessCount; }
		[[nodiscard]] auto getFailedCount() const -> int { return m_iFailedCount; }
		[[nodiscard]] auto getLevel() const -> int { return m_iCurrentLevel; }
		[[nodiscard]] auto getTargetScore() const -> int { return m_iTargetScore; }
		[[nodiscard]] auto getGameStatus() const -> model::GameState { return m_objStatus; }
		[[nodiscard]] auto getBasketX() const -> float { return m_fBasketX; }

		void pauseGame();
		void resumeGame();
		void endGame();
		void requestExit();
		void cancelExit();
		void nextLevel();

		[[nodiscard]] auto getStatus() const -> model::GameState {
			return m_objStatus;
		}

		// 外部获取接口
		[[nodiscard]] auto getConfig() const -> const common::AppleGameConfig& { return m_objConfig; }
		[[nodiscard]] auto getApples() const -> const std::vector<std::shared_ptr<model::AppleEntity>>& { return m_vecApples; }
		void setConfig(const common::AppleGameConfig& config) { m_objConfig = config; }

	private:
		void setupLevelParams();
		void gameOver();

		std::vector<std::shared_ptr<model::AppleEntity>> m_vecApples; // 苹果容器

		float m_fDropSpeed{ s_fBaseDropSpeed };		 //苹果掉落速度
		int   m_iSpawnTimer{ 0 };     // 产生计时器
		int   m_iSuccessCount{ 0 };   // 成功数
		int   m_iFailedCount{ 0 };    // 失败数
		int   m_iCurrentLevel{ 1 };   // 当前关卡等级
		int   m_iTargetScore{ 0 };    // 目标分数
		int   m_iMaxFails{ 0 };		 // 最大失败数
		float m_fBasketX{ s_fInitialBasketX };		 // 接住苹果的X坐标

		model::GameState m_ePreConfirmState{ model::GameState::StatusReady };
		common::AppleGameConfig m_objConfig;
	};

}
#endif //TYPEGAME_APPLEGAME_H