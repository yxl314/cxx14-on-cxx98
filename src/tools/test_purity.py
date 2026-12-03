#!/usr/bin/env python3
"""测试纯净度守卫（Phase 0 测试重写，task-45）。

把「黑盒铁律」与「假绿来源」机器化，扫描新测试体系（tests/unit/** 与
tests/negative/**；tests/integration/composite legacy 语料跳过，Phase 2 重写）：

  ① include detail：测试 TU 只允许 `<cxx14/cxx14.hpp>` 或模块聚合头
     `<cxx14/<模块>/<模块>.hpp>`；禁止 `<cxx14/detail/...>` 与
     `<cxx14/<模块>/detail/...>`（白盒测试一律 FAIL）。
  ② 恒真断言：EXPECT_TRUE(true)/EXPECT_FALSE(false)/`|| true`/同一表达式
     EXPECT_EQ(x, x) 等模式 → FAIL（这种断言永不失败 = 假绿）。
  ③ 自带 main：gtest TU 不得自带 main（与 gtest_main 链接冲突且绕过框架）。
  ④ 运行时跳过：GTEST_SKIP / DISABLED_ / printf("SKIP")/“跳过” 文案 → FAIL
     （跳过不得冒充通过；平台不支持的接口应走负向/条件编译并写清理由）。
  ⑤ 相对路径 include：quoted include 含 ".." 或绝对路径/`include/` → FAIL
     （黑盒测试只经公开头；相对路径还破坏可移植性）。
  附加：
  * 每个 gtest 文件至少 1 条 EXPECT_/ASSERT_（无断言 TEST = 空测试）；
  * oracle/*_stdref.cpp（C++14 参考侧）不得 include `<cxx14/...>`（参考侧必须
    是独立 std:: 实现，否则双标准差分退化为自我比较）；
  * 负向用例 NEG-EXPECT 必须是**措辞无关正则**：禁止绑定编译器文案
    （gcc/clang/msvc/mingw/cc1plus/note:/warning:/<source>/in expansion of）。

用法
  python3 src/tools/test_purity.py --repo src
  python3 src/tools/test_purity.py --repo src --gate
  python3 src/tools/test_purity.py --repo src --module type_traits
退出码：0 = 合规；1 = 有违规（--gate 下）。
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
UMBRELLA_TEST_DIR = "cxx14"
LEGACY_DIRS = ("tests/integration/composite",)

INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]')
DETAIL_INCLUDE_RE = re.compile(r'^cxx14/(?:detail/|[^/]+/detail/)')
QUOTED_REL_RE = re.compile(r'^\s*#\s*include\s*"([^"]+)"')
MAIN_RE = re.compile(r'^\s*int\s+main\s*\(', re.M)
TEST_MACRO_RE = re.compile(r'\bTEST(_F)?\s*\(')
ASSERT_MACRO_RE = re.compile(r'\b(?:EXPECT|ASSERT)_[A-Z_]+\s*\(')

# 恒真/恒假断言模式（误报率优先：只匹配无争议的形态）
TAUTOLOGY_PATTERNS = [
    (re.compile(r'\b(?:EXPECT|ASSERT)_TRUE\s*\(\s*(?:true|1|!0)\s*\)'),
     "恒真断言 EXPECT_TRUE(true)"),
    (re.compile(r'\b(?:EXPECT|ASSERT)_FALSE\s*\(\s*(?:false|0|!1)\s*\)'),
     "恒真断言 EXPECT_FALSE(false)"),
    (re.compile(r'\|\|\s*true\b'), "恒真表达式 `|| true`"),
    (re.compile(r'&&\s*true\b'), "恒真表达式 `&& true`"),
    (re.compile(r'\b(?:EXPECT|ASSERT)_(?:EQ|NE)\s*\(\s*([A-Za-z_]\w*)\s*,\s*\1\s*\)'),
     "同操作数 EXPECT_EQ(x, x)（恒真）"),
    (re.compile(r'\b(?:EXPECT|ASSERT)_TRUE\s*\(\s*([A-Za-z_]\w*)\s*==\s*\1\s*\)'),
     "同操作数 EXPECT_TRUE(x == x)（恒真）"),
    (re.compile(r'\bassert\s*\(\s*(?:true|1)\s*\)'), "恒真 assert(true)"),
    (re.compile(r'\bstatic_assert\s*\(\s*(?:true|1)\s*,'), "恒真 static_assert(true)"),
]

# 运行时跳过/禁用
SKIP_PATTERNS = [
    (re.compile(r'\bGTEST_SKIP\s*\('), "运行时 GTEST_SKIP()"),
    (re.compile(r'\bDISABLED_[A-Za-z0-9_]*\s*\('), "DISABLED_ 前缀测试（被 gtest 跳过）"),
    (re.compile(r'printf\s*\([^;]{0,300}"[^"]*(?:SKIP|跳过|skip)'),
     "打印运行时跳过文案"),
    (re.compile(r'std::cout\s*<<[^;]{0,300}"[^"]*(?:SKIP|跳过|skip)'),
     "打印运行时跳过文案"),
]

NEG_EXPECT_RE = re.compile(r'^[ \t]*//[ \t]*NEG-EXPECT:[ \t]*(.+?)[ \t]*$', re.M)
NEG_LINE_RE = re.compile(r'//[ \t]*NEG-LINE\b')
# 负向用例措辞无关：禁止绑定编译器标识与诊断排版 token（只描述语言语义）。
NEG_WORDING_BANNED = re.compile(
    r'\b(?:gcc|g\+\+|clang|clang\+\+|msvc|cc1plus|mingw)\b|'
    r'\bnote\s*:|\bwarning\s*:|<source>|in expansion of', re.IGNORECASE)


def read_text(path):
    return open(path, encoding="utf-8", errors="replace").read()


def walk_files(base):
    out = []
    for dirpath, dirnames, filenames in os.walk(base):
        dirnames.sort()
        for fn in sorted(filenames):
            out.append(os.path.join(dirpath, fn))
    return out


def check_gtest_file(path, rel, problems):
    """gtest TU（*_test.cpp）的黑盒/纯净度检查。"""
    text = read_text(path)
    if not TEST_MACRO_RE.search(text):
        problems.append("%s: 没有任何 TEST()/TEST_F()（空测试=假 PASS）" % rel)
    if not ASSERT_MACRO_RE.search(text):
        problems.append("%s: 没有任何 EXPECT_/ASSERT_ 断言（空测试=假 PASS）" % rel)
    if MAIN_RE.search(text):
        problems.append("%s: 禁止自带 main()（gtest_main 提供入口）" % rel)
    for pattern, why in TAUTOLOGY_PATTERNS:
        for m in pattern.finditer(text):
            line = text[:m.start()].count("\n") + 1
            problems.append("%s:%d: %s" % (rel, line, why))
    for pattern, why in SKIP_PATTERNS:
        for m in pattern.finditer(text):
            line = text[:m.start()].count("\n") + 1
            problems.append("%s:%d: %s" % (rel, line, why))


def check_includes(path, rel, problems, is_stdref=False):
    for lineno, line in enumerate(read_text(path).splitlines(), 1):
        m = INCLUDE_RE.match(line)
        if not m:
            continue
        hdr = m.group(1)
        if DETAIL_INCLUDE_RE.match(hdr):
            problems.append("%s:%d: 测试 TU 禁止 include detail 头：%s" %
                            (rel, lineno, hdr))
        if is_stdref and hdr.startswith("cxx14/"):
            problems.append(
                "%s:%d: oracle 参考侧不得 include cxx14 头（必须独立 std:: 实现）：%s"
                % (rel, lineno, hdr))
        q = QUOTED_REL_RE.match(line)
        if q:
            inc = q.group(1)
            if ".." in inc or inc.startswith("/") or inc.startswith("include/") \
                    or "/include/" in inc:
                problems.append(
                    "%s:%d: 禁止相对路径/绝对路径 include：\"%s\"（黑盒只经公开头）"
                    % (rel, lineno, inc))


def check_negative_file(path, rel, problems):
    text = read_text(path)
    for lineno, line in enumerate(text.splitlines(), 1):
        m = INCLUDE_RE.match(line)
        if m and DETAIL_INCLUDE_RE.match(m.group(1)):
            problems.append("%s:%d: 负向用例禁止 include detail 头：%s" %
                            (rel, lineno, m.group(1)))
    expects = NEG_EXPECT_RE.findall(text)
    if len(expects) != 1:
        problems.append("%s: NEG-EXPECT 必须恰有 1 条（实际 %d 条）" %
                        (rel, len(expects)))
    else:
        banned = NEG_WORDING_BANNED.search(expects[0])
        if banned:
            problems.append(
                "%s: NEG-EXPECT 绑定编译器文案 %r；负向正则必须措辞无关"
                "（只描述语言语义）" % (rel, banned.group(0)))
    if not NEG_LINE_RE.search(text):
        problems.append("%s: 缺少 NEG-LINE 标记" % rel)


def main():
    ap = argparse.ArgumentParser(description="测试纯净度守卫（Phase 0，task-45）")
    ap.add_argument("--repo", default="src", help="项目 src 目录（默认 src）")
    ap.add_argument("--gate", action="store_true", help="门禁模式：违规退出 1")
    ap.add_argument("--module", default="",
                    help="只检查某个模块（tests/unit/<模块>/ 与 "
                         "tests/negative/<模块>/）")
    args = ap.parse_args()
    root = os.path.abspath(args.repo)
    tests_root = os.path.join(root, "tests")
    modules = [args.module] if args.module else \
        PUBLIC_MODULES + [UMBRELLA_TEST_DIR]
    for m in modules:
        if m != UMBRELLA_TEST_DIR and m not in PUBLIC_MODULES:
            print("test_purity: ERROR: 未知模块 %s" % m)
            return 2

    problems = []
    scanned = 0
    unit_root = os.path.join(tests_root, "unit")
    for m in modules:
        mdir = os.path.join(unit_root, m)
        if not os.path.isdir(mdir):
            continue
        oracle_root = os.path.join(mdir, "oracle")
        for path in walk_files(mdir):
            if os.path.isdir(oracle_root) and \
                    path.startswith(oracle_root + os.sep):
                continue
            if not path.endswith("_test.cpp"):
                continue
            rel = os.path.relpath(path, root).replace(os.sep, "/")
            scanned += 1
            check_includes(path, rel, problems)
            check_gtest_file(path, rel, problems)
        if os.path.isdir(oracle_root):
            for path in walk_files(oracle_root):
                rel = os.path.relpath(path, root).replace(os.sep, "/")
                is_stdref = path.endswith("_stdref.cpp")
                check_includes(path, rel, problems, is_stdref=is_stdref)

    neg_root = os.path.join(tests_root, "negative")
    for m in modules:
        mdir = os.path.join(neg_root, m)
        if not os.path.isdir(mdir):
            continue
        for path in walk_files(mdir):
            if path.endswith(".cpp"):
                rel = os.path.relpath(path, root).replace(os.sep, "/")
                scanned += 1
                check_negative_file(path, rel, problems)

    print("== 测试纯净度（扫描 %d 个新测试 TU%s）" %
          (scanned, "；legacy 语料 %s 跳过（Phase 2 重写）" %
           ", ".join(LEGACY_DIRS)))
    print("   规则：①include detail ②恒真断言 ③自带 main ④运行时跳过 "
          "⑤相对路径 include ⑥NEG-EXPECT 措辞无关")
    if problems:
        for p in problems:
            print("  FAIL %s" % p)
        print("小结：FAIL（%d 项）" % len(problems))
        return 1 if args.gate else 0
    print("小结：PASS（无 detail 依赖/恒真断言/自带 main/运行时跳过/相对路径"
          " include；负向正则措辞无关）")
    return 0


if __name__ == "__main__":
    sys.exit(main())
