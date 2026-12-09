#!/usr/bin/env bash
# 刷新 swinx API 面门禁清单并重生成文档。
# 仅在确认改动了 swinx 的声明或实现后运行；不要手改生成的 JSON。
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO_ROOT="$(cd "${SCRIPT_DIR}/../../.." && pwd)"
cd "${REPO_ROOT}"

if [ ! -d swinx ]; then
    echo "[ERROR] 未找到 swinx 目录，当前仓库根目录: ${REPO_ROOT}" >&2
    exit 1
fi

PY="$(command -v python3 || true)"
if [ -z "${PY}" ]; then
    echo "[ERROR] 需要 python3" >&2
    exit 1
fi

echo "==> 刷新 api_scan.json"
"${PY}" swinx/doc/tools/api_scan.py

echo "==> 重生成 swinx-API实现清单.md"
"${PY}" swinx/doc/tools/gen_doc.py

echo "==> 校验门禁（--check 必须返回 0）"
"${PY}" swinx/doc/tools/api_scan.py --check

echo "==> 生成文件变更概览"
git status --short -- swinx/doc/tools/api_scan.json swinx/doc/tools/api_baseline.json swinx/doc/swinx-API实现清单.md || true
echo "完成。检查上述 diff 是否只含预期条目；--bless 只用于有意收敛能力，须在 PR 说明原因。"
