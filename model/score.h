#ifndef SCORE_H
#define SCORE_H

#include <algorithm>

namespace typegame {

    class Score {
    public:
        Score() : m_currentScore(0), m_highScore(0) {}

        void addScore(int points) {
            if (points > 0) {
                m_currentScore += points;
                m_highScore = std::max(m_highScore, m_currentScore);
            }
        }

        void reset() {
            m_currentScore = 0;
        }

        int getCurrentScore() const { return m_currentScore; }
        int getHighScore() const { return m_highScore; }

    private:
        int m_currentScore;
        int m_highScore;
    };

} // namespace typegame

#endif // SCORE_H