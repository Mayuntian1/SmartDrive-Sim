cmake_minimum_required(VERSION 3.16)
project(SmartDrive_Sim LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# 收集 src 下所有实现（头文件统一放在 include）
file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS
     "${CMAKE_SOURCE_DIR}/src/*.cpp")

add_executable(SmartDriveSim ${SOURCES})
target_include_directories(SmartDriveSim PRIVATE
     "${CMAKE_SOURCE_DIR}/include")

# 让 Visual Studio 调试时工作目录为项目根，data/ 始终输出到项目内
set_target_properties(SmartDriveSim PROPERTIES
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")

if (MSVC)
    # /utf-8：源码与执行字符集均为 UTF-8，避免中文注释被按 GBK 误解析(C4819)
    target_compile_options(SmartDriveSim PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(SmartDriveSim PRIVATE -Wall -Wextra
        -finput-charset=UTF-8 -fexec-charset=UTF-8)
endif()
