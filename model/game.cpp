/* ----------------------------------------------
//		文件名：		game.cpp
//		创建者：		ouxinyu
//		创建时间：	2026-4-7
//		功能描述：	游戏的基础模板
// ----------------------------------------------*/

#include "game.h"

namespace model {

	auto GameBase::getScore() const->int {
		return m_iScore;
	}
}