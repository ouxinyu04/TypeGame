/* ----------------------------------------------
//		文件名：		spacegamewindow.h
//		创建者：		ouxinyu
//		创建时间：	2026-5-12
//		功能描述：	太空大战游戏界面（含场景状态机）
// ----------------------------------------------*/

#ifndef TYPEGAME_SPACEGAMEWINDOW_H
#define TYPEGAME_SPACEGAMEWINDOW_H

#include <QWidget>
#include <QTimerEvent>
#include <QPaintEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QInputDialog>
#include <memory>
#include <cstdint>
#include "../games/spacegame.h"
#include "../common/timer.h"
#include "../common/basewindow.h"
#include "../common/wordprovider.h"
#include "../common/spacehighscorestore.h"

namespace ui {
	// 场景状态机
	enum class SpaceScene : std::uint8_t {
		MainMenu,   // 首界面
		Playing,    // 游戏中
		HighScore,  // 高分榜
		GameOver    // 结束
	};

	enum class SpaceButtonType : std::uint8_t {
		BtnStart,
		BtnPause,
		BtnEnd,
		BtnSetup,
		BtnExit,
		BtnDlgReplay,
		BtnDlgExit,
		BtnSetupCancel,
		BtnSetupOk,
		BtnSetupDefault,
		BtnSetupApplyYes,
		BtnSetupApplyNo,
		// 主界面 Space 风格按钮
		BtnMainStart,
		BtnMainHighScore,
		BtnMainOptions,
		BtnMainReturn
	};

	enum class SpaceButtonState : std::uint8_t {
		Normal,
		Hover,
		Pressed,
		Disabled
	};

	struct SpaceImageButton {
		SpaceButtonType m_eType;
		QPixmap m_pixNormal;
		QPixmap m_pixHover;
		QPixmap m_pixPressed;
		QRectF m_rectTarget;
		SpaceButtonState m_eState{SpaceButtonState::Normal};
	};

	struct SpaceSlider {
		QString m_strLabel;
		QRectF m_rectTrack;
		QRectF m_rectHandle;
		int m_iMinValue;
		int m_iMaxValue;
		int m_iCurrentValue;
		float m_fTextY;
		bool m_bIsDragging{false};
		bool m_bIsHovered{false};
	};

	struct SpaceCheckBox {
		QString m_strLabel;
		QRectF m_rectBox;
		bool m_bChecked{false};
		bool m_bHovered{false};
		bool m_bPressed{false};
	};

	struct StarParticle {
		float m_fPosX;
		float m_fPosY;
		float m_fSpeedY;
		float m_fAlpha;
	};

	class SpaceGameWindow : public common::BaseWindow {
		Q_OBJECT

	public:
		explicit SpaceGameWindow(QWidget* pParent = nullptr);
		~SpaceGameWindow() override;

		SpaceGameWindow(const SpaceGameWindow&) = delete;
		auto operator=(const SpaceGameWindow&) -> SpaceGameWindow& = delete;

	protected:
		auto paintEvent(QPaintEvent* pEvent) -> void override;
		auto timerEvent(QTimerEvent* pEvent) -> void override;
		auto keyPressEvent(QKeyEvent* pEvent) -> void override;
		auto mouseMoveEvent(QMouseEvent* pEvent) -> void override;
		auto mousePressEvent(QMouseEvent* pEvent) -> void override;
		auto mouseReleaseEvent(QMouseEvent* pEvent) -> void override;
		auto resizeEvent(QResizeEvent* pEvent) -> void override;

	private:
		// 场景绘制
		auto drawMainMenu(QPainter& painter) -> void;
		auto drawHighScoreScene(QPainter& painter) -> void;
		auto drawGameOverScene(QPainter& painter) -> void;
		auto drawStarField(QPainter& painter) -> void;

		// 游戏绘制
		auto drawEnemies(QPainter& painter) -> void;
		auto drawBullets(QPainter& painter) -> void;
		auto drawPlayer(QPainter& painter) -> void;
		auto drawHud(QPainter& painter) -> void;
		auto drawExplosions(QPainter& painter) -> void;
		auto drawRewards(QPainter& painter) -> void;
		auto drawMeteors(QPainter& painter) -> void;

		// UI 控件绘制
		auto drawButtons(QPainter& painter) -> void;
		auto drawConfirmDialog(QPainter& painter) -> void;
		auto drawSetupDialog(QPainter& painter) -> void;
		auto drawSliders(QPainter& painter) -> void;
		auto drawCheckBox(QPainter& painter) -> void;

		// UI 初始化
		auto initButtons() -> void;
		auto initMainMenuButtons() -> void;
		auto initDialogButtons() -> void;
		auto initSetupButtons() -> void;
		auto initSliders() -> void;
		auto initMainMenuRects() -> void;
		auto initSpriteFrames() -> void;
		auto initStars() -> void;

		// 按场景延迟加载资源
		auto ensureMainMenuAssetsLoaded() -> void;
		auto ensureDialogAssetsLoaded() -> void;
		auto ensureSetupAssetsLoaded() -> void;
		auto ensureHighScoreAssetsLoaded() -> void;
		auto ensurePlayingAssetsLoaded() -> void;
		bool m_bMainMenuAssetsLoaded{false};
		bool m_bDialogAssetsLoaded{false};
		bool m_bSetupAssetsLoaded{false};
		bool m_bHighScoreAssetsLoaded{false};
		bool m_bPlayingAssetsLoaded{false};

		// UI 事件处理
		auto executeButtonAction(SpaceButtonType eType) -> void;
		[[nodiscard]] auto isButtonEnabled(SpaceButtonType eType) const -> bool;
		[[nodiscard]] auto isButtonVisible(SpaceButtonType eType) const -> bool;
		[[nodiscard]] auto mapToLogical(const QPointF& physicalPos) const -> QPointF;
		static auto updateSliderHandlePos(SpaceSlider& slider) -> void;

		// 异步奖励词请求
		auto requestRewardWordFromApi() -> void;

		// 场景流程
		auto goToMainMenu() -> void;
		auto suspendToMainMenu() -> void;
		auto resumeFromMainMenu() -> void;
		auto clearSuspendSession() -> void;
		auto updateMainButtonAppearance() -> void;
		auto handleGameOverTriggered() -> void;
		auto showSettingsPanel() -> void;
		auto stopSpaceBackgroundMusic() -> void;
		auto resetIdleTimer() -> void;

		// 场景
		SpaceScene m_eCurrentScene{SpaceScene::MainMenu};

		// 游戏逻辑
		std::unique_ptr<games::SpaceGame> m_pGameLogic;
		common::GameTimer m_objGameTimer;
		common::AsyncApiWordProvider* m_pAsyncWordProvider{ nullptr };
		int m_iTimerId{0};
		QTimer* m_pIdlePreloadTimer{ nullptr };  // 用户空闲预加载触发器

		// UI 控件数据
		std::vector<SpaceImageButton> m_vecButtons;
		std::vector<SpaceSlider> m_vecSliders;
		SpaceCheckBox m_objRewardCheckBox;

		// 主界面按钮区域（逻辑坐标 800x600）
		QRectF m_rectBtnStart;
		QRectF m_rectBtnHighScore;
		QRectF m_rectBtnOptions;
		QRectF m_rectBtnExit;
		static constexpr int MAINMENU_BTN_W = 300;
		static constexpr int MAINMENU_BTN_H = 50;

		// 缩放
		float m_fScale{1.0F};
		float m_fOffsetX{0.0F};
		float m_fOffsetY{0.0F};

		// 设置面板状态
		common::SpaceGameConfig m_objConfigSnapshot;
		bool m_bShowSetupDialog{false};
		bool m_bShowApplyConfirm{false};

		// 可恢复局面标记（Esc 暂停回主菜单时置 true，GameOver/明确新局时清除）
		bool m_bCanResumeGameFromMenu{false};

		// 主界面退出确认弹窗标记（仿拯救苹果的退出确认机制）
		bool m_bMainMenuExitConfirm{false};

		// 主界面按钮动态切换贴图：返回按钮三态（SPACE_RETURN.png）
		QPixmap m_pixMainReturnNormal;
		QPixmap m_pixMainReturnHover;
		QPixmap m_pixMainReturnPressed;

		// 公共贴图（设置面板、弹窗等）
		QPixmap m_pixmapSetupBg;
		QPixmap m_pixmapDlgBg;
		QPixmap m_pixmapSliderBg;
		QPixmap m_pixmapSliderHandleNormal;
		QPixmap m_pixmapSliderHandleHover;

		// ---- Space 主题资源 ----
		// 背景
		QPixmap m_pixMainMenuBg;
		QPixmap m_pixHighScoreBg;
		QPixmap m_pixSpaceBg;
		QPixmap m_pixSpaceStars;
		float m_fBgScrollY{0.0F};

		// 星星粒子
		std::vector<StarParticle> m_vecStars;
		static constexpr int STAR_COUNT = 120;
		static constexpr float STAR_MIN_SPEED = 15.0F;
		static constexpr float STAR_MAX_SPEED = 75.0F;

		// 精灵动画帧索引与计时
		int m_iPlayerAnimFrame{0};
		int m_iEnemyAnimFrame{0};
		int m_iMeteorAnimFrame{0};
		int m_iPlayerAnimTimer{0};
		int m_iEnemyAnimTimer{0};
		int m_iMeteorAnimTimer{0};
		static constexpr int SPRITE_FRAME_INTERVAL_MS = 80;

		// 精灵图
		QPixmap m_pixPlayerShipSheet;
		QPixmap m_pixEnemySheet;
		QPixmap m_pixMeteorSheet;
		QPixmap m_pixBomb;
		QPixmap m_pixExplosionSheet;
		QPixmap m_pixCheckBoxSheet;
		QPixmap m_pixCaptionBack;

		// HUD 贴图
		QPixmap m_pixLabelScore;
		QPixmap m_pixLabelLife;
		QPixmap m_pixLifeBarBg;
		QPixmap m_pixLifeOver;
		QPixmap m_pixLabelTime;

		// 精灵帧源矩形（预计算）
		std::vector<QRect> m_vecPlayerFrames;
		std::vector<QRect> m_vecEnemyFrames;
		std::vector<QRect> m_vecMeteorFrames;
		std::vector<QRect> m_vecExplosionFrames;

		// 绘制尺寸（对齐精灵图实际帧大小）
		static constexpr int PLAYER_DRAW_W = 70;
		static constexpr int PLAYER_DRAW_H = 59;
		static constexpr int ENEMY_DRAW_W = 65;
		static constexpr int ENEMY_DRAW_H = 55;
		static constexpr int METEOR_DRAW_W = 75;
		static constexpr int METEOR_DRAW_H = 65;
		static constexpr int BOMB_DRAW_W = 12;
		static constexpr int BOMB_DRAW_H = 12;
		static constexpr int EXPLOSION_DRAW_W = 120;
		static constexpr int EXPLOSION_DRAW_H = 113;
		static constexpr int CAPTION_BACK_W = 40;
		static constexpr int CAPTION_BACK_H = 31;
		// 字母背景板 + 字母 整体 Y 偏移（负值上移，正值下移）
		static constexpr int CAPTION_Y_OFFSET = -8;

		// 生命槽布局
		static constexpr int LIFE_BAR_X = 230;
		static constexpr int LIFE_BAR_Y = 10;
		static constexpr int LIFE_BAR_W = 181;
		static constexpr int LIFE_BAR_H = 22;
		static constexpr int HUD_LABEL_H = 20;
		static constexpr int HUD_Y_BASE = 12;
	};

}

#endif //TYPEGAME_SPACEGAMEWINDOW_H
