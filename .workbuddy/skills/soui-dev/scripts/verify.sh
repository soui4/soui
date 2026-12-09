#!/usr/bin/env bash
# 提交前自验证：构建 fun_test + 执行无头 CTest 门禁。
# 用法: verify.sh [build目录]  默认 build
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../../.." && pwd)"
cd "${REPO_ROOT}"

BUILD_DIR="${1:-build}"

echo "==> 配置 (${BUILD_DIR}, Debug)"
cmake -S . -B "${BUILD_DIR}" -DCMAKE_BUILD_TYPE=Debug

echo "==> 构建 fun_test"
cmake --build "${BUILD_DIR}" --config Debug --target fun_test --parallel

echo "==> 注册用例概览"
ctest --test-dir "${BUILD_DIR}" -N -L '^soui-headless$'

echo "==> 执行无头门禁"
ctest --test-dir "${BUILD_DIR}" -L '^soui-headless$' --output-on-failure

echo "完成。把上面的命令、用例数与结果写入 PR 或任务交接记录，并标注未覆盖的平台与场景。"
