/* ----------------------------------------------
//		文件名：		spacegamewindow.cpp
//		创建者：		ouxinyu
//		创建时间：	2026-5-12
//		功能描述：	太空大战游戏界面（含场景状态机 + Space 主题资源）
// ----------------------------------------------*/

#include "spacegamewindow.h"
#include "../common/audiomanager.h"
#include <QPainter>
#include <QtMath>
#include <algorithm>
#include <QInputDialog>
#include <QTimer>
#include <QLineEdit>

#pragma execution_character_set("utf-8")

namespace {
	constexpr int WINDOW_WIDTH = 800;
	constexpr int WINDOW_HEIGHT = 600;
	constexpr int TIMER_INTERVAL = 16;

	// 缩放
	constexpr float DEFAULT_SCALE_W = 800.0F;
	constexpr float DEFAULT_SCALE_H = 600.0F;
	constexpr float HALF_DIVISOR = 2.0F;

	// 子弹
	constexpr int BULLET_R = 4;
	constexpr int ENEMY_FONT_SIZE = 16;

	// 按钮坐标 (复用苹果游戏公共按钮资源坐标)
	constexpr QRectF RECT_BTN_END{ 75.0, 525.0, 50.0, 50.0 };
	constexpr QRectF RECT_BTN_PAUSE{ 22.0, 525.0, 50.0, 50.0 };
	constexpr QRectF RECT_BTN_START{ 128.0, 525.0, 50.0, 50.0 };

	constexpr QRectF RECT_BTN_SETUP{ 143.0, 550.0, 50.0, 50.0 };
	constexpr QRectF RECT_BTN_EXIT{ 15.0, 515.0, 94.0, 51.0 };

	// 确认退出弹窗
	constexpr int DLG_X = 240;
	constexpr int DLG_Y = 212;
	constexpr int DLG_W = 320;
	constexpr int DLG_H = 176;
	constexpr int DLG_BTN_Y_OFFSET = 120;
	constexpr int DLG_BG_ALPHA = 150;
	constexpr QRectF RECT_DLG_REPLAY{ 298.0, 340.0, 92.0, 35.0 };
	constexpr QRectF RECT_DLG_EXIT{ 410.0, 340.0, 92.0, 35.0 };

	// 设置面板
	constexpr int SETUP_BG_X = 173;
	constexpr int SETUP_BG_Y = 143;
	constexpr int SETUP_BG_W = 454;
	constexpr int SETUP_BG_H = 314;
	constexpr int SETUP_BG_ALPHA = 127;
	constexpr QRectF RECT_SETUP_CANCEL{ 355.0, 413.0, 72.0, 29.0 };
	constexpr QRectF RECT_SETUP_OK{ 445.0, 413.0, 72.0, 29.0 };
	constexpr QRectF RECT_SETUP_DEFAULT{ 540.0, 413.0, 72.0, 29.0 };
	constexpr QRectF RECT_SETUP_YES{ 318.0, 322.0, 72.0, 29.0 };
	constexpr QRectF RECT_SETUP_NO{ 410.0, 322.0, 72.0, 29.0 };
	constexpr int SETUP_APPLY_TXT_Y_OFFSET = 48;
	constexpr int SETUP_APPLY_TXT_H = 60;

	// 滑块常量
	constexpr int SLIDER_TRACK_X = 360;
	constexpr int SLIDER_TRACK_W = 200;
	constexpr float SLIDER_TRACK_H = 4.0F;
	constexpr float SLIDER_HANDLE_W = 11.0F;
	constexpr float SLIDER_HANDLE_H = 23.0F;
	constexpr float SLIDER_HANDLE_Y_OFFSET = 9.5F;
	constexpr float SLIDER_TEXT_Y_OFFSET = 10.0F;
	constexpr int SLIDER_HITBOX_ADJUST = 10;
	constexpr int SLIDER_FONT_SIZE = 6;

	constexpr float SLIDER_DRAW_LABEL_W = 170.0F;
	constexpr float SLIDER_DRAW_LABEL_H = 24.0F;
	constexpr float SLIDER_DRAW_LABEL_X_OFFSET = 180.0F;
	constexpr float SLIDER_DRAW_VAL_W = 50.0F;
	constexpr float SLIDER_DRAW_VAL_X_OFFSET = 15.0F;
	constexpr int COLOR_GREEN_R = 34;
	constexpr int COLOR_GREEN_G = 139;
	constexpr int COLOR_GREEN_B = 34;

	// 设置面板滑块 Y 坐标
	constexpr int SLIDER_ENEMY_COUNT_Y = 240;
	constexpr int SLIDER_ENEMY_SPEED_Y = 280;
	constexpr int SLIDER_UPGRADE_INTERVAL_Y = 320;

	// 复选框坐标 (在设置面板内)
	constexpr float CHECK_BOX_X = 360.0F;
	constexpr float CHECK_BOX_Y = 355.0F;
	constexpr float CHECK_BOX_SIZE = 14.0F;

	// 默认值
	constexpr int DEFAULT_ENEMY_COUNT = 5;
	constexpr int DEFAULT_ENEMY_SPEED = 3;
	constexpr int DEFAULT_UPGRADE_INTERVAL = 30;
	constexpr bool DEFAULT_REWARD_MODE = false;

	constexpr float DISABLED_OPACITY = 0.4F;
	constexpr int DLG_SETUP_FONT_SIZE = 8;

	// 高分入榜分数线
	constexpr int HIGH_SCORE_THRESHOLD = 10000;

	// 主界面 Space 按钮（单切片尺寸）
	constexpr float MAIN_BTN_START_W = 266.0F;   // 798/3
	constexpr float MAIN_BTN_HISCORE_W = 266.0F; // 798/3
	constexpr float MAIN_BTN_OPTION_W = 268.0F;  // 804/3
	constexpr float MAIN_BTN_RETURN_W = 266.0F;  // 798/3
	constexpr float MAIN_BTN_H = 41.0F;

	constexpr float MAIN_BTN_START_X = (DEFAULT_SCALE_W - MAIN_BTN_START_W) / HALF_DIVISOR - 10.0F;
	constexpr float MAIN_BTN_HISCORE_X = (DEFAULT_SCALE_W - MAIN_BTN_HISCORE_W) / HALF_DIVISOR - 10.0F;
	constexpr float MAIN_BTN_OPTION_X = (DEFAULT_SCALE_W - MAIN_BTN_OPTION_W) / HALF_DIVISOR - 10.0F;
	constexpr float MAIN_BTN_RETURN_X = (DEFAULT_SCALE_W - MAIN_BTN_RETURN_W) / HALF_DIVISOR - 10.0F;

	constexpr float MAIN_BTN_START_Y = 288.0F;
	constexpr float MAIN_BTN_HISCORE_Y = 333.0F;
	constexpr float MAIN_BTN_OPTION_Y = 378.0F;
	constexpr float MAIN_BTN_RETURN_Y = 423.0F;

	// 复选框精灵切片: 80×20 总图, 4帧横向
	constexpr int CHECKBOX_FRAME_W = 20;
	constexpr int CHECKBOX_FRAME_H = 20;

	struct SliderConfig {
		int yPos;
		int minV;
		int maxV;
		int defaultV;
	};

	// 进程级内存高分榜
	static common::SpaceHighScoreStore g_highScoreStore;

	static QString formatScore(int score) {
		QString s = QString::number(score);
		for (int i = s.length() - 3; i > 0; i -= 3) {
			s.insert(i, ',');
		}
		return s;
	}
}

namespace ui {
	SpaceGameWindow::SpaceGameWindow(QWidget* pParent)
		: common::BaseWindow(pParent)
		, m_pGameLogic(std::make_unique<games::SpaceGame>())
	{
		// 提前初始化音频单例，避免首次鼠标悬停时懒加载阻塞主线程
		// 使用最小尺寸而非固定尺寸，使系统标题栏的最大化按钮可用
		setMinimumSize(WINDOW_WIDTH, WINDOW_HEIGHT);
		resize(WINDOW_WIDTH, WINDOW_HEIGHT);
		setWindowTitle(tr("太空大战"));
		setMouseTracking(true);

		// 加载 Space 主题贴图
		// Space theme images are now lazy-loaded by scene

		initSpriteFrames();
		initStars();
		initMainMenuRects();
		initSliders();

		m_eCurrentScene = SpaceScene::MainMenu;

		m_pAsyncWordProvider = new common::AsyncApiWordProvider(this);

		m_iTimerId = startTimer(TIMER_INTERVAL);
		setFocusPolicy(Qt::StrongFocus);

		// 主菜单 BG 同步加载（首屏必需），其它资源延后避免阻塞窗口 show
		ensureMainMenuAssetsLoaded();
		initMainMenuButtons();

		QTimer::singleShot(0, this, [this]() {
			CAudioManager::getInstance();
			// 预注册 space 专用音效，避免首次按键时同步加载阻塞主线程
			CAudioManager::getInstance()->ensureSpaceSoundsLoaded();
		});

		// 空闲预加载：用户停止操作 800ms 后才加载高分榜资源
		m_pIdlePreloadTimer = new QTimer(this);
		m_pIdlePreloadTimer->setSingleShot(true);
		m_pIdlePreloadTimer->setInterval(800);
		connect(m_pIdlePreloadTimer, &QTimer::timeout, this, [this]() {
			ensureHighScoreAssetsLoaded();
		});
		m_pIdlePreloadTimer->start();
}


	SpaceGameWindow::~SpaceGameWindow()
	{
		stopSpaceBackgroundMusic();
		if (m_iTimerId != 0) {
			killTimer(m_iTimerId);
		}
	}

	// ==================== 主界面按钮区域初始化 ====================
	auto SpaceGameWindow::initMainMenuRects() -> void
	{
		// 保留兼容；主菜单按钮实际走 m_vecButtons + initMainMenuButtons()
		m_rectBtnStart     = QRectF(static_cast<double>(MAIN_BTN_START_X),    static_cast<double>(MAIN_BTN_START_Y),    static_cast<double>(MAIN_BTN_START_W),    static_cast<double>(MAIN_BTN_H));
		m_rectBtnHighScore = QRectF(static_cast<double>(MAIN_BTN_HISCORE_X), static_cast<double>(MAIN_BTN_HISCORE_Y), static_cast<double>(MAIN_BTN_HISCORE_W), static_cast<double>(MAIN_BTN_H));
		m_rectBtnOptions   = QRectF(static_cast<double>(MAIN_BTN_OPTION_X),  static_cast<double>(MAIN_BTN_OPTION_Y),  static_cast<double>(MAIN_BTN_OPTION_W),  static_cast<double>(MAIN_BTN_H));
		m_rectBtnExit      = QRectF(static_cast<double>(MAIN_BTN_RETURN_X),  static_cast<double>(MAIN_BTN_RETURN_Y),  static_cast<double>(MAIN_BTN_RETURN_W),  static_cast<double>(MAIN_BTN_H));
	}

	// ==================== 精灵帧预计算 ====================
	auto SpaceGameWindow::initSpriteFrames() -> void
	{
		// 玩家飞船: 11帧, 3列×4行, 70×59每帧
		{
			constexpr int COLS = 3;
			constexpr int FW = 70;
			constexpr int FH = 59;
			constexpr int TOTAL = 11;
			for (int i = 0; i < TOTAL; ++i) {
				m_vecPlayerFrames.push_back(QRect((i % COLS) * FW, (i / COLS) * FH, FW, FH));
			}
		}
		// 敌机: 11帧, 3列×4行, 65×55每帧
		{
			constexpr int COLS = 3;
			constexpr int FW = 65;
			constexpr int FH = 55;
			constexpr int TOTAL = 11;
			for (int i = 0; i < TOTAL; ++i) {
				m_vecEnemyFrames.push_back(QRect((i % COLS) * FW, (i / COLS) * FH, FW, FH));
			}
		}
		// 陨石: 12帧, 3列×4行, 75×65每帧
		{
			constexpr int COLS = 3;
			constexpr int FW = 75;
			constexpr int FH = 65;
			constexpr int TOTAL = 12;
			for (int i = 0; i < TOTAL; ++i) {
				m_vecMeteorFrames.push_back(QRect((i % COLS) * FW, (i / COLS) * FH, FW, FH));
			}
		}
		// 爆炸: 9帧, 3列×3行, 197×186每帧
		{
			constexpr int COLS = 3;
			constexpr int FW = 197;
			constexpr int FH = 186;
			constexpr int TOTAL = 9;
			for (int i = 0; i < TOTAL; ++i) {
				m_vecExplosionFrames.push_back(QRect((i % COLS) * FW, (i / COLS) * FH, FW, FH));
			}
		}
	}

	// ==================== 定时器 ====================
	auto SpaceGameWindow::timerEvent(QTimerEvent* pEvent) -> void
	{
		if (pEvent->timerId() != m_iTimerId) { return; }

		bool bNeedFrameUpdate = false;

		if (m_eCurrentScene == SpaceScene::Playing && !m_bShowSetupDialog) {
			bNeedFrameUpdate = true;

			m_objGameTimer.tick();
			const int iDeltaMs = m_objGameTimer.getDeltaTimeMs();

			if (m_pGameLogic != nullptr) {
				if (m_pGameLogic->isRewardRequestNeeded()) {
					requestRewardWordFromApi();
				}
				m_pGameLogic->updateLogic(iDeltaMs);

				if (m_pGameLogic->getGameStatus() == model::GameState::StatusGameOver) {
					handleGameOverTriggered();
				}
			}

			// 精灵动画更新
			if (!m_vecPlayerFrames.empty()) {
				m_iPlayerAnimTimer += iDeltaMs;
				if (m_iPlayerAnimTimer >= SPRITE_FRAME_INTERVAL_MS) {
					m_iPlayerAnimTimer -= SPRITE_FRAME_INTERVAL_MS;
					m_iPlayerAnimFrame = (m_iPlayerAnimFrame + 1) % static_cast<int>(m_vecPlayerFrames.size());
				}
			}
			if (!m_vecEnemyFrames.empty()) {
				m_iEnemyAnimTimer += iDeltaMs;
				if (m_iEnemyAnimTimer >= SPRITE_FRAME_INTERVAL_MS) {
					m_iEnemyAnimTimer -= SPRITE_FRAME_INTERVAL_MS;
					m_iEnemyAnimFrame = (m_iEnemyAnimFrame + 1) % static_cast<int>(m_vecEnemyFrames.size());
				}
			}
			if (!m_vecMeteorFrames.empty()) {
				m_iMeteorAnimTimer += iDeltaMs;
				if (m_iMeteorAnimTimer >= SPRITE_FRAME_INTERVAL_MS) {
					m_iMeteorAnimTimer -= SPRITE_FRAME_INTERVAL_MS;
					m_iMeteorAnimFrame = (m_iMeteorAnimFrame + 1) % static_cast<int>(m_vecMeteorFrames.size());
				}
			}

			// 背景滚动
			m_fBgScrollY += 30.0F * (static_cast<float>(iDeltaMs) / 1000.0F);
			const int iBgH = m_pixSpaceBg.isNull() ? static_cast<int>(DEFAULT_SCALE_H) : m_pixSpaceBg.height();
			if (iBgH > 0 && m_fBgScrollY >= static_cast<float>(iBgH)) {
				m_fBgScrollY -= static_cast<float>(iBgH);
			}

			// 星星粒子独立运动
			for (auto& star : m_vecStars) {
				star.m_fPosY += star.m_fSpeedY * (static_cast<float>(iDeltaMs) / 1000.0F);
				if (star.m_fPosY > DEFAULT_SCALE_H) {
					star.m_fPosY = -5.0F;
					star.m_fPosX = 10.0F + static_cast<float>(rand() % 780);
				}
			}
		}

		if (bNeedFrameUpdate) {
			update();
		}
	}

	// ==================== 绘制入口 ====================
	auto SpaceGameWindow::paintEvent(QPaintEvent* pEvent) -> void
	{
		Q_UNUSED(pEvent);
		QPainter painter(this);
		painter.setRenderHint(QPainter::Antialiasing);

		const float fScaleX = static_cast<float>(width()) / DEFAULT_SCALE_W;
		const float fScaleY = static_cast<float>(height()) / DEFAULT_SCALE_H;
		m_fScale = std::min(fScaleX, fScaleY);
		m_fOffsetX = (static_cast<float>(width()) - (DEFAULT_SCALE_W * m_fScale)) / HALF_DIVISOR;
		m_fOffsetY = (static_cast<float>(height()) - (DEFAULT_SCALE_H * m_fScale)) / HALF_DIVISOR;

		painter.setRenderHint(QPainter::SmoothPixmapTransform);
		painter.translate(m_fOffsetX, m_fOffsetY);
		painter.scale(m_fScale, m_fScale);

		switch (m_eCurrentScene) {
		case SpaceScene::MainMenu:
			painter.fillRect(QRect(0, 0, static_cast<int>(DEFAULT_SCALE_W), static_cast<int>(DEFAULT_SCALE_H)), Qt::black);
			drawMainMenu(painter);
			drawButtons(painter);
			break;

		case SpaceScene::Playing:
			if (m_pGameLogic == nullptr) { return; }
			drawStarField(painter);

			drawEnemies(painter);
			drawMeteors(painter);
			drawBullets(painter);
			drawPlayer(painter);
			drawExplosions(painter);
			drawRewards(painter);
			drawHud(painter);
			drawButtons(painter);
			break;

		case SpaceScene::HighScore:
			painter.fillRect(QRect(0, 0, static_cast<int>(DEFAULT_SCALE_W), static_cast<int>(DEFAULT_SCALE_H)), QColor(10, 10, 40));
			drawHighScoreScene(painter);
			break;

		case SpaceScene::GameOver:
			painter.fillRect(QRect(0, 0, static_cast<int>(DEFAULT_SCALE_W), static_cast<int>(DEFAULT_SCALE_H)), Qt::black);
			drawGameOverScene(painter);
			break;
		}
	}

	// ==================== 星空粒子初始化 ====================
	void SpaceGameWindow::initStars()
	{
		m_vecStars.clear();
		m_vecStars.reserve(STAR_COUNT);
		for (int i = 0; i < STAR_COUNT; ++i) {
			StarParticle star;
			star.m_fPosX = 10.0F + static_cast<float>(rand() % 780);
			star.m_fPosY = static_cast<float>(rand() % static_cast<int>(DEFAULT_SCALE_H));
			star.m_fSpeedY = STAR_MIN_SPEED
				+ (static_cast<float>(rand()) / static_cast<float>(RAND_MAX))
				* (STAR_MAX_SPEED - STAR_MIN_SPEED);
			star.m_fAlpha = 0.25F
				+ (static_cast<float>(rand()) / static_cast<float>(RAND_MAX)) * 0.75F;
			m_vecStars.push_back(star);
		}
	}

	// ==================== 星空背景滚动 ====================
	void SpaceGameWindow::drawStarField(QPainter& painter)
	{
		const int iW = static_cast<int>(DEFAULT_SCALE_W);
		const int iH = static_cast<int>(DEFAULT_SCALE_H);
		painter.fillRect(0, 0, iW, iH, Qt::black);

		if (m_pixSpaceBg.isNull()) { return; }

		const int iBgH = m_pixSpaceBg.height();
		const int iY1 = static_cast<int>(m_fBgScrollY);
		const int iY2 = iY1 - iBgH;

		painter.drawPixmap(0, iY1, m_pixSpaceBg);
		painter.drawPixmap(0, iY2, m_pixSpaceBg);

		// independent star particles
		if (!m_pixSpaceStars.isNull()) {
			for (const auto& star : m_vecStars) {
				painter.setOpacity(static_cast<qreal>(star.m_fAlpha));
				painter.drawPixmap(static_cast<int>(star.m_fPosX),
				                   static_cast<int>(star.m_fPosY),
				                   m_pixSpaceStars);
			}
			painter.setOpacity(1.0);
		}
	}

	// ==================== 主界面绘制 ====================
	void SpaceGameWindow::drawMainMenu(QPainter& painter)
	{
		// 背景图含标题
		if (m_bMainMenuAssetsLoaded && !m_pixMainMenuBg.isNull()) {
			painter.drawPixmap(0, 0, static_cast<int>(DEFAULT_SCALE_W), static_cast<int>(DEFAULT_SCALE_H), m_pixMainMenuBg);
		} else if (!m_bMainMenuAssetsLoaded) {
			painter.setPen(QColor(180, 180, 200));
			painter.setFont(QFont("Microsoft YaHei", 20, QFont::Bold));
			painter.drawText(QRect(0, 0, static_cast<int>(DEFAULT_SCALE_W), static_cast<int>(DEFAULT_SCALE_H)),
			                 Qt::AlignCenter, QStringLiteral("Loading..."));
		}

	}

	// ==================== 高分榜绘制 ====================
	void SpaceGameWindow::drawHighScoreScene(QPainter& painter)
	{
		// 背景
		if (!m_pixHighScoreBg.isNull()) {
			painter.drawPixmap(0, 0, static_cast<int>(DEFAULT_SCALE_W), static_cast<int>(DEFAULT_SCALE_H), m_pixHighScoreBg);
		}

		// 榜单面板内容区域（基于 SPACE_HISCORE_BG.png 中央面板定位：X 250-590, Y 155-475）
		constexpr float fBoardX = 250.0F;
		constexpr float fBoardY = 155.0F;
		constexpr float fBoardW = 340.0F;
		constexpr float fBoardH = 320.0F;
		constexpr float fInsetX = 15.0F;
		constexpr float fInsetY = 10.0F;
		constexpr float fContentX = fBoardX + fInsetX;
		constexpr float fContentY = fBoardY + fInsetY;
		constexpr float fContentW = fBoardW - (fInsetX * 2.0F);
		constexpr float fContentH = fBoardH - fInsetY - 5.0F;

		// 四列宽度（从 content 左边界推导）
		constexpr float fColRankW = 40.0F;
		constexpr float fColNameW = 120.0F;
		constexpr float fColScoreW = 95.0F;
		constexpr float fColTimeW = 55.0F;
		constexpr float fColRankX = fContentX;
		constexpr float fColNameX = fColRankX + fColRankW;
		constexpr float fColScoreX = fColNameX + fColNameW;
		constexpr float fColTimeX = fColScoreX + fColScoreW;

		constexpr float fHeaderH = 28.0F;
		constexpr float fRowH = 28.0F;

		const QRectF rankHeaderRect(fColRankX, fContentY, fColRankW, fHeaderH);
		const QRectF nameHeaderRect(fColNameX, fContentY, fColNameW, fHeaderH);
		const QRectF scoreHeaderRect(fColScoreX, fContentY, fColScoreW, fHeaderH);
		const QRectF timeHeaderRect(fColTimeX, fContentY, fColTimeW, fHeaderH);

		// 表头
		painter.setPen(QColor(200, 200, 200));
		static const QFont fontConsolasHdr("Consolas", 14, QFont::Bold);
		painter.setFont(fontConsolasHdr);
		painter.drawText(rankHeaderRect, Qt::AlignCenter, tr("排名"));
		painter.drawText(nameHeaderRect, Qt::AlignLeft | Qt::AlignVCenter, tr("姓名"));
		painter.drawText(scoreHeaderRect, Qt::AlignRight | Qt::AlignVCenter, tr("分数"));
		painter.drawText(timeHeaderRect, Qt::AlignRight | Qt::AlignVCenter, tr("用时"));

		// 分隔线
		constexpr float fSepY = fContentY + fHeaderH + 2.0F;
		painter.setPen(QPen(QColor(80, 80, 120), 1));
		painter.drawLine(QPointF(fContentX, fSepY), QPointF(fContentX + fContentW, fSepY));

		// 条目
		constexpr float fRowStartY = fSepY + 8.0F;
		const auto& entries = g_highScoreStore.entries();

		if (entries.empty()) {
			painter.setPen(QColor(150, 150, 150));
			painter.setFont(QFont("Microsoft YaHei", 14));
			const QRectF emptyRect(fContentX, fRowStartY, fContentW, 40.0F);
			painter.drawText(emptyRect, Qt::AlignCenter, tr("暂无记录"));
		} else {
			static const QFont fontConsolas("Consolas", 14, QFont::Bold);
			static const QFont fontYaHei("Microsoft YaHei", 14);
			static const QFontMetrics fmName(fontYaHei);

			for (size_t i = 0; i < entries.size(); ++i) {
				const float fRowY = fRowStartY + static_cast<float>(i) * fRowH;
				const auto& e = entries[i];

				// 斑马纹行背景
				if (i % 2 == 0) {
					painter.fillRect(QRectF(fContentX, fRowY - 4.0F, fContentW, fRowH - 4.0F),
					                 QColor(30, 30, 60, 100));
				}

				const QRectF rowRankRect(fColRankX, fRowY, fColRankW, fRowH);
				const QRectF rowNameRect(fColNameX, fRowY, fColNameW, fRowH);
				const QRectF rowScoreRect(fColScoreX, fRowY, fColScoreW, fRowH);
				const QRectF rowTimeRect(fColTimeX, fRowY, fColTimeW, fRowH);

				// 排名：居中
				painter.setPen(i < 3 ? QColor(255, 215, 0) : QColor(220, 220, 220));
				painter.setFont(fontConsolas);
				painter.drawText(rowRankRect, Qt::AlignCenter, QString::number(i + 1));

				// 姓名：左对齐，elided 防溢出
				painter.setPen(Qt::white);
				painter.setFont(fontYaHei);
				const QString strNameElided = fmName.elidedText(e.name, Qt::ElideRight,
				                                                static_cast<int>(fColNameW));
				painter.drawText(rowNameRect, Qt::AlignLeft | Qt::AlignVCenter, strNameElided);

				// 分数：右对齐
				painter.setFont(fontConsolas);
				painter.setPen(QColor(100, 255, 100));
				painter.drawText(rowScoreRect, Qt::AlignRight | Qt::AlignVCenter,
				                 formatScore(e.score));

				// 用时：右对齐
				const int iSec = e.timeMs / 1000;
				painter.setPen(QColor(180, 180, 180));
				painter.drawText(rowTimeRect, Qt::AlignRight | Qt::AlignVCenter,
				                 QString("%1s").arg(iSec));
			}
		}

		// 底部提示
		painter.setPen(QColor(150, 150, 150));
		static const QFont fontYaHeiSmall("Microsoft YaHei", 10);
		painter.setFont(fontYaHeiSmall);
		painter.drawText(QRect(0, 540, static_cast<int>(DEFAULT_SCALE_W), 30), Qt::AlignCenter, tr("按 Esc 键返回主菜单"));
	}

	// ==================== GameOver 绘制 ====================
	void SpaceGameWindow::drawGameOverScene(QPainter& painter)
	{
		const int iScore = m_pGameLogic ? m_pGameLogic->getScore() : 0;
		const int iW = static_cast<int>(DEFAULT_SCALE_W);

		// ---- "GAME OVER" 火焰字：多层偏移叠绘 ----
		painter.save();
		{
			const QFont fontTitle("Arial", 48, QFont::Bold);
			painter.setFont(fontTitle);
			const QRect rectTitle(0, 160, iW, 80);

			// 8 层橙红辉光偏移（#FF4500）
			painter.setPen(QColor(255, 69, 0));
			constexpr int glowOffsets[8][2] = {
				{-2, -2}, { 0, -2}, { 2, -2},
				{-2,  0},           { 2,  0},
				{-2,  2}, { 0,  2}, { 2,  2}
			};
			for (const auto& off : glowOffsets) {
				painter.drawText(rectTitle.translated(off[0], off[1]),
				                 Qt::AlignCenter, tr("GAME OVER"));
			}

			// 1 层金黄主体（#FFD700）
			painter.setPen(QColor(255, 215, 0));
			painter.drawText(rectTitle, Qt::AlignCenter, tr("GAME OVER"));
		}
		painter.restore();

		// ---- 分数 ----
		painter.setPen(Qt::white);
		painter.setFont(QFont("Microsoft YaHei", 22, QFont::Bold));
		painter.drawText(QRect(0, 260, iW, 50), Qt::AlignCenter,
		                 QString(tr("最终得分: %1")).arg(formatScore(iScore)));

		// ---- 底部提示 ----
		painter.setPen(QColor(200, 200, 200));
		painter.setFont(QFont("Microsoft YaHei", 16));
		painter.drawText(QRect(0, 370, iW, 50), Qt::AlignCenter,
		                 tr("按 Esc 键返回主菜单"));
	}

	// ==================== 游戏元素绘制 ====================
	void SpaceGameWindow::drawEnemies(QPainter& painter)
	{
		const auto& vecEnemies = m_pGameLogic->getEnemies();
		if (vecEnemies.empty()) { return; }

		const bool bHasSprite = !m_pixEnemySheet.isNull() && !m_vecEnemyFrames.empty();
		const QRect srcRect = bHasSprite ? m_vecEnemyFrames[m_iEnemyAnimFrame] : QRect();

		painter.setFont(QFont("Arial", ENEMY_FONT_SIZE, QFont::Bold));

		for (const auto& pEnemy : vecEnemies) {
			if (pEnemy->m_bIsDead) { continue; }

			if (bHasSprite) {
				const int iDrawX = static_cast<int>(pEnemy->m_fPosX - ENEMY_DRAW_W / 2);
				const int iDrawY = static_cast<int>(pEnemy->m_fPosY - ENEMY_DRAW_H / 2);
				painter.drawPixmap(QRect(iDrawX, iDrawY, ENEMY_DRAW_W, ENEMY_DRAW_H), m_pixEnemySheet, srcRect);
			} else {
				// 回退：红色方块
				painter.setPen(QPen(Qt::red, 2));
				painter.setBrush(QColor(180, 40, 40));
				painter.drawRoundedRect(QRectF(static_cast<double>(pEnemy->m_fPosX - ENEMY_DRAW_W / 2),
				                               static_cast<double>(pEnemy->m_fPosY - ENEMY_DRAW_H / 2),
				                               ENEMY_DRAW_W, ENEMY_DRAW_H), 4, 4);
			}

			if (!m_pixCaptionBack.isNull()) {
				const int iCapX = static_cast<int>(pEnemy->m_fPosX - CAPTION_BACK_W / 2);
				const int iCapY = static_cast<int>(pEnemy->m_fPosY - CAPTION_BACK_H / 2) + CAPTION_Y_OFFSET;
				painter.drawPixmap(QRect(iCapX, iCapY, CAPTION_BACK_W, CAPTION_BACK_H), m_pixCaptionBack);
			}

			painter.setPen(QColor("#32FF32"));
			painter.drawText(QRect(static_cast<int>(pEnemy->m_fPosX - ENEMY_DRAW_W / 2),
			                       static_cast<int>(pEnemy->m_fPosY - ENEMY_DRAW_H / 2) + CAPTION_Y_OFFSET,
			                       ENEMY_DRAW_W, ENEMY_DRAW_H),
			                 Qt::AlignCenter, QString(QChar(pEnemy->m_cLetter)));
		}
	}

	void SpaceGameWindow::drawMeteors(QPainter& painter)
	{
		const auto& vecMeteors = m_pGameLogic->getMeteors();
		if (vecMeteors.empty()) { return; }

		const bool bHasSprite = !m_pixMeteorSheet.isNull() && !m_vecMeteorFrames.empty();
		const QRect srcRect = bHasSprite ? m_vecMeteorFrames[m_iMeteorAnimFrame] : QRect();

		painter.setFont(QFont("Arial", ENEMY_FONT_SIZE, QFont::Bold));

		for (const auto& pMeteor : vecMeteors) {
			if (pMeteor->m_bIsDead) { continue; }

			if (bHasSprite) {
				const int iDrawX = static_cast<int>(pMeteor->m_fPosX - METEOR_DRAW_W / 2);
				const int iDrawY = static_cast<int>(pMeteor->m_fPosY - METEOR_DRAW_H / 2);
				painter.drawPixmap(QRect(iDrawX, iDrawY, METEOR_DRAW_W, METEOR_DRAW_H), m_pixMeteorSheet, srcRect);
			} else {
				painter.setPen(QPen(QColor(139, 90, 43), 2));
				painter.setBrush(QColor(90, 70, 50));
				painter.drawRoundedRect(QRectF(static_cast<double>(pMeteor->m_fPosX - METEOR_DRAW_W / 2),
				                               static_cast<double>(pMeteor->m_fPosY - METEOR_DRAW_H / 2),
				                               METEOR_DRAW_W, METEOR_DRAW_H), 6, 6);
			}

			if (!m_pixCaptionBack.isNull()) {
				const int iCapX = static_cast<int>(pMeteor->m_fPosX - CAPTION_BACK_W / 2);
				const int iCapY = static_cast<int>(pMeteor->m_fPosY - CAPTION_BACK_H / 2) + CAPTION_Y_OFFSET;
				painter.drawPixmap(QRect(iCapX, iCapY, CAPTION_BACK_W, CAPTION_BACK_H), m_pixCaptionBack);
			}

			painter.setPen(QColor("#32FF32"));
			painter.drawText(QRect(static_cast<int>(pMeteor->m_fPosX - METEOR_DRAW_W / 2),
			                       static_cast<int>(pMeteor->m_fPosY - METEOR_DRAW_H / 2) + CAPTION_Y_OFFSET,
			                       METEOR_DRAW_W, METEOR_DRAW_H),
			                 Qt::AlignCenter, QString(QChar(pMeteor->m_cLetter)));
		}
	}

	void SpaceGameWindow::drawBullets(QPainter& painter)
	{
		const auto& vecBullets = m_pGameLogic->getBullets();
		for (const auto& pBullet : vecBullets) {
			if (pBullet->m_bIsDead) { continue; }
			if (!m_pixBomb.isNull()) {
				painter.drawPixmap(QRect(static_cast<int>(pBullet->m_fPosX - BOMB_DRAW_W / 2),
				                         static_cast<int>(pBullet->m_fPosY - BOMB_DRAW_H / 2),
				                         BOMB_DRAW_W, BOMB_DRAW_H), m_pixBomb);
			}
		}
	}

	void SpaceGameWindow::drawPlayer(QPainter& painter)
	{
		const auto& playerShip = m_pGameLogic->getPlayerShip();
		if (!playerShip.m_bAlive) { return; }

		if (!m_pixPlayerShipSheet.isNull() && !m_vecPlayerFrames.empty()) {
			const QRect& srcRect = m_vecPlayerFrames[m_iPlayerAnimFrame];
			const int iDrawX = static_cast<int>(playerShip.m_fPosX - PLAYER_DRAW_W / 2);
			const int iDrawY = static_cast<int>(playerShip.m_fPosY - PLAYER_DRAW_H / 2);
			painter.drawPixmap(QRect(iDrawX, iDrawY, PLAYER_DRAW_W, PLAYER_DRAW_H), m_pixPlayerShipSheet, srcRect);
		} else {
			// 回退：三角形
			const float fCx = playerShip.m_fPosX;
			const float fCy = playerShip.m_fPosY;
			const float fHalf = static_cast<float>(PLAYER_DRAW_W) / HALF_DIVISOR;

			QPointF pts[3] = {
				QPointF(static_cast<double>(fCx), static_cast<double>(fCy - fHalf)),
				QPointF(static_cast<double>(fCx - fHalf), static_cast<double>(fCy + fHalf)),
				QPointF(static_cast<double>(fCx + fHalf), static_cast<double>(fCy + fHalf))
			};

			painter.setPen(QPen(QColor(100, 200, 255), 2));
			painter.setBrush(QColor(30, 100, 200));
			painter.drawPolygon(pts, 3);
		}
	}

	void SpaceGameWindow::drawHud(QPainter& painter)
	{
		const int iScore = m_pGameLogic->getScore();
		const int iLife = m_pGameLogic->getLife();
		const int iRemainingMs = std::max(0, games::SpaceGame::s_iMaxGameDurationMs - m_pGameLogic->getElapsedGameMs());
		const int iRemainingSec = iRemainingMs / 1000;
		const int iMin = iRemainingSec / 60;
		const int iSec = iRemainingSec % 60;

		const int iY = HUD_Y_BASE;

		// 预计算总宽度
		const QString strScore = formatScore(iScore);
		const QString strTime = QString("%1:%2").arg(iMin, 2, 10, QChar('0')).arg(iSec, 2, 10, QChar('0'));

		const QFont fontConsolas("Consolas", 14, QFont::Bold);
		painter.setFont(fontConsolas);
		const QFontMetrics fm(fontConsolas);

		// HUD 间距常量：分数→生命槽、生命槽→时间这两段 ×1.2 防数字过大重叠
		constexpr int kGapAfterScoreLabel = 6;   // 标签内距，原值
		constexpr int kGapAfterScoreText  = 36;  // 30 × 1.2，分数→生命标签
		constexpr int kGapAfterLifeLabel  = 4;   // 标签内距，原值
		constexpr int kGapAfterLifeBar    = 12;  // 10 × 1.2，生命槽→时间标签
		constexpr int kGapAfterTimeLabel  = 6;   // 标签内距，原值

		int iTotalW = 0;
		// 得分标签 + 间距 + 分数文字
		if (!m_pixLabelScore.isNull()) {
			iTotalW += m_pixLabelScore.width() + kGapAfterScoreLabel;
		}
		iTotalW += fm.horizontalAdvance(strScore) + kGapAfterScoreText;
		// 生命标签 + 间距 + 生命槽 + 间距
		if (!m_pixLabelLife.isNull()) {
			iTotalW += m_pixLabelLife.width() + kGapAfterLifeLabel;
		}
		iTotalW += LIFE_BAR_W + kGapAfterLifeBar;
		// 时间标签 + 间距 + 时间文字
		if (!m_pixLabelTime.isNull()) {
			iTotalW += m_pixLabelTime.width() + kGapAfterTimeLabel;
		}
		iTotalW += fm.horizontalAdvance(strTime);

		int iX = (static_cast<int>(DEFAULT_SCALE_W) - iTotalW) / 2;

		// 得分标签
		if (!m_pixLabelScore.isNull()) {
			painter.drawPixmap(iX, iY, m_pixLabelScore);
			iX += m_pixLabelScore.width() + kGapAfterScoreLabel;
		}

		// 分数值
		painter.setPen(QColor("#32FF32"));
		painter.drawText(iX, iY + 20, strScore);
		iX += fm.horizontalAdvance(strScore) + kGapAfterScoreText;

		// 生命标签
		if (!m_pixLabelLife.isNull()) {
			painter.drawPixmap(iX, iY, m_pixLabelLife);
			iX += m_pixLabelLife.width() + kGapAfterLifeLabel;
		}

		// 生命槽
		if (!m_pixLifeBarBg.isNull()) {
			painter.drawPixmap(iX, iY, m_pixLifeBarBg);
			if (!m_pixLifeOver.isNull()) {
				constexpr int iMaxLife = model::PlayerShipState::s_iDefaultLife;
				const int iSegW = LIFE_BAR_W / iMaxLife;
				const int iValidLife = std::min(iLife, iMaxLife);
				for (int i = 0; i < iValidLife; ++i) {
					painter.drawPixmap(QRect(iX + i * iSegW, iY + 3, iSegW, LIFE_BAR_H - 6), m_pixLifeOver);
				}
			}
			iX += LIFE_BAR_W + kGapAfterLifeBar;
		}

		// 时间标签
		if (!m_pixLabelTime.isNull()) {
			painter.drawPixmap(iX, iY, m_pixLabelTime);
			iX += m_pixLabelTime.width() + kGapAfterTimeLabel;
		}

		// 时间值
		painter.setPen(QColor("#32FF32"));
		painter.drawText(iX, iY + 20, strTime);
	}

	void SpaceGameWindow::drawExplosions(QPainter& painter)
	{
		const auto& vecExplosions = m_pGameLogic->getExplosions();
		for (const auto& pExp : vecExplosions) {
			if (pExp->m_bIsDead) { continue; }

			const float fProgress = static_cast<float>(pExp->m_iTimer) /
			                        static_cast<float>(model::ExplosionEntity::s_iDuration);

			if (!m_pixExplosionSheet.isNull() && !m_vecExplosionFrames.empty()) {
				const int iTotalFrames = static_cast<int>(m_vecExplosionFrames.size());
				const int iFrame = std::min(static_cast<int>(fProgress * static_cast<float>(iTotalFrames)), iTotalFrames - 1);
				const QRect& srcRect = m_vecExplosionFrames[iFrame];
				const int iDrawW = EXPLOSION_DRAW_W;
				const int iDrawH = EXPLOSION_DRAW_H;
				painter.drawPixmap(QRect(static_cast<int>(pExp->m_fPosX - iDrawW / 2),
				                         static_cast<int>(pExp->m_fPosY - iDrawH / 2),
				                         iDrawW, iDrawH), m_pixExplosionSheet, srcRect);
			}
		}
	}

	void SpaceGameWindow::drawRewards(QPainter& painter)
	{
		constexpr int REWARD_FONT_SIZE = 14;
		const QColor COLOR_DARK_BLUE(20, 40, 180);
		const QColor COLOR_RED(235, 50, 50);

		painter.setFont(QFont("Consolas", REWARD_FONT_SIZE, QFont::Bold));

		const auto& vecRewards = m_pGameLogic->getRewards();
		for (const auto& pReward : vecRewards) {
			if (pReward->m_bIsDead) { continue; }

			const QString& strWord = pReward->m_strWord;
			const int iTyped = pReward->m_iTypedCount;
			const float fX = pReward->m_fPosX;
			const float fY = pReward->m_fPosY;

			if (iTyped > 0) {
				painter.setPen(COLOR_RED);
				painter.drawText(static_cast<int>(fX), static_cast<int>(fY),
				                 strWord.left(iTyped));
			}

			if (iTyped < strWord.length()) {
				painter.setPen(COLOR_DARK_BLUE);
				const QString strRemain = strWord.mid(iTyped);
				const int iOffsetX = (iTyped > 0)
					? QFontMetrics(painter.font()).horizontalAdvance(strWord.left(iTyped)) : 0;
				painter.drawText(static_cast<int>(fX) + iOffsetX, static_cast<int>(fY), strRemain);
			}
		}
	}

	// 重置空闲计时器：用户操作打断预加载，操作停后再启动
	auto SpaceGameWindow::resetIdleTimer() -> void
	{
		if (m_pIdlePreloadTimer != nullptr && !m_bHighScoreAssetsLoaded) {
			m_pIdlePreloadTimer->start();
		}
	}

	// ==================== 键盘 ====================
	auto SpaceGameWindow::keyPressEvent(QKeyEvent* pEvent) -> void
	{
		resetIdleTimer();
		// F11 全屏切换在所有场景均可用
		if (pEvent->key() == Qt::Key_F11) {
			if (isFullScreen()) {
				showNormal();
				setMinimumSize(WINDOW_WIDTH, WINDOW_HEIGHT);
				resize(WINDOW_WIDTH, WINDOW_HEIGHT);
			} else {
				setMinimumSize(0, 0);
				setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
				showFullScreen();
			}
			return;
		}

		if (pEvent->key() == Qt::Key_Escape) {
			switch (m_eCurrentScene) {
			case SpaceScene::MainMenu:
				if (m_bMainMenuExitConfirm) {
					m_bMainMenuExitConfirm = false;
					update();
					return;
				}
				if (m_bShowSetupDialog) {
					m_bShowSetupDialog = false;
					m_bShowApplyConfirm = false;
					update();
					return;
				}
				// Esc 等同点击"退出"按钮：弹出二次确认
				ensureDialogAssetsLoaded();
				m_bShowSetupDialog = false;
				m_bShowApplyConfirm = false;
				m_bMainMenuExitConfirm = true;
				update();
				return;

			case SpaceScene::Playing:
				if (m_bShowSetupDialog) {
					m_bShowSetupDialog = false;
					update();
					return;
				}
				if (m_pGameLogic->getGameStatus() == model::GameState::StatusConfirmExit) {
					m_pGameLogic->cancelExit();
					update();
					return;
				}
				// Playing 场景 Esc 返回主菜单（暂停游戏）
				suspendToMainMenu();
				return;

			case SpaceScene::HighScore:
			case SpaceScene::GameOver:
				m_eCurrentScene = SpaceScene::MainMenu;
				update();
				return;
			}
			return;
		}

		if (m_eCurrentScene == SpaceScene::Playing && m_pGameLogic != nullptr
		    && m_pGameLogic->getGameStatus() == model::GameState::StatusRunning) {
			const QString strKey = pEvent->text().toUpper();
			if (!strKey.isEmpty()) {
				m_pGameLogic->checkKey(strKey.at(0).toLatin1());
			}
		}
	}

	// ==================== 缩放 ====================
	auto SpaceGameWindow::resizeEvent(QResizeEvent* pEvent) -> void
	{
		common::BaseWindow::resizeEvent(pEvent);
		const float fScaleX = static_cast<float>(width()) / DEFAULT_SCALE_W;
		const float fScaleY = static_cast<float>(height()) / DEFAULT_SCALE_H;
		m_fScale = std::min(fScaleX, fScaleY);
		m_fOffsetX = (static_cast<float>(width()) - (DEFAULT_SCALE_W * m_fScale)) / HALF_DIVISOR;
		m_fOffsetY = (static_cast<float>(height()) - (DEFAULT_SCALE_H * m_fScale)) / HALF_DIVISOR;
	}

	auto SpaceGameWindow::mapToLogical(const QPointF& physicalPos) const -> QPointF
	{
		const auto fPhysX = static_cast<float>(physicalPos.x());
		const auto fPhysY = static_cast<float>(physicalPos.y());
		const float fLogicX = (fPhysX - m_fOffsetX) / m_fScale;
		const float fLogicY = (fPhysY - m_fOffsetY) / m_fScale;
		return QPointF(static_cast<double>(fLogicX), static_cast<double>(fLogicY));
	}

	// ==================== 鼠标事件 ====================
	auto SpaceGameWindow::mouseMoveEvent(QMouseEvent* pEvent) -> void
	{
		resetIdleTimer();
		const QPointF pos = mapToLogical(pEvent->localPos());
		bool bNeedsUpdate = false;

		// 设置面板中处理滑块拖拽
		if (m_bShowSetupDialog && !m_bShowApplyConfirm) {
			for (auto& slider : m_vecSliders) {
				if (slider.m_bIsDragging) {
					const auto fCoordX = static_cast<float>(pos.x());
					const float fRatio = std::clamp<float>(
						(fCoordX - static_cast<float>(slider.m_rectTrack.x())) /
						static_cast<float>(slider.m_rectTrack.width()), 0.0F, 1.0F);
					slider.m_iCurrentValue = slider.m_iMinValue +
						qRound(fRatio * static_cast<float>(slider.m_iMaxValue - slider.m_iMinValue));
					updateSliderHandlePos(slider);
					bNeedsUpdate = true;
				}
				const bool bHover = slider.m_rectHandle.adjusted(-5, -5, 5, 5).contains(pos);
				if (slider.m_bIsHovered != bHover) { slider.m_bIsHovered = bHover; bNeedsUpdate = true; }
			}
			// 复选框 hover
			{
				const bool bHover = m_objRewardCheckBox.m_rectBox.adjusted(-4, -4, 4, 4).contains(pos);
				if (m_objRewardCheckBox.m_bHovered != bHover) {
					m_objRewardCheckBox.m_bHovered = bHover;
					update();
					return;
				}
			}
			if (bNeedsUpdate) { CAudioManager::getInstance()->play(common::SoundType::SoundTypeGlide); update(); return; }
		}

		// 按钮 hover（MainMenu / Playing）
		if (m_eCurrentScene == SpaceScene::Playing || m_eCurrentScene == SpaceScene::MainMenu) {
			for (auto& btn : m_vecButtons) {
				if (isButtonVisible(btn.m_eType) && btn.m_eState != SpaceButtonState::Pressed) {
					if (btn.m_rectTarget.contains(pos) && isButtonEnabled(btn.m_eType)) {
						if (btn.m_eState != SpaceButtonState::Hover) {
							CAudioManager::getInstance()->play(common::SoundType::SoundTypeAnibtnEnter);
							btn.m_eState = SpaceButtonState::Hover;
							bNeedsUpdate = true;
						}
					} else if (btn.m_eState == SpaceButtonState::Hover) {
						btn.m_eState = SpaceButtonState::Normal;
						bNeedsUpdate = true;
					}
				}
			}
		}
		// 仅在状态确实变化时刷新，避免每次鼠标移动都触发全屏 SmoothPixmapTransform
		if (bNeedsUpdate) { update(); }
	}

	auto SpaceGameWindow::mousePressEvent(QMouseEvent* pEvent) -> void
	{
		if (pEvent->button() != Qt::LeftButton) { return; }

		const QPointF pos = mapToLogical(pEvent->localPos());

		// 设置面板滑块 / 复选框
		if (m_bShowSetupDialog && !m_bShowApplyConfirm) {
			for (auto& slider : m_vecSliders) {
				const auto fAdjust = static_cast<float>(SLIDER_HITBOX_ADJUST);
				if (slider.m_rectHandle.contains(pos) ||
				    slider.m_rectTrack.adjusted(0, -fAdjust, 0, fAdjust).contains(pos)) {
					slider.m_bIsDragging = true;
					const auto fCoordX = static_cast<float>(pos.x());
					const float fRatio = std::clamp<float>(
						(fCoordX - static_cast<float>(slider.m_rectTrack.x())) /
						static_cast<float>(slider.m_rectTrack.width()), 0.0F, 1.0F);
					slider.m_iCurrentValue = slider.m_iMinValue +
						qRound(fRatio * static_cast<float>(slider.m_iMaxValue - slider.m_iMinValue));
					updateSliderHandlePos(slider);
					update(); return;
				}
			}
			if (m_objRewardCheckBox.m_rectBox.adjusted(-4, -4, 4, 4).contains(pos)) {
				CAudioManager::getInstance()->play(common::SoundType::SoundTypeBtnClick);
				m_objRewardCheckBox.m_bChecked = !m_objRewardCheckBox.m_bChecked;
				m_objRewardCheckBox.m_bPressed = true;
				update(); return;
			}
		}

		// 按钮按压（MainMenu / Playing）
		if (m_eCurrentScene == SpaceScene::Playing || m_eCurrentScene == SpaceScene::MainMenu) {
			for (auto& btn : m_vecButtons) {
				if (btn.m_rectTarget.contains(pos) && isButtonVisible(btn.m_eType) && isButtonEnabled(btn.m_eType)) {
					btn.m_eState = SpaceButtonState::Pressed;
				}
			}
		}
		update();
	}

	auto SpaceGameWindow::mouseReleaseEvent(QMouseEvent* pEvent) -> void
	{
		if (pEvent->button() != Qt::LeftButton) { return; }

		const QPointF pos = mapToLogical(pEvent->localPos());

		// 设置面板：释放滑块
		if (m_bShowSetupDialog) {
			for (auto& slider : m_vecSliders) { slider.m_bIsDragging = false; }
			m_objRewardCheckBox.m_bPressed = false;
		}

		// 按钮点击（MainMenu / Playing）
		if (m_eCurrentScene == SpaceScene::Playing || m_eCurrentScene == SpaceScene::MainMenu) {
			for (auto& btn : m_vecButtons) {
				if (btn.m_eState == SpaceButtonState::Pressed) {
					btn.m_eState = btn.m_rectTarget.contains(pos)
						? SpaceButtonState::Hover : SpaceButtonState::Normal;
					if (btn.m_rectTarget.contains(pos) && isButtonEnabled(btn.m_eType)) {
						executeButtonAction(btn.m_eType);
					}
				}
			}
		}
		update();
	}

	// ==================== 按钮可见性 / 可用性 ====================
	auto SpaceGameWindow::isButtonVisible(SpaceButtonType eType) const -> bool
	{
		// 设置面板按钮（独立位置，与场景按钮共存）
		const bool bSetupBtn = (m_bShowApplyConfirm
			? (eType == SpaceButtonType::BtnSetupApplyYes || eType == SpaceButtonType::BtnSetupApplyNo)
			: (eType == SpaceButtonType::BtnSetupCancel || eType == SpaceButtonType::BtnSetupOk ||
			   eType == SpaceButtonType::BtnSetupDefault));

		// 主界面按钮
		if (m_eCurrentScene == SpaceScene::MainMenu) {
			const bool bMainMenuBtn = (eType == SpaceButtonType::BtnMainStart || eType == SpaceButtonType::BtnMainHighScore ||
			                           eType == SpaceButtonType::BtnMainOptions || eType == SpaceButtonType::BtnMainReturn);
			if (m_bShowSetupDialog) {
				return bMainMenuBtn || bSetupBtn;
			}
			if (m_bMainMenuExitConfirm) {
				return (eType == SpaceButtonType::BtnDlgReplay || eType == SpaceButtonType::BtnDlgExit || bMainMenuBtn);
			}
			return bMainMenuBtn;
		}

		// 仅在 Playing 场景显示游戏按钮
		if (m_eCurrentScene != SpaceScene::Playing) { return false; }

		const bool bPlayingBtn = (eType == SpaceButtonType::BtnStart || eType == SpaceButtonType::BtnPause ||
		                          eType == SpaceButtonType::BtnEnd);
		if (m_bShowSetupDialog) {
			return bPlayingBtn || bSetupBtn;
		}
		if (m_pGameLogic->getGameStatus() == model::GameState::StatusConfirmExit) {
			return (eType == SpaceButtonType::BtnDlgReplay || eType == SpaceButtonType::BtnDlgExit || bPlayingBtn);
		}
		return bPlayingBtn;
	}

	auto SpaceGameWindow::isButtonEnabled(SpaceButtonType eType) const -> bool
	{
		// 主界面退出确认弹窗
		if (m_eCurrentScene == SpaceScene::MainMenu && m_bMainMenuExitConfirm) {
			return (eType == SpaceButtonType::BtnDlgReplay || eType == SpaceButtonType::BtnDlgExit);
		}

		// 设置面板优先：仅设置面板按钮可点
		if (m_bShowSetupDialog) {
			if (m_bShowApplyConfirm) {
				return (eType == SpaceButtonType::BtnSetupApplyYes || eType == SpaceButtonType::BtnSetupApplyNo);
			}
			return (eType == SpaceButtonType::BtnSetupCancel || eType == SpaceButtonType::BtnSetupOk ||
			        eType == SpaceButtonType::BtnSetupDefault);
		}

		// 主界面按钮（仅在非设置面板状态下始终可用）
		if (eType == SpaceButtonType::BtnMainStart || eType == SpaceButtonType::BtnMainHighScore ||
		    eType == SpaceButtonType::BtnMainOptions || eType == SpaceButtonType::BtnMainReturn) {
			return true;
		}

		const model::GameState eStatus = m_pGameLogic->getGameStatus();
		if (eStatus == model::GameState::StatusConfirmExit) {
			return (eType == SpaceButtonType::BtnDlgReplay || eType == SpaceButtonType::BtnDlgExit);
		}

		switch (eType) {
		case SpaceButtonType::BtnStart:  return eStatus != model::GameState::StatusRunning;
		case SpaceButtonType::BtnPause:
		case SpaceButtonType::BtnEnd:    return eStatus == model::GameState::StatusRunning;
		case SpaceButtonType::BtnSetup:
		case SpaceButtonType::BtnExit:   return true;
		default: return false;
		}
	}

	// ==================== 按钮绘制 ====================
	void SpaceGameWindow::drawButtons(QPainter& painter)
	{
		auto isDlgBtn = [](SpaceButtonType t) {
			return t == SpaceButtonType::BtnDlgReplay || t == SpaceButtonType::BtnDlgExit ||
			       t == SpaceButtonType::BtnSetupCancel || t == SpaceButtonType::BtnSetupOk ||
			       t == SpaceButtonType::BtnSetupDefault ||
			       t == SpaceButtonType::BtnSetupApplyYes || t == SpaceButtonType::BtnSetupApplyNo;
		};

		auto drawOne = [this, &painter](const SpaceImageButton& btn) {
			if (!isButtonVisible(btn.m_eType)) { return; }

			QPixmap pixToDraw;
			const bool bEnabled = isButtonEnabled(btn.m_eType);

			if (!bEnabled) {
				if (btn.m_eType == SpaceButtonType::BtnDlgReplay ||
				    btn.m_eType == SpaceButtonType::BtnDlgExit) { return; }
				pixToDraw = btn.m_pixNormal;
				painter.setOpacity(static_cast<qreal>(DISABLED_OPACITY));
			} else {
				if (btn.m_eType == SpaceButtonType::BtnMainStart && m_bCanResumeGameFromMenu) {
					switch (btn.m_eState) {
					case SpaceButtonState::Normal:  pixToDraw = m_pixMainReturnNormal;  break;
					case SpaceButtonState::Hover:   pixToDraw = m_pixMainReturnHover;   break;
					case SpaceButtonState::Pressed: pixToDraw = m_pixMainReturnPressed; break;
					default: pixToDraw = m_pixMainReturnNormal; break;
					}
				} else {
					switch (btn.m_eState) {
					case SpaceButtonState::Normal:  pixToDraw = btn.m_pixNormal;  break;
					case SpaceButtonState::Hover:   pixToDraw = btn.m_pixHover;   break;
					case SpaceButtonState::Pressed: pixToDraw = btn.m_pixPressed; break;
					default: pixToDraw = btn.m_pixNormal; break;
					}
				}
				painter.setOpacity(1.0);
			}

			if (pixToDraw.isNull()) {
				painter.setBrush(Qt::gray);
				painter.drawEllipse(btn.m_rectTarget);
			} else {
				painter.drawPixmap(btn.m_rectTarget.toRect(), pixToDraw);
			}
		};

		// 第一遍：背景层（场景按钮，非弹窗）
		for (const auto& btn : m_vecButtons) {
			if (isDlgBtn(btn.m_eType)) { continue; }
			drawOne(btn);
		}
		painter.setOpacity(1.0);

		// 弹窗层背景：confirm 优先于 setup
		const bool bConfirmActive = (m_pGameLogic->getGameStatus() == model::GameState::StatusConfirmExit)
			|| (m_eCurrentScene == SpaceScene::MainMenu && m_bMainMenuExitConfirm);
		if (bConfirmActive) {
			drawConfirmDialog(painter);
		} else {
			drawSetupDialog(painter);
		}

		// 第二遍：弹窗按钮（顶层）
		for (const auto& btn : m_vecButtons) {
			if (!isDlgBtn(btn.m_eType)) { continue; }
			drawOne(btn);
		}
		painter.setOpacity(1.0);
	}

	// ==================== 确认退出弹窗 ====================
	void SpaceGameWindow::drawConfirmDialog(QPainter& painter)
	{
		if (m_pGameLogic->getGameStatus() != model::GameState::StatusConfirmExit
		    && !(m_eCurrentScene == SpaceScene::MainMenu && m_bMainMenuExitConfirm)) { return; }

		painter.save();
		painter.resetTransform();
		painter.fillRect(0, 0, width(), height(), QColor(0, 0, 0, DLG_BG_ALPHA));
		painter.restore();

		if (!m_pixmapDlgBg.isNull()) {
			painter.drawPixmap(DLG_X, DLG_Y, DLG_W, DLG_H, m_pixmapDlgBg);
		}
		// 文本"你确定要退出吗"
		painter.setPen(Qt::black);
		painter.setFont(QFont("Microsoft YaHei", DLG_SETUP_FONT_SIZE, QFont::Bold));
		painter.drawText(QRect(DLG_X, DLG_Y + SETUP_APPLY_TXT_Y_OFFSET, DLG_W, SETUP_APPLY_TXT_H),
		                 Qt::AlignCenter, tr("你确定要退出吗"));
	}

	// ==================== 设置面板 ====================
	void SpaceGameWindow::drawSetupDialog(QPainter& painter)
	{
		if (!m_bShowSetupDialog) { return; }

		painter.save();
		painter.resetTransform();
		painter.fillRect(0, 0, width(), height(), QColor(0, 0, 0, SETUP_BG_ALPHA));
		painter.restore();

		if (m_bShowApplyConfirm) {
			if (!m_pixmapDlgBg.isNull()) {
				painter.drawPixmap(DLG_X, DLG_Y, DLG_W, DLG_H, m_pixmapDlgBg);
			}
			painter.setPen(Qt::black);
			painter.setFont(QFont("Microsoft YaHei", DLG_SETUP_FONT_SIZE, QFont::Bold));
			painter.drawText(QRect(DLG_X, DLG_Y + SETUP_APPLY_TXT_Y_OFFSET, DLG_W, SETUP_APPLY_TXT_H),
			                 Qt::AlignCenter, tr("设置改变，立即生效吗"));
		} else {
			if (!m_pixmapSetupBg.isNull()) {
				painter.drawPixmap(SETUP_BG_X, SETUP_BG_Y, SETUP_BG_W, SETUP_BG_H, m_pixmapSetupBg);
			}
			drawSliders(painter);
			drawCheckBox(painter);
		}
	}

	void SpaceGameWindow::drawSliders(QPainter& painter)
	{
		painter.setFont(QFont("Microsoft YaHei", SLIDER_FONT_SIZE, QFont::Bold));
		for (const auto& slider : m_vecSliders) {
			painter.setPen(Qt::black);
			painter.drawText(
				QRectF(static_cast<double>(SLIDER_DRAW_LABEL_X_OFFSET),
				       static_cast<double>(slider.m_rectTrack.y() - static_cast<double>(SLIDER_TEXT_Y_OFFSET)),
				       static_cast<double>(SLIDER_DRAW_LABEL_W),
				       static_cast<double>(SLIDER_DRAW_LABEL_H)),
				Qt::AlignRight | Qt::AlignVCenter, slider.m_strLabel);

			painter.setPen(QColor(COLOR_GREEN_R, COLOR_GREEN_G, COLOR_GREEN_B));
			painter.drawText(
				QRectF(static_cast<double>(slider.m_rectTrack.right() + static_cast<double>(SLIDER_DRAW_VAL_X_OFFSET)),
				       static_cast<double>(slider.m_rectTrack.y() - static_cast<double>(SLIDER_TEXT_Y_OFFSET)),
				       static_cast<double>(SLIDER_DRAW_VAL_W),
				       static_cast<double>(SLIDER_DRAW_LABEL_H)),
				Qt::AlignLeft | Qt::AlignVCenter, QString::number(slider.m_iCurrentValue));

			if (!m_pixmapSliderBg.isNull()) {
				painter.drawPixmap(slider.m_rectTrack.toRect(), m_pixmapSliderBg);
			}
			const QPixmap& pixHandle = (slider.m_bIsDragging || slider.m_bIsHovered)
				? m_pixmapSliderHandleHover : m_pixmapSliderHandleNormal;
			if (!pixHandle.isNull()) {
				painter.drawPixmap(slider.m_rectHandle.toRect(), pixHandle);
			}
		}
	}

	void SpaceGameWindow::drawCheckBox(QPainter& painter)
	{
		const auto& cb = m_objRewardCheckBox;

		if (!m_pixCheckBoxSheet.isNull()) {
			// 四态切片: 0=未勾选常态/按下, 1=未勾选悬停, 2=勾选常态/按下, 3=勾选悬停
			int iFrame = 0;
			if (cb.m_bChecked) {
				iFrame = cb.m_bHovered ? 3 : 2;
			} else {
				iFrame = cb.m_bHovered ? 1 : 0;
			}
			const QRect srcRect(iFrame * CHECKBOX_FRAME_W, 0, CHECKBOX_FRAME_W, CHECKBOX_FRAME_H);
			painter.drawPixmap(cb.m_rectBox.toRect(), m_pixCheckBoxSheet, srcRect);
		} else {
			// 回退
			painter.setPen(QPen(cb.m_bHovered ? Qt::yellow : Qt::white, 1));
			painter.setBrush(cb.m_bChecked ? QColor(100, 200, 100) : QColor(60, 60, 60));
			painter.drawRect(cb.m_rectBox);

			if (cb.m_bChecked) {
				painter.setPen(QPen(Qt::white, 2));
				const double cx = cb.m_rectBox.center().x();
				const double cy = cb.m_rectBox.center().y();
				painter.drawLine(QPointF(cb.m_rectBox.left() + 3, cy),
				                 QPointF(cx, cb.m_rectBox.bottom() - 3));
				painter.drawLine(QPointF(cx, cb.m_rectBox.bottom() - 3),
				                 QPointF(cb.m_rectBox.right() - 2, cb.m_rectBox.top() + 4));
			}
		}

		// 标签
		painter.setPen(Qt::black);
		painter.setFont(QFont("Microsoft YaHei", SLIDER_FONT_SIZE, QFont::Bold));
		painter.drawText(QRectF(static_cast<double>(cb.m_rectBox.right() + 8),
		                        static_cast<double>(cb.m_rectBox.top() - 2),
		                        100, 18),
		                 Qt::AlignLeft | Qt::AlignVCenter, cb.m_strLabel);
	}

	// ==================== UI 初始化 ====================
	void SpaceGameWindow::initButtons()
	{
		auto loadAndSlice3 = [](const QString& strPath, SpaceImageButton& btn, bool bIsExitBtn) -> void {
			QPixmap fullMap(strPath);
			if (fullMap.isNull()) { return; }
			const int iFrameWidth = fullMap.width() / 3;
			const int iFrameHeight = fullMap.height();
			btn.m_pixNormal = fullMap.copy(0, 0, iFrameWidth, iFrameHeight);
			btn.m_pixHover = fullMap.copy(iFrameWidth, 0, iFrameWidth, iFrameHeight);
			btn.m_pixPressed = bIsExitBtn ? btn.m_pixHover
				: fullMap.copy(iFrameWidth * 2, 0, iFrameWidth, iFrameHeight);
		};

		SpaceImageButton btnEnd;
		btnEnd.m_eType = SpaceButtonType::BtnEnd;
		btnEnd.m_rectTarget = RECT_BTN_END;
		loadAndSlice3(":/assets/Common/Images/PUBLIC_END.png", btnEnd, false);

		SpaceImageButton btnSetup;
		btnSetup.m_eType = SpaceButtonType::BtnSetup;
		btnSetup.m_rectTarget = RECT_BTN_SETUP;
		loadAndSlice3(":/assets/Common/Images/PUBLIC_SETUP.png", btnSetup, false);

		SpaceImageButton btnPause;
		btnPause.m_eType = SpaceButtonType::BtnPause;
		btnPause.m_rectTarget = RECT_BTN_PAUSE;
		loadAndSlice3(":/assets/Common/Images/PUBLIC_PAUSE.png", btnPause, false);

		SpaceImageButton btnStart;
		btnStart.m_eType = SpaceButtonType::BtnStart;
		btnStart.m_rectTarget = RECT_BTN_START;
		loadAndSlice3(":/assets/Common/Images/PUBLIC_START.png", btnStart, false);

		SpaceImageButton btnExit;
		btnExit.m_eType = SpaceButtonType::BtnExit;
		btnExit.m_rectTarget = RECT_BTN_EXIT;
		loadAndSlice3(":/assets/Common/Images/PUBLIC_EXIT.png", btnExit, true);

		for (auto* pBtn : { &btnEnd, &btnSetup, &btnPause, &btnStart, &btnExit }) {
			pBtn->m_eState = SpaceButtonState::Normal;
			m_vecButtons.push_back(*pBtn);
		}
	}

	void SpaceGameWindow::initMainMenuButtons()
	{
		auto loadMainBtn = [](const QString& strPath, SpaceImageButton& btn) -> void {
			QPixmap fullMap(strPath);
			if (fullMap.isNull()) { return; }
			const int iFrameWidth = fullMap.width() / 3;
			const int iFrameHeight = fullMap.height();
			btn.m_pixNormal  = fullMap.copy(0, 0, iFrameWidth, iFrameHeight);
			btn.m_pixHover   = fullMap.copy(iFrameWidth, 0, iFrameWidth, iFrameHeight);
			btn.m_pixPressed = fullMap.copy(iFrameWidth * 2, 0, iFrameWidth, iFrameHeight);
		};

		SpaceImageButton btnMainStart;
		btnMainStart.m_eType = SpaceButtonType::BtnMainStart;
		btnMainStart.m_rectTarget = QRectF(static_cast<double>(MAIN_BTN_START_X), static_cast<double>(MAIN_BTN_START_Y),
		                                   static_cast<double>(MAIN_BTN_START_W), static_cast<double>(MAIN_BTN_H));
		loadMainBtn(":/assets/Space/Images/SPACE_START.png", btnMainStart);

		SpaceImageButton btnMainHighScore;
		btnMainHighScore.m_eType = SpaceButtonType::BtnMainHighScore;
		btnMainHighScore.m_rectTarget = QRectF(static_cast<double>(MAIN_BTN_HISCORE_X), static_cast<double>(MAIN_BTN_HISCORE_Y),
		                                       static_cast<double>(MAIN_BTN_HISCORE_W), static_cast<double>(MAIN_BTN_H));
		loadMainBtn(":/assets/Space/Images/SPACE_HISCORE.png", btnMainHighScore);

		SpaceImageButton btnMainOptions;
		btnMainOptions.m_eType = SpaceButtonType::BtnMainOptions;
		btnMainOptions.m_rectTarget = QRectF(static_cast<double>(MAIN_BTN_OPTION_X), static_cast<double>(MAIN_BTN_OPTION_Y),
		                                     static_cast<double>(MAIN_BTN_OPTION_W), static_cast<double>(MAIN_BTN_H));
		loadMainBtn(":/assets/Space/Images/SPACE_OPTION.png", btnMainOptions);

		SpaceImageButton btnMainReturn;
		btnMainReturn.m_eType = SpaceButtonType::BtnMainReturn;
		btnMainReturn.m_rectTarget = QRectF(static_cast<double>(MAIN_BTN_RETURN_X), static_cast<double>(MAIN_BTN_RETURN_Y),
		                                    static_cast<double>(MAIN_BTN_RETURN_W), static_cast<double>(MAIN_BTN_H));
		loadMainBtn(":/assets/Space/Images/SPACE_EXIT.png", btnMainReturn);

		// 预加载返回按钮贴图（用于主界面 BtnMainStart 动态切换）
		{
			QPixmap fullReturn(":/assets/Space/Images/SPACE_RETURN.png");
			if (!fullReturn.isNull()) {
				const int iFrameWidth = fullReturn.width() / 3;
				const int iFrameHeight = fullReturn.height();
				m_pixMainReturnNormal  = fullReturn.copy(0, 0, iFrameWidth, iFrameHeight);
				m_pixMainReturnHover   = fullReturn.copy(iFrameWidth, 0, iFrameWidth, iFrameHeight);
				m_pixMainReturnPressed = fullReturn.copy(iFrameWidth * 2, 0, iFrameWidth, iFrameHeight);
			}
		}

		for (auto* pBtn : { &btnMainStart, &btnMainHighScore, &btnMainOptions, &btnMainReturn }) {
			pBtn->m_eState = SpaceButtonState::Normal;
			m_vecButtons.push_back(*pBtn);
		}
	}

	void SpaceGameWindow::initDialogButtons()
	{
		auto sliceDialogBtn = [](const QString& strPath, SpaceImageButton& btn) -> void {
			QPixmap fullMap(strPath);
			if (fullMap.isNull()) { return; }
			const int iFrameWidth = fullMap.width() / 3;
			btn.m_pixNormal = fullMap.copy(0, 0, iFrameWidth, fullMap.height());
			btn.m_pixHover = fullMap.copy(iFrameWidth, 0, iFrameWidth, fullMap.height());
			btn.m_pixPressed = btn.m_pixHover;
		};

		SpaceImageButton btnReplay;
		btnReplay.m_eType = SpaceButtonType::BtnDlgReplay;
		btnReplay.m_rectTarget = RECT_DLG_REPLAY;
		sliceDialogBtn(":/assets/Common/Images/MAIN_DLG_REPLAY.png", btnReplay);

		SpaceImageButton btnRealExit;
		btnRealExit.m_eType = SpaceButtonType::BtnDlgExit;
		btnRealExit.m_rectTarget = RECT_DLG_EXIT;
		sliceDialogBtn(":/assets/Common/Images/MAIN_DLG_EXIT.png", btnRealExit);

		m_vecButtons.push_back(btnReplay);
		m_vecButtons.push_back(btnRealExit);
	}

	void SpaceGameWindow::initSetupButtons()
	{
		auto sliceSetupBtn = [](const QString& strPath, SpaceImageButton& btn) -> void {
			QPixmap fullMap(strPath);
			if (fullMap.isNull()) { return; }
			const int iFrameWidth = fullMap.width() / 3;
			btn.m_pixNormal = fullMap.copy(0, 0, iFrameWidth, fullMap.height());
			btn.m_pixHover = btn.m_pixPressed =
				fullMap.copy(iFrameWidth, 0, iFrameWidth, fullMap.height());
		};

		SpaceImageButton btnCancel;
		btnCancel.m_eType = SpaceButtonType::BtnSetupCancel;
		btnCancel.m_rectTarget = RECT_SETUP_CANCEL;
		sliceSetupBtn(":/assets/Common/Images/CANCEL.png", btnCancel);

		SpaceImageButton btnOk;
		btnOk.m_eType = SpaceButtonType::BtnSetupOk;
		btnOk.m_rectTarget = RECT_SETUP_OK;
		sliceSetupBtn(":/assets/Common/Images/OK.png", btnOk);

		SpaceImageButton btnDefault;
		btnDefault.m_eType = SpaceButtonType::BtnSetupDefault;
		btnDefault.m_rectTarget = RECT_SETUP_DEFAULT;
		sliceSetupBtn(":/assets/Common/Images/DEFAULT.png", btnDefault);

		SpaceImageButton btnYes;
		btnYes.m_eType = SpaceButtonType::BtnSetupApplyYes;
		btnYes.m_rectTarget = RECT_SETUP_YES;
		sliceSetupBtn(":/assets/Common/Images/YES.png", btnYes);

		SpaceImageButton btnNo;
		btnNo.m_eType = SpaceButtonType::BtnSetupApplyNo;
		btnNo.m_rectTarget = RECT_SETUP_NO;
		sliceSetupBtn(":/assets/Common/Images/NO.png", btnNo);

		for (const auto& btn : { btnCancel, btnOk, btnDefault, btnYes, btnNo }) {
			m_vecButtons.push_back(btn);
		}
	}

	void SpaceGameWindow::initSliders()
	{
		m_vecSliders.clear();

		auto createSlider = [&](const QString& strLabel, const SliderConfig& conf) -> void {
			SpaceSlider slider;
			slider.m_fTextY = static_cast<float>(conf.yPos) - SLIDER_TEXT_Y_OFFSET;
			slider.m_strLabel = strLabel;
			slider.m_rectTrack = QRectF(static_cast<double>(SLIDER_TRACK_X),
			                            static_cast<double>(conf.yPos),
			                            static_cast<double>(SLIDER_TRACK_W),
			                            static_cast<double>(SLIDER_TRACK_H));
			slider.m_rectHandle = QRectF(0,
			                             static_cast<double>(static_cast<float>(conf.yPos) - SLIDER_HANDLE_Y_OFFSET),
			                             static_cast<double>(SLIDER_HANDLE_W),
			                             static_cast<double>(SLIDER_HANDLE_H));
			slider.m_iMinValue = conf.minV;
			slider.m_iMaxValue = conf.maxV;
			slider.m_iCurrentValue = conf.defaultV;
			slider.m_bIsDragging = false;
			slider.m_bIsHovered = false;
			updateSliderHandlePos(slider);
			m_vecSliders.push_back(slider);
		};

		const auto cfg = m_pGameLogic->getConfig();
		createSlider(tr("敌机数量："),
		             SliderConfig{SLIDER_ENEMY_COUNT_Y, 1, 10, cfg.iEnemyCount});
		createSlider(tr("敌机速度："),
		             SliderConfig{SLIDER_ENEMY_SPEED_Y, 1, 10, cfg.iEnemySpeedLevel});
		createSlider(tr("升级间隔(秒)："),
		             SliderConfig{SLIDER_UPGRADE_INTERVAL_Y, 10, 120, cfg.iUpgradeIntervalSec});

		// 复选框
		m_objRewardCheckBox.m_strLabel = tr("奖励模式");
		m_objRewardCheckBox.m_rectBox = QRectF(
			static_cast<double>(CHECK_BOX_X), static_cast<double>(CHECK_BOX_Y),
			static_cast<double>(CHECK_BOX_SIZE), static_cast<double>(CHECK_BOX_SIZE));
		m_objRewardCheckBox.m_bChecked = cfg.bRewardModeEnabled;
	}

	auto SpaceGameWindow::updateSliderHandlePos(SpaceSlider& slider) -> void
	{
		const auto fVal = static_cast<float>(slider.m_iCurrentValue - slider.m_iMinValue);
		const auto fRange = static_cast<float>(slider.m_iMaxValue - slider.m_iMinValue);
		const float fRatio = fVal / fRange;
		const float fCenterX = static_cast<float>(slider.m_rectTrack.x()) +
			(fRatio * static_cast<float>(slider.m_rectTrack.width()));
		slider.m_rectHandle.moveLeft(static_cast<double>(
			fCenterX - (static_cast<float>(slider.m_rectHandle.width()) / HALF_DIVISOR)));
	}

	// ==================== 异步奖励词请求 ====================
	auto SpaceGameWindow::requestRewardWordFromApi() -> void
	{
		if (!m_pAsyncWordProvider || !m_pGameLogic) { return; }

		m_pGameLogic->setRewardRequestInFlight(true);

		m_pAsyncWordProvider->requestRewardWordAsync(
			QStringLiteral("space"), -1,
			[this](const QString& strWord) {
				if (m_pGameLogic) {
					m_pGameLogic->queueRewardWord(strWord);
					m_pGameLogic->setRewardRequestInFlight(false);
				}
			});
	}

	// ==================== 场景流程 ====================
	auto SpaceGameWindow::goToMainMenu() -> void
	{
		clearSuspendSession();
		stopSpaceBackgroundMusic();
		if (m_pGameLogic) {
			m_pGameLogic->resetToReady();
		}
		m_eCurrentScene = SpaceScene::MainMenu;
		m_bShowSetupDialog = false;
		m_bShowApplyConfirm = false;
		update();
	}

	auto SpaceGameWindow::suspendToMainMenu() -> void
	{
		CAudioManager::getInstance()->pause(common::SoundType::SoundTypeSpaceBg);
		if (m_pGameLogic) {
			m_pGameLogic->pauseGame();
		}
		m_bCanResumeGameFromMenu = true;
		m_eCurrentScene = SpaceScene::MainMenu;
		m_bShowSetupDialog = false;
		m_bShowApplyConfirm = false;
		update();
	}

	auto SpaceGameWindow::resumeFromMainMenu() -> void
	{
		m_bCanResumeGameFromMenu = false;
		CAudioManager::getInstance()->resume(common::SoundType::SoundTypeSpaceBg);
		if (m_pGameLogic) {
			m_pGameLogic->resumeGame();
		}
		m_eCurrentScene = SpaceScene::Playing;
		this->setFocus();
		update();
	}

	auto SpaceGameWindow::clearSuspendSession() -> void
	{
		m_bCanResumeGameFromMenu = false;
	}

	auto SpaceGameWindow::updateMainButtonAppearance() -> void
	{
		// 当前实现中，按钮贴图在 drawButtons() 中按 m_bCanResumeGameFromMenu 动态选用，
		// 本函数保留为扩展点（若将来需要在别处主动刷新按钮贴图缓存时使用）。
	}

	auto SpaceGameWindow::handleGameOverTriggered() -> void
	{
		clearSuspendSession();
		stopSpaceBackgroundMusic();
		const int iScore = m_pGameLogic->getScore();
		const int iElapsed = m_pGameLogic->getElapsedGameMs();

		if (iScore >= HIGH_SCORE_THRESHOLD) {
			bool bOk = false;
			const QString strName = QInputDialog::getText(
				this,
				tr("高分英雄"),
				tr("请留下您的大名").arg(formatScore(iScore)),
				QLineEdit::Normal,
				QString(),
				&bOk);

			if (bOk && !strName.trimmed().isEmpty()) {
				g_highScoreStore.addEntry(strName.trimmed(), iScore, iElapsed);
			}
		}

		m_eCurrentScene = SpaceScene::GameOver;
		update();
	}

	auto SpaceGameWindow::stopSpaceBackgroundMusic() -> void
	{
		CAudioManager::getInstance()->stop(common::SoundType::SoundTypeSpaceBg);
	}

	auto SpaceGameWindow::showSettingsPanel() -> void
	{
		ensureDialogAssetsLoaded();
		ensureSetupAssetsLoaded();
		m_bShowApplyConfirm = false;
		const auto cfg = m_pGameLogic->getConfig();
		m_objConfigSnapshot = cfg;
		m_vecSliders[0].m_iCurrentValue = cfg.iEnemyCount;
		m_vecSliders[1].m_iCurrentValue = cfg.iEnemySpeedLevel;
		m_vecSliders[2].m_iCurrentValue = cfg.iUpgradeIntervalSec;
		for (auto& slider : m_vecSliders) { updateSliderHandlePos(slider); }
		m_objRewardCheckBox.m_bChecked = cfg.bRewardModeEnabled;
		m_bShowSetupDialog = true;
	}

	// ==================== lazy-load by scene ====================
	auto SpaceGameWindow::ensureMainMenuAssetsLoaded() -> void
	{
		if (m_bMainMenuAssetsLoaded) { return; }
		loadCachedPixmap(m_pixMainMenuBg, ":/assets/Space/Images/SPACE_MAINMENU_BG.png");
		m_bMainMenuAssetsLoaded = true;
		update();
	}

	auto SpaceGameWindow::ensureDialogAssetsLoaded() -> void
	{
		if (m_bDialogAssetsLoaded) { return; }
		loadCachedPixmap(m_pixmapDlgBg, ":/assets/Common/Images/MAIN_DLG_BG.png");
		initButtons();
		initDialogButtons();
		m_bDialogAssetsLoaded = true;
	}

	auto SpaceGameWindow::ensureSetupAssetsLoaded() -> void
	{
		if (m_bSetupAssetsLoaded) { return; }
		loadCachedPixmap(m_pixmapSetupBg, ":/assets/Space/Images/APPLE_SETUP.png");
		loadCachedPixmap(m_pixmapSliderBg, ":/assets/Common/Images/SLIDER_BG.png");
		loadCachedPixmap(m_pixCheckBoxSheet, ":/assets/Space/Images/CHECKBOX_BUTTON.png");

		QPixmap fullSlider(":/assets/Common/Images/SLIDER_SLIDER.png");
		if (!fullSlider.isNull()) {
			const int iSingleWidth = fullSlider.width() / 2;
			const int iHeight = fullSlider.height();
			m_pixmapSliderHandleNormal = fullSlider.copy(0, 0, iSingleWidth, iHeight);
			m_pixmapSliderHandleHover = fullSlider.copy(iSingleWidth, 0, iSingleWidth, iHeight);
		}

		initSetupButtons();
		m_bSetupAssetsLoaded = true;
	}

	auto SpaceGameWindow::ensurePlayingAssetsLoaded() -> void
	{
		if (m_bPlayingAssetsLoaded) { return; }
		ensureDialogAssetsLoaded();
		ensureSetupAssetsLoaded();
		loadCachedPixmap(m_pixSpaceBg, ":/assets/Space/Images/SPACE_BACKGROUND.png");
		loadCachedPixmap(m_pixSpaceStars, ":/assets/Space/Images/SPACE_STARS.png");
		loadCachedPixmap(m_pixPlayerShipSheet, ":/assets/Space/Images/SPACE_SHIP.png");
		loadCachedPixmap(m_pixEnemySheet, ":/assets/Space/Images/SPACE_ENEMY_0.png");
		loadCachedPixmap(m_pixMeteorSheet, ":/assets/Space/Images/SPACE_ENEMY_4.png");
		loadCachedPixmap(m_pixBomb, ":/assets/Space/Images/SPACE_BOMB.png");
		loadCachedPixmap(m_pixExplosionSheet, ":/assets/Space/Images/SPACE_EXPLOSION_0.png");
		loadCachedPixmap(m_pixLabelScore, ":/assets/Space/Images/SPACE_LABEL_SCORE.png");
		loadCachedPixmap(m_pixLabelLife, ":/assets/Space/Images/SPACE_LABEL_LIFE.png");
		loadCachedPixmap(m_pixLifeBarBg, ":/assets/Space/Images/SPACE_LIFE.png");
		loadCachedPixmap(m_pixLifeOver, ":/assets/Space/Images/SPACE_LIFE_OVER.png");
		loadCachedPixmap(m_pixLabelTime, ":/assets/Space/Images/SPACE_LABEL_TIME.png");
		loadCachedPixmap(m_pixCheckBoxSheet, ":/assets/Space/Images/CHECKBOX_BUTTON.png");
		loadCachedPixmap(m_pixCaptionBack, ":/assets/Space/Images/SPACE_CAPTION_BACK.png");
		CAudioManager::getInstance()->ensureSpaceSoundsLoaded();
		m_bPlayingAssetsLoaded = true;
	}

	auto SpaceGameWindow::ensureHighScoreAssetsLoaded() -> void
	{
		if (m_bHighScoreAssetsLoaded) { return; }
		loadCachedPixmap(m_pixHighScoreBg, ":/assets/Space/Images/SPACE_HISCORE_BG.png");
		m_bHighScoreAssetsLoaded = true;
		// 字体预热在主线程跑会阻塞 mouseMove → update → paintEvent 的事件流
		// 用户表现为 hover 数秒无反应。改为首次进入 highscore 时让 Qt 自然加载（仅一次，~1s）
	}

	// ==================== button actions ====================
	void SpaceGameWindow::executeButtonAction(SpaceButtonType eType)
	{
		const bool isAniBtn = (eType == SpaceButtonType::BtnStart || eType == SpaceButtonType::BtnPause
			|| eType == SpaceButtonType::BtnEnd || eType == SpaceButtonType::BtnSetup
			|| eType == SpaceButtonType::BtnExit
			|| eType == SpaceButtonType::BtnMainStart || eType == SpaceButtonType::BtnMainHighScore
			|| eType == SpaceButtonType::BtnMainOptions || eType == SpaceButtonType::BtnMainReturn);
		CAudioManager::getInstance()->play(isAniBtn ? common::SoundType::SoundTypeAnibtnClick : common::SoundType::SoundTypeBtnClick);

		switch (eType) {
		// 主界面按钮
		case SpaceButtonType::BtnMainStart:
			ensurePlayingAssetsLoaded();
			if (m_bCanResumeGameFromMenu) {
				resumeFromMainMenu();
			} else {
				clearSuspendSession();
				CAudioManager::getInstance()->play(common::SoundType::SoundTypeSpaceBg, true);
				m_pGameLogic->startGame();
				m_eCurrentScene = SpaceScene::Playing;
				this->setFocus();
			}
			break;

		case SpaceButtonType::BtnMainHighScore:
			ensureHighScoreAssetsLoaded();
			m_eCurrentScene = SpaceScene::HighScore;
			break;

		case SpaceButtonType::BtnMainOptions:
			showSettingsPanel();
			break;

		case SpaceButtonType::BtnMainReturn:
			ensureDialogAssetsLoaded();
			m_bShowSetupDialog = false;
			m_bShowApplyConfirm = false;
			m_bMainMenuExitConfirm = true;
			break;

		// 游戏内按钮
		case SpaceButtonType::BtnStart:
			ensurePlayingAssetsLoaded();
			if (m_pGameLogic->getGameStatus() == model::GameState::StatusPaused) {
				CAudioManager::getInstance()->resume(common::SoundType::SoundTypeSpaceBg);
				m_pGameLogic->resumeGame();
			} else {
				CAudioManager::getInstance()->play(common::SoundType::SoundTypeSpaceBg, true);
				m_pGameLogic->startGame();
			}
			this->setFocus();
			break;

		case SpaceButtonType::BtnPause:
			CAudioManager::getInstance()->pause(common::SoundType::SoundTypeSpaceBg);
			m_pGameLogic->pauseGame();
			break;

		case SpaceButtonType::BtnEnd:
			clearSuspendSession();
			stopSpaceBackgroundMusic();
			m_pGameLogic->endGame();
			handleGameOverTriggered();
			break;

		case SpaceButtonType::BtnSetup:
			showSettingsPanel();
			if (m_eCurrentScene == SpaceScene::Playing
			    && m_pGameLogic->getGameStatus() == model::GameState::StatusRunning) {
				CAudioManager::getInstance()->pause(common::SoundType::SoundTypeSpaceBg);
				m_pGameLogic->pauseGame();
			}
			break;

		case SpaceButtonType::BtnSetupCancel:
			m_bShowSetupDialog = false;
			if (m_eCurrentScene == SpaceScene::Playing
			    && m_pGameLogic->getGameStatus() == model::GameState::StatusPaused) {
				CAudioManager::getInstance()->resume(common::SoundType::SoundTypeSpaceBg);
				m_pGameLogic->resumeGame();
			}
			this->setFocus();
			break;

		case SpaceButtonType::BtnSetupOk:
			if ((m_vecSliders[0].m_iCurrentValue != m_objConfigSnapshot.iEnemyCount) ||
			    (m_vecSliders[1].m_iCurrentValue != m_objConfigSnapshot.iEnemySpeedLevel) ||
			    (m_vecSliders[2].m_iCurrentValue != m_objConfigSnapshot.iUpgradeIntervalSec) ||
			    (m_objRewardCheckBox.m_bChecked != m_objConfigSnapshot.bRewardModeEnabled)) {
				m_bShowApplyConfirm = true;
			} else {
				m_bShowSetupDialog = false;
				if (m_eCurrentScene == SpaceScene::Playing
				    && m_pGameLogic->getGameStatus() == model::GameState::StatusPaused) {
					CAudioManager::getInstance()->resume(common::SoundType::SoundTypeSpaceBg);
					m_pGameLogic->resumeGame();
				}
				this->setFocus();
			}
			break;

		case SpaceButtonType::BtnSetupApplyYes:
			{
				clearSuspendSession();
				common::SpaceGameConfig newCfg;
				newCfg.iEnemyCount = m_vecSliders[0].m_iCurrentValue;
				newCfg.iEnemySpeedLevel = m_vecSliders[1].m_iCurrentValue;
				newCfg.iUpgradeIntervalSec = m_vecSliders[2].m_iCurrentValue;
				newCfg.bRewardModeEnabled = m_objRewardCheckBox.m_bChecked;
				newCfg.iInitialLife = m_objConfigSnapshot.iInitialLife;
				m_pGameLogic->setConfig(newCfg);
				if (m_eCurrentScene == SpaceScene::Playing) {
					CAudioManager::getInstance()->play(common::SoundType::SoundTypeSpaceBg, true);
					m_pGameLogic->startGame();
				}
			}
			m_bShowApplyConfirm = false;
			m_bShowSetupDialog = false;
			this->setFocus();
			break;

		case SpaceButtonType::BtnSetupApplyNo:
			m_bShowApplyConfirm = false;
			break;

		case SpaceButtonType::BtnSetupDefault:
			m_vecSliders[0].m_iCurrentValue = DEFAULT_ENEMY_COUNT;
			m_vecSliders[1].m_iCurrentValue = DEFAULT_ENEMY_SPEED;
			m_vecSliders[2].m_iCurrentValue = DEFAULT_UPGRADE_INTERVAL;
			for (auto& slider : m_vecSliders) { updateSliderHandlePos(slider); }
			m_objRewardCheckBox.m_bChecked = DEFAULT_REWARD_MODE;
			break;

		case SpaceButtonType::BtnExit:
			m_bShowSetupDialog = false;
			m_bShowApplyConfirm = false;
			m_pGameLogic->requestExit();
			break;

		case SpaceButtonType::BtnDlgReplay:
			m_bMainMenuExitConfirm = false;
			m_pGameLogic->cancelExit();
			this->setFocus();
			break;

		case SpaceButtonType::BtnDlgExit:
			m_bMainMenuExitConfirm = false;
			stopSpaceBackgroundMusic();
			this->close();
			break;

		default:
			break;
		}
		update();
	}
}
