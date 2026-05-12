#include <iostream>
#include <algorithm>
#include <ctime>
#include "spacegame.h"

namespace games {
	SpaceGame::SpaceGame()
	{
		m_objStatus = model::GameState::StatusReady;
		std::cout << "[太空大战] 逻辑层已初始化\n";
	}

	SpaceGame::~SpaceGame() = default;

	void SpaceGame::startGame() {
		// 初始生命取配置值
		m_iLife = m_objConfig.iInitialLife;
		m_iScore = 0;

		m_vecEnemies.clear();
		m_vecBullets.clear();
		m_vecRewards.clear();

		m_fEnemySpeed = s_fBaseEnemySpeed + (static_cast<float>(m_objConfig.iEnemySpeedLevel) * s_fSpeedLevelScale);
		m_iSpawnTimer = 0;
		m_iUpgradeTimer = 0;

		m_objStatus = model::GameState::StatusRunning;
		std::cout << "[太空大战] 游戏开始，初始生命: " << m_iLife << "\n";
	}

	void SpaceGame::updateLogic(int deltaTime) {
		if (m_objStatus != model::GameState::StatusRunning) {
			return;
		}

		// --- 敌机下落与触底扣血 ---
		for (auto& enemy : m_vecEnemies) {
			if (enemy->m_bIsDead) { continue; }

			enemy->m_fPosY += m_fEnemySpeed * (static_cast<float>(deltaTime) / s_fTimeDivisor);

			if (enemy->m_fPosY >= s_fGroundY) {
				enemy->m_bIsDead = true;
				m_iLife--;
				std::cout << "[太空大战] 敌机触底，剩余生命: " << m_iLife << "\n";
				if (m_iLife <= 0) {
					checkGameOver();
				}
			}
		}

		// --- 敌机定时生成 ---
		m_iSpawnTimer += deltaTime;
		if (m_iSpawnTimer > (s_iMinSpawnInterval + (rand() % s_iRandomSpawnRange))) {
			if (m_vecEnemies.size() < s_iMaxEnemiesOnScreen) {
				spawnEnemy();
			}
			m_iSpawnTimer = 0;
		}

		// --- 基础升级计时 ---
		m_iUpgradeTimer += deltaTime;
		if (m_iUpgradeTimer >= m_objConfig.iUpgradeIntervalSec * 1000) {
			m_fEnemySpeed += s_fSpeedLevelScale;
			m_iUpgradeTimer = 0;
			std::cout << "[太空大战] 难度升级，当前敌机速度: " << m_fEnemySpeed << "\n";
		}

		// --- 清理死亡实体 ---
		m_vecEnemies.erase(
			std::remove_if(m_vecEnemies.begin(), m_vecEnemies.end(),
				[](const std::shared_ptr<model::SpaceEnemyEntity>& pEnemy) -> bool {
					return pEnemy->m_bIsDead;
				}),
			m_vecEnemies.end()
		);

		m_vecBullets.erase(
			std::remove_if(m_vecBullets.begin(), m_vecBullets.end(),
				[](const std::shared_ptr<model::SpaceBulletEntity>& pBullet) -> bool {
					return pBullet->m_bIsDead;
				}),
			m_vecBullets.end()
		);

		m_vecRewards.erase(
			std::remove_if(m_vecRewards.begin(), m_vecRewards.end(),
				[](const std::shared_ptr<model::RewardWordEntity>& pReward) -> bool {
					return pReward->m_bIsDead;
				}),
			m_vecRewards.end()
		);
	}

	void SpaceGame::spawnEnemy() {
		if (m_vecEnemies.size() >= s_iMaxEnemiesOnScreen) { return; }

		float fPosX = s_fMinSpawnX + static_cast<float>(rand() % s_iSpawnXRange);

		auto newEnemy = std::make_shared<model::SpaceEnemyEntity>(fPosX, s_fSpawnInitialY, m_fEnemySpeed);
		m_vecEnemies.push_back(newEnemy);
	}

	void SpaceGame::checkGameOver() {
		if (m_iLife <= 0) {
			std::cout << "[太空大战] 生命归零，Game Over!\n";
			m_objStatus = model::GameState::StatusGameOver;
		}
	}

	void SpaceGame::pauseGame() {
		if (m_objStatus == model::GameState::StatusRunning) {
			m_objStatus = model::GameState::StatusPaused;
			std::cout << "[太空大战] 游戏已暂停\n";
		}
	}

	void SpaceGame::resumeGame() {
		if (m_objStatus == model::GameState::StatusPaused) {
			m_objStatus = model::GameState::StatusRunning;
			std::cout << "[太空大战] 游戏已恢复\n";
		}
	}

	void SpaceGame::endGame() {
		if (m_objStatus == model::GameState::StatusRunning || m_objStatus == model::GameState::StatusPaused) {
			m_objStatus = model::GameState::StatusGameOver;
			std::cout << "[太空大战] 游戏已结束\n";
		}
	}

	void SpaceGame::requestExit() {
		if (m_objStatus == model::GameState::StatusConfirmExit) { return; }
		m_ePreConfirmState = m_objStatus;
		m_objStatus = model::GameState::StatusConfirmExit;
		std::cout << "[太空大战] 请求退出，进入确认状态\n";
	}

	void SpaceGame::cancelExit() {
		if (m_objStatus == model::GameState::StatusConfirmExit) {
			m_objStatus = m_ePreConfirmState;
			std::cout << "[太空大战] 取消退出，恢复状态\n";
		}
	}
}
