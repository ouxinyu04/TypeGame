# TypeGame07

TypeGame07 是使用 C++17 与 Qt5 Widgets 实现的打字练习项目，包含“苹果游戏”和“太空大战”两种模式。项目重点展示 Qt 桌面界面、游戏逻辑拆分、命令行测试入口和 GTest 测试。

## 已实现功能

- Qt GUI：主菜单、苹果游戏、太空大战及音效播放。
- CLI Test Mode：读取 JSON 配置，执行 `apple` 或 `space` 测试并生成 JSON 结果。
- 测试：覆盖分数、命令解析、苹果游戏逻辑及 CLI 测试模式。
- 工程辅助：异步日志、行为记录和本地 PowerShell 检查脚本。
- 奖励词：配置 SiliconFlow API Key 时请求在线词汇；未配置或请求失败时使用内置本地词库。
- 附加能力：Linux 环境可读取 `/proc` 展示基础系统状态；升级模块仅实现本地升级包校验、替换与回滚流程。

## 技术栈

- C++17
- Qt5：Core、Gui、Widgets、Multimedia、Network
- CMake、Visual Studio 2022、vcpkg
- GTest / GMock

## 模块结构

| 目录 | 实际职责 |
| --- | --- |
| `common/` | 音频调度、日志、行为记录、词库、系统状态等公共能力 |
| `controller/` | 命令行解析、GUI/CLI 模式分流及测试执行协调 |
| `games/` | 苹果游戏和太空大战的核心规则 |
| `model/` | 游戏实体、状态和分数模型 |
| `ui/` | Qt 窗口与交互界面 |
| `tests/` | GTest 单元测试与集成测试 |
| `scripts/` | Windows 本地构建检查、测试和静态检查脚本 |
| `assets/` | 图片与音频资源 |

上述目录体现职责拆分，但不将项目描述为完整或成熟的 MVC 架构。

## 运行方式

无参数启动 GUI：

```text
TypeGame07.exe
```

CLI Test Mode：

```text
TypeGame07.exe <game_name> --test --input <config.json> --output <result.json>
```

`game_name` 支持 `apple` 和 `space`。CLI 模式使用 `QCoreApplication`，不创建 GUI 窗口；输出文件包含 `passCount`、`failCount` 等 JSON 字段。

已有构建产物可通过以下脚本统一验证 GTest 与两种 CLI 模式：

```powershell
.\scripts\run_tests.ps1 -BuildBin <可执行文件目录> -InputJson .\input.json
```

## SiliconFlow API Key

项目不在源码中保存 API Key。使用在线奖励词前设置环境变量：

```powershell
$env:SILICONFLOW_API_KEY = "<your-key>"
```

```bash
export SILICONFLOW_API_KEY="<your-key>"
```

环境变量缺失、网络失败、超时或返回内容无效时，程序自动使用内置本地词库。不要提交 `.env`、`*.secret` 或其他凭据文件；曾提交到 Git 历史的 Key 必须在服务平台撤销并重新生成。

## 能力边界

- 排行数据保存在当前进程内存中，不使用数据库。
- `/proc` 状态展示只在 Linux 可用，不代表底层 Linux 系统开发能力。
- 升级模块是本地文件流程，不是完整 OTA 系统。
- 仓库包含本地检查脚本，不宣称已建立 CI/CD 或完成测试覆盖率建设。
