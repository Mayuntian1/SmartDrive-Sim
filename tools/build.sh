#!/usr/bin/env bash
# ---------------------------------------------------------------------------
# 编译辅助脚本（何玉个人工具，不属于任务书分工文件）
#
# 用法：
#   bash tools/build.sh              # 增量编译主工程
#   bash tools/build.sh --rebuild    # 清理后全量编译
#   bash tools/build.sh --run        # 编译并运行控制台程序
# ---------------------------------------------------------------------------
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/msvc_env.sh"

DO_RUN=0
REBUILD=0
for arg in "$@"; do
    case "${arg}" in
        --run)     DO_RUN=1 ;;
        --rebuild) REBUILD=1 ;;
    esac
done

if [[ "${REBUILD}" == "1" ]]; then
    # CMake 在 Windows 上要求 Windows 风格路径（正斜杠也可，但盘符必须是 D:/ 形式）
    NINJA='D:/Visual Studio/Visual Studio 2022/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja/ninja.exe'
    CL='D:/Visual Studio/Visual Studio 2022/Community/VC/Tools/MSVC/14.44.35207/bin/Hostx64/x64/cl.exe'
    echo "[build] 清理后全量编译..."
    rm -rf "${BUILD_DIR}"
    "${CMAKE_BIN}" -S "${PROJECT_ROOT}" -B "${BUILD_DIR}" -G Ninja \
        -DCMAKE_MAKE_PROGRAM="${NINJA}" \
        -DCMAKE_CXX_COMPILER="${CL}" \
        -DCMAKE_BUILD_TYPE=Debug >/dev/null
fi

echo "[build] 编译 ${BUILD_DIR} ..."
"${CMAKE_BIN}" --build "${BUILD_DIR}"
echo "[build] 完成。"

if [[ "${DO_RUN}" == "1" ]]; then
    echo "[run] 启动 SmartDriveSim ..."
    cd "${PROJECT_ROOT}" && "${BUILD_DIR}/SmartDriveSim.exe"
fi
