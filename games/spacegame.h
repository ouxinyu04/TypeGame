/* ----------------------------------------------
//		文件名：		spacegame.h
//		创建者：		ouxinyu
//		创建时间：	2026-5-12
//		功能描述：	太空大战游戏逻辑
// ----------------------------------------------*/

#ifndef TYPEGAME_SPACEGAME_H
#define TYPEGAME_SPACEGAME_H

#include "../model/game.h"
#include "../model/entity.h"
#include "../common/config.h"
#include <vector>
#include <memory>

namespace games {
	class SpaceGame final : public model::GameBase {

	public:
		// --- 静态屏幕参数 ---
		static constexpr float s_fScreenWidth = 800.0F;
		static constexpr float s_fScreenHeight = 600.0F;
		static constexpr float s_fGroundY = 550.0F;          // 敌机触底判定线
		static constexpr float s_fBaseEnemySpeed = 1.5F;     // 基础敌机速度
		static constexpr float s_fSpeedLevelScale = 0.3F;    // 每级速度增量
		static constexpr float s_fTimeDivisor = 100.0F;      // 时间除数(ms转帧)

		static constexpr int   s_iMinSpawnInterval = 800;    // 最小生成间隔(ms)
		static constexpr int   s_iRandomSpawnRange = 1200;   // 随机生成范围(ms)
		static constexpr size_t s_iMaxEnemiesOnScreen = 10;  // 同屏最大敌机

		static constexpr float s_fMinSpawnX = 30.0F;         // 生成X起点
		static constexpr int   s_iSpawnXRange = 740;         // 生成X范围
		static constexpr float s_fSpawnInitialY = -40.0F;    // 生成初始Y

		explicit SpaceGame();
		~SpaceGame() override;

		SpaceGame(const SpaceGame&) = delete;
		auto operator=(const SpaceGame&) -> SpaceGame& = delete;

		void startGame() override;
		void updateLogic(int deltaTime) override;

		void pauseGame();
		void resumeGame();
		void endGame();
		void requestExit();
		void cancelExit();

		void setConfig(const common::SpaceGameConfig& config) { m_objConfig = config; }
		[[nodiscard]] auto getConfig() const -> const common::SpaceGameConfig& { return m_objConfig; }
		[[nodiscard]] auto getGameStatus() const -> model::GameState { return m_objStatus; }
		[[nodiscard]] auto getLife() const -> int { return m_iLife; }

	private:
		void spawnEnemy();
		void checkGameOver();

		std::vector<std::shared_ptr<model::SpaceEnemyEntity>>  m_vecEnemies;  // 敌机列表
		std::vector<std::shared_ptr<model::SpaceBulletEntity>> m_vecBullets;  // 子弹列表
		std::vector<std::shared_ptr<model::RewardWordEntity>>  m_vecRewards;  // 奖励词列表

		float m_fEnemySpeed{ s_fBaseEnemySpeed };  // 当前敌机速度
		int   m_iSpawnTimer{ 0 };                  // 敌机生成计时器(ms)
		int   m_iUpgradeTimer{ 0 };                // 升级计时器(ms)
		int   m_iLife{ 18 };                       // 生命值

		model::GameState m_ePreConfirmState{ model::GameState::StatusReady };
		common::SpaceGameConfig m_objConfig;
	};

}
#endif //TYPEGAME_SPACEGAME_H
