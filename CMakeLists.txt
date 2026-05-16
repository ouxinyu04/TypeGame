project(TypeGame07 LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets Multimedia)
find_package(GTest CONFIG REQUIRED) # 引入 GTest/GMock

# 1. 逻辑层源码 (非 UI, 非 main)
set(CORE_HDR_FILES
    "common/audiomanager.h" 
    "common/config.h"
    "common/logmanager.h" 
    "common/trackmanager.h"
    "common/random.h"
    "common/timer.h"
    "common/wordprovider.h"
    "controller/commandparser.h"
    "controller/gamemanager.h"
    "games/applegame.h"
    "games/spacegame.h"
    "model/entity.h"
    "model/game.h"
    "model/score.h"
)

set(CORE_SRC_FILES
    "common/audiomanager.cpp"
    "common/logmanager.cpp" 
    "common/trackmanager.cpp"
    "controller/commandparser.cpp"
    "controller/gamemanager.cpp"
    "games/applegame.cpp"
    "games/spacegame.cpp"
    "model/game.cpp"
)

# 2. UI 层源码 (仅界面相关)
set(UI_CORE_FILES
    "common/basewindow.cpp"
    "ui/applegamewindow.cpp"
    "ui/mainmenuwindow.cpp"
    "ui/gamecardwidget.cpp"
    "ui/mainwindow.cpp"
    "ui/spacegamewindow.cpp"

)

set(UI_SRC_FILES
    "main.cpp"
    ${UI_CORE_FILES}
    "resources.qrc"
)

# 3. 声明静态库 (重点：这里统一叫 TypeGame07_Lib)
add_library(TypeGame07_Lib STATIC ${CORE_SRC_FILES} ${CORE_HDR_FILES})

# 修正：将库名统一为 TypeGame07_Lib
target_link_libraries(TypeGame07_Lib PUBLIC
    Qt5::Core
    Qt5::Gui
    Qt5::Widgets
    Qt5::Multimedia
    Qt5::Network
)

target_include_directories(TypeGame07_Lib PUBLIC 
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/common"
    "${CMAKE_CURRENT_SOURCE_DIR}/controller"
    "${CMAKE_CURRENT_SOURCE_DIR}/games"
    "${CMAKE_CURRENT_SOURCE_DIR}/model"
)

# 4. 主程序目标
add_executable(${PROJECT_NAME} WIN32 ${UI_SRC_FILES})
target_link_libraries(${PROJECT_NAME} PRIVATE TypeGame07_Lib Qt5::Widgets)
deploy_vcpkg_deps_to_target(${PROJECT_NAME})

# === 单元测试目标 ===
set(TEST_NAME "TypeGame07_Tests")

set(TEST_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_main.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_score.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_parser.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_applegame.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_gamemanager.cpp"
)

add_executable(${TEST_NAME} ${TEST_SOURCES} ${UI_CORE_FILES})

if(MSVC)
    target_link_options(${TEST_NAME} PRIVATE "/OPT:NOREF" "/OPT:NOICF")
endif()

target_link_libraries(${TEST_NAME} PRIVATE
    TypeGame07_Lib
    GTest::gtest
    GTest::gmock
    Qt5::Widgets
    Qt5::Multimedia
)

deploy_vcpkg_deps_to_target(${TEST_NAME})
# ========================================================