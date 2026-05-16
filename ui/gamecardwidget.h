/* ----------------------------------------------
//		文件名：		gamecardwidget.h
//		创建者：		ouxinyu
//		创建时间：	2026-5-13
//		功能描述：	主菜单子游戏卡片控件
// ----------------------------------------------*/

#ifndef TYPEGAME_GAMECARDWIDGET_H
#define TYPEGAME_GAMECARDWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QVBoxLayout>
#include <QString>

namespace ui {

class GameCardWidget : public QWidget {
    Q_OBJECT

public:
    explicit GameCardWidget(const QString& strGameId, const QString& strName,
                            const QString& strImagePath, QWidget* pParent = nullptr);
    ~GameCardWidget() override = default;

    GameCardWidget(const GameCardWidget&) = delete;
    auto operator=(const GameCardWidget&) -> GameCardWidget& = delete;

    void loadPreviewImage();
    void setScaleFactor(float fScale);
    [[nodiscard]] auto scaleFactor() const -> float { return m_fScale; }

signals:
    void clicked(const QString& strGameId);

protected:
    void enterEvent(QEvent* pEvent) override;
    void leaveEvent(QEvent* pEvent) override;
    void mousePressEvent(QMouseEvent* pEvent) override;

private:
    void applyScale();

    QString m_strGameId;
    QString m_strImagePath;
    QLabel* m_pImageLabel;
    QLabel* m_pNameLabel;
    float m_fScale{1.0F};
};

} // namespace ui

#endif // TYPEGAME_GAMECARDWIDGET_H
