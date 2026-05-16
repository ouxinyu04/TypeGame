/* ----------------------------------------------
//		文件名：		spacehighscorestore.h
//		创建者：		ouxinyu
//		创建时间：	2026-5-13
//		功能描述：	太空大战内存高分榜（当前运行期，不接数据库）
// ----------------------------------------------*/

#ifndef TYPEGAME_COMMON_SPACEHIGHSCORESTORE_H
#define TYPEGAME_COMMON_SPACEHIGHSCORESTORE_H

#include <QString>
#include <vector>
#include <algorithm>

namespace common {

struct SpaceHighScoreEntry {
	QString name;
	int     score;
	int     timeMs;  // 本局用时(ms)
};

class SpaceHighScoreStore {
public:
	void addEntry(const QString& name, int score, int timeMs) {
		m_vecEntries.push_back({name, score, timeMs});
		std::sort(m_vecEntries.begin(), m_vecEntries.end(),
			[](const SpaceHighScoreEntry& a, const SpaceHighScoreEntry& b) {
				return a.score > b.score; // 降序
			});
		if (m_vecEntries.size() > 10) {
			m_vecEntries.resize(10); // 仅保留 Top 10
		}
	}

	[[nodiscard]] auto entries() const -> const std::vector<SpaceHighScoreEntry>& {
		return m_vecEntries;
	}

	[[nodiscard]] auto count() const -> int { return static_cast<int>(m_vecEntries.size()); }

private:
	std::vector<SpaceHighScoreEntry> m_vecEntries;
};

} // namespace common

#endif // TYPEGAME_COMMON_SPACEHIGHSCORESTORE_H
