#include <iostream>
#include <algorithm>
#include <ctime>
#include "applegame.h"
#include "../common/audiomanager.h"
#include "../common/logmanager.h"
#include "../common/trackmanager.h"

namespace games {
    AppleGame::AppleGame()
    {
        m_objStatus = model::GameState::StatusReady;
        std::cout << "拯救苹果逻辑层已初始化！\n";
    }

    AppleGame::~AppleGame() = default;

    void AppleGame::startGame() {
        m_iCurrentLevel = m_objConfig.iLevel;
        m_iSuccessCount = 0;
        m_iFailedCount = 0;
        m_iMaxFails = m_objConfig.iMaxFails;
        m_fBasketX = s_fInitialBasketX;

        setupLevelParams();

        m_objStatus = model::GameState::StatusRunning;
        std::cout << "开始拯救苹果游戏,当前等级:\n" << m_iCurrentLevel << "\n";
    }

    void AppleGame::setupLevelParams() {
        m_vecApples.clear();
        m_iSpawnTimer = 0;

        m_fDropSpeed = s_fBaseDropSpeed + (static_cast<float>(m_iCurrentLevel) * s_fLevelSpeedScale);
        m_iTargetScore = m_objConfig.iTargetScore;
    }

    void AppleGame::updateLogic(int deltaTime) {
        if (m_objStatus != model::GameState::StatusRunning) {
            return;
        }

        for (auto& apple : m_vecApples) {
            if (apple->m_bIsDead) { continue; }

            if (apple->m_bIsBad) {
                apple->m_iBadTimer += deltaTime;
                if (apple->m_iBadTimer > s_iBadAppleDuration) {
                    apple->m_bIsDead = true;
                }
                continue;
            }

            apple->m_fPosY += (m_fDropSpeed * apple->m_fSpeedMult) * (static_cast<float>(deltaTime) / s_fTimeDivisor);

            if (apple->m_fPosY >= s_fGroundY) {
                apple->m_bIsBad = true;
                m_iFailedCount++;
                std::cout << "苹果落地，失败数: " << m_iFailedCount << "\n";
                if (m_iFailedCount >= m_iMaxFails) {
                    gameOver();
                }
            }
        }

        m_iSpawnTimer += deltaTime;
        if (m_iSpawnTimer > (s_iMinSpawnInterval + (rand() % s_iRandomSpawnRange))) {
            if (m_vecApples.size() < s_iMaxApplesOnScreen) {
                spawnApple();
            }
            m_iSpawnTimer = 0;
        }

        m_vecApples.erase(
            std::remove_if(m_vecApples.begin(), m_vecApples.end(),
                [](const std::shared_ptr<model::AppleEntity>& pApple) -> bool{
                    return pApple->m_bIsDead;
                }),
            m_vecApples.end()
        );
    }

    void AppleGame::spawnApple() {
        if (m_vecApples.size() >= s_iMaxApplesOnScreen) { return; }

        char cNewLetter = 'A';
        int iRetry = 0;
        do {
            cNewLetter = static_cast<char>('A' + (rand() % s_iAlphabetSize));
            iRetry++;
        } while (isLetterExist(cNewLetter) && iRetry < s_iMaxLetterRetry);

        float fPosX = s_fMinSpawnX + static_cast<float>(rand() % s_iSpawnXRange);

        model::AppleType eType = model::AppleType::Normal;
        if (rand() % s_iChanceDenominator < s_iSmallAppleChance) {
            eType = model::AppleType::Small;
            std::cout << "生成隐藏小苹果:" << cNewLetter << "\n";
        }

        auto newApple = std::make_shared<model::AppleEntity>(cNewLetter, model::Position{ fPosX, s_fSpawnInitialY }, eType);
        m_vecApples.push_back(newApple);
        std::cout << "生成新苹果:" << cNewLetter << "\n";
    }

    void AppleGame::checkKey(char cKey) {
        if (m_objStatus != model::GameState::StatusRunning) { return; }

        for (auto& pApple : m_vecApples) {
            if (!pApple->m_bIsDead && !pApple->m_bIsBad && pApple->m_cLetter == cKey) {
                pApple->m_bIsDead = true;
                m_iScore += pApple->m_iScoreValue;
                m_iSuccessCount++;

                CAudioManager::getInstance()->play(common::SoundType::SoundTypeAppleIn);
                CTrackManager::getInstance()->track({ "AppleGame", "SaveSuccess", QString("Success hit: %1").arg(cKey) });

                m_fBasketX = pApple->m_fPosX;

                std::cout << "击中！当前成功: " << m_iSuccessCount << "/" << m_iTargetScore << "\n";

                if (m_iSuccessCount >= m_iTargetScore) {
                    nextLevel();
                }
                break;
            }
        }
    }

    void AppleGame::nextLevel() {
        if (m_iCurrentLevel < s_iMaxLevel) {
            m_iCurrentLevel++;
            setupLevelParams();
            std::cout << "恭喜过关！进入 Level " << m_iCurrentLevel << "\n";
        }
        else {
            std::cout << "游戏通关！你拯救了所有的苹果！\n";
            m_objStatus = model::GameState::StatusReady;
        }
    }

    auto AppleGame::isLetterExist(char cLetter) const -> bool {
        return std::any_of(m_vecApples.begin(), m_vecApples.end(), [cLetter](const auto& pApple) -> bool {
            return !pApple->m_bIsDead && pApple->m_cLetter == cLetter;
            });
    }

    void AppleGame::gameOver() {
        std::cout << "失败次数过多，Game Over!\n";
        m_objStatus = model::GameState::StatusGameOver;
    }

    void AppleGame::pauseGame() {
        if (m_objStatus == model::GameState::StatusRunning) {
            m_objStatus = model::GameState::StatusPaused;
            std::cout << "游戏已暂停\n";
        }
    }

    void AppleGame::resumeGame() {
        if (m_objStatus == model::GameState::StatusPaused) {
            m_objStatus = model::GameState::StatusRunning;
            std::cout << "游戏恢复运行\n";
        }
    }

    void AppleGame::endGame() {
        if (m_objStatus == model::GameState::StatusRunning || m_objStatus == model::GameState::StatusPaused) {
            m_objStatus = model::GameState::StatusGameOver;
            std::cout << "游戏被结束\n";
        }
    }

    void AppleGame::requestExit() {
        if (m_objStatus == model::GameState::StatusConfirmExit) { return; }
        m_ePreConfirmState = m_objStatus;
        m_objStatus = model::GameState::StatusConfirmExit;
        std::cout << "逻辑层：请求退出，进入确认状态\n";
    }

    void AppleGame::cancelExit() {
        if (m_objStatus == model::GameState::StatusConfirmExit) {
            m_objStatus = m_ePreConfirmState;
            std::cout << "逻辑层：取消退出，恢复状态\n";
        }
    }
}