#!/usr/bin/env python3
"""检查 SOUI 仓库文件的 UTF-8 BOM 是否符合所在模块的编码口径。

用法:
    python3 check_bom.py <path> [<path> ...] [--expect bom|nobom|either] [--strict]

默认规则（--expect auto）:
    - swinx/ 下的文件 -> 无 BOM（见 swinx/AGENTS.md §10）
    - .xml 文件       -> 接受无 BOM（既有 demo 资源现状），但给出提示
    - 其余源码文件     -> 必须有 BOM（根 AGENTS.md）

退出码: 出现不匹配时返回 1，否则返回 0。--strict 会把 XML 无 BOM 的提示也视为失败。
"""

import os
import sys

BOM = b"\xef\xbb\xbf"
SOURCE_EXTS = (".cpp", ".h", ".hpp", ".inl", ".c", ".cc", ".xml")


def expected_for(path):
    normalized = path.replace(os.sep, "/")
    if "/swinx/" in normalized or normalized.startswith("swinx/"):
        return "nobom", "swinx 子模块新文件无 BOM"
    if path.lower().endswith(".xml"):
        return "either", "XML 既有资源可能无 BOM，新增按根 AGENTS.md 要求带 BOM"
    return "bom", "根 AGENTS.md 要求源码 UTF-8 + BOM"


def collect(paths):
    files = []
    for item in paths:
        if os.path.isfile(item):
            files.append(item)
        elif os.path.isdir(item):
            for root, dirs, names in os.walk(item):
                dirs[:] = [d for d in dirs if d not in (".git", "build", ".workbuddy")]
                for name in names:
                    if name.lower().endswith(SOURCE_EXTS):
                        files.append(os.path.join(root, name))
        else:
            print("[WARN] 路径不存在: %s" % item)
    return files


def main(argv):
    paths = []
    expect_override = None
    strict = False
    i = 0
    while i < len(argv):
        arg = argv[i]
        if arg == "--expect":
            if i + 1 >= len(argv):
                print("[ERROR] --expect 缺少参数")
                return 2
            expect_override = argv[i + 1]
            if expect_override not in ("bom", "nobom", "either"):
                print("[ERROR] --expect 只接受 bom / nobom / either")
                return 2
            i += 2
            continue
        if arg == "--strict":
            strict = True
            i += 1
            continue
        paths.append(arg)
        i += 1

    if not paths:
        print(__doc__)
        return 2

    files = collect(paths)
    bad = 0
    warnings = 0
    for path in files:
        with open(path, "rb") as handle:
            head = handle.read(3)
        has_bom = head == BOM
        expected, reason = expected_for(path)
        if expect_override is not None:
            expected = expect_override
            reason = "命令行 --expect 覆盖"

        if expected == "bom" and not has_bom:
            print("[FAIL] 缺少 BOM: %s (%s)" % (path, reason))
            bad += 1
        elif expected == "nobom" and has_bom:
            print("[FAIL] 不应有 BOM: %s (%s)" % (path, reason))
            bad += 1
        elif expected == "either" and not has_bom:
            print("[WARN] 无 BOM: %s (%s)" % (path, reason))
            warnings += 1
            if strict:
                bad += 1
        else:
            print("[ OK ] %s" % path)

    print("检查 %d 个文件，失败 %d，提示 %d" % (len(files), bad, warnings))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
