/* ----------------------------------------------
//		文件名：		game.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-7
//		功能描述：	游戏的基础模板
// ----------------------------------------------*/

#ifndef TYPEGAME_GAME_H
#define TYPEGAME_GAME_H

#include <cstdint>

namespace model {

	/**
	 * @brief 游戏状态枚举
	 * 使用 uint8_t 减少内存占用 
	 */
	enum class GameState : std::uint8_t{
		StatusReady,		// 准备
		StatusRunning,		// 游戏中
		StatusPaused,		// 暂停
		StatusGameOver,		// 游戏结束
		StatusConfirmExit	// 确认退出
	};

	class GameBase {
	public:
		explicit GameBase()=default;

		//要求虚析构函数默认实现，允许派生类正确清理资源
		virtual ~GameBase()=default;

		GameBase(const GameBase&) = delete;
		auto operator=(const GameBase&)-> GameBase& = delete;

		//纯虚函数，要求派生类必须实现
		virtual void startGame() = 0; 
		virtual void updateLogic(int deltaTime) = 0;

		[[nodiscard]] auto getScore() const->int;

	protected:
		int m_iScore{0}; //当前分数
		GameState m_objStatus{GameState::StatusReady}; //当前游戏状态
	};
}
#endif //TYPEGAME_GAME_H