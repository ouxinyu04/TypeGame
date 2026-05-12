/* ----------------------------------------------
//		文件名：		basewindow.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-7
//		功能描述：	窗口的通用属性
// ----------------------------------------------*/

#ifndef  TYPEGAME_BASEWINDOW_H
#define  TYPEGAME_BASEWINDOW_H

#include <QWidget>
#include <QString>
#include <QSize> 
#include <cstdint>

namespace common {
	enum class ButtonSoundType :std::uint8_t{
		Normal,         // 普通按钮
		Animated,       // 动画按钮
		GameSelect      // 游戏选择按钮
	};

	class BaseWindow : public QWidget {
		Q_OBJECT

	public:
		static constexpr int DEFAULT_WIDTH = 800;
		static constexpr int DEFAULT_HEIGHT = 600;

		explicit BaseWindow(QWidget* parent = nullptr);
		~BaseWindow() override= default;

		BaseWindow(const BaseWindow&) = delete;
		auto operator=(const BaseWindow&) ->BaseWindow& = delete;

	protected:
		void initWindow(const QString& title, const QSize& size);

		void initWindow(const QString& title, int width, int height) 
		{ 
			initWindow(title, QSize(width, height));
		}

		static void playButtonClick(ButtonSoundType eType = ButtonSoundType::Normal);
		static void playButtonHover(ButtonSoundType eType = ButtonSoundType::Normal);

		int m_iWindowWidth{ DEFAULT_WIDTH };
		int m_iWindowHeight{ DEFAULT_HEIGHT };
	};
}
#endif //TYPEGAME_BASEWINDOW_H