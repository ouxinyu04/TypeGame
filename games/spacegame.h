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
#include <QStringList>

namespace common { class WordProvider; }

namespace games {
	class SpaceGame final : public model::GameBase {

	public:
		// --- 静态屏幕参数 ---
		static constexpr float s_fScreenWidth = 800.0F;
		static constexpr float s_fScreenHeight = 600.0F;
		static constexpr float s_fGroundY = 550.0F;          // 敌机/陨石触底判定线
		static constexpr float s_fBaseEnemySpeed = 10.5F;     // 基础敌机速度
		static constexpr float s_fSpeedLevelScale = 0.3F;    // 每级速度增量
		static constexpr float s_fTimeDivisor = 100.0F;      // 时间除数(ms转帧)
		static constexpr float s_fPI = 3.14159265358979323846F; // 圆周率

		static constexpr int   s_iMinSpawnInterval = 800;    // 最小生成间隔(ms)
		static constexpr int   s_iRandomSpawnRange = 1200;   // 随机生成范围(ms)
		static constexpr size_t s_iMaxEnemiesOnScreen = 10;  // 同屏最大敌机

		static constexpr float s_fMinSpawnX = 30.0F;         // 生成X起点
		static constexpr int   s_iSpawnXRange = 740;         // 生成X范围
		static constexpr float s_fSpawnInitialY = -40.0F;    // 生成初始Y

		static constexpr float s_fBulletSpeed = 40.0F;        // 子弹速度
		static constexpr float s_fBulletHitRadius = 25.0F;   // 子弹命中判定半径
		static constexpr float s_fPlayerHitRadius = 40.0F;   // 玩家碰撞判定半径
		static constexpr int   s_iAlphabetSize = 26;         // 字母表大小
		static constexpr int   s_iMaxLetterRetry = 50;       // 字母重试上限
		static constexpr int   s_iRewardSpawnInterval = 10000; // 奖励词生成间隔(ms)

		explicit SpaceGame();
		~SpaceGame() override;

		SpaceGame(const SpaceGame&) = delete;
		auto operator=(const SpaceGame&) -> SpaceGame& = delete;

		void startGame() override;
		void updateLogic(int deltaTime) override;

		void checkKey(char cKey);
		[[nodiscard]] auto isLetterExist(char cLetter) const -> bool;

		void pauseGame();
		void resumeGame();
		void endGame();
		void requestExit();
		void cancelExit();
		void resetToReady();

		[[nodiscard]] auto getElapsedGameMs() const -> int { return m_iElapsedGameMs; }
		static constexpr int s_iMaxGameDurationMs = 120000; // 120秒上限

		void setConfig(const common::SpaceGameConfig& config) { m_objConfig = config; }
		[[nodiscard]] auto getConfig() const -> const common::SpaceGameConfig& { return m_objConfig; }
		[[nodiscard]] auto getGameStatus() const -> model::GameState { return m_objStatus; }
		[[nodiscard]] auto getLife() const -> int { return m_objPlayerShip.m_iLife; }
		[[nodiscard]] auto getPlayerShip() const -> const model::PlayerShipState& { return m_objPlayerShip; }

		[[nodiscard]] auto getEnemies()    const -> const std::vector<std::shared_ptr<model::SpaceEnemyEntity>>&  { return m_vecEnemies; }
		[[nodiscard]] auto getBullets()    const -> const std::vector<std::shared_ptr<model::SpaceBulletEntity>>& { return m_vecBullets; }
		[[nodiscard]] auto getExplosions() const -> const std::vector<std::shared_ptr<model::ExplosionEntity>>&   { return m_vecExplosions; }
		[[nodiscard]] auto getRewards()    const -> const std::vector<std::shared_ptr<model::RewardWordEntity>>&  { return m_vecRewards; }
		[[nodiscard]] auto getMeteors()    const -> const std::vector<std::shared_ptr<model::SpaceMeteorEntity>>& { return m_vecMeteors; }

		void setWordProvider(std::unique_ptr<common::WordProvider> pProvider);

	void queueRewardWord(const QString& strWord);
	[[nodiscard]] auto isRewardRequestNeeded() const -> bool;
	void setRewardRequestInFlight(bool bInFlight);
	void setSyncWordProviderMode(bool bEnable);

	[[nodiscard]] auto getMeteorDestroyedCount() const -> int { return m_iMeteorDestroyedCount; }

	// CLI 测试用统计计数
	[[nodiscard]] auto getCorrectKeyCount() const -> int { return m_iCorrectKeyCount; }
	[[nodiscard]] auto getWrongKeyCount() const -> int { return m_iWrongKeyCount; }
	[[nodiscard]] auto getRewardCharsTyped() const -> int { return m_iRewardCharsTyped; }
	[[nodiscard]] auto getRewardWordsCompleted() const -> int { return m_iRewardWordsCompleted; }

	private:
		void spawnEnemy();
		void spawnMeteor();
		void spawnRewardWord();
		void checkGameOver();
		void nextDifficultyStage();
		[[nodiscard]] auto collectEnemyLetters() const -> QString;

		std::vector<std::shared_ptr<model::SpaceEnemyEntity>>  m_vecEnemies;    // 敌机列表
		std::vector<std::shared_ptr<model::SpaceBulletEntity>> m_vecBullets;    // 子弹列表
		std::vector<std::shared_ptr<model::RewardWordEntity>>  m_vecRewards;    // 奖励词列表
		std::vector<std::shared_ptr<model::ExplosionEntity>>   m_vecExplosions; // 爆炸效果列表
		std::vector<std::shared_ptr<model::SpaceMeteorEntity>> m_vecMeteors;    // 陨石列表

		model::PlayerShipState m_objPlayerShip;       // 玩家飞船状态

		float m_fEnemySpeed{ s_fBaseEnemySpeed };  // 当前敌机速度
		int   m_iSpawnTimer{ 0 };                  // 敌机生成计时器(ms)
		int   m_iUpgradeTimer{ 0 };                // 升级计时器(ms)
		int   m_iNextEnemyId{ 0 };                 // 敌机唯一ID计数器
		int   m_iRewardSpawnTimer{ 0 };            // 奖励词生成计时器(ms)

		// 陨石生成计数
		int   m_iSpawnWaveCount{ 0 };              // 普通敌机生成计数(用于陨石波次判定)
		int   m_iNextMeteorWaveInterval{ 3 };      // 下次陨石生成间隔(敌机数)
		int   m_iNextMeteorId{ 0 };                // 陨石唯一ID计数器

		std::unique_ptr<common::WordProvider> m_pWordProvider;

		QStringList m_pendingRewardWords;
		bool m_bRewardRequestInFlight{ false };
		int  m_iRewardRequestElapsed{ 0 };
		bool m_bUseSyncWordProvider{ false };
		int  m_iMeteorDestroyedCount{ 0 };

		// CLI 测试统计
		int  m_iCorrectKeyCount{ 0 };
		int  m_iWrongKeyCount{ 0 };
		int  m_iRewardCharsTyped{ 0 };
		int  m_iRewardWordsCompleted{ 0 };

		int   m_iElapsedGameMs{ 0 };            // 本局已用时间(ms)

		model::GameState m_ePreConfirmState{ model::GameState::StatusReady };
		common::SpaceGameConfig m_objConfig;
	};

}
#endif //TYPEGAME_SPACEGAME_H
