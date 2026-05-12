/* ----------------------------------------------
//		文件名：		timer.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-10
//		功能描述：	跨平台高精度计时器，用于计算 DeltaTime
// ----------------------------------------------*/

#ifndef TYPEGAME_TIMER_H
#define TYPEGAME_TIMER_H

#include <chrono>
#include <algorithm>

namespace common {
	class GameTimer {
	public:
		static constexpr int s_iMaxDeltaTimeMs = 100;

		GameTimer() {
			reset();
		}

		GameTimer(const GameTimer&) = delete;
		auto operator=(const GameTimer&) -> GameTimer & = delete;

		void reset() {
			m_tpLastTime = std::chrono::steady_clock::now();
			m_iDeltaTimeMs = 0;
		}

		void tick() {
			auto tpCurrentTime = std::chrono::steady_clock::now();
			auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(tpCurrentTime - m_tpLastTime);
			m_iDeltaTimeMs = static_cast<int>(duration.count());
			m_tpLastTime = tpCurrentTime;

			// 限制最大 DeltaTime，防止程序挂起回来后发生“逻辑穿透”
			m_iDeltaTimeMs = std::min(m_iDeltaTimeMs, s_iMaxDeltaTimeMs);
		}

		[[nodiscard]] auto getDeltaTimeMs() const -> int {
			return m_iDeltaTimeMs;
		}

	private:
		std::chrono::time_point<std::chrono::steady_clock> m_tpLastTime;
		int m_iDeltaTimeMs;

	};
}

#endif //TYPEGAME_TIMER_H