/* ----------------------------------------------
//		文件名：		basewindow.cpp
//		创建者：		ouxinyu
//		创建时间：	2026-4-7
//		功能描述：	窗口的通用属性
// ----------------------------------------------*/
#include <QApplication>
#include <QSoundEffect>
#include <QUrl>
#include "basewindow.h"
#include "audiomanager.h"
#include "logmanager.h"


namespace common {
	BaseWindow::BaseWindow(QWidget* parent) : QWidget(parent)
	{
		CLogManager::getInstance()->log("BaseWindow: Application window initialized.");
	}

	void BaseWindow::initWindow(const QString& title, const QSize& size) {
		m_iWindowWidth = size.width();
		m_iWindowHeight = size.height();

		this->setWindowTitle(title);
		this->setFixedSize(size);
	}

	void BaseWindow::playButtonClick(ButtonSoundType eType) {
		static QSoundEffect* testSound = nullptr;
		if (testSound == nullptr) {
			testSound = new QSoundEffect(qApp);
			testSound->setSource(QUrl("qrc:/assets/Common/Sounds/BTN_CLICK.wav"));
			testSound->setVolume(1.0F);
		}
		testSound->play();
	}

	void BaseWindow::playButtonHover(ButtonSoundType eType) {
		if (eType == ButtonSoundType::Animated) {
			CAudioManager::getInstance()->play(common::SoundType::SoundTypeAnibtnEnter);
		}
		else if (eType == ButtonSoundType::GameSelect) {
			CAudioManager::getInstance()->play(common::SoundType::SoundTypeType);
		}
	}
}