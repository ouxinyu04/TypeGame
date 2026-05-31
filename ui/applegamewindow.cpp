/* ----------------------------------------------
//		文件名：		applegamewindow.cpp
//		创建者：		ouxinyu
//		创建时间：	2026-4-9
//		功能描述：	苹果游戏界面
// ----------------------------------------------*/

#include "applegamewindow.h"
#include "../common/audiomanager.h"
#include "../common/logmanager.h"
#include <QPainter>
#include <QDebug>
#include <algorithm>
#include <QSoundEffect>
#include <Thread>
#include <QThread>
#include <QTimer>

#pragma execution_character_set("utf-8")

namespace
{
	constexpr int WINDOW_WIDTH = 800;
	constexpr int WINDOW_HEIGHT = 600;
	constexpr int TIMER_INTERVAL = 16;
	constexpr float LERP_FACTOR = 0.01F;
	constexpr float DEFAULT_SCALE_W = 800.0F;
	constexpr float DEFAULT_SCALE_H = 600.0F;
	constexpr int SCORE_X = 10;
	constexpr int SCORE_Y = 40;
	constexpr int LEVEL_X_OFFSET = 140;

	constexpr float DISABLED_OPACITY = 0.4F;
	constexpr float HALF_DIVISOR = 2.0F;
	constexpr float SLIDER_HANDLE_Y_OFFSET = 9.5F;
	constexpr float SLIDER_TRACK_HEIGHT = 4.0F;
	constexpr int SLIDER_HITBOX_ADJUST = 10;
	constexpr int SLIDER_FONT_SIZE = 6;
	constexpr int APPLE_FONT_SIZE = 20;
	constexpr int SCORE_FONT_SIZE = 16;
	constexpr int DLG_TITLE_FONT_SIZE = 12;
	constexpr int DLG_SETUP_FONT_SIZE = 8;

	// 弹窗坐标常量
	constexpr int DLG_X = 240;
	constexpr int DLG_Y = 212;
	constexpr int DLG_W = 320;
	constexpr int DLG_H = 176;
	constexpr int DLG_BTN_Y_OFFSET = 120;

	//【修改43：补充大量 UI 界面坐标及魔法字，将其全部常量化处理】
	constexpr QRectF RECT_BTN_END{ 163.0, 480.0, 50.0, 50.0 };
	constexpr QRectF RECT_BTN_SETUP{ 143.0, 550.0, 50.0, 50.0 };
	constexpr QRectF RECT_BTN_PAUSE{ 118.0, 505.0, 50.0, 50.0 };
	constexpr QRectF RECT_BTN_START{ 198.0, 525.0, 50.0, 50.0 };
	constexpr QRectF RECT_BTN_EXIT{ 15.0, 515.0, 94.0, 51.0 };

	constexpr QRectF RECT_DLG_REPLAY{ 298.0, 340.0, 92.0, 35.0 };
	constexpr QRectF RECT_DLG_EXIT{ 410.0, 340.0, 92.0, 35.0 };
	constexpr int DLG_BG_ALPHA = 150;

	constexpr float LEVEL_BTN_OFFSET_REPLAY_X = 30.0F;
	constexpr float LEVEL_BTN_OFFSET_NEXT_X = 120.0F;
	constexpr float LEVEL_BTN_OFFSET_END_X = 210.0F;
	constexpr float LEVEL_BTN_OFFSET_Y = 5.0F;
	constexpr float LEVEL_BTN_W = 72.0F;
	constexpr float LEVEL_BTN_H = 29.0F;
	constexpr int MAX_LEVEL = 10;
	constexpr int LEVEL_TITLE_X = 120;
	constexpr int LEVEL_TITLE_Y = 30;
	constexpr int LEVEL_TITLE_W = 200;
	constexpr int LEVEL_TITLE_H = 40;
	constexpr int LEVEL_STATS_X = 40;
	constexpr int LEVEL_STATS_Y = 80;
	constexpr int LEVEL_STATS_W = 320;
	constexpr int LEVEL_STATS_H = 30;

	constexpr QRectF RECT_SETUP_CANCEL{ 355.0, 413.0, 72.0, 29.0 };
	constexpr QRectF RECT_SETUP_OK{ 445.0, 413.0, 72.0, 29.0 };
	constexpr QRectF RECT_SETUP_DEFAULT{ 540.0, 413.0, 72.0, 29.0 };
	constexpr QRectF RECT_SETUP_YES{ 318.0, 322.0, 72.0, 29.0 };
	constexpr QRectF RECT_SETUP_NO{ 410.0, 322.0, 72.0, 29.0 };
	constexpr int SETUP_BG_ALPHA = 127;
	constexpr int SETUP_APPLY_TXT_Y_OFFSET = 48;
	constexpr int SETUP_APPLY_TXT_H = 60;
	constexpr int SETUP_BG_X = 173;
	constexpr int SETUP_BG_Y = 143;
	constexpr int SETUP_BG_W = 454;
	constexpr int SETUP_BG_H = 314;

	constexpr int DEFAULT_LEVEL = 3;
	constexpr int DEFAULT_TARGET_SCORE = 100;
	constexpr int DEFAULT_MAX_FAILS = 10;

	constexpr float SLIDER_TEXT_Y_OFFSET = 10.0F;
	constexpr float SLIDER_HANDLE_X = 0.0F;
	constexpr float SLIDER_HANDLE_W = 11.0F;
	constexpr float SLIDER_HANDLE_H = 23.0F;
	constexpr int SLIDER_LEVEL_Y = 240;
	constexpr int SLIDER_LEVEL_MAX = 9;
	constexpr int SLIDER_SCORE_Y = 280;
	constexpr int SLIDER_SCORE_MAX = 900;
	constexpr int SLIDER_FAILS_Y = 320;
	constexpr int SLIDER_FAILS_MIN = 5;
	constexpr int SLIDER_FAILS_MAX = 50;

	constexpr float SLIDER_DRAW_LABEL_W = 170.0F;
	constexpr float SLIDER_DRAW_LABEL_H = 24.0F;
	constexpr float SLIDER_DRAW_LABEL_X_OFFSET = 180.0F;
	constexpr float SLIDER_DRAW_VAL_W = 50.0F;
	constexpr float SLIDER_DRAW_VAL_X_OFFSET = 15.0F;
	constexpr int COLOR_GREEN_R = 34;
	constexpr int COLOR_GREEN_G = 139;
	constexpr int COLOR_GREEN_B = 34;

	//【修改44：提取结构体消除易混淆相邻形参（bugprone-easily-swappable-parameters）】
	struct SliderConfig
	{
		int yPos;
		int minV;
		int maxV;
		int defaultV;
	};
}

namespace ui
{
	AppleGameWindow::AppleGameWindow(QWidget* pParent)
		: common::BaseWindow(pParent),
		m_pGameLogic(std::make_unique<games::AppleGame>())
	{
		// 使用最小尺寸而非固定尺寸，使系统标题栏的最大化按钮可用
		setMinimumSize(WINDOW_WIDTH, WINDOW_HEIGHT);
		resize(WINDOW_WIDTH, WINDOW_HEIGHT);
		setWindowTitle(tr("拯救苹果"));

		setMouseTracking(true);

		// 仅同步加载首屏必需的背景，其它资源延迟加载，避免冷启白屏
		loadCachedPixmap(m_pixmapBg, ":/assets/Apple/Images/APPLE_BACKGROUND.png");
		loadCachedPixmap(m_pixmapAppleBasket, ":/assets/Apple/Images/APPLE_BASKET.png");
		initButtons();
		initDialogButtons();

		QTimer::singleShot(0, this, [this]() {
			loadCachedPixmap(m_pixmapAppleNormal, ":/assets/Apple/Images/APPLE_NORMAL.png");
			loadCachedPixmap(m_pixmapAppleSmall, ":/assets/Apple/Images/APPLE_SMALL.png");
			loadCachedPixmap(m_pixmapAppleBad, ":/assets/Apple/Images/APPLE_BAD.png");
			loadCachedPixmap(m_pixmapSetupBg, ":/assets/Apple/Images/APPLE_SETUP.png");
			loadCachedPixmap(m_pixmapSliderBg, ":/assets/Common/Images/SLIDER_BG.png");
			loadCachedPixmap(m_pixmapLevelBg, ":/assets/Apple/Images/APPLE_DLG_BG.png");
			loadCachedPixmap(m_pixmapLevelReplay, ":/assets/Apple/Images/APPLE_DLG_REPLAY.png");
			loadCachedPixmap(m_pixmapLevelNext, ":/assets/Apple/Images/APPLE_DLG_NEXT.png");
			loadCachedPixmap(m_pixmapLevelEnd, ":/assets/Apple/Images/APPLE_DLG_END.png");

			QPixmap fullSlider(":/assets/Common/Images/SLIDER_SLIDER.png");
			if (!fullSlider.isNull())
			{
				const int iSingleWidth = fullSlider.width() / 2;
				const int iHeight = fullSlider.height();
				m_pixmapSliderHandleNormal = fullSlider.copy(0, 0, iSingleWidth, iHeight);
				m_pixmapSliderHandleHover = fullSlider.copy(iSingleWidth, 0, iSingleWidth, iHeight);
			}

			initSetupButtons();
			initSliders();
			initLevelCompleteButtons();
			// 预注册 apple 专用音效，避免首次接苹果时同步加载导致卡顿/瞬移
			CAudioManager::getInstance()->ensureAppleSoundsLoaded();
			update();
		});

		if (m_pGameLogic != nullptr)
		{
			// 注：构造时不立即 startGame，与 space 一致——让用户点"开始"按钮触发
			// 这样从进入子游戏到第一次按键有充足时间预热音频后端，避免卡顿
			// m_pGameLogic->startGame();  // 移除：避免冷启动卡顿
		}

		m_iTimerId = startTimer(TIMER_INTERVAL);
		setFocusPolicy(Qt::StrongFocus);

	}

	AppleGameWindow::~AppleGameWindow()
	{
		CAudioManager::getInstance()->stop(common::SoundType::SoundTypeAppleBg);
		if (m_iTimerId != 0)
		{
			killTimer(m_iTimerId);
		}
	}

	auto AppleGameWindow::timerEvent(QTimerEvent* pEvent) -> void
	{
		if (pEvent->timerId() == m_iTimerId)
		{
			if (m_bShowLevelCompleteDlg || m_bShowSetupDialog) { return; }

			m_objGameTimer.tick();
			const int iDeltaMs = m_objGameTimer.getDeltaTimeMs();

			if (m_pGameLogic != nullptr)
			{
				m_pGameLogic->updateLogic(iDeltaMs);

				if (m_pGameLogic->getGameStatus() == model::GameState::StatusRunning)
				{
					const int iCurrentScore = m_pGameLogic->getSuccessCount();
					const int iTarget = m_pGameLogic->getTargetScore();

					if (iTarget > 0 && iCurrentScore >= iTarget)
					{
						m_bShowLevelCompleteDlg = true;
						m_pGameLogic->pauseGame();
						update();
						return;
					}
				}

				const float fTargetX = m_pGameLogic->getBasketX();
				m_fBasketCurrentX += (fTargetX - m_fBasketCurrentX) * (LERP_FACTOR * static_cast<float>(iDeltaMs));
			}
			update();
		}
	}

	auto AppleGameWindow::paintEvent(QPaintEvent* pEvent) -> void
	{
		Q_UNUSED(pEvent);
		QPainter windowPainter(this);

		windowPainter.fillRect(rect(), Qt::black);

		const float fScaleX = static_cast<float>(width()) / DEFAULT_SCALE_W;
		const float fScaleY = static_cast<float>(height()) / DEFAULT_SCALE_H;
		m_fScale = std::min(fScaleX, fScaleY);
		m_fOffsetX = (static_cast<float>(width()) - (DEFAULT_SCALE_W * m_fScale)) / HALF_DIVISOR;
		m_fOffsetY = (static_cast<float>(height()) - (DEFAULT_SCALE_H * m_fScale)) / HALF_DIVISOR;

		// SmoothPixmapTransform 在帧驱动场景成本高（每帧全屏拉伸）
		// 仅在窗口尺寸非默认时启用以保证缩放视觉，否则 1:1 走快速路径
		if (std::abs(m_fScale - 1.0F) > 0.01F) {
			windowPainter.setRenderHint(QPainter::SmoothPixmapTransform);
		}
		// 去掉 Antialiasing：pixmap 不需要，文字 Qt 自动用 sub-pixel

		windowPainter.translate(m_fOffsetX, m_fOffsetY);
		windowPainter.scale(m_fScale, m_fScale);

		if (!m_pixmapBg.isNull()) { windowPainter.drawPixmap(0, 0, WINDOW_WIDTH, WINDOW_HEIGHT, m_pixmapBg); }
		drawApples(windowPainter);
		drawBasket(windowPainter);
		drawScore(windowPainter);
		drawLevelCompleteDialog(windowPainter);

		drawButtons(windowPainter);
	}

	void AppleGameWindow::drawApples(QPainter& painter)
	{
		static constexpr int NORMAL_W = 63;
		static constexpr int NORMAL_H = 71;
		static constexpr int BAD_W = 138;
		static constexpr int BAD_H = 76;
		static constexpr int SMALL_W = 40;
		static constexpr int SMALL_H = 44;

		painter.setFont(QFont("Arial", APPLE_FONT_SIZE, QFont::Bold));
		const auto& vecApples = m_pGameLogic->getApples();

		for (const auto& pApple : vecApples)
		{
			if (pApple->m_bIsDead || pApple->m_bInBasket) { continue; }

			int iWidth = NORMAL_W;
			int iHeight = NORMAL_H;

			if (pApple->m_bIsBad) { iWidth = BAD_W; iHeight = BAD_H; }
			else if (pApple->m_eType == model::AppleType::Small) { iWidth = SMALL_W; iHeight = SMALL_H; }

			const float fHalfW = static_cast<float>(iWidth) / HALF_DIVISOR;
			const float fHalfH = static_cast<float>(iHeight) / HALF_DIVISOR;
			QRectF targetRect(pApple->m_fPosX - fHalfW, pApple->m_fPosY - fHalfH,
				static_cast<float>(iWidth), static_cast<float>(iHeight));

			QPixmap* pCurrentPixmap = &m_pixmapAppleNormal;
			if (pApple->m_bIsBad) { pCurrentPixmap = &m_pixmapAppleBad; }
			else if (pApple->m_eType == model::AppleType::Small) { pCurrentPixmap = &m_pixmapAppleSmall; }

			if (!m_pixmapAppleNormal.isNull()) { painter.drawPixmap(targetRect.toRect(), *pCurrentPixmap); }
			else
			{
				painter.setBrush(pApple->m_bIsBad ? Qt::darkGreen : Qt::red);
				painter.drawEllipse(targetRect);
			}

			if (!pApple->m_bIsBad)
			{
				painter.setPen(Qt::white);
				painter.drawText(targetRect, Qt::AlignCenter, QString("%1").arg(pApple->m_cLetter));
			}
		}
	}

	void AppleGameWindow::drawScore(QPainter& painter)
	{
		const int iSuccess = m_pGameLogic->getSuccessCount();
		const int iFailed = m_pGameLogic->getFailedCount();
		const int iTotal = iSuccess + iFailed;
		const int iAccuracy = (iTotal > 0) ? (iSuccess * 100 / iTotal) : 0;

		QString scoretext = QString("成功: %1/%2 失败: %3 准确率:%4%")
			.arg(iSuccess).arg(m_pGameLogic->getTargetScore())
			.arg(iFailed).arg(iAccuracy);

		painter.setPen(Qt::white);
		painter.setFont(QFont("Arial", SCORE_FONT_SIZE));
		painter.drawText(SCORE_X, SCORE_Y, scoretext);

		painter.drawText(width() - LEVEL_X_OFFSET, SCORE_Y, QString("Level: %1").arg(m_pGameLogic->getLevel()));
	}

	void AppleGameWindow::drawBasket(QPainter& painter)
	{
		static constexpr int BASKET_W = 180;
		static constexpr int BASKET_H = 135;

		const float fBasketY = static_cast<float>(height()) - static_cast<float>(BASKET_H);
		const float fHalfW = static_cast<float>(BASKET_W) / HALF_DIVISOR;

		// 1. 先绘制篮内的苹果实体（底层），让苹果被篮框遮住
		const auto* pBasketApple = m_pGameLogic ? m_pGameLogic->getBasketApple() : nullptr;
		if (pBasketApple != nullptr && !m_pixmapAppleSmall.isNull()) {
			static constexpr int IN_BASKET_W = 50;
			static constexpr int IN_BASKET_H = 56;
			static constexpr int IN_BASKET_Y_OFFSET = 38;
			const QRectF inBasketRect(
				m_fBasketCurrentX - static_cast<float>(IN_BASKET_W) / HALF_DIVISOR,
				fBasketY + static_cast<float>(IN_BASKET_Y_OFFSET),
				static_cast<float>(IN_BASKET_W),
				static_cast<float>(IN_BASKET_H));

			QPixmap* pPix = &m_pixmapAppleSmall;
			if (pBasketApple->m_eType == model::AppleType::Normal) {
				pPix = &m_pixmapAppleNormal;
			}
			painter.drawPixmap(inBasketRect.toRect(), *pPix);

			painter.setPen(Qt::white);
			painter.setFont(QFont("Arial", APPLE_FONT_SIZE - 2, QFont::Bold));
			painter.drawText(inBasketRect, Qt::AlignCenter, QString(QChar(pBasketApple->m_cLetter)));
		}

		// 2. 再绘制苹果篮贴图（上层），篮框自然遮挡篮内苹果
		QRectF targetRect(m_fBasketCurrentX - fHalfW, fBasketY, static_cast<float>(BASKET_W), static_cast<float>(BASKET_H));
		if (!m_pixmapAppleBasket.isNull()) { painter.drawPixmap(targetRect.toRect(), m_pixmapAppleBasket); }
		else
		{
			painter.setBrush(Qt::blue);
			painter.drawRect(targetRect);
		}
	}

	void AppleGameWindow::keyPressEvent(QKeyEvent* pEvent)
	{
		// F11 全屏切换在所有状态均可用
		if (pEvent->key() == Qt::Key_F11)
		{
			if (isFullScreen()) { showNormal(); setMinimumSize(WINDOW_WIDTH, WINDOW_HEIGHT); resize(WINDOW_WIDTH, WINDOW_HEIGHT); }
			else { setMinimumSize(0, 0); setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX); showFullScreen(); }
			return;
		}

		if (m_bShowSetupDialog && pEvent->key() == Qt::Key_Escape)
		{
			m_bShowSetupDialog = false;
			CAudioManager::getInstance()->resume(common::SoundType::SoundTypeAppleBg);
			m_pGameLogic->resumeGame();
			update();
			return;
		}

		if (m_pGameLogic->getGameStatus() == model::GameState::StatusConfirmExit)
		{
			if (pEvent->key() == Qt::Key_Escape) { m_pGameLogic->cancelExit(); update(); }
			return;
		}

		if (pEvent->key() == Qt::Key_Escape)
		{
			if (isFullScreen()) { showNormal(); setMinimumSize(WINDOW_WIDTH, WINDOW_HEIGHT); resize(WINDOW_WIDTH, WINDOW_HEIGHT); return; }
			// 非全屏下 Esc 等同点击"退出"按钮，进入二次确认
			m_pGameLogic->requestExit();
			update();
			return;
		}

		const QString strKey = pEvent->text().toUpper();
		if (!strKey.isEmpty()) { m_pGameLogic->checkKey(strKey.at(0).toLatin1()); }
	}

	void AppleGameWindow::initButtons()
	{
		auto loadAndSlice3 = [](const QString& strPath, ImageButton& btn, bool isExitBtn) -> void
			{
				QPixmap fullMap(strPath);
				if (fullMap.isNull()) { return; }
				const int iFrameWidth = fullMap.width() / 3;
				const int iFrameHeight = fullMap.height();
				btn.m_pixNormal = fullMap.copy(0, 0, iFrameWidth, iFrameHeight);
				btn.m_pixHover = fullMap.copy(iFrameWidth, 0, iFrameWidth, iFrameHeight);
				btn.m_pixPressed = isExitBtn ? btn.m_pixHover : fullMap.copy(iFrameWidth * 2, 0, iFrameWidth, iFrameHeight);
			};

		//【修改45：替换全部按键的魔法数字坐标】
		ImageButton btnEnd;
		btnEnd.m_eType = ButtonType::BtnEnd;
		btnEnd.m_rectTarget = RECT_BTN_END;
		loadAndSlice3(":/assets/Common/Images/PUBLIC_END.png", btnEnd, false);

		ImageButton btnSetup;
		btnSetup.m_eType = ButtonType::BtnSetup;
		btnSetup.m_rectTarget = RECT_BTN_SETUP;
		loadAndSlice3(":/assets/Common/Images/PUBLIC_SETUP.png", btnSetup, false);

		ImageButton btnPause;
		btnPause.m_eType = ButtonType::BtnPause;
		btnPause.m_rectTarget = RECT_BTN_PAUSE;
		loadAndSlice3(":/assets/Common/Images/PUBLIC_PAUSE.png", btnPause, false);

		ImageButton btnStart;
		btnStart.m_eType = ButtonType::BtnStart;
		btnStart.m_rectTarget = RECT_BTN_START;
		loadAndSlice3(":/assets/Common/Images/PUBLIC_START.png", btnStart, false);

		ImageButton btnExit;
		btnExit.m_eType = ButtonType::BtnExit;
		btnExit.m_rectTarget = RECT_BTN_EXIT;
		loadAndSlice3(":/assets/Common/Images/PUBLIC_EXIT.png", btnExit, true);

		for (auto* pBtn : { &btnEnd, &btnSetup, &btnPause, &btnStart, &btnExit })
		{
			pBtn->m_eState = ButtonState::Normal;
			m_vecButtons.push_back(*pBtn);
		}
	}

	auto AppleGameWindow::isButtonEnabled(ButtonType eType) const -> bool
	{
		if (m_bShowLevelCompleteDlg) { return (eType == ButtonType::BtnLevelReplay || eType == ButtonType::BtnLevelNext || eType == ButtonType::BtnLevelEnd); }
		if (m_bShowSetupDialog)
		{
			if (m_bShowApplyConfirm) { return (eType == ButtonType::BtnSetupApplyYes || eType == ButtonType::BtnSetupApplyNo); }
			return (eType == ButtonType::BtnSetupCancel || eType == ButtonType::BtnSetupOk || eType == ButtonType::BtnSetupDefault);
		}

		const model::GameState eStatus = m_pGameLogic->getGameStatus();
		if (eStatus == model::GameState::StatusConfirmExit) { return (eType == ButtonType::BtnDlgReplay || eType == ButtonType::BtnDlgExit); }

		switch (eType)
		{
		case ButtonType::BtnStart: return eStatus != model::GameState::StatusRunning;
		case ButtonType::BtnPause:
		case ButtonType::BtnEnd: return eStatus == model::GameState::StatusRunning;
		case ButtonType::BtnSetup:
		case ButtonType::BtnExit: return true;
		default: return false;
		}
	}

	void AppleGameWindow::drawButtons(QPainter& painter)
	{
		auto drawOne = [this, &painter](const ImageButton& btn) {
			if (!isButtonVisible(btn.m_eType)) { return; }

			QPixmap pixToDraw;
			const bool bEnabled = isButtonEnabled(btn.m_eType);

			if (!bEnabled)
			{
				if (btn.m_eType == ButtonType::BtnDlgReplay || btn.m_eType == ButtonType::BtnDlgExit) { return; }
				pixToDraw = btn.m_pixNormal;
				painter.setOpacity(static_cast<qreal>(DISABLED_OPACITY));
			}
			else
			{
				switch (btn.m_eState)
				{
				case ButtonState::Normal: pixToDraw = btn.m_pixNormal; break;
				case ButtonState::Hover: pixToDraw = btn.m_pixHover; break;
				case ButtonState::Pressed: pixToDraw = btn.m_pixPressed; break;
				default: pixToDraw = btn.m_pixNormal; break;
				}
				painter.setOpacity(1.0);
			}

			if (pixToDraw.isNull()) { painter.setBrush(Qt::gray); painter.drawEllipse(btn.m_rectTarget); }
			else { painter.drawPixmap(btn.m_rectTarget.toRect(), pixToDraw); }
		};

		auto isDlgBtn = [](ButtonType t) {
			return t == ButtonType::BtnDlgReplay || t == ButtonType::BtnDlgExit ||
			       t == ButtonType::BtnSetupCancel || t == ButtonType::BtnSetupOk ||
			       t == ButtonType::BtnSetupDefault ||
			       t == ButtonType::BtnSetupApplyYes || t == ButtonType::BtnSetupApplyNo;
		};

		// 第一遍：背景层（场景按钮，非弹窗）
		for (const auto& btn : m_vecButtons)
		{
			if (isDlgBtn(btn.m_eType)) { continue; }
			drawOne(btn);
		}
		painter.setOpacity(1.0);

		// 弹窗层背景
		drawConfirmDialog(painter);
		drawSetupDialog(painter);

		// 第二遍：弹窗按钮（顶层）
		for (const auto& btn : m_vecButtons)
		{
			if (!isDlgBtn(btn.m_eType)) { continue; }
			drawOne(btn);
		}
		painter.setOpacity(1.0);
	}

	auto AppleGameWindow::mouseMoveEvent(QMouseEvent* pEvent) -> void
	{
		const QPointF pos = mapToLogical(pEvent->localPos());
		bool bNeedsUpdate = false;

		if (m_bShowSetupDialog)
		{
			for (auto& slider : m_vecSliders)
			{
				if (slider.m_bIsDragging)
				{
					//【修改46：使用 auto 及更长变量名，补充类型强转防止狭窄转换】
					const auto coordX = static_cast<float>(pos.x());
					const float fRatio = std::clamp<float>((coordX - static_cast<float>(slider.m_rectTrack.x())) / static_cast<float>(slider.m_rectTrack.width()), 0.0F, 1.0F);
					slider.m_iCurrentValue = slider.m_iMinValue + qRound(fRatio * static_cast<float>(slider.m_iMaxValue - slider.m_iMinValue));
					updateSliderHandlePos(slider);
					bNeedsUpdate = true;
				}
				const bool bHover = slider.m_rectHandle.adjusted(-5, -5, 5, 5).contains(pos);
				if (slider.m_bIsHovered != bHover) { slider.m_bIsHovered = bHover; bNeedsUpdate = true; }
			}
			if (bNeedsUpdate) { CAudioManager::getInstance()->play(common::SoundType::SoundTypeGlide); update(); return; }
		}

		for (auto& btn : m_vecButtons)
		{
			if (isButtonVisible(btn.m_eType) && btn.m_eState != ButtonState::Pressed)
			{
				if (btn.m_rectTarget.contains(pos) && isButtonEnabled(btn.m_eType))
				{
					if (btn.m_eState != ButtonState::Hover)
					{
						CAudioManager::getInstance()->play(common::SoundType::SoundTypeAnibtnEnter);
						btn.m_eState = ButtonState::Hover;
						bNeedsUpdate = true;
					}
				}
				else if (btn.m_eState == ButtonState::Hover) { btn.m_eState = ButtonState::Normal; bNeedsUpdate = true; }
			}
		}
		if (bNeedsUpdate) { update(); }
	}

	void AppleGameWindow::mousePressEvent(QMouseEvent* pEvent)
	{
		if (pEvent->button() == Qt::LeftButton)
		{
			const QPointF pos = mapToLogical(pEvent->localPos());
			if (m_bShowSetupDialog && !m_bShowApplyConfirm)
			{
				for (auto& slider : m_vecSliders)
				{
					//【修改47：修复 adjust 强制转换和冗长坐标计算】
					const auto adjust = static_cast<float>(SLIDER_HITBOX_ADJUST);
					if (slider.m_rectHandle.contains(pos) || slider.m_rectTrack.adjusted(0, -adjust, 0, adjust).contains(pos))
					{
						slider.m_bIsDragging = true;
						const auto coordX = static_cast<float>(pos.x());
						const float ratio = std::clamp<float>((coordX - static_cast<float>(slider.m_rectTrack.x())) / static_cast<float>(slider.m_rectTrack.width()), 0.0F, 1.0F);
						slider.m_iCurrentValue = slider.m_iMinValue + qRound(ratio * static_cast<float>(slider.m_iMaxValue - slider.m_iMinValue));
						updateSliderHandlePos(slider);
						update(); return;
					}
				}
			}
			for (auto& btn : m_vecButtons) { if (btn.m_rectTarget.contains(pos) && isButtonEnabled(btn.m_eType)) { btn.m_eState = ButtonState::Pressed; } }
			update();
		}
	}

	void AppleGameWindow::mouseReleaseEvent(QMouseEvent* pEvent)
	{
		if (pEvent->button() == Qt::LeftButton)
		{
			if (m_bShowSetupDialog) { for (auto& slider : m_vecSliders) { slider.m_bIsDragging = false; } }
			const QPointF pos = mapToLogical(pEvent->localPos());
			for (auto& btn : m_vecButtons)
			{
				if (btn.m_eState == ButtonState::Pressed)
				{
					btn.m_eState = btn.m_rectTarget.contains(pos) ? ButtonState::Hover : ButtonState::Normal;
					if (btn.m_rectTarget.contains(pos) && isButtonEnabled(btn.m_eType)) { executeButtonAction(btn.m_eType); }
				}
			}
			update();
		}
	}

	void AppleGameWindow::executeButtonAction(ButtonType eType)
	{
		const bool isAniBtn = (eType == ButtonType::BtnStart || eType == ButtonType::BtnPause || eType == ButtonType::BtnEnd || eType == ButtonType::BtnSetup || eType == ButtonType::BtnExit);
		CAudioManager::getInstance()->play(isAniBtn ? common::SoundType::SoundTypeAnibtnClick : common::SoundType::SoundTypeBtnClick);

		switch (eType)
		{
		case ButtonType::BtnStart:
			if (m_pGameLogic->getGameStatus() == model::GameState::StatusPaused) {
				CAudioManager::getInstance()->resume(common::SoundType::SoundTypeAppleBg);
				m_pGameLogic->resumeGame();
			} else {
				CAudioManager::getInstance()->play(common::SoundType::SoundTypeAppleBg, true);
				m_pGameLogic->startGame();
			}
			this->setFocus(); break;
		case ButtonType::BtnPause:
			CAudioManager::getInstance()->pause(common::SoundType::SoundTypeAppleBg);
			m_pGameLogic->pauseGame(); break;
		case ButtonType::BtnEnd: CAudioManager::getInstance()->stop(common::SoundType::SoundTypeAppleBg); m_pGameLogic->endGame(); break;
		case ButtonType::BtnSetup:
			m_bShowApplyConfirm = false;
			{
				const auto cfg = m_pGameLogic->getConfig();
				m_objConfigSnapshot = cfg;
				m_vecSliders[0].m_iCurrentValue = cfg.iLevel;
				m_vecSliders[1].m_iCurrentValue = cfg.iTargetScore;
				m_vecSliders[2].m_iCurrentValue = cfg.iMaxFails;
				for (auto& slider : m_vecSliders) { updateSliderHandlePos(slider); }
				m_bShowSetupDialog = true;
				CAudioManager::getInstance()->pause(common::SoundType::SoundTypeAppleBg);
				m_pGameLogic->pauseGame();
			} break;
		case ButtonType::BtnSetupCancel:
			m_bShowSetupDialog = false;
			CAudioManager::getInstance()->resume(common::SoundType::SoundTypeAppleBg);
			m_pGameLogic->resumeGame(); this->setFocus(); break;
		case ButtonType::BtnSetupOk:
			if ((m_vecSliders[0].m_iCurrentValue != m_objConfigSnapshot.iLevel) || (m_vecSliders[1].m_iCurrentValue != m_objConfigSnapshot.iTargetScore) || (m_vecSliders[2].m_iCurrentValue != m_objConfigSnapshot.iMaxFails))
			{
				m_bShowApplyConfirm = true;
			}
			else {
				m_bShowSetupDialog = false;
				CAudioManager::getInstance()->resume(common::SoundType::SoundTypeAppleBg);
				m_pGameLogic->resumeGame(); this->setFocus();
			} break;
		case ButtonType::BtnSetupApplyYes:
		{
			common::AppleGameConfig newCfg;
			newCfg.iLevel = m_vecSliders[0].m_iCurrentValue;
			newCfg.iTargetScore = m_vecSliders[1].m_iCurrentValue;
			newCfg.iMaxFails = m_vecSliders[2].m_iCurrentValue;
			m_pGameLogic->setConfig(newCfg);
			CAudioManager::getInstance()->play(common::SoundType::SoundTypeAppleBg, true);
			m_pGameLogic->startGame();
		}
		m_bShowApplyConfirm = m_bShowSetupDialog = false; this->setFocus(); break;
		case ButtonType::BtnSetupApplyNo: m_bShowApplyConfirm = false; break;
		case ButtonType::BtnSetupDefault:
			//【修改48：用常量替代默认滑块恢复值】
			m_vecSliders[0].m_iCurrentValue = DEFAULT_LEVEL; m_vecSliders[1].m_iCurrentValue = DEFAULT_TARGET_SCORE; m_vecSliders[2].m_iCurrentValue = DEFAULT_MAX_FAILS;
			for (auto& slider : m_vecSliders) { updateSliderHandlePos(slider); } break;
		case ButtonType::BtnExit: m_pGameLogic->requestExit(); break;
		case ButtonType::BtnDlgReplay: m_pGameLogic->cancelExit(); this->setFocus(); break;
		case ButtonType::BtnDlgExit:
			CAudioManager::getInstance()->stop(common::SoundType::SoundTypeAppleBg);
			this->close(); break;
		case ButtonType::BtnLevelReplay:
			m_bShowLevelCompleteDlg = false;
			CAudioManager::getInstance()->play(common::SoundType::SoundTypeAppleBg, true);
			m_pGameLogic->startGame(); this->setFocus(); break;
		case ButtonType::BtnLevelNext:
		{
			//【修改49：替换升级逻辑中的魔法上限】
			m_bShowLevelCompleteDlg = false; auto cfg = m_pGameLogic->getConfig();
			cfg.iLevel = std::min(cfg.iLevel + 1, MAX_LEVEL); m_pGameLogic->setConfig(cfg);
			CAudioManager::getInstance()->play(common::SoundType::SoundTypeAppleBg, true);
			m_pGameLogic->startGame();
		} this->setFocus(); break;
		case ButtonType::BtnLevelEnd:
			m_bShowLevelCompleteDlg = false;
			CAudioManager::getInstance()->stop(common::SoundType::SoundTypeAppleBg);
			m_pGameLogic->endGame(); break;
		default: break;
		}
		update();
	}

	void AppleGameWindow::resizeEvent(QResizeEvent* pEvent)
	{
		common::BaseWindow::resizeEvent(pEvent);
		const float fScaleX = static_cast<float>(width()) / DEFAULT_SCALE_W;
		const float fScaleY = static_cast<float>(height()) / DEFAULT_SCALE_H;
		m_fScale = std::min(fScaleX, fScaleY);
		m_fOffsetX = (static_cast<float>(width()) - (DEFAULT_SCALE_W * m_fScale)) / HALF_DIVISOR;
		m_fOffsetY = (static_cast<float>(height()) - (DEFAULT_SCALE_H * m_fScale)) / HALF_DIVISOR;
	}

	void AppleGameWindow::initDialogButtons()
	{
		m_pixmapDlgBg.load(":/assets/Common/Images/MAIN_DLG_BG.png");
		auto sliceDialogBtn = [](const QString& strPath, ImageButton& btn) -> void {
			QPixmap fullMap(strPath); if (fullMap.isNull()) { return; }
			const int iFrameWidth = fullMap.width() / 3;
			btn.m_pixNormal = fullMap.copy(0, 0, iFrameWidth, fullMap.height());
			btn.m_pixHover = fullMap.copy(iFrameWidth, 0, iFrameWidth, fullMap.height());
			btn.m_pixPressed = btn.m_pixHover;
			};

		//【修改50：替代弹窗按钮的魔术字】
		ImageButton btnReplay; btnReplay.m_eType = ButtonType::BtnDlgReplay; btnReplay.m_rectTarget = RECT_DLG_REPLAY;
		sliceDialogBtn(":/assets/Common/Images/MAIN_DLG_REPLAY.png", btnReplay);
		ImageButton btnRealExit; btnRealExit.m_eType = ButtonType::BtnDlgExit; btnRealExit.m_rectTarget = RECT_DLG_EXIT;
		sliceDialogBtn(":/assets/Common/Images/MAIN_DLG_EXIT.png", btnRealExit);

		m_vecButtons.push_back(btnReplay); m_vecButtons.push_back(btnRealExit);
	}

	void AppleGameWindow::drawConfirmDialog(QPainter& painter)
	{
		if (m_pGameLogic->getGameStatus() != model::GameState::StatusConfirmExit) { return; }
		painter.save(); painter.resetTransform(); painter.fillRect(0, 0, width(), height(), QColor(0, 0, 0, DLG_BG_ALPHA)); painter.restore();
		if (!m_pixmapDlgBg.isNull()) { painter.drawPixmap(DLG_X, DLG_Y, DLG_W, DLG_H, m_pixmapDlgBg); }
		// 文本"你确定要退出吗"，与按钮区错开（按钮 Y = DLG_Y + DLG_BTN_Y_OFFSET = +120）
		painter.setPen(Qt::black);
		painter.setFont(QFont("Microsoft YaHei", DLG_SETUP_FONT_SIZE, QFont::Bold));
		painter.drawText(QRect(DLG_X, DLG_Y + SETUP_APPLY_TXT_Y_OFFSET, DLG_W, SETUP_APPLY_TXT_H),
		                 Qt::AlignCenter, tr("你确定要退出吗"));
	}

	void AppleGameWindow::initLevelCompleteButtons()
	{
		auto sliceLevelBtn = [](const QPixmap& src, ImageButton& btn) -> void {
			if (src.isNull()) { return; }
			const int iFrameWidth = 72;
			btn.m_pixNormal = src.copy(0, 0, iFrameWidth, src.height());
			btn.m_pixHover = src.copy(iFrameWidth, 0, iFrameWidth, src.height());
			btn.m_pixPressed = src.copy(iFrameWidth * 2, 0, iFrameWidth, src.height());
			};

		const int dlgX = DLG_X;
		const int btnY = DLG_Y + DLG_BTN_Y_OFFSET;

		//【修改52：常态化过关结算界面按钮坐标】
		ImageButton btnReplay; btnReplay.m_eType = ButtonType::BtnLevelReplay; btnReplay.m_rectTarget = QRectF(static_cast<double>(dlgX) + static_cast<double>(LEVEL_BTN_OFFSET_REPLAY_X), static_cast<double>(btnY) + static_cast<double>(LEVEL_BTN_OFFSET_Y), static_cast<double>(LEVEL_BTN_W), static_cast<double>(LEVEL_BTN_H));
		sliceLevelBtn(m_pixmapLevelReplay, btnReplay);
		ImageButton btnNext; btnNext.m_eType = ButtonType::BtnLevelNext; btnNext.m_rectTarget = QRectF(static_cast<double>(dlgX) + static_cast<double>(LEVEL_BTN_OFFSET_NEXT_X), static_cast<double>(btnY) + static_cast<double>(LEVEL_BTN_OFFSET_Y), static_cast<double>(LEVEL_BTN_W), static_cast<double>(LEVEL_BTN_H));
		sliceLevelBtn(m_pixmapLevelNext, btnNext);
		ImageButton btnEnd; btnEnd.m_eType = ButtonType::BtnLevelEnd; btnEnd.m_rectTarget = QRectF(static_cast<double>(dlgX) + static_cast<double>(LEVEL_BTN_OFFSET_END_X), static_cast<double>(btnY) + static_cast<double>(LEVEL_BTN_OFFSET_Y), static_cast<double>(LEVEL_BTN_W), static_cast<double>(LEVEL_BTN_H));
		sliceLevelBtn(m_pixmapLevelEnd, btnEnd);

		m_vecButtons.push_back(btnReplay); m_vecButtons.push_back(btnNext); m_vecButtons.push_back(btnEnd);
	}

	void AppleGameWindow::drawLevelCompleteDialog(QPainter& painter)
	{
		if (!m_bShowLevelCompleteDlg) { return; }
		//【修改53：替换魔法 Alpha，整理结算坐标数值】
		painter.save(); painter.resetTransform(); painter.fillRect(0, 0, width(), height(), QColor(0, 0, 0, DLG_BG_ALPHA)); painter.restore();
		const int dlgX = DLG_X;
		const int dlgY = DLG_Y;
		if (!m_pixmapLevelBg.isNull()) { painter.drawPixmap(dlgX, dlgY, DLG_W, DLG_H, m_pixmapLevelBg); }
		painter.setPen(Qt::black); painter.setFont(QFont("Microsoft YaHei", DLG_TITLE_FONT_SIZE, QFont::Bold));
		painter.drawText(QRect(dlgX + LEVEL_TITLE_X, dlgY + LEVEL_TITLE_Y, LEVEL_TITLE_W, LEVEL_TITLE_H), Qt::AlignCenter, tr("恭喜，您通过了！"));
		painter.setFont(QFont("Microsoft YaHei", SLIDER_FONT_SIZE, QFont::Normal));
		const QString strStats = QString(tr("当前等级：%1    最终得分：%2")).arg(m_pGameLogic->getLevel() - 1).arg(m_pGameLogic->getSuccessCount());
		painter.drawText(QRect(dlgX + LEVEL_STATS_X, dlgY + LEVEL_STATS_Y, LEVEL_STATS_W, LEVEL_STATS_H), Qt::AlignCenter, strStats);
	}

	void AppleGameWindow::initSetupButtons()
	{
		auto sliceSetupBtn = [](const QString& strPath, ImageButton& btn) -> void {
			QPixmap fullMap(strPath); if (fullMap.isNull()) { return; }
			const int iFrameWidth = fullMap.width() / 3;
			btn.m_pixNormal = fullMap.copy(0, 0, iFrameWidth, fullMap.height());
			btn.m_pixHover = btn.m_pixPressed = fullMap.copy(iFrameWidth, 0, iFrameWidth, fullMap.height());
			};

		//【修改54：常量化设置页面按钮绘制参数】
		ImageButton btnCancel; btnCancel.m_eType = ButtonType::BtnSetupCancel; btnCancel.m_rectTarget = RECT_SETUP_CANCEL;
		sliceSetupBtn(":/assets/Common/Images/CANCEL.png", btnCancel);
		ImageButton btnOk; btnOk.m_eType = ButtonType::BtnSetupOk; btnOk.m_rectTarget = RECT_SETUP_OK;
		sliceSetupBtn(":/assets/Common/Images/OK.png", btnOk);
		ImageButton btnDefault; btnDefault.m_eType = ButtonType::BtnSetupDefault; btnDefault.m_rectTarget = RECT_SETUP_DEFAULT;
		sliceSetupBtn(":/assets/Common/Images/DEFAULT.png", btnDefault);
		ImageButton btnYes; btnYes.m_eType = ButtonType::BtnSetupApplyYes; btnYes.m_rectTarget = RECT_SETUP_YES;
		sliceSetupBtn(":/assets/Common/Images/YES.png", btnYes);
		ImageButton btnNo; btnNo.m_eType = ButtonType::BtnSetupApplyNo; btnNo.m_rectTarget = RECT_SETUP_NO;
		sliceSetupBtn(":/assets/Common/Images/NO.png", btnNo);

		for (const auto& btn : { btnCancel, btnOk, btnDefault, btnYes, btnNo }) { m_vecButtons.push_back(btn); }
	}

	void AppleGameWindow::drawSetupDialog(QPainter& painter)
	{
		if (!m_bShowSetupDialog) { return; }
		//【修改55：提取半透明度和背景区域尺寸作为全局字面常量】
		painter.save(); painter.resetTransform(); painter.fillRect(0, 0, width(), height(), QColor(0, 0, 0, SETUP_BG_ALPHA)); painter.restore();
		if (m_bShowApplyConfirm)
		{
			if (!m_pixmapDlgBg.isNull()) { painter.drawPixmap(DLG_X, DLG_Y, DLG_W, DLG_H, m_pixmapDlgBg); }
			painter.setPen(Qt::black); painter.setFont(QFont("Microsoft YaHei", DLG_SETUP_FONT_SIZE, QFont::Bold));
			painter.drawText(QRect(DLG_X, DLG_Y + SETUP_APPLY_TXT_Y_OFFSET, DLG_W, SETUP_APPLY_TXT_H), Qt::AlignCenter, tr("设置改变，立即生效吗"));
		}
		else
		{
			if (!m_pixmapSetupBg.isNull()) { painter.drawPixmap(SETUP_BG_X, SETUP_BG_Y, SETUP_BG_W, SETUP_BG_H, m_pixmapSetupBg); }
			drawSliders(painter);
		}
	}

	auto AppleGameWindow::mapToLogical(const QPointF& physicalPos) const -> QPointF
	{
		//【修改56：修复 auto 和变量命名长度警告】
		const auto coordX = static_cast<float>(physicalPos.x());
		const auto coordY = static_cast<float>(physicalPos.y());
		const float logicX = (coordX - m_fOffsetX) / m_fScale;
		const float logicY = (coordY - m_fOffsetY) / m_fScale;
		return QPointF{ static_cast<double>(logicX), static_cast<double>(logicY) };
	}

	void AppleGameWindow::initSliders()
	{
		m_vecSliders.clear();
		const int trackX = 360;
		const int trackWidth = 200;

		//【修改57：采用结构体解偶易错形参】
		auto createSlider = [&](const QString& label, const SliderConfig& conf) -> void {
			CustomSlider slider; slider.m_fTextY = static_cast<float>(conf.yPos) - SLIDER_TEXT_Y_OFFSET; slider.m_strLabel = label;
			slider.m_rectTrack = QRectF(static_cast<double>(trackX), static_cast<double>(conf.yPos), static_cast<double>(trackWidth), static_cast<double>(SLIDER_TRACK_HEIGHT));
			slider.m_rectHandle = QRectF(static_cast<double>(SLIDER_HANDLE_X), static_cast<double>(static_cast<float>(conf.yPos) - SLIDER_HANDLE_Y_OFFSET), static_cast<double>(SLIDER_HANDLE_W), static_cast<double>(SLIDER_HANDLE_H));
			slider.m_iMinValue = conf.minV; slider.m_iMaxValue = conf.maxV; slider.m_iCurrentValue = conf.defaultV;
			slider.m_bIsDragging = slider.m_bIsHovered = false; updateSliderHandlePos(slider);
			m_vecSliders.push_back(slider);
			};

		const auto cfg = m_pGameLogic->getConfig();
		createSlider(tr("游戏等级："), SliderConfig{ SLIDER_LEVEL_Y, 0, SLIDER_LEVEL_MAX, cfg.iLevel });
		createSlider(tr("过关苹果数量："), SliderConfig{ SLIDER_SCORE_Y, DEFAULT_TARGET_SCORE, SLIDER_SCORE_MAX, cfg.iTargetScore });
		createSlider(tr("失败苹果数量："), SliderConfig{ SLIDER_FAILS_Y, SLIDER_FAILS_MIN, SLIDER_FAILS_MAX, cfg.iMaxFails });
	}

	void AppleGameWindow::updateSliderHandlePos(CustomSlider& slider)
	{
		//【修改58：补充 auto 和 static】
		const auto fVal = static_cast<float>(slider.m_iCurrentValue - slider.m_iMinValue);
		const auto fRange = static_cast<float>(slider.m_iMaxValue - slider.m_iMinValue);
		const float ratio = fVal / fRange;
		const float centerX = static_cast<float>(slider.m_rectTrack.x()) + (ratio * static_cast<float>(slider.m_rectTrack.width()));
		slider.m_rectHandle.moveLeft(static_cast<double>(centerX - (static_cast<float>(slider.m_rectHandle.width()) / HALF_DIVISOR)));
	}

	void AppleGameWindow::drawSliders(QPainter& painter)
	{
		painter.setFont(QFont("Microsoft YaHei", SLIDER_FONT_SIZE, QFont::Bold));
		for (const auto& slider : m_vecSliders)
		{
			//【修改59：常量化滑块文本绘制数值和颜色魔术字】
			painter.setPen(Qt::black); painter.drawText(QRectF(static_cast<double>(SLIDER_DRAW_LABEL_X_OFFSET), static_cast<double>(slider.m_rectTrack.y() - static_cast<double>(SLIDER_TEXT_Y_OFFSET)), static_cast<double>(SLIDER_DRAW_LABEL_W), static_cast<double>(SLIDER_DRAW_LABEL_H)), Qt::AlignRight | Qt::AlignVCenter, slider.m_strLabel);
			painter.setPen(QColor(COLOR_GREEN_R, COLOR_GREEN_G, COLOR_GREEN_B)); painter.drawText(QRectF(static_cast<double>(slider.m_rectTrack.right() + static_cast<double>(SLIDER_DRAW_VAL_X_OFFSET)), static_cast<double>(slider.m_rectTrack.y() - static_cast<double>(SLIDER_TEXT_Y_OFFSET)), static_cast<double>(SLIDER_DRAW_VAL_W), static_cast<double>(SLIDER_DRAW_LABEL_H)), Qt::AlignLeft | Qt::AlignVCenter, QString::number(slider.m_iCurrentValue));
			if (!m_pixmapSliderBg.isNull()) { painter.drawPixmap(slider.m_rectTrack.toRect(), m_pixmapSliderBg); }
			const QPixmap& pix = (slider.m_bIsDragging || slider.m_bIsHovered) ? m_pixmapSliderHandleHover : m_pixmapSliderHandleNormal;
			if (!pix.isNull()) { painter.drawPixmap(slider.m_rectHandle.toRect(), pix); }
		}
	}

	auto AppleGameWindow::isButtonVisible(ButtonType eType) const -> bool
	{
		if (m_bShowLevelCompleteDlg) { return (eType == ButtonType::BtnLevelReplay || eType == ButtonType::BtnLevelNext || eType == ButtonType::BtnLevelEnd); }
		const bool bGameButton = (eType == ButtonType::BtnStart || eType == ButtonType::BtnPause || eType == ButtonType::BtnEnd || eType == ButtonType::BtnSetup || eType == ButtonType::BtnExit);
		const bool bSetupBtn = (m_bShowApplyConfirm
			? (eType == ButtonType::BtnSetupApplyYes || eType == ButtonType::BtnSetupApplyNo)
			: (eType == ButtonType::BtnSetupCancel || eType == ButtonType::BtnSetupOk || eType == ButtonType::BtnSetupDefault));
		if (m_pGameLogic->getGameStatus() == model::GameState::StatusConfirmExit) { return (eType == ButtonType::BtnDlgReplay || eType == ButtonType::BtnDlgExit || bGameButton); }
		if (m_bShowSetupDialog)
		{
			return bGameButton || bSetupBtn;
		}
		return bGameButton;
	}
}
