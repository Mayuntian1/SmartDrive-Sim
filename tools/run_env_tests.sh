#!/usr/bin/env bash
# ---------------------------------------------------------------------------
# 环境模块单元测试运行脚本（何玉个人工具，不属于任务书分工文件）
#
# 用法： bash tools/run_env_tests.sh
# 独立编译 tests_env/test_env_module.cpp + 环境模块源文件，不依赖主工程构建。
# ---------------------------------------------------------------------------
set -euo pipefail
source "$(dirname "${BASH_SOURCE[0]}")/msvc_env.sh"

OUT_DIR="${PROJECT_ROOT}/out/env_tests"
mkdir -p "${OUT_DIR}"

# cl 的 -Fo 路径不支持 POSIX 绝对路径（会重复盘符前缀），故切到项目根用相对路径输出
cd "${PROJECT_ROOT}"

echo "[test] 编译环境模块单元测试 ..."
cl -nologo -EHsc -std:c++17 -utf-8 \
    -I"include" \
    "tests_env/test_env_module.cpp" \
    "src/Road.cpp" \
    "src/Vehicle.cpp" \
    "src/Scenario.cpp" \
    -Fe:"out/env_tests/test_env_module.exe" \
    -Fo:"out/env_tests/" \
    -link -incremental:no

echo
echo "[test] 编译场景行为验证 ..."
cl -nologo -EHsc -std:c++17 -utf-8 \
    -I"include" \
    "tests_env/test_scenario_behavior.cpp" \
    "src/Road.cpp" \
    "src/Vehicle.cpp" \
    "src/Scenario.cpp" \
    "src/IDM.cpp" \
    "src/MOBIL.cpp" \
    -Fe:"out/env_tests/test_scenario_behavior.exe" \
    -Fo:"out/env_tests/" \
    -link -incremental:no

echo
echo "[test] 运行：环境模块单元测试 ..."
"${OUT_DIR}/test_env_module.exe"
echo
echo "[test] 运行：场景行为验证 ..."
"${OUT_DIR}/test_scenario_behavior.exe"
