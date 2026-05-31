- AGENTS.md

  ## Core Rules

  - 输出语言：中文
  - 回答风格：简洁直接，不做冗长解释
  - 小问题（语法、符号、明显小 bug）可直接修改
  - 中大型修改必须先分析原因与影响，再执行
  - 删除文件、重构架构、修改 CMakeLists.txt 必须先征得确认
  - 优先最小改动，不做无必要重构
  - 不主动提出优化建议，除非当前方案无法继续

  ---

  ## Project Rules

  - 项目名称：TypeGame07
  - 项目类型：C++ + Qt + vcpkg
  - 主入口：main.cpp
  - 默认模式：GUI 模式（无参数启动）
  - 必须支持 CLI Test Mode（教师验收模式）

  命令格式：

  typegame.exe <game_name> --test --input <config_file> --output <result_file>

  要求：

  - CLI 模式禁止创建 GUI 窗口
  - 必须读取 JSON 输入文件
  - 必须生成 JSON 输出文件
  - 支持 game_name：
    - apple
    - space

  ---

  ## Forbidden

  - 禁止修改 make.bat
  - 禁止修改 thirdparty_install/
  - 禁止随意重构现有架构
  - 禁止引入数据库
  - 禁止增加无关网络功能

  ---

  ## Build Rules

  - 使用 Visual Studio 2022
  - 使用 CMake 构建
  - 输出保持在既有结构中，不修改二进制输出路径

  ---

  ## Validation

  - CLI 输出必须为合法 JSON
  - 测试结果只汇报：
    - pass count
    - fail count
  - 不展开逐条测试日志