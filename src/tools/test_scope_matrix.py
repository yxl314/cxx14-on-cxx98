#!/usr/bin/env python3
"""测试范围矩阵守卫（Phase 0 测试重写，task-45）。

与旧版（task-27）的区别
  * 目录结构：公开测试**只**注册 `tests/unit/<模块>/*_test.cpp`（GLOB 自动发现）；
    旧 `tests/integration/<模块>/` 已删除，`tests/integration/` 只保留
    `composite/` 旧语料（Phase 2 重写，标 cxx14_legacy_corpus）。
  * 辅助资产改为**路径白名单**：`tests/unit/<模块>/oracle/**` 整目录是双标准
    oracle 差分资产（任意 `.hpp/.inc` + `<name>_stdref.cpp`），不需要人工清单，
    避免「加一个 aux 文件就假红」。
  * 负向用例：`tests/negative/<模块>/**`，`*.cpp` 必须自带 NEG-EXPECT/NEG-LINE
    （措辞无关正则由 tools/test_purity.py 深查），允许 `.txt` 期望文件。
  * 空测试集（Phase 0 初始状态）只做**结构检查**即 PASS；`--require-tests`
    严格模式才要求 18 个公开模块各 >=1 个 `*_test.cpp`（模块任务陆续交付后
    由 CI/验收任务开启，模块任务永远不需要改 CMakeLists）。

规则汇总
  * include/cxx14 的 18 个聚合头必须与清单完全一致；
  * tests/unit 下只允许 18 模块目录 + 伞头目录 cxx14；tests/integration 下只允许
    composite；tests/negative 下只允许 18 模块目录；
  * tests/unit/<模块>/ 顶层只允许 `<name>_test.cpp` 与 `oracle/` 目录；
  * oracle/ 内允许任意 .hpp/.inc/.md；`.cpp` 必须命名 `<name>_stdref.cpp`，且
    必须有配对的顶层 `<name>_test.cpp`（防未注册资产/孤儿参考侧）；
  * 公开测试源不得 include detail 头（与 test_purity.py 双保险）；不得出现旧的
    `*_cxx14_diff_test.cpp` 命名（双标准差分统一走 oracle/ 机制）；
  * `--require-tests`：18 个公开模块各需 >=1 个公开测试源（伞头 cxx14 也要求）。

用法
  python3 src/tools/test_scope_matrix.py --repo src
  python3 src/tools/test_scope_matrix.py --repo src --gate
  python3 src/tools/test_scope_matrix.py --repo src --gate --require-tests
退出码：0 = PASS；1 = FAIL（--gate 下）。
"""
from __future__ import print_function

import argparse
import os
import re
import sys

PUBLIC_MODULES = [
    "algorithm", "atomic", "bitset", "chrono", "concurrency", "container",
    "error", "functional", "iterator", "memory", "move", "smart_ptr", "tuple",
    "typeindex", "type_traits", "utility", "variadic",
]
UMBRELLA_MODULE = "cxx14.hpp"
UMBRELLA_TEST_DIR = "cxx14"
# tests/integration 只保留的旧语料目录（Phase 2 重写，不计公开矩阵）
LEGACY_INTEGRATION_DIRS = {"composite"}
# Phase 2 集成测试目录（复合日常调用线，标签 cxx14_integration；
# 不属于旧语料，也不计入 18 单模块矩阵）
NEW_INTEGRATION_DIRS = ["phase2"]

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*<([^>]+)>')
DETAIL_RE = re.compile(r'^cxx14/(?:detail/|[^/]+/detail/)')
NEG_EXPECT_RE = re.compile(r'^[ \t]*//[ \t]*NEG-EXPECT:[ \t]*(.+)$', re.M)
NEG_LINE_RE = re.compile(r'//[ \t]*NEG-LINE\b')
LEGACY_DIFF_NAME_RE = re.compile(r'_cxx14_diff_test\.cpp$')
ORACLE_STDREF_RE = re.compile(r'_stdref\.cpp$')

ORACLE_ALLOWED_EXTS = (".hpp", ".inc", ".md")
NEG_ALLOWED_EXTS = (".cpp", ".txt", ".hpp", ".inc", ".md")


def read_text(path):
    return open(path, encoding="utf-8", errors="replace").read()


def aggregate_modules(include_root):
    mods = set()
    root = os.path.join(include_root, "cxx14")
    if os.path.isdir(root):
        for name in os.listdir(root):
            if os.path.isfile(os.path.join(root, name, name + ".hpp")):
                mods.add(name)
    return mods


def listdir_sorted(path):
    if not os.path.isdir(path):
        return []
    return sorted(os.listdir(path))


def walk_files(base):
    out = []
    for dirpath, dirnames, filenames in os.walk(base):
        dirnames.sort()
        for fn in sorted(filenames):
            out.append(os.path.join(dirpath, fn))
    return out


def check_include_purity(rel, path, problems):
    for line in read_text(path).splitlines():
        m = INCLUDE_RE.match(line)
        if m and DETAIL_RE.match(m.group(1)):
            problems.append("%s 直接 include detail 头：%s" % (rel, m.group(1)))


def check_oracle_assets(module_dir, rel_dir, problems):
    """oracle/ 路径白名单：任意 hpp/inc/md；cpp 只能是 <name>_stdref.cpp 且有配对测试。"""
    oracle = os.path.join(module_dir, "oracle")
    top_tests = set()
    for fn in listdir_sorted(module_dir):
        if fn.endswith("_test.cpp"):
            top_tests.add(fn[:-len("_test.cpp")])
    for path in walk_files(oracle):
        rel = rel_dir + "/" + os.path.basename(path)
        name = os.path.basename(path)
        lower = name.lower()
        if ORACLE_STDREF_RE.search(name):
            base = name[:-len("_stdref.cpp")]
            if base not in top_tests:
                problems.append(
                    "%s 是孤儿 oracle 参考侧（缺少 test 侧 oracle/%s_stdref.cpp "
                    "<-> %s_test.cpp 配对）" % (rel, base, base))
            # 参考侧被测侧共享声明只允许 include 公开头或 oracle/ 内本地文件
            check_include_purity(rel, path, problems)
            continue
        if lower.endswith(".cpp"):
            problems.append(
                "%s 非法 oracle 源（oracle/ 内 .cpp 只允许 <name>_stdref.cpp；"
                "其它辅助逻辑放 .hpp/.inc）" % rel)
            continue
        if not lower.endswith(ORACLE_ALLOWED_EXTS):
            problems.append(
                "%s 非法 oracle 资产扩展名（只允许 .hpp/.inc/.md 或 "
                "<name>_stdref.cpp）" % rel)


def check_module_unit_dir(tests_root, module, problems, mapping):
    module_dir = os.path.join(tests_root, "unit", module)
    if not os.path.isdir(module_dir):
        return
    rel_dir = "tests/unit/%s" % module
    for entry in listdir_sorted(module_dir):
        path = os.path.join(module_dir, entry)
        rel = rel_dir + "/" + entry
        if os.path.isdir(path):
            if entry != "oracle":
                problems.append(
                    "%s 出现非 oracle 子目录（不会被 CMake 自动注册；辅助资产"
                    "请放 oracle/）" % rel)
            continue
        if entry == "README.md":
            continue
        if LEGACY_DIFF_NAME_RE.search(entry):
            problems.append(
                "%s 使用旧差分命名；双标准差分请用 oracle/<name>_stdref.cpp "
                "机制（见 docs/test-spec.md）" % rel)
            continue
        if entry.endswith("_test.cpp"):
            mapping[module].append(rel)
            text = read_text(path)
            if not re.search(r'\bTEST(_F)?\s*\(', text):
                problems.append(
                    "%s 没有任何 TEST()/TEST_F() 用例（空测试等于假 PASS）" % rel)
            check_include_purity(rel, path, problems)
            continue
        problems.append(
            "%s 是未登记资产（公开模块顶层只允许 *_test.cpp 与 oracle/ 目录）"
            % rel)
    check_oracle_assets(module_dir, rel_dir, problems)


def check_unit_tree(tests_root, problems, mapping):
    base = os.path.join(tests_root, "unit")
    for entry in listdir_sorted(base):
        path = os.path.join(base, entry)
        if not os.path.isdir(path):
            problems.append("tests/unit/%s 是未归类文件（只允许模块目录）" % entry)
            continue
        if entry in PUBLIC_MODULES:
            check_module_unit_dir(tests_root, entry, problems, mapping)
        elif entry == UMBRELLA_TEST_DIR:
            check_module_unit_dir(tests_root, entry, problems, mapping)
        else:
            problems.append(
                "未分类 unit 测试目录：tests/unit/%s（18 公开模块之外不得"
                "自行长目录）" % entry)


def check_integration_tree(tests_root, problems):
    base = os.path.join(tests_root, "integration")
    for entry in listdir_sorted(base):
        path = os.path.join(base, entry)
        if not os.path.isdir(path):
            problems.append("tests/integration/%s 是未归类文件（旧语料已迁走）" % entry)
            continue
        if entry not in LEGACY_INTEGRATION_DIRS and entry not in NEW_INTEGRATION_DIRS:
            problems.append(
                "tests/integration/%s 不是允许的旧语料目录；新测试请放 "
                "tests/unit/<模块>/" % entry)


def check_negative_tree(tests_root, problems):
    base = os.path.join(tests_root, "negative")
    for entry in listdir_sorted(base):
        path = os.path.join(base, entry)
        if not os.path.isdir(path):
            problems.append(
                "tests/negative/%s 是未归类文件（负向用例按模块目录归档）" % entry)
            continue
        if entry not in PUBLIC_MODULES and entry != UMBRELLA_TEST_DIR:
            problems.append(
                "tests/negative/%s 未分类（负向用例目录必须是 18 公开模块之一"
                "或伞头目录 %s）" % (entry, UMBRELLA_TEST_DIR))
            continue
        for neg in walk_files(path):
            rel = "tests/negative/%s/%s" % (
                entry, os.path.relpath(neg, path).replace(os.sep, "/"))
            lower = os.path.basename(neg).lower()
            if lower.endswith(NEG_ALLOWED_EXTS) is False:
                problems.append(
                    "%s 非法负向资产扩展名（只允许 .cpp/.txt/.hpp/.inc/.md）" % rel)
                continue
            if not lower.endswith(".cpp"):
                continue
            text = read_text(neg)
            expects = NEG_EXPECT_RE.findall(text)
            if len(expects) != 1:
                problems.append(
                    "%s NEG-EXPECT 必须恰有 1 条（实际 %d 条）" % (rel, len(expects)))
            if not NEG_LINE_RE.search(text):
                problems.append("%s 缺少 NEG-LINE 标记" % rel)
            check_include_purity(rel, neg, problems)


def main():
    ap = argparse.ArgumentParser(description="公开模块测试范围矩阵守卫（Phase 0）")
    ap.add_argument("--repo", default="src", help="项目 src 目录（默认 src）")
    ap.add_argument("--gate", action="store_true", help="门禁模式：不合规退出 1")
    ap.add_argument("--require-tests", action="store_true",
                    help="严格模式：18 个公开模块各需 >=1 个 *_test.cpp")
    args = ap.parse_args()
    root = os.path.abspath(args.repo)
    include_root = os.path.join(root, "include")
    tests_root = os.path.join(root, "tests")

    aggregates = aggregate_modules(include_root)
    expected = set(PUBLIC_MODULES)
    problems = []
    if aggregates != expected:
        problems.append(
            "include/cxx14 聚合头模块与 18 项清单不一致：多=%s 缺=%s" %
            (sorted(aggregates - expected), sorted(expected - aggregates)))

    mapping = dict((m, []) for m in PUBLIC_MODULES + [UMBRELLA_TEST_DIR])
    check_unit_tree(tests_root, problems, mapping)
    check_integration_tree(tests_root, problems)
    check_negative_tree(tests_root, problems)

    # 严格模式（Phase 1+）：18 个公开模块各需 >=1 个公开测试源。
    pending_modules = []
    for m in PUBLIC_MODULES:
        if not mapping[m]:
            pending_modules.append(m)
    if args.require_tests and pending_modules:
        for m in pending_modules:
            problems.append("公开模块无 CTest 测试源：%s（要求 >=1 个 "
                            "tests/unit/%s/*_test.cpp）" % (m, m))

    public_count = sum(len(v) for v in mapping.values())
    print("== 公开模块测试范围矩阵（%d 个公开测试源，%d 个模块有测试）" %
          (public_count, len([m for m in PUBLIC_MODULES
                              if mapping[m]])))
    for m in PUBLIC_MODULES + [UMBRELLA_TEST_DIR]:
        items = mapping[m]
        rep = items[0] if items else "-"
        label = UMBRELLA_MODULE if m == UMBRELLA_TEST_DIR else m
        print("  %-12s %2d  %s" % (label, len(items), rep))

    legacy = []
    composite = os.path.join(tests_root, "integration", "composite")
    if os.path.isdir(composite):
        legacy.append("tests/integration/composite=%d" %
                      len([f for f in walk_files(composite)
                           if f.endswith((".cpp", ".hpp"))]))
    gcc_dir = os.path.join(tests_root, "gcc")
    if os.path.isdir(gcc_dir):
        legacy.append("tests/gcc=%d" % len(walk_files(gcc_dir)))
    print("  legacy 旧语料（cxx14_legacy_corpus，不计覆盖率/契约）：%s" %
          (", ".join(legacy) if legacy else "-"))

    negative_count = len([f for f in walk_files(os.path.join(tests_root, "negative"))
                          if f.endswith(".cpp")])
    print("  负向用例：%d 个（tests/negative/<模块>/）" % negative_count)

    if pending_modules:
        if args.require_tests:
            pass  # 已计入 problems
        else:
            print("  Phase 0 结构模式：%d 个模块尚无测试（--require-tests 严格"
                  "模式下会 FAIL）：%s" % (len(pending_modules),
                                           " ".join(pending_modules)))

    if problems:
        for p in problems:
            print("  FAIL %s" % p)
        print("小结：FAIL（%d 项）" % len(problems))
        return 1 if args.gate else 0
    print("小结：PASS（结构合规；%s）" %
          ("18 模块均有测试源" if not pending_modules
           else "Phase 0 空测试集/部分模块待交付"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
