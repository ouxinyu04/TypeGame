/* ----------------------------------------------
//		�ļ�����		mainwindow.h
//		�����ߣ�		ouxinyu
//		����ʱ�䣺	2026-4-7
//		����������	��Ϸ����������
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
		void onSpaceGameBtnClicked();

	private:
		void setupUI();

		static constexpr int s_iDefaultWidth = 800;
		static constexpr int s_iDefaultHeight = 600;
		static constexpr int s_iTitleFontSize = 24;
		static constexpr int s_iLayoutSpacing = 50;
		static constexpr int s_iButtonMinHeight = 50;

		// Qt �Ŀؼ�ָ��
		QPushButton* m_btnAppleGame{ nullptr };
		QPushButton* m_btnSpaceGame{ nullptr };
		QPushButton* m_btnExit{ nullptr };
	};
}
#endif //TYPEGAME_MAINWINDOW_H