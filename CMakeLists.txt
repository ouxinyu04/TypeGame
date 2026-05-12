project(TypeGame06 LANGUAGES CXX)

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

# 2. UI 层源码
set(UI_CORE_FILES
    "common/basewindow.cpp"
    "ui/applegamewindow.cpp"
    "ui/mainwindow.cpp"
)

set(UI_SRC_FILES
    "main.cpp"
    ${UI_CORE_FILES}
    "resources.qrc"
)

# 3. 声明静态库 (被测对象)
add_library(TypeGame06_Lib STATIC ${CORE_SRC_FILES} ${CORE_HDR_FILES})
target_link_libraries(TypeGame06_Lib PUBLIC 
    Qt5::Core 
    Qt5::Gui 
    Qt5::Widgets 
    Qt5::Multimedia
)
target_include_directories(TypeGame06_Lib PUBLIC 
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/common"
    "${CMAKE_CURRENT_SOURCE_DIR}/controller"
    "${CMAKE_CURRENT_SOURCE_DIR}/games"
    "${CMAKE_CURRENT_SOURCE_DIR}/model"
)

# 4. 主程序目标
add_executable(${PROJECT_NAME} WIN32 ${UI_SRC_FILES})
target_link_libraries(${PROJECT_NAME} PRIVATE TypeGame06_Lib Qt5::Widgets)
deploy_vcpkg_deps_to_target(${PROJECT_NAME})

# 5. 单元测试目标
set(TEST_NAME "TypeGame_Tests")

# 将测试文件放在项目根目录下的 tests 文件夹中
set(TEST_SOURCES 
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_main.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_score.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_parser.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_applegame.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_gamemanager.cpp"
)

message(STATUS "Test Source 1: ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_score.cpp")
message(STATUS "Test Source 2: ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_parser.cpp")

add_executable(${TEST_NAME} ${TEST_SOURCES} ${UI_CORE_FILES}) 

if(MSVC)
    target_link_options(${TEST_NAME} PRIVATE "/OPT:NOREF" "/OPT:NOICF")
endif()

target_link_libraries(${TEST_NAME} PRIVATE 
    TypeGame06_Lib 
    GTest::gtest 
    GTest::gmock
    Qt5::Widgets 
    Qt5::Multimedia
)
