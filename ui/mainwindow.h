/* ----------------------------------------------
//		文件名：		mainwindow.h
//		创建者：		ouxinyu
//		创建时间：	2026-4-7
//		功能描述：	游戏启动主窗口
// ----------------------------------------------*/

#ifndef TYPEGAME_MAINWINDOW_H
#define TYPEGAME_MAINWINDOW_H

#include "../common/basewindow.h"
#include <QPushButton>

namespace ui {

	class MainWindow : public common::BaseWindow{
			Q_OBJECT

	public:
		explicit MainWindow(QWidget* parent=nullptr);
		~MainWindow() override = default;

		void onAppleGameBtnClicked();

	private:
		void setupUI();

		static constexpr int s_iDefaultWidth = 800;
		static constexpr int s_iDefaultHeight = 600;
		static constexpr int s_iTitleFontSize = 24;
		static constexpr int s_iLayoutSpacing = 50;
		static constexpr int s_iButtonMinHeight = 50;

		// Qt 的控件指针
		QPushButton* m_btnAppleGame{ nullptr };
		QPushButton* m_btnSpaceGame{ nullptr };
		QPushButton* m_btnExit{ nullptr };
	};
}
#endif //TYPEGAME_MAINWINDOW_H