#include "gamecardwidget.h"
#include <QMouseEvent>
#include <QGraphicsDropShadowEffect>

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
    m_pImageLabel->setScaledContents(true);
    m_pImageLabel->setStyleSheet(QLatin1String(kImagePlaceholderStyle));

    m_pNameLabel = new QLabel(strName, this);
    m_pNameLabel->setAlignment(Qt::AlignCenter);
    m_pNameLabel->setStyleSheet(QLatin1String(kNameNormalStyle));

    pLayout->addWidget(m_pImageLabel, 0, Qt::AlignCenter);
    pLayout->addWidget(m_pNameLabel, 0, Qt::AlignCenter);
}

void GameCardWidget::loadPreviewImage()
{
    QPixmap pix(m_strImagePath);
    if (!pix.isNull()) {
        m_pImageLabel->setPixmap(pix);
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
