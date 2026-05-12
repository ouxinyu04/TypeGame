/* ----------------------------------------------
//		文件名：		applegamewindow.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-9
//		功能描述：	苹果游戏界面
// ----------------------------------------------*/

#ifndef TYPEGAME_APPLEGAMEMAINWINDOW_H
#define TYPEGAME_APPLEGAMEMAINWINDOW_H

#include <QWidget>
#include <QTimerEvent>
#include <QPaintEvent>
#include <QKeyEvent>
#include <memory>
#include <cstdint>
#include "../games/applegame.h"
#include "../common/timer.h"
#include "../common/basewindow.h"

namespace ui
{
	//【修改40：在命名空间中统一定义篮子默认初始 X 坐标】
	constexpr float DEFAULT_BASKET_POS_X = 700.0F;

	enum class ButtonType : std::uint8_t
	{
		BtnStart,
		BtnPause,
		BtnEnd,
		BtnSetup,
		BtnExit,
		BtnDlgReplay,
		BtnDlgExit,
		BtnLevelReplay,
		BtnLevelNext,
		BtnLevelEnd,
		BtnSetupCancel,
		BtnSetupOk,
		BtnSetupDefault,
		BtnSetupApplyYes,
		BtnSetupApplyNo
	};

	enum class ButtonState : std::uint8_t
	{
		Normal,
		Hover,
		Pressed,
		Disabled
	};

	struct ImageButton
	{
		ButtonType m_eType;
		QPixmap m_pixNormal;
		QPixmap m_pixHover;
		QPixmap m_pixPressed;
		QRectF m_rectTarget;
		ButtonState m_eState;
	};

	struct CustomSlider
	{
		QString m_strLabel;	 // 名称文本
		QRectF m_rectTrack;	 // 轨道区域 (用 1x4 贴图拉伸)
		QRectF m_rectHandle; // 滑块实体区域 (11x23)
		int m_iMinValue;
		int m_iMaxValue;
		int m_iCurrentValue;
		float m_fTextY;
		bool m_bIsDragging;
		bool m_bIsHovered;
	};

	class AppleGameWindow : public common::BaseWindow
	{
		Q_OBJECT

	public:
		explicit AppleGameWindow(QWidget* pParent = nullptr);
		~AppleGameWindow() override;

		AppleGameWindow(const AppleGameWindow&) = delete;
		auto operator=(const AppleGameWindow&) -> AppleGameWindow & = delete;

	protected:
		auto paintEvent(QPaintEvent* pEvent) -> void override;
		auto timerEvent(QTimerEvent* pEvent) -> void override;
		auto keyPressEvent(QKeyEvent* pEvent) -> void override;
		auto mouseMoveEvent(QMouseEvent* pEvent) -> void override;
		auto mousePressEvent(QMouseEvent* pEvent) -> void override;
		auto mouseReleaseEvent(QMouseEvent* pEvent) -> void override;
		auto resizeEvent(QResizeEvent* pEvent) -> void override;

	private:
		auto drawApples(QPainter& painter) -> void;
		auto drawScore(QPainter& painter) -> void;
		auto drawBasket(QPainter& painter) -> void;
		auto drawButtons(QPainter& painter) -> void;
		auto drawConfirmDialog(QPainter& painter) -> void;
		auto initButtons() -> void;
		auto executeButtonAction(ButtonType eType) -> void;
		[[nodiscard]] auto isButtonEnabled(ButtonType eType) const -> bool;
		auto initDialogButtons() -> void;
		auto initSetupButtons() -> void;
		auto initLevelCompleteButtons() -> void;
		auto drawSetupDialog(QPainter& painter) -> void;
		auto drawLevelCompleteDialog(QPainter& painter) -> void;
		auto initSliders() -> void;
		auto drawSliders(QPainter& painter) -> void;

		//【修改41：修复 readability-convert-member-functions-to-static 警告，标为静态方法】
		static auto updateSliderHandlePos(CustomSlider& slider) -> void;
		[[nodiscard]] auto isButtonVisible(ButtonType eType) const -> bool;

		[[nodiscard]] auto mapToLogical(const QPointF& physicalPos) const -> QPointF;

		std::unique_ptr<games::AppleGame> m_pGameLogic;
		std::vector<ImageButton> m_vecButtons;
		std::vector<CustomSlider> m_vecSliders;

		int m_iTimerId{ 0 };

		//【修改42：修复头文件声明中的浮点数魔术字】
		float m_fBasketCurrentX{ DEFAULT_BASKET_POS_X };
		float m_fScale{ 1.0F };
		float m_fOffsetX{ 0.0F };
		float m_fOffsetY{ 0.0F };
		common::GameTimer m_objGameTimer;
		common::AppleGameConfig m_objConfigSnapshot;
		bool m_bShowSetupDialog{ false };
		bool m_bShowApplyConfirm{ false };
		bool m_bShowLevelCompleteDlg{ false };

		QPixmap m_pixmapBg;
		QPixmap m_pixmapAppleNormal;
		QPixmap m_pixmapAppleSmall;
		QPixmap m_pixmapAppleBad;
		QPixmap m_pixmapAppleBasket;
		QPixmap m_pixmapDlgBg;
		QPixmap m_pixmapLevelBg;
		QPixmap m_pixmapLevelReplay;
		QPixmap m_pixmapLevelNext;
		QPixmap m_pixmapLevelEnd;
		QPixmap m_pixmapSetupBg;
		QPixmap m_pixmapSliderBg;
		QPixmap m_pixmapSliderHandleNormal;
		QPixmap m_pixmapSliderHandleHover;
	};
}

#endif //TYPEGAME_APPLEGAMEMAINWINDOW_H