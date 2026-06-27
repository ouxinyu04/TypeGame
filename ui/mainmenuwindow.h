/* ----------------------------------------------
//		文件名：		mainmenuwindow.h
//		创建者：		ouxinyu
//		创建时间：	2026-5-13
//		功能描述：	游戏启动主界面（卡片选择 + 缩放 + 滚动）
// ----------------------------------------------*/

#ifndef TYPEGAME_MAINMENUWINDOW_H
#define TYPEGAME_MAINMENUWINDOW_H

#include "../common/basewindow.h"
#include "../common/systemmonitor.h"
#include "../common/upgrademanager.h"
#include "gamecardwidget.h"
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QPixmap>
#include <QPoint>
#include <QVector>

class QGridLayout;
class QResizeEvent;
class QScrollArea;
class QTimer;
class QWheelEvent;

namespace ui {

class MainMenuWindow : public common::BaseWindow {
    Q_OBJECT

public:
    explicit MainMenuWindow(QWidget* pParent = nullptr);
    ~MainMenuWindow() override = default;

    MainMenuWindow(const MainMenuWindow&) = delete;
    auto operator=(const MainMenuWindow&) -> MainMenuWindow& = delete;

protected:
    void paintEvent(QPaintEvent* pEvent) override;
    void closeEvent(QCloseEvent* pEvent) override;
    void mousePressEvent(QMouseEvent* pEvent) override;
    void mouseMoveEvent(QMouseEvent* pEvent) override;
    void mouseReleaseEvent(QMouseEvent* pEvent) override;
    void wheelEvent(QWheelEvent* pEvent) override;
    void resizeEvent(QResizeEvent* pEvent) override;

private:
    void setupTitleBar(QVBoxLayout* pMainLayout);
    void setupContentArea(QVBoxLayout* pMainLayout);
    void setupStatusBar(QVBoxLayout* pMainLayout);
    void updateSystemMonitorStatus();
    void updateUpgradeStatus();
    void onSelectUpgradePackage();
    void onRollbackUpgrade();
    void onCardClicked(const QString& strGameId);
    void onToggleMaximize();
    void relayoutCards();
    void repositionTitleButtons();
    void updateContentMargins();
    void preloadPhase1();
    void preloadPhase2();
    void preloadPhase3();

    QPixmap m_pixBackground;
    QPixmap m_pixBgScaled;
    bool m_bDragging{false};
    bool m_bIsMaximized{false};
    QPoint m_dragStartPos;
    QSize m_szNormal;
    QRect m_rectNormalGeometry;
    QPushButton* m_pBtnMax{nullptr};
    QWidget* m_pTitleBtnBar{nullptr};
    QWidget* m_pContentWrapper{nullptr};
    QScrollArea* m_pScrollArea{nullptr};
    QWidget* m_pCardContainer{nullptr};
    QGridLayout* m_pCardLayout{nullptr};
    QLabel* m_pMonitorLabel{nullptr};
    QLabel* m_pUpgradeLabel{nullptr};
    QPushButton* m_pUpgradeButton{nullptr};
    QPushButton* m_pRollbackButton{nullptr};
    QTimer* m_pMonitorTimer{nullptr};
    QTimer* m_pUpgradeTimer{nullptr};
    common::SystemMonitor m_systemMonitor;
    common::UpgradeManager m_upgradeManager;
    int m_iZoomLevel{0}; // 0=最大(5列), 1=中(2列), 2=最小(1列)
    QVector<GameCardWidget*> m_vecCards;
};

} // namespace ui

#endif // TYPEGAME_MAINMENUWINDOW_H
