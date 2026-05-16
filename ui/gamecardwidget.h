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

signals:
    void clicked(const QString& strGameId);

protected:
    void enterEvent(QEvent* pEvent) override;
    void leaveEvent(QEvent* pEvent) override;
    void mousePressEvent(QMouseEvent* pEvent) override;

private:
    QString m_strGameId;
    QString m_strImagePath;
    QLabel* m_pImageLabel;
    QLabel* m_pNameLabel;
};

} // namespace ui

#endif // TYPEGAME_GAMECARDWIDGET_H
