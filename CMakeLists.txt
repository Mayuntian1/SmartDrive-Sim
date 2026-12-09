cmake_minimum_required(VERSION 3.16)
project(SmartDrive_Sim LANGUAGES CXX)

# 可选：构建 Qt6 Widgets 图形界面（默认关闭，保证核心零第三方依赖、可独立编译）
option(ENABLE_QT_GUI "Build the Qt6 Widgets graphical interface" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
    # /utf-8：源码与执行字符集均为 UTF-8，避免中文注释被按 GBK 误解析(C4819)
    add_compile_options(/W4 /permissive- /utf-8)
else ()
    add_compile_options(-Wall -Wextra -finput-charset=UTF-8 -fexec-charset=UTF-8)
endif ()

# ---- 核心静态库：仿真内核（src 下除控制台入口 main.cpp 外的全部实现）----
file(GLOB CORE_SOURCES CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/src/*.cpp")
list(REMOVE_ITEM CORE_SOURCES "${CMAKE_SOURCE_DIR}/src/main.cpp")

add_library(smartdrive_core STATIC ${CORE_SOURCES})
target_include_directories(smartdrive_core PUBLIC "${CMAKE_SOURCE_DIR}/include")

# ---- 控制台可执行程序（默认产物，零依赖）----
add_executable(SmartDriveSim src/main.cpp)
target_link_libraries(SmartDriveSim PRIVATE smartdrive_core)
# 让 Visual Studio 调试时工作目录为项目根，data/ 始终输出到项目内
set_target_properties(SmartDriveSim PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

# ---- 单元测试（零第三方依赖，assert 风格）----
enable_testing()
add_executable(smartdrive_tests tests/test_main.cpp)
target_link_libraries(smartdrive_tests PRIVATE smartdrive_core)
add_test(NAME smartdrive_tests COMMAND smartdrive_tests)

# ---- 轨迹 CSV 校验（需先运行 SmartDriveSim 生成 data/trajectory.csv）----
# 文件不存在时校验器返回 2，ctest 记为 Skipped，不阻塞其他测试
add_executable(smartdrive_csvcheck tests/validate_csv.cpp)
add_test(NAME smartdrive_csv COMMAND smartdrive_csvcheck "${CMAKE_SOURCE_DIR}/data/trajectory.csv")
set_tests_properties(smartdrive_csv PROPERTIES SKIP_RETURN_CODE 2)

# ---- 可选 Qt6 图形界面 ----
if (ENABLE_QT_GUI)
    find_package(Qt6 COMPONENTS Widgets REQUIRED)
    add_subdirectory(gui)
endif ()
