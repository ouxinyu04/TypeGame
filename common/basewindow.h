/* ----------------------------------------------
//		�ļ�����		basewindow.h
//		�����ߣ�		ouxinyu
//		����ʱ�䣺	2026-4-7
//		����������	���ڵ�ͨ������
// ----------------------------------------------*/

#ifndef  TYPEGAME_BASEWINDOW_H
#define  TYPEGAME_BASEWINDOW_H

#include <QWidget>
#include <QString>
#include <QSize>
#include <QPixmap>
#include <QPixmapCache>
#include <cstdint>

// QPixmap::load() 带 QPixmapCache 缓存：首次从 qrc 解码后存入缓存，
// 后续同名路径直接命中缓存，跳过 PNG 解码，显著降低子游戏冷启动延迟
inline void loadCachedPixmap(QPixmap& pix, const QString& strPath) {
    if (!QPixmapCache::find(strPath, &pix)) {
        pix.load(strPath);
        if (!pix.isNull()) {
            QPixmapCache::insert(strPath, pix);
        }
    }
}

namespace common {
	enum class ButtonSoundType :std::uint8_t{
		Normal,         // ��ͨ��ť
		Animated,       // ������ť
		GameSelect      // ��Ϸѡ��ť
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