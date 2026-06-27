/* ----------------------------------------------
//		文件名：		mainmenuwindow.cpp
//		创建者：		ouxinyu
//		创建时间：	2026-5-13
//		功能描述：	游戏启动主界面实现
// ----------------------------------------------*/

#include "mainmenuwindow.h"
#include "../common/audiomanager.h"
#include "applegamewindow.h"
#include "spacegamewindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QWheelEvent>
#include <QPainter>
#include <QMouseEvent>
#include <QMessageBox>
#include <QApplication>
#include <QScreen>
#include <QTimer>
#include <QCloseEvent>
#include <QFileDialog>
#include <QSizePolicy>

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

    // 窗口尺寸按背景图比例 1470:1050 (1.4:1) 适配，避免左右黑边
    QScreen* pScreen = QApplication::primaryScreen();
    const QRect screenGeo = pScreen ? pScreen->availableGeometry()
                                    : QRect(0, 0, 1920, 1080);
    constexpr double dBgRatio = 1470.0 / 1050.0;
    const int iMaxH = qBound(550, screenGeo.height() * 78 / 100, 800);
    const int iWinH = iMaxH;
    const int iWinW = qBound(800, static_cast<int>(iWinH * dBgRatio), screenGeo.width() * 90 / 100);
    m_szNormal = QSize(iWinW, iWinH);
    setFixedSize(iWinW, iWinH);

    // 背景图同步加载并立即降采样到屏幕尺寸的 1.5 倍以内，避免每次缩放扫描 6MB 像素
    m_pixBackground.load(":/assets/Common/Images/CLASSIC_MENU.png");
    if (!m_pixBackground.isNull()) {
        const QSize maxSz = screenGeo.size() * 3 / 2; // 屏幕 1.5 倍
        if (m_pixBackground.width() > maxSz.width() || m_pixBackground.height() > maxSz.height()) {
            m_pixBackground = m_pixBackground.scaled(
                maxSz, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        }
    }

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
    });

    // 异步预热 CAudioManager（首次构造会同步初始化 Windows 媒体后端，约 1-2s）
    // 在主菜单空闲后预热，避免进入子游戏时白屏
    QTimer::singleShot(50, this, []() {
        CAudioManager::getInstance();
    });
}

void MainMenuWindow::setupTitleBar(QVBoxLayout* pMainLayout)
{
    // 占位 widget 给主布局保留顶部空间（鼠标事件透传给父窗口，便于拖动）
    auto* pTitleSpacer = new QWidget(this);
    pTitleSpacer->setFixedHeight(28);
    pTitleSpacer->setStyleSheet("QWidget { background: transparent; }");
    pTitleSpacer->setAttribute(Qt::WA_TransparentForMouseEvents);
    pMainLayout->addWidget(pTitleSpacer);

    // 实际按钮容器：脱离主布局，根据背景图缩放后位置浮动定位
    m_pTitleBtnBar = new QWidget(this);
    m_pTitleBtnBar->setFixedHeight(22);
    m_pTitleBtnBar->setStyleSheet("QWidget { background: transparent; }");
    m_pTitleBtnBar->setAttribute(Qt::WA_TransparentForMouseEvents, false);

    auto* pTitleLayout = new QHBoxLayout(m_pTitleBtnBar);
    pTitleLayout->setContentsMargins(0, 0, 0, 0);
    pTitleLayout->setSpacing(0);

    const QString strBaseStyle =
        "QPushButton {"
        "  color: white;"
        "  background-color: transparent;"
        "  border: none;"
        "  border-radius: 0;"
        "  font-family: 'Microsoft YaHei';"
        "  font-size: 14px;"
        "  font-weight: normal;"
        "}";
    const QString strNormalHoverStyle = strBaseStyle +
        "QPushButton:hover {"
        "  background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 rgba(255,255,255,180), stop:1 rgba(255,255,255,30));"
        "}";
    const QString strCloseHoverStyle = strBaseStyle +
        "QPushButton:hover {"
        "  background-color: qlineargradient(x1:0, y1:0, x2:0, y2:1,"
        "    stop:0 rgba(255,80,80,200), stop:1 rgba(255,80,80,40));"
        "}";

    auto* pBtnMin = new QPushButton(tr("-"), m_pTitleBtnBar);
    pBtnMin->setFixedSize(28, 22);
    pBtnMin->setCursor(Qt::PointingHandCursor);
    pBtnMin->setStyleSheet(strNormalHoverStyle);
    connect(pBtnMin, &QPushButton::clicked, this, &QWidget::showMinimized);

    m_pBtnMax = new QPushButton(tr("□"), m_pTitleBtnBar);
    m_pBtnMax->setFixedSize(28, 22);
    m_pBtnMax->setCursor(Qt::PointingHandCursor);
    m_pBtnMax->setStyleSheet(strNormalHoverStyle);
    connect(m_pBtnMax, &QPushButton::clicked, this, &MainMenuWindow::onToggleMaximize);

    auto* pBtnClose = new QPushButton(tr("×"), m_pTitleBtnBar);
    pBtnClose->setFixedSize(28, 22);
    pBtnClose->setCursor(Qt::PointingHandCursor);
    pBtnClose->setStyleSheet(strCloseHoverStyle);
    connect(pBtnClose, &QPushButton::clicked, this, &QWidget::close);

    pTitleLayout->addWidget(pBtnMin);
    pTitleLayout->addWidget(m_pBtnMax);
    pTitleLayout->addWidget(pBtnClose);

    m_pTitleBtnBar->setFixedSize(28 * 3, 22);
    m_pTitleBtnBar->raise();
    repositionTitleButtons();
}

void MainMenuWindow::repositionTitleButtons()
{
    if (m_pTitleBtnBar == nullptr) { return; }

    // 按钮贴齐"背景图缩放后"的右上角，避免最大化时落到黑边里
    int iBgRight = width();
    int iBgTop = 0;
    if (!m_pixBackground.isNull()) {
        const QSize bgSz = m_pixBackground.size().scaled(size(), Qt::KeepAspectRatio);
        const int iBgX = (width()  - bgSz.width())  / 2;
        const int iBgY = (height() - bgSz.height()) / 2;
        iBgRight = iBgX + bgSz.width();
        iBgTop   = iBgY;
    }
    const int iBarW = m_pTitleBtnBar->width();
    const int iBarH = m_pTitleBtnBar->height();
    m_pTitleBtnBar->move(iBgRight - iBarW, iBgTop + 2);
    m_pTitleBtnBar->raise();
}

void MainMenuWindow::onToggleMaximize()
{
    if (m_bIsMaximized) {
        // 还原到最大化前的位置和尺寸
        setMinimumSize(800, 550);
        setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
        setFixedSize(m_szNormal);
        if (!m_rectNormalGeometry.isNull()) {
            move(m_rectNormalGeometry.topLeft());
        }
        m_bIsMaximized = false;
        if (m_pBtnMax != nullptr) { m_pBtnMax->setText(tr("□")); }
    } else {
        // 最大化到屏幕可用区域，先记录当前位置/尺寸
        m_rectNormalGeometry = geometry();
        QScreen* pScreen = QApplication::primaryScreen();
        const QRect screenGeo = pScreen ? pScreen->availableGeometry()
                                        : QRect(0, 0, 1920, 1080);
        setMinimumSize(0, 0);
        setMaximumSize(QWIDGETSIZE_MAX, QWIDGETSIZE_MAX);
        setGeometry(screenGeo);
        m_bIsMaximized = true;
        if (m_pBtnMax != nullptr) { m_pBtnMax->setText(tr("❐")); }
    }
}

void MainMenuWindow::setupContentArea(QVBoxLayout* pMainLayout)
{
    // 用 QScrollArea 包裹卡片容器，放大或多排时自动出现滚动条
    m_pScrollArea = new QScrollArea(this);
    m_pScrollArea->setFrameShape(QFrame::NoFrame);
    m_pScrollArea->setWidgetResizable(true);
    m_pScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_pScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_pScrollArea->setStyleSheet(
        "QScrollArea { background: transparent; border: none; }"
        "QScrollArea > QWidget > QWidget { background: transparent; }"
        "QScrollBar:vertical { width: 8px; background: rgba(0,0,0,80); }"
        "QScrollBar::handle:vertical { background: rgba(255,255,255,120); border-radius: 4px; }"
    );

    m_pCardContainer = new QWidget(m_pScrollArea);
    m_pCardContainer->setStyleSheet("QWidget { background: transparent; }");

    // 外层垂直居中
    auto* pOuterV = new QVBoxLayout(m_pCardContainer);
    pOuterV->setContentsMargins(0, 0, 0, 0);
    pOuterV->setSpacing(0);
    pOuterV->addStretch();

    // 中间水平居中
    auto* pMidH = new QHBoxLayout();
    pMidH->setContentsMargins(0, 0, 0, 0);
    pMidH->setSpacing(0);
    pMidH->addStretch();

    // 卡片网格
    auto* pGridHost = new QWidget(m_pCardContainer);
    pGridHost->setStyleSheet("QWidget { background: transparent; }");
    m_pCardLayout = new QGridLayout(pGridHost);
    m_pCardLayout->setContentsMargins(0, 0, 0, 0);
    m_pCardLayout->setHorizontalSpacing(14);  // 12 × 1.2
    m_pCardLayout->setVerticalSpacing(19);    // 16 × 1.2
    pMidH->addWidget(pGridHost);
    pMidH->addStretch();

    pOuterV->addLayout(pMidH);
    pOuterV->addStretch();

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
        auto* pCard = new GameCardWidget(info.strId, info.strName, info.strPath, pGridHost);
        connect(pCard, &GameCardWidget::clicked, this, &MainMenuWindow::onCardClicked);
        m_vecCards.append(pCard);
    }

    m_pScrollArea->setWidget(m_pCardContainer);

    // 用 wrapper 容器给 ScrollArea 留出对齐 CLASSIC_MENU 的上下/左右边距
    m_pContentWrapper = new QWidget(this);
    m_pContentWrapper->setStyleSheet("QWidget { background: transparent; }");
    auto* pWrapLayout = new QVBoxLayout(m_pContentWrapper);
    pWrapLayout->setContentsMargins(0, 0, 0, 0);
    pWrapLayout->setSpacing(0);
    pWrapLayout->addWidget(m_pScrollArea);

    pMainLayout->addWidget(m_pContentWrapper, 1);

    // 立即用窗口当前尺寸做一次 layout，避免首帧用默认小尺寸再被异步布局覆盖
    // 用 m_szNormal 推算 viewport 宽度，本次 layout 接近最终结果
    relayoutCards();

    // show 之后再做一次精确 layout（viewport 实际宽度已就绪）
    QTimer::singleShot(0, this, [this]() {
        updateContentMargins();
        relayoutCards();
    });
}

void MainMenuWindow::updateContentMargins()
{
    if (m_pContentWrapper == nullptr) { return; }
    // 根据背景图缩放后区域，限制卡片显示在"经典游戏"文字下方与底部蓝带上方之间
    // CLASSIC_MENU.png 1470x1050 中：红框 y 约 220~1010，左右边距约 10
    int iBgX = 0;
    int iBgY = 0;
    int iBgW = width();
    int iBgH = height();
    if (!m_pixBackground.isNull()) {
        const QSize bgSz = m_pixBackground.size().scaled(size(), Qt::KeepAspectRatio);
        iBgX = (width()  - bgSz.width())  / 2;
        iBgY = (height() - bgSz.height()) / 2;
        iBgW = bgSz.width();
        iBgH = bgSz.height();
    }
    constexpr float kTopRatio    = 0.223F; // 顶部蓝带 + "经典游戏"标题，y=234/1050
    constexpr float kBottomRatio = 0.143F; // 底部蓝带，(1050-900)/1050
    constexpr float kLeftRatio   = 0.031F; // 左边距 x=46/1470
    constexpr float kRightRatio  = 0.116F; // 右边距 (1470-1300)/1470
    const int iTop    = iBgY + static_cast<int>(static_cast<float>(iBgH) * kTopRatio);
    const int iBottom = (height() - (iBgY + iBgH)) + static_cast<int>(static_cast<float>(iBgH) * kBottomRatio);
    const int iLeft   = iBgX + static_cast<int>(static_cast<float>(iBgW) * kLeftRatio);
    const int iRight  = (width() - (iBgX + iBgW)) + static_cast<int>(static_cast<float>(iBgW) * kRightRatio);
    m_pContentWrapper->layout()->setContentsMargins(iLeft, iTop - 28, iRight, iBottom);
    // 注：减 28 是因为标题栏 spacer 已占位，wrapper 的 top 是从 spacer 之后算起
}

void MainMenuWindow::relayoutCards()
{
    if (m_pCardLayout == nullptr || m_pScrollArea == nullptr) { return; }

    // 清空原网格
    while (QLayoutItem* pItem = m_pCardLayout->takeAt(0)) {
        delete pItem;
    }

    // 缩放档位：0=最大（5 列 1 行）, 1=中（2 列）, 2=最小（1 列 5 行）
    static constexpr int kColsPerLevel[3] = { 5, 2, 1 };
    const int iLevel = std::clamp(m_iZoomLevel, 0, 2);
    int iCols = kColsPerLevel[iLevel];

    // 显示区域宽度：viewport 宽 × 限制比例
    constexpr float kAreaRatio = 0.92F;
    constexpr float kBaseScale = 1.3F;  // 卡片基础放大倍率
    int iViewportW = m_pScrollArea->viewport()->width();
    if (iViewportW <= 0) {
        // ScrollArea 还未就绪：用窗口/默认尺寸推算（避免首帧落小尺寸）
        iViewportW = (m_szNormal.width() > 0 ? m_szNormal.width() : width()) - 16;
    }
    iViewportW = std::max(200, iViewportW);
    const int iAvailW = static_cast<int>(static_cast<float>(iViewportW) * kAreaRatio);

    // 单卡基础宽（含 1.3× 放大）
    const int iCardBaseW = static_cast<int>(160.0F * kBaseScale);
    const int iSpacing = m_pCardLayout->horizontalSpacing();

    // 检测 5 列模式下是否超出可用宽度，自动降列以适配
    while (iCols > 1) {
        const int iNeededW = iCardBaseW * iCols + iSpacing * (iCols - 1);
        if (iNeededW <= iAvailW) { break; }
        --iCols;
    }

    // 在选定列数下，单卡 width 取较小值（按 viewport 限制 vs 基础放大），保证不溢出
    const int iSpacingTotal = (iCols - 1) * iSpacing;
    const int iCardWByViewport = std::max(80, (iAvailW - iSpacingTotal) / iCols);
    const int iCardW = std::min(iCardWByViewport, static_cast<int>(160.0F * 2.5F)); // 上限 400
    const float fScale = std::clamp(static_cast<float>(iCardW) / 160.0F, kBaseScale, 2.5F);

    for (auto* pCard : m_vecCards) {
        pCard->setScaleFactor(fScale);
    }

    int iRow = 0;
    int iCol = 0;
    for (auto* pCard : m_vecCards) {
        m_pCardLayout->addWidget(pCard, iRow, iCol, Qt::AlignCenter);
        ++iCol;
        if (iCol >= iCols) { iCol = 0; ++iRow; }
    }
    for (int c = 0; c < iCols; ++c) { m_pCardLayout->setColumnStretch(c, 0); }
}

void MainMenuWindow::setupStatusBar(QVBoxLayout* pMainLayout)
{
    auto* pStatusBar = new QWidget(this);
    pStatusBar->setFixedHeight(58);
    pStatusBar->setStyleSheet(
        "QWidget { background: rgba(0, 0, 0, 80); }"
        "QLabel { color: white; font-family: 'Microsoft YaHei'; font-size: 12px; background: transparent; }"
        "QPushButton { color: white; background-color: rgba(255,255,255,35);"
        " border: 1px solid rgba(255,255,255,90); border-radius: 3px; padding: 4px 10px; }"
        "QPushButton:hover { background-color: rgba(255,255,255,70); }"
        "QPushButton:disabled { color: rgba(255,255,255,90); border-color: rgba(255,255,255,35); }"
    );

    auto* pStatusLayout = new QHBoxLayout(pStatusBar);
    pStatusLayout->setContentsMargins(20, 6, 20, 6);
    pStatusLayout->setSpacing(10);

    m_pMonitorLabel = new QLabel(pStatusBar);
    m_pMonitorLabel->setMinimumWidth(260);
    m_pMonitorLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    m_pUpgradeLabel = new QLabel(pStatusBar);
    m_pUpgradeLabel->setMinimumWidth(320);
    m_pUpgradeLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    m_pUpgradeButton = new QPushButton(tr("选择升级包"), pStatusBar);
    m_pRollbackButton = new QPushButton(tr("回滚"), pStatusBar);

    pStatusLayout->addWidget(m_pMonitorLabel, 3);
    pStatusLayout->addWidget(m_pUpgradeLabel, 4);
    pStatusLayout->addStretch();
    pStatusLayout->addWidget(m_pUpgradeButton);
    pStatusLayout->addWidget(m_pRollbackButton);

    pMainLayout->addWidget(pStatusBar);

    connect(m_pUpgradeButton, &QPushButton::clicked, this, &MainMenuWindow::onSelectUpgradePackage);
    connect(m_pRollbackButton, &QPushButton::clicked, this, &MainMenuWindow::onRollbackUpgrade);

    m_pMonitorTimer = new QTimer(this);
    m_pMonitorTimer->setInterval(1000);
    connect(m_pMonitorTimer, &QTimer::timeout, this, &MainMenuWindow::updateSystemMonitorStatus);
    m_pMonitorTimer->start();

    m_pUpgradeTimer = new QTimer(this);
    m_pUpgradeTimer->setInterval(500);
    connect(m_pUpgradeTimer, &QTimer::timeout, this, [this]() {
        m_upgradeManager.tick();
        updateUpgradeStatus();
    });
    m_pUpgradeTimer->start();

    updateSystemMonitorStatus();
    updateUpgradeStatus();
}

void MainMenuWindow::updateSystemMonitorStatus()
{
    if (m_pMonitorLabel == nullptr) { return; }
    const common::SystemMonitorSample sample = m_systemMonitor.sample();
    m_pMonitorLabel->setText(common::SystemMonitor::formatSample(sample));
}

void MainMenuWindow::updateUpgradeStatus()
{
    if (m_pUpgradeLabel == nullptr) { return; }

    const common::UpgradeStatus status = m_upgradeManager.status();
    QString strText = QStringLiteral("OTA: %1 | 当前: %2")
        .arg(common::UpgradeManager::stateName(status.eState), status.strCurrentVersion);
    if (!status.strTargetVersion.isEmpty()) {
        strText += QStringLiteral(" | 目标: %1").arg(status.strTargetVersion);
    }
    if (status.uCrc32 != 0) {
        strText += QStringLiteral(" | CRC: %1").arg(status.uCrc32, 8, 16, QLatin1Char('0')).toUpper();
    }
    if (!status.strMessage.isEmpty()) {
        strText += QStringLiteral(" | %1").arg(status.strMessage);
    }

    m_pUpgradeLabel->setText(strText);
    if (m_pUpgradeButton != nullptr) {
        m_pUpgradeButton->setEnabled(!status.bBusy);
    }
    if (m_pRollbackButton != nullptr) {
        m_pRollbackButton->setEnabled(!status.bBusy);
    }
}

void MainMenuWindow::onSelectUpgradePackage()
{
    const QString strPackagePath = QFileDialog::getOpenFileName(
        this,
        tr("选择本地升级包"),
        QApplication::applicationDirPath(),
        tr("升级包 (*.pkg *.bin *.dat *.zip);;所有文件 (*)"));
    if (strPackagePath.isEmpty()) {
        return;
    }

    m_upgradeManager.startUpgrade(strPackagePath);
    updateUpgradeStatus();
}

void MainMenuWindow::onRollbackUpgrade()
{
    m_upgradeManager.requestRollback();
    updateUpgradeStatus();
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
        // 提前在主菜单触发 apple 音频异步注册，进入子游戏后用户操作时已就绪
        CAudioManager::getInstance()->ensureAppleSoundsLoaded();
        auto* pWin = new AppleGameWindow();
        pWin->setAttribute(Qt::WA_DeleteOnClose);
        QObject::connect(pWin, &QObject::destroyed, this, [this]() {
            this->show();
        });
        pWin->show();
        this->hide();
    } else if (strGameId == "space") {
        // 提前异步注册 space 音频
        CAudioManager::getInstance()->ensureSpaceSoundsLoaded();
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

    // 两侧/上下空白用纯色填充，避免拉伸变形
    painter.fillRect(rect(), QColor(20, 20, 30));

    if (!m_pixBackground.isNull()) {
        // 缓存缩放后的背景图，仅在尺寸变化时重算
        // 使用 FastTransformation：背景图本身分辨率高 (1470x1050)，
        // 拉伸到典型屏幕尺寸视觉差异很小，但比 SmoothTransformation 快约 10 倍
        if (m_pixBgScaled.isNull() || m_pixBgScaled.size() != size()) {
            m_pixBgScaled = m_pixBackground.scaled(
                size(), Qt::KeepAspectRatio, Qt::FastTransformation);
        }
        const int x = (width()  - m_pixBgScaled.width())  / 2;
        const int y = (height() - m_pixBgScaled.height()) / 2;
        painter.drawPixmap(x, y, m_pixBgScaled);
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
        // 最大化状态下拖动时自动恢复到普通尺寸（Windows 默认行为）
        if (m_bIsMaximized) {
            const int iCursorX = pEvent->globalPos().x();
            onToggleMaximize();
            // 调整拖动起始点，让窗口跟随鼠标位置自然
            const int iWinW = m_szNormal.width();
            m_dragStartPos = QPoint(std::min(iWinW / 2, iCursorX), pEvent->globalPos().y() - frameGeometry().top());
        }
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

void MainMenuWindow::wheelEvent(QWheelEvent* pEvent)
{
    // Ctrl + 滚轮：3 档缩放 (0=最大5列, 1=2列, 2=最小1列)
    if (pEvent->modifiers() & Qt::ControlModifier) {
        const int iDelta = pEvent->angleDelta().y();
        if (iDelta != 0) {
            const int iOld = m_iZoomLevel;
            const int iNew = std::clamp(m_iZoomLevel + (iDelta > 0 ? -1 : 1), 0, 2);
            if (iNew != iOld) {
                m_iZoomLevel = iNew;
                relayoutCards();
            }
            pEvent->accept();
            return;
        }
    }
    BaseWindow::wheelEvent(pEvent);
}

void MainMenuWindow::resizeEvent(QResizeEvent* pEvent)
{
    BaseWindow::resizeEvent(pEvent);
    repositionTitleButtons();
    updateContentMargins();
    relayoutCards();
}

} // namespace ui
