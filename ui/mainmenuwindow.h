#ifndef TYPEGAME_MAINMENUWINDOW_H
#define TYPEGAME_MAINMENUWINDOW_H

#include "../common/basewindow.h"
#include "gamecardwidget.h"
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QPixmap>
#include <QPoint>
#include <QVector>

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

private:
    void setupTitleBar(QVBoxLayout* pMainLayout);
    void setupContentArea(QVBoxLayout* pMainLayout);
    void setupStatusBar(QVBoxLayout* pMainLayout);
    void onCardClicked(const QString& strGameId);
    void preloadPhase1();
    void preloadPhase2();
    void preloadPhase3();

    QPixmap m_pixBackground;
    bool m_bDragging{false};
    QPoint m_dragStartPos;
    QVector<GameCardWidget*> m_vecCards;
};

} // namespace ui

#endif // TYPEGAME_MAINMENUWINDOW_H
