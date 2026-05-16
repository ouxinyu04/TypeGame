# AGENTS.md | TypeGame07 Engineering Constraints

## 1. Core Behavior Principles (A-Class Rules)

- Output language: Chinese only
- Response style: simple, direct, minimal explanation
- For minor syntax issues (e.g., punctuation, missing semicolons), fix directly
- For major logic changes, must analyze before modifying
- File deletion or architectural refactoring requires explicit user confirmation
- Use minimal changes approach (do not over-refactor)
- Keep comments minimal, no emojis allowed
- Do not use “teacher-style narration” in comments or explanations
- High score persistence should use a local JSON file (no SQL database). If time is tight, implement memory-only storage first as a placeholder.
- In GUI/Debug mode, output mandatory [API LOG] markers to console for verification. In CLI mode, maintain minimal JSON output.
- Do not proactively suggest optimizations unless explicitly requested or required to proceed

---

## 2. Project Overview (B-Class Rules)

### Project Name
TypeGame07

### Project Type
C++ Qt application with third-party dependencies managed via vcpkg

### Environment
- Qt located at:
  D:\QtProject\thirdparty_install\vcpkg\installed\x64-windows
- vcpkg-based dependency system (not official Qt installation)
- No database
- No network communication EXCEPT for the specific LLM API integration for word generation.
- Single-user project (no collaboration system required)

---

## 3. Build System & Directory Structure

### Root Path
D:\QtProject\KDevelop-Train

### Source Path
D:\QtProject\KDevelop-Train\LessonCode\week07\homework\TypeGame07

### Build Output
D:\QtProject\build\bin\TypeGame07.exe

### Build Toolchain
- Visual Studio 2022 (x64 Debug)
- CMake generator: "Visual Studio 17 2022"

### Build Script
Build is executed via make.bat located at D:\QtProject\make.bat
This script is fixed and must not be modified.

---

## 4. Entry Point & Runtime Modes (Critical)

### Entry Point
- Program entry: main.cpp

### Execution Modes

#### 1. GUI Mode (Default)
- No command-line arguments
- Launch Qt window application normally

#### 2. CLI Test Mode (Required by teacher)
Triggered when arguments match:

typegame.exe <game_name> --test --input <config_file> --output <result_file>

Rules:
- Must NOT create GUI window
- Must run fully automated test pipeline
- Must read JSON input file
- Must generate JSON output file
- Must support game names:
  - apple (space war variant)
  - space (space war variant)

---

## 5. Command Line Specification

### Parameters
- <game_name>: game identifier
- --test: enable automated test mode
- --input <file>: input JSON config file (absolute or relative)
- --output <file>: output JSON result file (absolute or relative)

### Execution Requirement
- Program must initialize game state from input file first
- Then execute automated test logic
- Finally write detailed results and statistics to output file

---

## 6. Dependency Management

### vcpkg + Qt Integration

- Qt is managed via vcpkg installed directory
- Qt5_DIR is explicitly set in top-level CMake
- All dependency resolution must follow vcpkg structure
- deploy_vcpkg_deps_to_target function exists and is allowed to execute automatically

---

## 7. CMake Modification Rules (Strict)

- Any modification to CMakeLists.txt must be confirmed with user
- Must explain:
  - benefit
  - risk
  - impact on build system
- No silent modification of build configuration allowed

---

## 8. Forbidden Operations

- Do NOT modify third-party directory:
  thirdparty_install/
- Do NOT restructure existing project architecture without approval
- Do NOT modify make.bat
- Do NOT introduce network or database dependencies
- Do NOT change output binary path structure

---

## 9. Testing & Validation

- Program is validated via Visual Studio execution and CLI mode
- CLI mode output must be valid JSON format
- Only report:
  - pass count
  - fail count

No detailed per-test logs unless explicitly requested

---

## 10. Deployment Behavior

- DLL dependencies must be copied using deploy_vcpkg_deps_to_target
- Manual DLL handling is allowed only via existing deployment scripts
- Build output must remain in:
  D:\QtProject\build\bin

---

## 11. Entry Safety Rule

- main.cpp must handle mode switching between GUI and CLI
- CLI logic must NOT be separated into a different executable
- GUI logic must remain default behavior