# Bugfix Requirements Document

## Introduction

太空大战（SpaceGameWindow）与拯救苹果（AppleGameWindow）两个子游戏在弹出"退出确认"二次弹窗时，背景中原有的场景按钮图片（开始/高分榜/选项/退出，或开始/暂停/结束/设置/退出）会全部消失，仅显示弹窗内的"再来一局"和"退出"两个按钮。期望：弹窗叠加显示时，背景按钮应保持可见（以 disabled 半透明形式呈现），仅弹窗按钮可交互。

## Bug Analysis

### Current Behavior (Defect)

进入退出确认状态后，`isButtonVisible()` 仅对弹窗按钮返回 true，其余按钮被判定为不可见，`drawButtons()` 因此跳过它们的绘制，导致界面上原有按钮图片全部消失。

1.1 WHEN SpaceGameWindow 处于 MainMenu 场景且 `m_bMainMenuExitConfirm == true` THEN `isButtonVisible(eType)` 仅对 `BtnDlgReplay` 和 `BtnDlgExit` 返回 true，主界面按钮（BtnMainStart/BtnMainHighScore/BtnMainOptions/BtnMainReturn）返回 false，`drawButtons()` 不再绘制这些主界面按钮

1.2 WHEN AppleGameWindow 处于游玩界面且 `m_pGameLogic->getGameStatus() == StatusConfirmExit` THEN `isButtonVisible(eType)` 仅对 `BtnDlgReplay` 和 `BtnDlgExit` 返回 true，游戏内按钮（开始/暂停/结束/设置/退出）返回 false，`drawButtons()` 不再绘制这些游戏内按钮

1.3 WHEN SpaceGameWindow 处于 Playing 场景且 `m_pGameLogic->getGameStatus() == StatusConfirmExit` THEN `isButtonVisible(eType)` 仅对 `BtnDlgReplay` 和 `BtnDlgExit` 返回 true，游戏内按钮返回 false，`drawButtons()` 不再绘制这些游戏内按钮

### Expected Behavior (Correct)

退出确认弹窗显示时，背景原有按钮应保持可见但不可点击；`drawButtons()` 已通过 `DISABLED_OPACITY` 对 disabled 按钮降低不透明度，因此只需让 `isButtonVisible()` 在确认状态下也返回原场景按钮即可。

2.1 WHEN SpaceGameWindow 处于 MainMenu 场景且 `m_bMainMenuExitConfirm == true` THEN the system SHALL 让 `isButtonVisible(eType)` 对原 MainMenu 场景下应可见的按钮（BtnMainStart/BtnMainHighScore/BtnMainOptions/BtnMainReturn）继续返回 true，`drawButtons()` SHALL 以 disabled 半透明效果绘制它们，且 `isButtonEnabled()` SHALL 保持仅弹窗按钮可点击

2.2 WHEN AppleGameWindow 处于游玩界面且 `m_pGameLogic->getGameStatus() == StatusConfirmExit` THEN the system SHALL 让 `isButtonVisible(eType)` 对原游玩界面下应可见的按钮（开始/暂停/结束/设置/退出）继续返回 true，`drawButtons()` SHALL 以 disabled 半透明效果绘制它们，且 `isButtonEnabled()` SHALL 保持仅弹窗按钮可点击

2.3 WHEN SpaceGameWindow 处于 Playing 场景且 `m_pGameLogic->getGameStatus() == StatusConfirmExit` THEN the system SHALL 让 `isButtonVisible(eType)` 对原 Playing 场景下应可见的按钮继续返回 true，`drawButtons()` SHALL 以 disabled 半透明效果绘制它们，且 `isButtonEnabled()` SHALL 保持仅弹窗按钮可点击

### Unchanged Behavior (Regression Prevention)

未进入退出确认状态时，按钮可见性、可用性、绘制逻辑必须完全不变；其他叠加层（关卡完成弹窗、设置面板等）行为也不受影响。

3.1 WHEN SpaceGameWindow 处于 MainMenu 场景且 `m_bMainMenuExitConfirm == false` THEN the system SHALL CONTINUE TO 仅显示并启用主界面四个按钮（BtnMainStart/BtnMainHighScore/BtnMainOptions/BtnMainReturn）

3.2 WHEN SpaceGameWindow 处于 Playing 场景且 `m_pGameLogic->getGameStatus() != StatusConfirmExit` 且未进入设置面板等其他叠加层 THEN the system SHALL CONTINUE TO 按现有规则显示并启用游戏内按钮

3.3 WHEN AppleGameWindow 处于游玩界面且 `m_pGameLogic->getGameStatus() != StatusConfirmExit` 且未显示关卡完成弹窗或设置面板 THEN the system SHALL CONTINUE TO 按现有规则显示并启用游戏内按钮（开始/暂停/结束/设置/退出）

3.4 WHEN AppleGameWindow 显示关卡完成弹窗（`m_bShowLevelCompleteDlg == true`）THEN the system SHALL CONTINUE TO 仅显示 BtnLevelReplay/BtnLevelNext/BtnLevelEnd

3.5 WHEN 任一窗口显示设置面板（`m_bShowSetupDialog == true`）THEN the system SHALL CONTINUE TO 按现有规则显示设置面板相关按钮

3.6 WHEN 处于退出确认状态时 THEN the system SHALL CONTINUE TO 仅允许 `BtnDlgReplay` 与 `BtnDlgExit` 可点击（`isButtonEnabled()` 行为不变），背景按钮的点击与悬停事件 SHALL CONTINUE TO 被忽略

3.7 WHEN 处于退出确认状态时 THEN the system SHALL CONTINUE TO 正常绘制半透明遮罩与确认弹窗内容（`drawConfirmDialog()` 行为不变）
