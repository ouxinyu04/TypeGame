/* ----------------------------------------------
//		�ļ�����		applegame.h
//		�����ߣ�		ouxinyu
//		����ʱ�䣺	2026-4-7
//		����������	ƻ����Ϸ�߼�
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
		// --- ��̬�������� ---
		static constexpr float s_fGroundY = 420.0F;
	static constexpr float s_fBasketCatchY = 490.0F;  // 苹果飞入篮子的目标 Y
		static constexpr float s_fInitialBasketX = 700.0F;
		static constexpr float s_fBaseDropSpeed = 2.0F;
		static constexpr float s_fLevelSpeedScale = 1.5F;
		static constexpr float s_fTimeDivisor = 100.0F;

		static constexpr int   s_iBadAppleDuration = 1000;  // ��ƻ����ʧʱ��(ms)
		static constexpr int   s_iMinSpawnInterval = 500;   // ��С���ɼ��
		static constexpr int   s_iRandomSpawnRange = 1000;  // ������ɷ�Χ
		static constexpr size_t s_iMaxApplesOnScreen = 5;

		static constexpr int   s_iAlphabetSize = 26;
		static constexpr int   s_iMaxLetterRetry = 50;
		static constexpr float s_fMinSpawnX = 50.0F;
		static constexpr int   s_iSpawnXRange = 700;
		static constexpr float s_fSpawnInitialY = -50.0F;

		static constexpr int   s_iSmallAppleChance = 20;    // 20% ����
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
		[[nodiscard]] auto getWrongKeyCount() const -> int { return m_iWrongKeyCount; }
		[[nodiscard]] auto getLastCaughtLetter() const -> char { return m_cLastCaughtLetter; }
	[[nodiscard]] auto getBasketApple() const -> const model::AppleEntity* { return m_pBasketApple.get(); }
		[[nodiscard]] auto getAccuracy() const -> float {
			const int iTotal = m_iSuccessCount + m_iFailedCount;
			return (iTotal > 0) ? (static_cast<float>(m_iSuccessCount) / static_cast<float>(iTotal)) : 0.0F;
		}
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

		// �ⲿ��ȡ�ӿ�
		[[nodiscard]] auto getConfig() const -> const common::AppleGameConfig& { return m_objConfig; }
		[[nodiscard]] auto getApples() const -> const std::vector<std::shared_ptr<model::AppleEntity>>& { return m_vecApples; }
		void setConfig(const common::AppleGameConfig& config) { m_objConfig = config; }

	private:
		void setupLevelParams();
		void gameOver();

		std::vector<std::shared_ptr<model::AppleEntity>> m_vecApples; // 苹果容器
		std::shared_ptr<model::AppleEntity> m_pBasketApple;  // 当前篮内的苹果实体（直接显示，不再单独生成图片）

		float m_fDropSpeed{ s_fBaseDropSpeed };		 //ƻ�������ٶ�
		int   m_iSpawnTimer{ 0 };     // ������ʱ��
		int   m_iSuccessCount{ 0 };   // �ɹ���
		int   m_iWrongKeyCount{ 0 };  // 错误按键计数（CLI 测试用）
		char  m_cLastCaughtLetter{ 0 }; // 最近一次成功接住的字母（篮子展示用）
		int   m_iFailedCount{ 0 };    // ʧ����
		int   m_iCurrentLevel{ 1 };   // ��ǰ�ؿ��ȼ�
		int   m_iTargetScore{ 0 };    // Ŀ�����
		int   m_iMaxFails{ 0 };		 // ���ʧ����
		float m_fBasketX{ s_fInitialBasketX };		 // ��סƻ����X����

		model::GameState m_ePreConfirmState{ model::GameState::StatusReady };
		common::AppleGameConfig m_objConfig;
	};

}
#endif //TYPEGAME_APPLEGAME_H