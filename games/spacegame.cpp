#include <iostream>
#include <algorithm>
#include <cmath>
#include <cctype>
#include <ctime>
#include "spacegame.h"
#include "../common/wordprovider.h"
#include "../common/clisilent.h"
#include "../common/audiomanager.h"
#include "../common/trackmanager.h"

#define CLI_COUT if (!common::g_bCliSilent) std::cout

namespace games {
    SpaceGame::SpaceGame()
    {
        m_objStatus = model::GameState::StatusReady;
        m_pWordProvider = std::make_unique<common::LocalWordProvider>();
        CLI_COUT << "[太空大战] 逻辑层已初始化\n";
    }

    SpaceGame::~SpaceGame() = default;

    void SpaceGame::startGame() {
        m_objPlayerShip.m_iLife = m_objConfig.iInitialLife;
        m_iScore = 0;

        m_vecEnemies.clear();
        m_vecBullets.clear();
        m_vecRewards.clear();
        m_vecExplosions.clear();
        m_vecMeteors.clear();

        m_fEnemySpeed = s_fBaseEnemySpeed + (static_cast<float>(m_objConfig.iEnemySpeedLevel) * s_fSpeedLevelScale);
        m_iSpawnTimer = 0;
        m_iUpgradeTimer = 0;
        m_iRewardSpawnTimer = 0;
        m_iNextEnemyId = 0;
        m_iNextMeteorId = 0;
        m_iSpawnWaveCount = 0;
        m_iMeteorDestroyedCount = 0;
        m_iCorrectKeyCount = 0;
        m_iWrongKeyCount = 0;
        m_iRewardCharsTyped = 0;
        m_iRewardWordsCompleted = 0;
        m_iNextMeteorWaveInterval = 3 + (rand() % 4); // 3~6个敌机(=1~2波)后尝试生成陨石
        m_iElapsedGameMs = 0;
        m_pendingRewardWords.clear();
        m_bRewardRequestInFlight = false;
        m_iRewardRequestElapsed = 0;

        // 初始化玩家飞船位置与移动方向
        m_objPlayerShip.m_fPosX = model::PlayerShipState::s_fDefaultX;
        m_objPlayerShip.m_fPosY = model::PlayerShipState::s_fDefaultY;
        m_objPlayerShip.m_iMoveDirection = 1;
        m_objPlayerShip.m_bAlive = true;

        m_objStatus = model::GameState::StatusRunning;
        CLI_COUT << "[太空大战] 游戏开始，初始生命: " << m_objPlayerShip.m_iLife << "\n";
    }

    void SpaceGame::updateLogic(int deltaTime) {
        if (m_objStatus != model::GameState::StatusRunning) {
            return;
        }

        m_iElapsedGameMs += deltaTime;

        // --- 玩家自动巡逻 ---
        if (m_objPlayerShip.m_bAlive) {
            m_objPlayerShip.m_fPosX += m_objPlayerShip.m_fMoveSpeedX
                * static_cast<float>(m_objPlayerShip.m_iMoveDirection)
                * (static_cast<float>(deltaTime) / s_fTimeDivisor);

            // 边界反弹
            if (m_objPlayerShip.m_fPosX <= model::PlayerShipState::s_fLeftBound) {
                m_objPlayerShip.m_fPosX = model::PlayerShipState::s_fLeftBound;
                m_objPlayerShip.m_iMoveDirection = 1;
            } else if (m_objPlayerShip.m_fPosX >= model::PlayerShipState::s_fRightBound) {
                m_objPlayerShip.m_fPosX = model::PlayerShipState::s_fRightBound;
                m_objPlayerShip.m_iMoveDirection = -1;
            }
        }

        // --- 敌机曲线下落与触底扣血 ---
        for (auto& enemy : m_vecEnemies) {
            if (enemy->m_bIsDead) { continue; }

            enemy->m_fTimeAlive += static_cast<float>(deltaTime);
            const float t = enemy->m_fTimeAlive / s_fTimeDivisor;

            // X: 正弦波 + 水平漂移
            enemy->m_fPosX = enemy->m_fStartX
                + std::sin(t * enemy->m_fWaveFrequency) * enemy->m_fWaveAmplitude
                + enemy->m_fDriftSpeedX * t;

            // Y: 匀速下落
            enemy->m_fPosY = s_fSpawnInitialY + enemy->m_fSpeed * t;

            if (enemy->m_fPosY >= s_fGroundY) {
                enemy->m_bIsDead = true;
                m_objPlayerShip.m_iLife--;
                CLI_COUT << "[太空大战] 敌机触底，剩余生命: " << m_objPlayerShip.m_iLife << "\n";
                if (m_objPlayerShip.m_iLife <= 0) {
                    checkGameOver();
                }
            }
        }

        // --- 陨石竖直下落与触底扣血 ---
        for (auto& meteor : m_vecMeteors) {
            if (meteor->m_bIsDead) { continue; }

            meteor->m_fPosY += meteor->m_fSpeedY * (static_cast<float>(deltaTime) / s_fTimeDivisor);

            if (meteor->m_fPosY >= s_fGroundY) {
                meteor->m_bIsDead = true;
                m_objPlayerShip.m_iLife--;
                CLI_COUT << "[太空大战] 陨石触底，剩余生命: " << m_objPlayerShip.m_iLife << "\n";
                if (m_objPlayerShip.m_iLife <= 0) {
                    checkGameOver();
                }
            }
        }

        // --- 子弹追踪与命中 ---
        for (auto& bullet : m_vecBullets) {
            if (bullet->m_bIsDead) { continue; }

            if (bullet->m_eTargetType == model::BulletTargetType::Enemy) {
                // 追踪普通敌机
                auto it = std::find_if(m_vecEnemies.begin(), m_vecEnemies.end(),
                    [&bullet](const std::shared_ptr<model::SpaceEnemyEntity>& pEnemy) -> bool {
                        return !pEnemy->m_bIsDead && pEnemy->m_iEnemyId == bullet->m_iTargetId;
                    });

                if (it == m_vecEnemies.end()) {
                    bullet->m_bIsDead = true;
                    continue;
                }

                auto& target = *it;

                float dx = target->m_fPosX - bullet->m_fPosX;
                float dy = target->m_fPosY - bullet->m_fPosY;
                float dist = std::sqrt(dx * dx + dy * dy);

                if (dist < s_fBulletHitRadius) {
                    target->m_bIsDead = true;
                    bullet->m_bIsDead = true;
                    m_iScore += target->m_iScoreValue;
                    auto explosion = std::make_shared<model::ExplosionEntity>(target->m_fPosX, target->m_fPosY);
                    m_vecExplosions.push_back(explosion);
                    CAudioManager::getInstance()->play(common::SoundType::SoundTypeSpaceBlast);
                    CTrackManager::getInstance()->track({ "SpaceGame", "Blast", QString("击毁敌机: %1, 得分: %2").arg(target->m_cLetter).arg(m_iScore) });
                    CLI_COUT << "[太空大战] 击毁敌机: " << target->m_cLetter << "，得分: " << m_iScore << "\n";
                } else if (dist > 0.0F) {
                    float fStep = bullet->m_fSpeed * (static_cast<float>(deltaTime) / s_fTimeDivisor);
                    bullet->m_fPosX += (dx / dist) * fStep;
                    bullet->m_fPosY += (dy / dist) * fStep;
                }
            } else {
                // 追踪陨石
                auto it = std::find_if(m_vecMeteors.begin(), m_vecMeteors.end(),
                    [&bullet](const std::shared_ptr<model::SpaceMeteorEntity>& pMeteor) -> bool {
                        return !pMeteor->m_bIsDead && pMeteor->m_iMeteorId == bullet->m_iTargetId;
                    });

                if (it == m_vecMeteors.end()) {
                    bullet->m_bIsDead = true;
                    continue;
                }

                auto& target = *it;

                float dx = target->m_fPosX - bullet->m_fPosX;
                float dy = target->m_fPosY - bullet->m_fPosY;
                float dist = std::sqrt(dx * dx + dy * dy);

                if (dist < s_fBulletHitRadius) {
                    target->m_bIsDead = true;
                    bullet->m_bIsDead = true;
                    m_iScore += target->m_iScoreValue;
                    m_iMeteorDestroyedCount++;
                    auto explosion = std::make_shared<model::ExplosionEntity>(target->m_fPosX, target->m_fPosY);
                    explosion->m_bIsMeteorExplosion = true;
                    m_vecExplosions.push_back(explosion);
                    CAudioManager::getInstance()->play(common::SoundType::SoundTypeSpaceBlast);
                    CTrackManager::getInstance()->track({ "SpaceGame", "Blast", QString("击毁陨石: %1, 得分: %2").arg(target->m_cLetter).arg(m_iScore) });
                    CLI_COUT << "[太空大战] 击毁陨石: " << target->m_cLetter << "，得分: " << m_iScore << "\n";
                } else if (dist > 0.0F) {
                    float fStep = bullet->m_fSpeed * (static_cast<float>(deltaTime) / s_fTimeDivisor);
                    bullet->m_fPosX += (dx / dist) * fStep;
                    bullet->m_fPosY += (dy / dist) * fStep;
                }
            }
        }

        // --- 敌机撞玩家 ---
        for (auto& enemy : m_vecEnemies) {
            if (enemy->m_bIsDead) { continue; }

            float dx = enemy->m_fPosX - m_objPlayerShip.m_fPosX;
            float dy = enemy->m_fPosY - m_objPlayerShip.m_fPosY;
            float dist = std::sqrt(dx * dx + dy * dy);

            if (dist < s_fPlayerHitRadius) {
                enemy->m_bIsDead = true;
                m_objPlayerShip.m_iLife--;
                auto explosion = std::make_shared<model::ExplosionEntity>(enemy->m_fPosX, enemy->m_fPosY);
                m_vecExplosions.push_back(explosion);
                CAudioManager::getInstance()->play(common::SoundType::SoundTypeSpaceBlast);
                CTrackManager::getInstance()->track({ "SpaceGame", "Blast", QString("敌机撞击: %1, 剩余生命: %2").arg(enemy->m_cLetter).arg(m_objPlayerShip.m_iLife) });
                CLI_COUT << "[太空大战] 敌机撞到玩家，剩余生命: " << m_objPlayerShip.m_iLife << "\n";
                if (m_objPlayerShip.m_iLife <= 0) {
                    checkGameOver();
                }
            }
        }

        // --- 陨石撞玩家 ---
        for (auto& meteor : m_vecMeteors) {
            if (meteor->m_bIsDead) { continue; }

            float dx = meteor->m_fPosX - m_objPlayerShip.m_fPosX;
            float dy = meteor->m_fPosY - m_objPlayerShip.m_fPosY;
            float dist = std::sqrt(dx * dx + dy * dy);

            if (dist < s_fPlayerHitRadius) {
                meteor->m_bIsDead = true;
                m_objPlayerShip.m_iLife--;
                auto explosion = std::make_shared<model::ExplosionEntity>(meteor->m_fPosX, meteor->m_fPosY);
                explosion->m_bIsMeteorExplosion = true;
                m_vecExplosions.push_back(explosion);
                CAudioManager::getInstance()->play(common::SoundType::SoundTypeSpaceBlast);
                CTrackManager::getInstance()->track({ "SpaceGame", "Blast", QString("陨石撞击: %1, 剩余生命: %2").arg(meteor->m_cLetter).arg(m_objPlayerShip.m_iLife) });
                CLI_COUT << "[太空大战] 陨石撞到玩家，剩余生命: " << m_objPlayerShip.m_iLife << "\n";
                if (m_objPlayerShip.m_iLife <= 0) {
                    checkGameOver();
                }
            }
        }

        // --- 爆炸计时 ---
        for (auto& explosion : m_vecExplosions) {
            if (explosion->m_bIsDead) { continue; }
            explosion->m_iTimer += deltaTime;
            if (explosion->m_iTimer >= model::ExplosionEntity::s_iDuration) {
                explosion->m_bIsDead = true;
            }
        }

        // --- 敌机定时生成 ---
        m_iSpawnTimer += deltaTime;
        if (m_iSpawnTimer > (s_iMinSpawnInterval + (rand() % s_iRandomSpawnRange))) {
            if (static_cast<int>(m_vecEnemies.size()) < m_objConfig.iEnemyCount) {
                spawnEnemy();
            }
            m_iSpawnTimer = 0;
        }

        // --- 难度升级计时 ---
        m_iUpgradeTimer += deltaTime;
        if (m_iUpgradeTimer >= m_objConfig.iUpgradeIntervalSec * 1000) {
            nextDifficultyStage();
        }

        // --- 奖励词生成与移动 ---
        if (m_objConfig.bRewardModeEnabled) {
            m_iRewardSpawnTimer += deltaTime;
            if (m_iRewardSpawnTimer >= s_iRewardSpawnInterval) {
                if (!m_pendingRewardWords.isEmpty()) {
                    spawnRewardWord();
                    m_iRewardSpawnTimer = 0;
                    m_bRewardRequestInFlight = false;
                }
            }

            // 同步模式：CLI 或本地降级时直接走本地词库
            if (m_bUseSyncWordProvider
                && m_pendingRewardWords.isEmpty()
                && !m_bRewardRequestInFlight) {
                if (m_pWordProvider) {
                    QString strWord = m_pWordProvider->requestRewardWord(
                        QStringLiteral("space"), -1);
                    if (!strWord.isEmpty()) {
                        m_pendingRewardWords.append(strWord);
                    }
                }
            }

            // 安全阀：请求超时未返回则强制本地降级
            if (m_bRewardRequestInFlight) {
                m_iRewardRequestElapsed += deltaTime;
                if (m_iRewardRequestElapsed > 8000) {
                    if (m_pWordProvider) {
                        QString strFallback = m_pWordProvider->requestRewardWord(
                            QStringLiteral("space"), -1);
                        if (!strFallback.isEmpty()) {
                            m_pendingRewardWords.append(strFallback);
                        }
                    }
                    m_bRewardRequestInFlight = false;
                    m_iRewardRequestElapsed = 0;
                }
            }

            // 奖励词左移，仅飞出左边界或输入完成才消失
            for (auto& reward : m_vecRewards) {
                if (reward->m_bIsDead) { continue; }
                reward->m_fPosX -= reward->m_fSpeedX * (static_cast<float>(deltaTime) / s_fTimeDivisor);
                reward->m_iTimer += deltaTime;
                // 仅左边界消失，不再使用超时删除
                if (reward->m_fPosX < -100.0F) {
                    reward->m_bIsDead = true;
                }
            }
        }

        // 120秒超时判定 (生命归零判定已分散在各碰撞处)
        checkGameOver();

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

        m_vecExplosions.erase(
            std::remove_if(m_vecExplosions.begin(), m_vecExplosions.end(),
                [](const std::shared_ptr<model::ExplosionEntity>& pExp) -> bool {
                    return pExp->m_bIsDead;
                }),
            m_vecExplosions.end()
        );

        m_vecMeteors.erase(
            std::remove_if(m_vecMeteors.begin(), m_vecMeteors.end(),
                [](const std::shared_ptr<model::SpaceMeteorEntity>& pMeteor) -> bool {
                    return pMeteor->m_bIsDead;
                }),
            m_vecMeteors.end()
        );
    }

    void SpaceGame::spawnEnemy() {
        if (static_cast<int>(m_vecEnemies.size()) >= m_objConfig.iEnemyCount) { return; }

        char cNewLetter = 'A';
        int iRetry = 0;
        do {
            cNewLetter = static_cast<char>('A' + (rand() % s_iAlphabetSize));
            iRetry++;
        } while (isLetterExist(cNewLetter) && iRetry < s_iMaxLetterRetry);

        float fPosX = s_fMinSpawnX + static_cast<float>(rand() % s_iSpawnXRange);
        int iEnemyId = m_iNextEnemyId++;

        auto newEnemy = std::make_shared<model::SpaceEnemyEntity>(
            cNewLetter, iEnemyId, fPosX, s_fSpawnInitialY, m_fEnemySpeed);

        // 振幅与漂移保留随机，频率按2~4次完整波形计算
        newEnemy->m_fWaveAmplitude = 20.0F + static_cast<float>(rand() % 60);   // 20~79 px
        newEnemy->m_fDriftSpeedX = -0.3F + static_cast<float>(rand() % 60) * 0.01F;  // -0.30~0.29

        // 计算波形频率：确保落地前完成2~4次完整正弦波
        const int   iCycleCount     = 2 + (rand() % 3); // 2, 3, 4
        const float fTravelDistance = s_fGroundY - s_fSpawnInitialY;
        newEnemy->m_fWaveFrequency  = static_cast<float>(iCycleCount) * 2.0F * s_fPI
                                    * m_fEnemySpeed / fTravelDistance;

        m_vecEnemies.push_back(newEnemy);
        CLI_COUT << "[太空大战] 生成敌机: " << cNewLetter << " (ID:" << iEnemyId
                  << "，波形次数:" << iCycleCount << ")\n";

        // 陨石波次计数
        m_iSpawnWaveCount++;
        if (m_iSpawnWaveCount >= m_iNextMeteorWaveInterval) {
            spawnMeteor();
            m_iSpawnWaveCount = 0;
            m_iNextMeteorWaveInterval = 3 + (rand() % 4); // 重置间隔: 3~6个敌机后尝试
        }
    }

    void SpaceGame::spawnMeteor() {
        // 同屏比例约束: 陨石数 * 3 < 普通敌机数
        const int iActiveMeteors = static_cast<int>(
            std::count_if(m_vecMeteors.begin(), m_vecMeteors.end(),
                [](const std::shared_ptr<model::SpaceMeteorEntity>& p) { return !p->m_bIsDead; }));
        const int iActiveEnemies = static_cast<int>(
            std::count_if(m_vecEnemies.begin(), m_vecEnemies.end(),
                [](const std::shared_ptr<model::SpaceEnemyEntity>& p) { return !p->m_bIsDead; }));

        if (iActiveMeteors * 3 >= iActiveEnemies || iActiveEnemies == 0) {
            return; // 不满足比例或无敌机时跳过
        }

        // 字母唯一性：与普通敌机共享约束
        char cNewLetter = 'A';
        int iRetry = 0;
        do {
            cNewLetter = static_cast<char>('A' + (rand() % s_iAlphabetSize));
            iRetry++;
        } while (isLetterExist(cNewLetter) && iRetry < s_iMaxLetterRetry);

        float fPosX = s_fMinSpawnX + static_cast<float>(rand() % s_iSpawnXRange);
        int iMeteorId = m_iNextMeteorId++;

        auto newMeteor = std::make_shared<model::SpaceMeteorEntity>(
            cNewLetter, iMeteorId, fPosX, s_fSpawnInitialY, m_fEnemySpeed);

        m_vecMeteors.push_back(newMeteor);
        CAudioManager::getInstance()->play(common::SoundType::SoundTypeSpacePlaneOut);
        CTrackManager::getInstance()->track({ "SpaceGame", "MeteorSpawn", QString("陨石: %1, 同屏陨石:%2, 敌机:%3").arg(cNewLetter).arg(iActiveMeteors + 1).arg(iActiveEnemies) });
        CLI_COUT << "[太空大战] 生成陨石: " << cNewLetter << " (ID:" << iMeteorId
                  << ")，同屏陨石:" << (iActiveMeteors + 1)
                  << "，敌机:" << iActiveEnemies << "\n";
    }

    void SpaceGame::spawnRewardWord() {
        if (m_pendingRewardWords.isEmpty()) { return; }

        const QString strWord = m_pendingRewardWords.takeFirst();
        if (strWord.isEmpty()) { return; }

        const float fPosX = s_fScreenWidth + 30.0F;
        const float fPosY = 80.0F + static_cast<float>(rand() % 350);

        auto newReward = std::make_shared<model::RewardWordEntity>(strWord, fPosX, fPosY);
        m_vecRewards.push_back(newReward);
        CAudioManager::getInstance()->play(common::SoundType::SoundTypeSpaceWordOut);
        CTrackManager::getInstance()->track({ "SpaceGame", "RewardWordSpawn", QString("奖励词: %1").arg(strWord) });
        CLI_COUT << "[太空大战] 生成奖励词: " << strWord.toStdString() << "\n";
    }

    void SpaceGame::setWordProvider(std::unique_ptr<common::WordProvider> pProvider) {
        m_pWordProvider = std::move(pProvider);
    }

    void SpaceGame::checkKey(char cKey) {
        if (m_objStatus != model::GameState::StatusRunning) { return; }

        const char cUpper = static_cast<char>(std::toupper(static_cast<unsigned char>(cKey)));

        // 优先：奖励词逐字匹配
        if (m_objConfig.bRewardModeEnabled) {
            for (auto& pReward : m_vecRewards) {
                if (pReward->m_bIsDead || pReward->m_bRewardGranted) { continue; }
                const int iNextIdx = pReward->m_iTypedCount;
                if (iNextIdx >= pReward->m_strWord.length()) { continue; }
                if (pReward->m_strWord.at(iNextIdx).toUpper() == QChar::fromLatin1(cUpper)) {
                    pReward->m_iTypedCount++;
                    m_iCorrectKeyCount++;
                    m_iRewardCharsTyped++;
                    if (pReward->m_iTypedCount >= pReward->m_strWord.length()) {
                        m_objPlayerShip.m_iLife = model::PlayerShipState::s_iDefaultLife;
                        pReward->m_bRewardGranted = true;
                        pReward->m_bIsDead = true;
                        m_iRewardWordsCompleted++;
                        CLI_COUT << "[太空大战] 奖励词完成: "
                                  << pReward->m_strWord.toStdString()
                                  << "，生命恢复至: " << m_objPlayerShip.m_iLife << "\n";
                    }
                    return; // 命中奖励词，不再匹配敌机/陨石
                }
            }
        }

        // 未命中奖励词 -> 普通敌机匹配
        for (auto& pEnemy : m_vecEnemies) {
            if (!pEnemy->m_bIsDead && pEnemy->m_cLetter == cKey) {
                auto newBullet = std::make_shared<model::SpaceBulletEntity>(
                    m_objPlayerShip.m_fPosX,
                    m_objPlayerShip.m_fPosY,
                    pEnemy->m_iEnemyId,
                    s_fBulletSpeed
                );
                m_vecBullets.push_back(newBullet);
                m_iCorrectKeyCount++;
                CAudioManager::getInstance()->play(common::SoundType::SoundTypeSpaceShoot);
                CTrackManager::getInstance()->track({ "SpaceGame", "Shoot", QString("目标敌机: %1").arg(cKey) });
                CLI_COUT << "[太空大战] 发射子弹，目标敌机: " << cKey << "\n";
                return;
            }
        }

        // 未命中敌机 -> 陨石匹配
        for (auto& pMeteor : m_vecMeteors) {
            if (!pMeteor->m_bIsDead && pMeteor->m_cLetter == cKey) {
                auto newBullet = std::make_shared<model::SpaceBulletEntity>(
                    m_objPlayerShip.m_fPosX,
                    m_objPlayerShip.m_fPosY,
                    pMeteor->m_iMeteorId,
                    s_fBulletSpeed
                );
                newBullet->m_eTargetType = model::BulletTargetType::Meteor;
                m_vecBullets.push_back(newBullet);
                m_iCorrectKeyCount++;
                CAudioManager::getInstance()->play(common::SoundType::SoundTypeSpaceShoot);
                CTrackManager::getInstance()->track({ "SpaceGame", "Shoot", QString("目标陨石: %1").arg(cKey) });
                CLI_COUT << "[太空大战] 发射子弹，目标陨石: " << cKey << "\n";
                return;
            }
        }

        // 全部未命中：错误输入
        m_iWrongKeyCount++;
    }

    auto SpaceGame::isLetterExist(char cLetter) const -> bool {
        // 检查普通敌机
        const bool bInEnemies = std::any_of(m_vecEnemies.begin(), m_vecEnemies.end(),
            [cLetter](const std::shared_ptr<model::SpaceEnemyEntity>& pEnemy) -> bool {
                return !pEnemy->m_bIsDead && pEnemy->m_cLetter == cLetter;
            });
        if (bInEnemies) { return true; }

        // 检查陨石 (共用字母唯一性约束)
        return std::any_of(m_vecMeteors.begin(), m_vecMeteors.end(),
            [cLetter](const std::shared_ptr<model::SpaceMeteorEntity>& pMeteor) -> bool {
                return !pMeteor->m_bIsDead && pMeteor->m_cLetter == cLetter;
            });
    }

    auto SpaceGame::collectEnemyLetters() const -> QString {
        QString strLetters;
        for (const auto& pEnemy : m_vecEnemies) {
            if (!pEnemy->m_bIsDead) {
                strLetters.append(QChar(pEnemy->m_cLetter));
            }
        }
        for (const auto& pMeteor : m_vecMeteors) {
            if (!pMeteor->m_bIsDead) {
                strLetters.append(QChar(pMeteor->m_cLetter));
            }
        }
        return strLetters;
    }

    void SpaceGame::checkGameOver() {
        if (m_objPlayerShip.m_iLife <= 0) {
            m_objPlayerShip.m_bAlive = false;
            CLI_COUT << "[太空大战] 生命归零，Game Over!\n";
            m_objStatus = model::GameState::StatusGameOver;
        } else if (m_iElapsedGameMs >= s_iMaxGameDurationMs) {
            m_objPlayerShip.m_bAlive = false;
            CLI_COUT << "[太空大战] 120秒时间到，Game Over!\n";
            m_objStatus = model::GameState::StatusGameOver;
        }
    }

    void SpaceGame::nextDifficultyStage() {
        m_fEnemySpeed += s_fSpeedLevelScale;
        m_iUpgradeTimer = 0;
        CAudioManager::getInstance()->play(common::SoundType::SoundTypeUpgrade);
        CTrackManager::getInstance()->track({ "SpaceGame", "DifficultyUpgrade", QString("速度: %1").arg(m_fEnemySpeed) });
        CLI_COUT << "[太空大战] 难度升级，当前敌机速度: " << m_fEnemySpeed << "\n";
    }

    void SpaceGame::queueRewardWord(const QString& strWord) {
        m_pendingRewardWords.append(strWord);
    }

    auto SpaceGame::isRewardRequestNeeded() const -> bool {
        return m_objConfig.bRewardModeEnabled
            && m_iRewardSpawnTimer >= s_iRewardSpawnInterval
            && m_pendingRewardWords.isEmpty()
            && !m_bRewardRequestInFlight;
    }

    void SpaceGame::setRewardRequestInFlight(bool bInFlight) {
        m_bRewardRequestInFlight = bInFlight;
        if (bInFlight) {
            m_iRewardRequestElapsed = 0;
        }
    }

    void SpaceGame::setSyncWordProviderMode(bool bEnable) {
        m_bUseSyncWordProvider = bEnable;
    }

    void SpaceGame::pauseGame() {
        if (m_objStatus == model::GameState::StatusRunning) {
            m_objStatus = model::GameState::StatusPaused;
            CLI_COUT << "[太空大战] 游戏已暂停\n";
        }
    }

    void SpaceGame::resumeGame() {
        if (m_objStatus == model::GameState::StatusPaused) {
            m_objStatus = model::GameState::StatusRunning;
            CLI_COUT << "[太空大战] 游戏已恢复\n";
        }
    }

    void SpaceGame::endGame() {
        if (m_objStatus == model::GameState::StatusRunning || m_objStatus == model::GameState::StatusPaused) {
            m_objStatus = model::GameState::StatusGameOver;
            CLI_COUT << "[太空大战] 游戏已结束\n";
        }
    }

    void SpaceGame::requestExit() {
        if (m_objStatus == model::GameState::StatusConfirmExit) { return; }
        m_ePreConfirmState = m_objStatus;
        m_objStatus = model::GameState::StatusConfirmExit;
        CLI_COUT << "[太空大战] 请求退出，进入确认状态\n";
    }

    void SpaceGame::cancelExit() {
        if (m_objStatus == model::GameState::StatusConfirmExit) {
            m_objStatus = m_ePreConfirmState;
            CLI_COUT << "[太空大战] 取消退出，恢复状态\n";
        }
    }

    void SpaceGame::resetToReady() {
        m_objStatus = model::GameState::StatusReady;
        m_vecEnemies.clear();
        m_vecBullets.clear();
        m_vecRewards.clear();
        m_vecExplosions.clear();
        m_vecMeteors.clear();
        m_pendingRewardWords.clear();
        m_bRewardRequestInFlight = false;
        m_iRewardRequestElapsed = 0;
        m_iSpawnTimer = 0;
        m_iUpgradeTimer = 0;
        m_iRewardSpawnTimer = 0;
        m_iNextEnemyId = 0;
        m_iNextMeteorId = 0;
        m_iSpawnWaveCount = 0;
        m_iMeteorDestroyedCount = 0;
        m_iCorrectKeyCount = 0;
        m_iWrongKeyCount = 0;
        m_iRewardCharsTyped = 0;
        m_iRewardWordsCompleted = 0;
        m_iElapsedGameMs = 0;
        m_objPlayerShip.m_bAlive = true;
        CLI_COUT << "[太空大战] 已重置为就绪状态\n";
    }
}
