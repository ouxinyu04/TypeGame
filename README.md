# 金山打字通游戏复现

C++ / Qt5 实现金山打字通经典打字练习小游戏，包含苹果游戏和太空大战两个模式。

## 技术栈

- C++ / Qt5 (Widgets + Multimedia)
- CMake 构建
- vcpkg 包管理
- GTest 单元测试

## 运行方式

- **GUI 模式**：直接运行 `typegame.exe`
- **CLI 测试模式**：`typegame.exe <game_name> --test --input <config.json> --output <result.json>`

## 项目结构

| 目录 | 说明 |
|------|------|
| `common/` | 公共工具（音频、日志、计时器等） |
| `controller/` | 游戏控制器、命令解析 |
| `games/` | 游戏逻辑（苹果、太空大战） |
| `model/` | 数据模型 |
| `ui/` | 界面窗口 |
| `tests/` | 单元测试 |
| `assets/` | 图片、音效资源 |
