#!/usr/bin/env bash
# ---------------------------------------------------------------------------
# MSVC 编译环境（何玉个人工具，不属于任务书分工文件）
#
# Git Bash 下直接调用 cl.exe 缺少 INCLUDE / LIB，会报
#   "fatal error C1083: 无法打开包括文件: vector"
# 本脚本等价于 vcvars64 的核心部分，可被 source 复用：
#   source tools/msvc_env.sh
#
# 注意：INCLUDE / LIB 必须是 Windows 风格（反斜杠、分号分隔），
#      PATH 必须是 POSIX 风格（正斜杠、冒号分隔）。
# ---------------------------------------------------------------------------

MSVC_ROOT_POSIX="/d/Visual Studio/Visual Studio 2022/Community/VC/Tools/MSVC/14.44.35207"
MSVC_ROOT_WIN='D:\Visual Studio\Visual Studio 2022\Community\VC\Tools\MSVC\14.44.35207'
SDK_ROOT_WIN='D:\Windows Kits\10'
SDK_VER="10.0.26100.0"

export INCLUDE="${MSVC_ROOT_WIN}\\include;${SDK_ROOT_WIN}\\Include\\${SDK_VER}\\ucrt;${SDK_ROOT_WIN}\\Include\\${SDK_VER}\\um;${SDK_ROOT_WIN}\\Include\\${SDK_VER}\\shared"
export LIB="${MSVC_ROOT_WIN}\\lib\\x64;${SDK_ROOT_WIN}\\Lib\\${SDK_VER}\\ucrt\\x64;${SDK_ROOT_WIN}\\Lib\\${SDK_VER}\\um\\x64"
# SDK 的 bin 目录提供 rc.exe / mt.exe 等资源工具，链接阶段必需
export PATH="${MSVC_ROOT_POSIX}/bin/Hostx64/x64:/d/Windows Kits/10/bin/${SDK_VER}/x64:${PATH}"

export CMAKE_BIN="/d/Visual Studio/Visual Studio 2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe"
export PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
export BUILD_DIR="${PROJECT_ROOT}/out/build/x64-Debug"
