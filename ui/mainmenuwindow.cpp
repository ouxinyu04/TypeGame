#include "mainmenuwindow.h"
#include "../common/audiomanager.h"
#include "applegamewindow.h"
#include "spacegamewindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPainter>
#include <QMouseEvent>
#include <QMessageBox>
#include <QApplication>
#include <QScreen>
#include <QTimer>
#include <QCloseEvent>

namespace ui {

MainMenuWindow::MainMenuWindow(QWidget* pParent)
    : common::BaseWindow(pParent)
{
    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
    setWindowTitle(tr("打字通游戏合集"));
    setMouseTracking(true);

    // 禁止"最后窗口关闭自动退出"：子游戏退出时首界面处于隐藏状态，
    // 若开启此选项 Qt 会误判无窗口而直接退出进程
    QApplication::setQuitOnLastWindowClosed(false);

    // 窗口尺寸适配当前屏幕：取可用区域的 78%，限制在 800×550 ~ 1200×800
    QScreen* pScreen = QApplication::primaryScreen();
    const QRect screenGeo = pScreen ? pScreen->availableGeometry()
                                    : QRect(0, 0, 1920, 1080);
    const int iWinW = qBound(800, screenGeo.width()  * 78 / 100, 1200);
    const int iWinH = qBound(550, screenGeo.height() * 78 / 100, 800);
    setFixedSize(iWinW, iWinH);

    // 背景图同步加载（19KB，不影响冷启）
    m_pixBackground.load(":/assets/Common/Images/CLASSIC_MENU.png");

    auto* pMainLayout = new QVBoxLayout(this);
    pMainLayout->setContentsMargins(0, 0, 0, 0);
    pMainLayout->setSpacing(0);

    setupTitleBar(pMainLayout);
    setupContentArea(pMainLayout);
    setupStatusBar(pMainLayout);

    // 卡片预览图延迟加载（~1.4MB，避免阻塞首帧）
    QTimer::singleShot(0, this, [this]() {
        for (auto* pCard : m_vecCards) {
            pCard->loadPreviewImage();
        }
        // 阶段1：预加载子游戏首屏核心资源
        preloadPhase1();
        // 阶段2：预加载对话框/设置面板公共资源
        QTimer::singleShot(10, this, [this]() { preloadPhase2(); });
        // 阶段3：预加载游戏内重型精灵资源
        QTimer::singleShot(30, this, [this]() { preloadPhase3(); });
    });
}

void MainMenuWindow::setupTitleBar(QVBoxLayout* pMainLayout)
{
    auto* pTitleBar = new QWidget(this);
    pTitleBar->setFixedHeight(55);
    pTitleBar->setStyleSheet(
        "QWidget {"
        "  background-color: rgba(0, 0, 0, 100);"
        "}"
    );

    auto* pTitleLayout = new QHBoxLayout(pTitleBar);
    pTitleLayout->setContentsMargins(20, 0, 10, 0);

    auto* pTitleLabel = new QLabel(tr("打字通游戏合集"), pTitleBar);
    pTitleLabel->setStyleSheet(
        "QLabel {"
        "  color: white;"
        "  font-family: 'Microsoft YaHei';"
        "  font-size: 22px;"
        "  font-weight: bold;"
        "  background: transparent;"
        "}"
    );

    auto* pBtnClose = new QPushButton(tr("X"), pTitleBar);
    pBtnClose->setFixedSize(32, 32);
    pBtnClose->setCursor(Qt::PointingHandCursor);
    pBtnClose->setStyleSheet(
        "QPushButton {"
        "  color: white;"
        "  background-color: rgba(255, 80, 80, 180);"
        "  border: none;"
        "  border-radius: 16px;"
        "  font-family: 'Arial';"
        "  font-size: 16px;"
        "  font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "  background-color: rgba(255, 40, 40, 220);"
        "}"
    );
    connect(pBtnClose, &QPushButton::clicked, this, &QWidget::close);

    pTitleLayout->addWidget(pTitleLabel);
    pTitleLayout->addStretch();
    pTitleLayout->addWidget(pBtnClose);

    pMainLayout->addWidget(pTitleBar);
}

void MainMenuWindow::setupContentArea(QVBoxLayout* pMainLayout)
{
    auto* pContent = new QWidget(this);
    pContent->setStyleSheet("QWidget { background: transparent; }");

    auto* pCardLayout = new QHBoxLayout(pContent);
    pCardLayout->setContentsMargins(25, 0, 25, 0);
    pCardLayout->setSpacing(12);
    pCardLayout->addStretch();

    struct CardInfo {
        QString strId;
        QString strName;
        QString strPath;
    };

    const CardInfo arrCards[] = {
        { "police", tr("生死时速"), ":/assets/Police/Images/POLICE_CHOICE.png"   },
        { "mole",   tr("鼠的故事"), ":/assets/Mole/Images/MOLE_CHOICE.png"        },
        { "apple",  tr("拯救苹果"), ":/assets/Apple/Images/APPLE_CHOICE.png"     },
        { "space",  tr("太空大战"), ":/assets/Space/Images/SPACE_CHOICE.png"     },
        { "frog",   tr("激流勇进"), ":/assets/Frog/Images/FROG_CHOICE.png"         },
    };

    for (const auto& info : arrCards) {
        auto* pCard = new GameCardWidget(info.strId, info.strName, info.strPath, pContent);
        connect(pCard, &GameCardWidget::clicked, this, &MainMenuWindow::onCardClicked);
        pCardLayout->addWidget(pCard);
        m_vecCards.append(pCard);
    }

    pCardLayout->addStretch();
    pMainLayout->addWidget(pContent, 1);
}

void MainMenuWindow::setupStatusBar(QVBoxLayout* pMainLayout)
{
    auto* pStatusBar = new QWidget(this);
    pStatusBar->setFixedHeight(35);
    pStatusBar->setStyleSheet(
        "QWidget {"
        "  background-color: rgba(0, 0, 0, 100);"
        "}"
    );

    auto* pStatusLayout = new QHBoxLayout(pStatusBar);
    pStatusLayout->setContentsMargins(20, 0, 20, 0);
    pStatusLayout->addStretch();
    pStatusLayout->addStretch();

    pMainLayout->addWidget(pStatusBar);
}

void MainMenuWindow::preloadPhase1()
{
    // Apple 首屏核心素材
    QPixmap tmp;
    loadCachedPixmap(tmp, ":/assets/Apple/Images/APPLE_BACKGROUND.png");
    loadCachedPixmap(tmp, ":/assets/Apple/Images/APPLE_NORMAL.png");
    loadCachedPixmap(tmp, ":/assets/Apple/Images/APPLE_BASKET.png");
    // Space 主界面素材
    loadCachedPixmap(tmp, ":/assets/Space/Images/SPACE_MAINMENU_BG.png");
    loadCachedPixmap(tmp, ":/assets/Space/Images/SPACE_HISCORE_BG.png");
}

void MainMenuWindow::preloadPhase2()
{
    QPixmap tmp;
    loadCachedPixmap(tmp, ":/assets/Common/Images/MAIN_DLG_BG.png");
    loadCachedPixmap(tmp, ":/assets/Common/Images/MAIN_DLG_EXIT.png");
    loadCachedPixmap(tmp, ":/assets/Common/Images/MAIN_DLG_REPLAY.png");
    loadCachedPixmap(tmp, ":/assets/Common/Images/SLIDER_BG.png");
    loadCachedPixmap(tmp, ":/assets/Common/Images/SLIDER_SLIDER.png");
    loadCachedPixmap(tmp, ":/assets/Common/Images/PUBLIC_START.png");
    loadCachedPixmap(tmp, ":/assets/Common/Images/PUBLIC_PAUSE.png");
    loadCachedPixmap(tmp, ":/assets/Common/Images/PUBLIC_END.png");
    loadCachedPixmap(tmp, ":/assets/Common/Images/PUBLIC_SETUP.png");
    loadCachedPixmap(tmp, ":/assets/Common/Images/PUBLIC_EXIT.png");
    loadCachedPixmap(tmp, ":/assets/Common/Images/CANCEL.png");
    loadCachedPixmap(tmp, ":/assets/Common/Images/OK.png");
    loadCachedPixmap(tmp, ":/assets/Common/Images/DEFAULT.png");
    loadCachedPixmap(tmp, ":/assets/Space/Images/APPLE_SETUP.png");
    loadCachedPixmap(tmp, ":/assets/Apple/Images/APPLE_SETUP.png");
    loadCachedPixmap(tmp, ":/assets/Apple/Images/APPLE_DLG_BG.png");
    loadCachedPixmap(tmp, ":/assets/Apple/Images/APPLE_DLG_REPLAY.png");
    loadCachedPixmap(tmp, ":/assets/Apple/Images/APPLE_DLG_NEXT.png");
    loadCachedPixmap(tmp, ":/assets/Apple/Images/APPLE_DLG_END.png");
}

void MainMenuWindow::preloadPhase3()
{
    QPixmap tmp;
    // Space 游戏内精灵素材（最重）
    loadCachedPixmap(tmp, ":/assets/Space/Images/SPACE_BACKGROUND.png");
    loadCachedPixmap(tmp, ":/assets/Space/Images/SPACE_STARS.png");
    loadCachedPixmap(tmp, ":/assets/Space/Images/SPACE_SHIP.png");
    loadCachedPixmap(tmp, ":/assets/Space/Images/SPACE_ENEMY_0.png");
    loadCachedPixmap(tmp, ":/assets/Space/Images/SPACE_ENEMY_4.png");
    loadCachedPixmap(tmp, ":/assets/Space/Images/SPACE_EXPLOSION_0.png");
    loadCachedPixmap(tmp, ":/assets/Space/Images/SPACE_BOMB.png");
    // Space HUD 素材
    loadCachedPixmap(tmp, ":/assets/Space/Images/SPACE_LABEL_SCORE.png");
    loadCachedPixmap(tmp, ":/assets/Space/Images/SPACE_LABEL_LIFE.png");
    loadCachedPixmap(tmp, ":/assets/Space/Images/SPACE_LABEL_TIME.png");
    loadCachedPixmap(tmp, ":/assets/Space/Images/SPACE_LIFE.png");
    loadCachedPixmap(tmp, ":/assets/Space/Images/SPACE_LIFE_OVER.png");
    loadCachedPixmap(tmp, ":/assets/Space/Images/CHECKBOX_BUTTON.png");
    loadCachedPixmap(tmp, ":/assets/Space/Images/SPACE_CAPTION_BACK.png");
    // Apple 次要素材
    loadCachedPixmap(tmp, ":/assets/Apple/Images/APPLE_SMALL.png");
    loadCachedPixmap(tmp, ":/assets/Apple/Images/APPLE_BAD.png");
}

void MainMenuWindow::onCardClicked(const QString& strGameId)
{
    if (strGameId == "apple") {
        auto* pWin = new AppleGameWindow();
        pWin->setAttribute(Qt::WA_DeleteOnClose);
        QObject::connect(pWin, &QObject::destroyed, this, [this]() {
            this->show();
        });
        pWin->show();
        this->hide();
    } else if (strGameId == "space") {
        auto* pWin = new SpaceGameWindow();
        pWin->setAttribute(Qt::WA_DeleteOnClose);
        QObject::connect(pWin, &QObject::destroyed, this, [this]() {
            this->show();
        });
        pWin->show();
        this->hide();
    } else {
        QMessageBox::information(this, tr("提示"),
            tr("「%1」即将推出，敬请期待！").arg(
                strGameId == "police" ? tr("生死时速") :
                strGameId == "mole"   ? tr("鼠的故事") :
                strGameId == "frog"   ? tr("激流勇进") : strGameId));
    }
}

void MainMenuWindow::paintEvent(QPaintEvent* pEvent)
{
    Q_UNUSED(pEvent);
    QPainter painter(this);
    painter.setRenderHint(QPainter::SmoothPixmapTransform);

    if (!m_pixBackground.isNull()) {
        // 等比缩放填满窗口，居中裁剪，不变形
        const QSize scaledSz = m_pixBackground.size().scaled(
            size(), Qt::KeepAspectRatioByExpanding);
        const int x = (width()  - scaledSz.width())  / 2;
        const int y = (height() - scaledSz.height()) / 2;
        painter.drawPixmap(x, y, scaledSz.width(), scaledSz.height(), m_pixBackground);
    } else {
        painter.fillRect(rect(), QColor(30, 30, 50));
    }
}

void MainMenuWindow::closeEvent(QCloseEvent* pEvent)
{
    QApplication::quit();
    BaseWindow::closeEvent(pEvent);
}

void MainMenuWindow::mousePressEvent(QMouseEvent* pEvent)
{
    if (pEvent->button() == Qt::LeftButton) {
        m_bDragging = true;
        m_dragStartPos = pEvent->globalPos() - frameGeometry().topLeft();
    }
    BaseWindow::mousePressEvent(pEvent);
}

void MainMenuWindow::mouseMoveEvent(QMouseEvent* pEvent)
{
    if (m_bDragging) {
        move(pEvent->globalPos() - m_dragStartPos);
    }
    BaseWindow::mouseMoveEvent(pEvent);
}

void MainMenuWindow::mouseReleaseEvent(QMouseEvent* pEvent)
{
    if (pEvent->button() == Qt::LeftButton) {
        m_bDragging = false;
    }
    BaseWindow::mouseReleaseEvent(pEvent);
}

} // namespace ui
