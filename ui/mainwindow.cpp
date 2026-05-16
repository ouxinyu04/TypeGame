/* ----------------------------------------------
//		文件名：		mainWindow.cpp
//		创建者：		ouxinyu
//		创建时间：	2026-4-7
//		功能描述：	游戏启动主窗口
// ----------------------------------------------*/

#include "mainwindow.h"
#include "applegamewindow.h"
#include "spacegamewindow.h"
#include <QVBoxLayout> 
#include <QLabel>
#include <QFont>

#pragma execution_character_set("utf-8") 

namespace ui {
	MainWindow::MainWindow(QWidget* parent)
		:common::BaseWindow(parent)
	{
        initWindow("TypeGame - Main Menu", QSize(s_iDefaultWidth, s_iDefaultHeight));
        setupUI();
	}

    void MainWindow::setupUI() {
        // 创建一个垂直布局
        auto* mainLayout = new QVBoxLayout(this);

        // 创建大标题
        auto* titleLabel = new QLabel(tr("打字通游戏合集"), this);
        QFont titleFont("Microsoft YaHei", s_iTitleFontSize, QFont::Bold);
        titleLabel->setFont(titleFont);
        titleLabel->setAlignment(Qt::AlignCenter);

        // 创建按钮
        m_btnAppleGame = new QPushButton(tr("1. 拯救苹果"), this);
        m_btnSpaceGame = new QPushButton(tr("2. 太空大战"), this);
        m_btnExit = new QPushButton(tr("3. 退出游戏"), this);

        // 设置按钮的大小策略
        m_btnAppleGame->setMinimumHeight(s_iButtonMinHeight);
        m_btnSpaceGame->setMinimumHeight(s_iButtonMinHeight);
        m_btnExit->setMinimumHeight(s_iButtonMinHeight);

        // 把部件加入布局（加入弹簧让控件居中好看点）
        mainLayout->addStretch();
        mainLayout->addWidget(titleLabel);
        mainLayout->addSpacing(s_iLayoutSpacing);
        mainLayout->addWidget(m_btnAppleGame);
        mainLayout->addWidget(m_btnSpaceGame);
        mainLayout->addWidget(m_btnExit);
        mainLayout->addStretch();

        // 当玩家点击苹果游戏按钮时，触发一个 Lambda 匿名函数，把状态改成选了苹果，并关闭窗口
        connect(m_btnAppleGame, &QPushButton::clicked, this, [this]() -> void {
            this->onAppleGameBtnClicked();
            });

        connect(m_btnSpaceGame, &QPushButton::clicked, this, [this]() -> void {
            this->onSpaceGameBtnClicked();
            });

        connect(m_btnExit, &QPushButton::clicked, this, [this]() -> void {
            this->close();
            });
    }

    void MainWindow::onAppleGameBtnClicked() {
        auto* pAppleWin = new ui::AppleGameWindow(); // 实际项目中建议管理好内存
        pAppleWin->setAttribute(Qt::WA_DeleteOnClose);
        pAppleWin->show();
        this->close(); // 隐藏主菜单
    }

    void MainWindow::onSpaceGameBtnClicked() {
        auto* pSpaceWin = new ui::SpaceGameWindow();
        pSpaceWin->setAttribute(Qt::WA_DeleteOnClose);
        pSpaceWin->show();
        this->close();
    }
}