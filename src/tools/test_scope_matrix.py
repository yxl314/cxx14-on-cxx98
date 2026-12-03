#!/usr/bin/env python3
"""测试范围矩阵守卫：公开测试源码 → 18 个公开模块映射（task-27）。

规则
  * 公开模块恰好 18 项：algorithm atomic bitset chrono concurrency container
    error functional iterator memory move smart_ptr tuple typeindex type_traits
    utility variadic + 伞头 cxx14.hpp；
  * 公开测试 = tests/unit/<模块>/*_test.cpp 与 tests/integration/<模块>/*_test.cpp
    （cxx14.hpp 伞头的映射目录为 tests/unit/cxx14/）；
  * 每个公开模块必须至少有一个公开测试源；否则 FAIL（--gate）；
  * 公开测试不得 include detail/模块 detail 头（与 check_test_includes.py 双保险）；
  * 公开测试源必须真实执行：至少一个 TEST()/TEST_F()，且不得自带 main()
    （空测试/无断言的“PASS”等于假绿）；
  * 公开模块目录只允许顶层 *_test.cpp：出现子目录或其它文件即 FAIL
    （这些资产不会被 CMake 的 *_test.cpp glob 注册，属于未注册测试）；
  * 公开测试源不得打印运行时跳过文案（SKIP/跳过）——跳过不得冒充通过；
  * infra owner 目录（unit/numeric、unit/smoke、integration/composite、
    integration/composite/cross；结构性归属，非放行白名单）不计入公开矩阵；出现未分类的 unit/integration
    目录同样 FAIL，防止测试悄悄长出 19 号模块。

用法：
  python3 src/tools/test_scope_matrix.py --repo src          # 打印映射表
  python3 src/tools/test_scope_matrix.py --repo src --gate   # 门禁（缺模块/未分类目录/ detail 即 FAIL）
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
INFRA_UNIT_DIRS = {"numeric", "smoke"}
INFRA_INTEGRATION_DIRS = {"composite"}

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*<([^>]+)>')
DETAIL_RE = re.compile(r'^cxx14/(?:detail/|[^/]+/detail/)')
TEST_MACRO_RE = re.compile(r'\bTEST(_F)?\s*\(')
MAIN_RE = re.compile(r'^\s*int\s+main\s*\(', re.M)
SKIP_PRINT_RE = re.compile(r'printf\s*\([^;]{0,400}"[^"]*(?:SKIP|跳过)',
                           re.IGNORECASE)


def aggregate_modules(include_root):
    mods = set()
    root = os.path.join(include_root, "cxx14")
    if os.path.isdir(root):
        for name in os.listdir(root):
            if os.path.isfile(os.path.join(root, name, name + ".hpp")):
                mods.add(name)
    return mods


def read_includes(path):
    out = []
    for line in open(path, encoding="utf-8", errors="replace"):
        m = INCLUDE_RE.match(line)
        if m and m.group(1).startswith("cxx14/"):
            out.append(m.group(1))
    return out


# 差分测试的配套资产：不是独立 gtest TU，而是被某个 *_test.cpp / 独立 TU 使用的
# 用例清单或「另一方言」参照 TU，由 CMakeLists 显式注册（见 type_traits 的双标准
# 三 TU 方案：impl 用 C++98、std_ref 用 C++14、gtest 运行期比对）。
# 它们出现在公开模块目录是**设计如此**，不算未注册资产；新增此类文件必须同时在
# 此登记（门禁仍会拦下真正遗漏注册的资产）。
AUX_TEST_ASSETS = frozenset([
    "type_traits_cxx14_diff_cases.hpp",
    "type_traits_cxx14_diff_cases.inc",
    "type_traits_cxx14_diff_impl.cpp",
    "type_traits_cxx14_diff_std_ref.cpp",
])


def collect_sources(tests_root, kind, dirs):
    out = []
    base = os.path.join(tests_root, kind)
    if not os.path.isdir(base):
        return out
    for d in dirs:
        p = os.path.join(base, d)
        if not os.path.isdir(p):
            continue
        for fn in sorted(os.listdir(p)):
            if fn.endswith("_test.cpp"):
                out.append(os.path.join(p, fn))
    return out


def main():
    ap = argparse.ArgumentParser(description="18 公开模块测试范围矩阵")
    ap.add_argument("--repo", default="src", help="项目 src 目录（默认 src）")
    ap.add_argument("--gate", action="store_true", help="门禁模式：不合规退出 1")
    args = ap.parse_args()
    root = os.path.abspath(args.repo)
    include_root = os.path.join(root, "include")
    tests_root = os.path.join(root, "tests")

    aggregates = aggregate_modules(include_root)
    expected_aggregates = set(PUBLIC_MODULES)
    problems = []
    if aggregates != expected_aggregates:
        problems.append("include/cxx14 聚合头模块与 18 项清单不一致：多=%s 缺=%s" %
                        (sorted(aggregates - expected_aggregates),
                         sorted(expected_aggregates - aggregates)))

    # 目录 owner 检查：unit/integration 下只允许公开模块目录 + infra owner 目录（无放行名单）。
    for kind, infra in (("unit", INFRA_UNIT_DIRS),
                        ("integration", INFRA_INTEGRATION_DIRS)):
        base = os.path.join(tests_root, kind)
        if not os.path.isdir(base):
            continue
        for name in sorted(os.listdir(base)):
            p = os.path.join(base, name)
            if not os.path.isdir(p):
                continue
            if name in PUBLIC_MODULES:
                continue
            if name in infra:
                continue
            if kind == "unit" and name == UMBRELLA_TEST_DIR:
                continue
            problems.append("未分类 %s 测试目录：tests/%s/%s" % (kind, kind, name))

    # 公开模块目录卫生：只允许顶层 *_test.cpp（防未注册测试资产/嵌套目录）。
    public_dirs = [(kind, name) for kind in ("unit", "integration")
                   for name in PUBLIC_MODULES]
    public_dirs.append(("unit", UMBRELLA_TEST_DIR))
    for kind, name in public_dirs:
        base = os.path.join(tests_root, kind, name)
        if not os.path.isdir(base):
            continue
        for entry in sorted(os.listdir(base)):
            entry_path = os.path.join(base, entry)
            rel_entry = "tests/%s/%s/%s" % (kind, name, entry)
            if os.path.isdir(entry_path):
                problems.append(
                    "公开模块目录出现子目录（不会被 CMake 注册）：%s"
                    % rel_entry)
            elif not entry.endswith("_test.cpp") and entry not in AUX_TEST_ASSETS:
                problems.append(
                    "公开模块目录出现非 *_test.cpp 文件（未注册测试资产）：%s"
                    % rel_entry)

    # 公开测试映射：目录即主模块；include 扫描做 detail 双保险 + 记录直接模块。
    mapping = dict((m, []) for m in PUBLIC_MODULES + [UMBRELLA_MODULE])
    source_count = 0
    for kind in ("unit", "integration"):
        dirs = list(PUBLIC_MODULES)
        if kind == "unit":
            dirs.append(UMBRELLA_TEST_DIR)
        for src in collect_sources(tests_root, kind, dirs):
            source_count += 1
            rel = os.path.relpath(src, root).replace(os.sep, "/")
            moddir = os.path.basename(os.path.dirname(src))
            primary = UMBRELLA_MODULE if moddir == UMBRELLA_TEST_DIR else moddir
            mapping[primary].append(rel)
            for hdr in read_includes(src):
                if DETAIL_RE.match(hdr):
                    problems.append("%s 直接 include detail 头：%s" %
                                    (rel, hdr))
            text = open(src, encoding="utf-8", errors="replace").read()
            if not TEST_MACRO_RE.search(text):
                problems.append(
                    "%s 没有任何 TEST()/TEST_F() 用例（空测试等于假 PASS）"
                    % rel)
            if MAIN_RE.search(text):
                problems.append(
                    "%s 自带 main()（与 gtest_main 链接冲突）" % rel)
            if SKIP_PRINT_RE.search(text):
                problems.append(
                    "%s 打印运行时跳过文案（不得用跳过冒充通过）" % rel)

    missing = [m for m in PUBLIC_MODULES + [UMBRELLA_MODULE]
               if not mapping[m]]
    for m in missing:
        problems.append("公开模块无 CTest 测试源：%s" % m)

    print("== 公开模块测试范围矩阵（%d 个公开测试源）" % source_count)
    for m in PUBLIC_MODULES + [UMBRELLA_MODULE]:
        items = mapping[m]
        rep = items[0] if items else "-"
        print("  %-12s %2d  %s" % (m, len(items), rep))
    infra_assets = []
    for kind, dirs in (("unit", sorted(INFRA_UNIT_DIRS)),
                       ("integration", sorted(INFRA_INTEGRATION_DIRS))):
        for d in dirs:
            p = os.path.join(tests_root, kind, d)
            if os.path.isdir(p):
                n = len([f for f in os.listdir(p) if f.endswith("_test.cpp")])
                infra_assets.append("tests/%s/%s=%d" % (kind, d, n))
    cross = os.path.join(tests_root, "integration", "composite", "cross")
    if os.path.isdir(cross):
        infra_assets.append("composite/cross=%d" %
                            len([f for f in os.listdir(cross)
                                 if f.endswith((".cpp", ".cpp.in"))]))
    print("  infra 单列资产（不计入公开矩阵）：%s" % ", ".join(infra_assets))
    if problems:
        for p in problems:
            print("  FAIL %s" % p)
        print("小结：FAIL（%d 项）" % len(problems))
        return 1 if args.gate else 0
    print("小结：PASS（18 模块均有公开测试源；无 detail 测试；无未分类目录）")
    return 0


if __name__ == "__main__":
    sys.exit(main())
