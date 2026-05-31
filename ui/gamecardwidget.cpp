/* ----------------------------------------------
//		文件名：		gamecardwidget.cpp
//		创建者：		ouxinyu
//		创建时间：	2026-5-13
//		功能描述：	主菜单子游戏卡片控件实现
// ----------------------------------------------*/

#include "gamecardwidget.h"
#include <QMouseEvent>
#include <QGraphicsDropShadowEffect>
#include <QImageReader>
#include <algorithm>

namespace ui {

static const char* kImagePlaceholderStyle =
    "QLabel {"
    "  border: 2px solid rgba(255, 255, 255, 180);"
    "  border-radius: 8px;"
    "  background-color: rgba(0, 0, 0, 120);"
    "}";

static const char* kImageHoverStyle =
    "QLabel {"
    "  border: 2px solid rgb(255, 255, 100);"
    "  border-radius: 8px;"
    "  background-color: rgba(0, 0, 0, 120);"
    "}";

static const char* kNameNormalStyle =
    "QLabel {"
    "  color: rgb(40, 40, 40);"
    "  font-family: 'Microsoft YaHei';"
    "  font-size: 14px;"
    "  font-weight: bold;"
    "}";

static const char* kNameHoverStyle =
    "QLabel {"
    "  color: rgb(255, 60, 60);"
    "  font-family: 'Microsoft YaHei';"
    "  font-size: 14px;"
    "  font-weight: bold;"
    "  text-decoration: underline;"
    "}";

GameCardWidget::GameCardWidget(const QString& strGameId, const QString& strName,
                               const QString& strImagePath, QWidget* pParent)
    : QWidget(pParent)
    , m_strGameId(strGameId)
    , m_strImagePath(strImagePath)
{
    setFixedSize(160, 210);
    setCursor(Qt::PointingHandCursor);

    auto* pLayout = new QVBoxLayout(this);
    pLayout->setContentsMargins(4, 8, 4, 8);
    pLayout->setSpacing(8);

    m_pImageLabel = new QLabel(this);
    m_pImageLabel->setFixedSize(150, 150);
    m_pImageLabel->setAlignment(Qt::AlignCenter);
    // 不启用 setScaledContents：避免 QLabel 强制拉伸忽略宽高比
    // pixmap 已在 loadPreviewImage 中按 KeepAspectRatio 缩到目标尺寸
    m_pImageLabel->setStyleSheet(QLatin1String(kImagePlaceholderStyle));

    m_pNameLabel = new QLabel(strName, this);
    m_pNameLabel->setAlignment(Qt::AlignCenter);
    m_pNameLabel->setStyleSheet(QLatin1String(kNameNormalStyle));

    pLayout->addWidget(m_pImageLabel, 0, Qt::AlignCenter);
    pLayout->addWidget(m_pNameLabel, 0, Qt::AlignCenter);
}

void GameCardWidget::setScaleFactor(float fScale)
{
    fScale = std::clamp(fScale, 0.6F, 2.5F);
    if (qFuzzyCompare(fScale, m_fScale)) { return; }
    m_fScale = fScale;
    applyScale();
}

void GameCardWidget::applyScale()
{
    const int iCardW = static_cast<int>(160.0F * m_fScale);
    const int iCardH = static_cast<int>(210.0F * m_fScale);
    const int iImgSz = static_cast<int>(150.0F * m_fScale);
    const int iFont  = std::max(10, static_cast<int>(14.0F * m_fScale));

    setFixedSize(iCardW, iCardH);
    if (m_pImageLabel != nullptr) {
        m_pImageLabel->setFixedSize(iImgSz, iImgSz);
    }
    if (m_pNameLabel != nullptr) {
        QFont f = m_pNameLabel->font();
        f.setPointSize(iFont);
        m_pNameLabel->setFont(f);
    }
    loadPreviewImage();
}

void GameCardWidget::loadPreviewImage()
{
    // 使用 QImageReader::setScaledSize 在解码时直接缩放到目标尺寸，
    // 采用 KeepAspectRatioByExpanding 等比例放大直至完全覆盖 label，不留灰色占位边
    QImageReader reader(m_strImagePath);
    const QSize targetSz = m_pImageLabel->size();
    if (targetSz.isValid() && !targetSz.isEmpty()) {
        const QSize srcSz = reader.size();
        if (srcSz.isValid()) {
            reader.setScaledSize(srcSz.scaled(targetSz, Qt::KeepAspectRatioByExpanding));
        }
    }
    const QImage img = reader.read();
    if (!img.isNull()) {
        m_pImageLabel->setPixmap(QPixmap::fromImage(img));
    }
}

void GameCardWidget::enterEvent(QEvent* pEvent)
{
    Q_UNUSED(pEvent);
    m_pImageLabel->setStyleSheet(QLatin1String(kImageHoverStyle));
    m_pNameLabel->setStyleSheet(QLatin1String(kNameHoverStyle));
}

void GameCardWidget::leaveEvent(QEvent* pEvent)
{
    Q_UNUSED(pEvent);
    m_pImageLabel->setStyleSheet(QLatin1String(kImagePlaceholderStyle));
    m_pNameLabel->setStyleSheet(QLatin1String(kNameNormalStyle));
}

void GameCardWidget::mousePressEvent(QMouseEvent* pEvent)
{
    if (pEvent->button() == Qt::LeftButton) {
        emit clicked(m_strGameId);
    }
    QWidget::mousePressEvent(pEvent);
}

} // namespace ui
