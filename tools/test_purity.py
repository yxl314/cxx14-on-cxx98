#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""测试纯净度门禁（test purity guard）——新测试架构的「黑盒铁律」机器化。

范围（tests/README.md 定义的新架构；旧 oracle/api_probe/gcc/msvc 资产已删除）：
  * 单元：``tests/unit/<模块>/<topic>_test.cpp``（gtest，gtest_main 提供入口）；
  * 集成：``tests/integration/<topic>_test.cpp``（gtest）；
  * 回归：``tests/regression/<module>/hunt_r*_<bugid>_test.cpp``（gtest，
    防已修复缺陷回退；与单元/集成同一 R1–R8 纪律，不是扫描盲区）；
  * C++14 标准模式：``tests/cxx14/<module>/*_test.cpp``（gtest；type_traits 的
    标准版本分支，源文件级 -std=c++14 编译；目录名/编译标准不同，但 R1–R8
    同一纪律——标准档自检由 CMake 注入宏，不在测试源码里写探测宏/预处理分支）；
  * 负向：``tests/negative/**/*.cpp``（必须编译失败，独立目录）；
  * 辅助 TU：``<stem>_<xxx>.cpp``（同目录、非 ``_test.cpp``，链接进测试目标）。

规则（每条独立 PASS/FAIL 行，零白名单、零豁免）：
  R1 只允许 include 伞头 ``<cxx14/cxx14.hpp>``、顶层基础公开头
     （``<cxx14/version.hpp>`` / ``<cxx14/cstdint.hpp>`` / ``<cxx14/cstddef.hpp>``，
     由档案 ``top_allowed_files`` 声明）或模块聚合头
     ``<cxx14/<module>/<module>.hpp>``；禁止细头、``detail/``、裸 ``<bits/*>``；
  R2 禁平台/编译器/语言标准分支：``#if/#ifdef/#ifndef/#elif``（任何）、
     ``_MSC_VER``/``__GNUC__``/``__clang__``/``__cplusplus``/``_MSVC_LANG``/
     ``__has_*`` 探测宏、``#pragma`` 编译器抑制；**唯一例外**是公开能力宏守卫的
     精确形态 ``#if defined(<能力宏>) && <能力宏>``（宏名由项目档案
     ``test.purity_capability_guards`` 声明，如 chrono steady_clock 的
     ``CXX14_CHRONO_HAS_STEADY_CLOCK``）；配对 ``#else/#endif`` 允许，其余任何
     条件分支仍 FAIL；
  R3 禁系统/平台头（``<pthread.h>``、``<windows.h>``、``<unistd.h>``、``<sys/*>``、
     ``<mach/*>``、``<linux/*>`` 等）；
  R4 禁相对/绝对路径 include（quoted 含 ``..`` 或 ``/`` 开头 / Windows 盘符）；
  R5 gtest TU 禁自带 ``main()``、禁运行时跳过（``GTEST_SKIP``/``DISABLED_``/
     打印跳过文案）、禁恒真/恒假断言（沿用旧实现判定集合）；
  R6 每个 ``*_test.cpp`` 至少 1 个 ``TEST()``/``TEST_F()`` 且至少 1 条断言；
  R7 负向用例规格：每个 ``tests/negative/**/*.cpp`` 恰 1 条 ``NEG-EXPECT`` +
     必有 ``NEG-LINE``，且 ``NEG-EXPECT`` 不得绑定编译器文案/``note:``/``warning:``；
  R8 测试不得引用已删资产（``tests/api_probe``/``oracle/``/``conformance.hpp``/
     ``CONFORMANCE-ROW`` 等）。

辅助 TU 只纳入 R1/R2/R3/R4（不要求 TEST/断言）；负向用例只在 R1–R4/R7/R8 范围内；
gtest TU 适用全部规则。

设计约定：去注释/字符串、include 解析、文件遍历、PASS/FAIL 与统一小结复用
``tools/gate/``（profile/layout/source/results）；项目事实（包名/模块/目录）
全部来自 ``tools/gate/profiles/<name>.json``；本工具零 allowlist。

用法：
  python3 tools/test_purity.py --repo . --gate
  python3 tools/test_purity.py --repo . --module typeindex --gate
  python3 tools/test_purity.py --repo . --json
  python3 tools/test_purity.py --selftest
退出码：0 = 合规；1 = 有违规；2 = 用法/环境错误。
"""
from __future__ import print_function

import argparse
import contextlib
import io
import json
import os
import re
import shutil
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)

from gate.console import configure_stdio  # noqa: E402
from gate import profile                                    # noqa: E402
from gate.layout import (EXIT_FAIL, EXIT_OK, EXIT_USAGE,    # noqa: E402
                         resolve_repo)
from gate.results import Results                            # noqa: E402
from gate.selftest import SelfChecks                        # noqa: E402
from gate.source import (INCLUDE_ANY_RE, iter_files,        # noqa: E402
                         line_of, parse_includes,           # noqa: E402
                         read_text, rel_posix,              # noqa: E402
                         strip_code, write_text)

PROF = profile.load()

# -- 项目事实（项目档案；新架构的测试体系约定在此集中声明） --------------------
PKG = PROF.package
UNIT_DIR = PROF.test("unit_dir", "tests/unit")
INTEGRATION_DIR = PROF.test("integration_dir", "tests/integration")
NEGATIVE_DIR = PROF.test("negative_dir", "tests/negative")
REGRESSION_DIR = PROF.test("regression_dir", "tests/regression")
STD14_DIR = PROF.test("std14_dir", "")
MODULES = PROF.modules + [PKG]
GTEST_SUFFIX = "_test.cpp"

# 规则编号 → 标题（顺序即输出顺序；FAIL 明细按此分组）。
RULES = (
    ("R1", "只许 include 伞头/模块聚合头（禁 detail/细头/<bits/*>）"),
    ("R2", "禁平台/编译器/标准分支（#if 族/探测宏/#pragma；能力宏守卫除外）"),
    ("R3", "禁系统/平台头（pthread.h/windows.h/unistd.h/sys/* 等）"),
    ("R4", "禁相对/绝对路径 quoted include"),
    ("R5", "gtest TU：禁自带 main()/运行时跳过/恒真恒假断言"),
    ("R6", "gtest TU：必须含 TEST()/TEST_F() 与至少 1 条断言"),
    ("R7", "负向用例：恰 1 条 NEG-EXPECT + NEG-LINE + 措辞无关"),
    ("R8", "测试不得引用已删资产（api_probe/oracle/conformance.hpp 等）"),
)
RULE_IDS = tuple(rid for rid, _title in RULES)

# R1：伞头、顶层基础公开头与模块聚合头的合法形态。
UMBRELLA = PROF.umbrella or "%s/%s.hpp" % (PKG, PKG)
# 顶层基础公开头（version.hpp / cstdint.hpp / cstddef.hpp 等，档案
# top_allowed_files 声明）：与伞头同级，是公开面而不是 detail/ 细头。
TOP_PUBLIC_HEADERS = frozenset(
    "%s/%s" % (PKG, name) for name in PROF.top_allowed_files)
AGGREGATE_RE = re.compile(
    r"^%s/([^/]+)/\1\.hpp$" % re.escape(PKG))

# R2：预处理分支 / 编译器探测宏 / pragma 抑制。
PREPROC_BRANCH_RE = re.compile(r"^[ \t]*#[ \t]*(?:if|ifdef|ifndef|elif)\b")
# 公开能力宏守卫（契约允许的唯一 #if 形态）：`#if defined(M) && M`。
# 宏名来自项目档案 `test.purity_capability_guards`（gate 框架零项目字符串）。
CAPABILITY_GUARDS = tuple(PROF.test("purity_capability_guards", ()))
if CAPABILITY_GUARDS:
    CAPABILITY_GUARD_RE = re.compile(
        r"^[ \t]*#[ \t]*if[ \t]+defined[ \t]*\([ \t]*(?P<macro>%s)"
        r"[ \t]*\)[ \t]*&&[ \t]*(?P=macro)[ \t]*$"
        % "|".join(re.escape(m) for m in CAPABILITY_GUARDS))
else:
    CAPABILITY_GUARD_RE = None
PRAGMA_RE = re.compile(r"^[ \t]*#[ \t]*pragma\b", re.M)
COMPILER_MACRO_RE = re.compile(
    r"\b(?:_MSC_VER|__GNUC__|__clang__|__cplusplus|_MSVC_LANG|"
    r"__has_[A-Za-z0-9_]+)\b")

# R3：系统/平台头（显式集合 + 目录前缀；不把标准无后缀头误判为平台头）。
PLATFORM_HEADERS = frozenset((
    "pthread.h", "windows.h", "unistd.h", "dlfcn.h", "fcntl.h", "io.h",
    "process.h", "direct.h", "conio.h", "tchar.h", "crtdbg.h", "intrin.h",
    "x86intrin.h", "arm_neon.h", "winsock2.h", "ws2tcpip.h", "semaphore.h",
    "mach.h", "sysctl.h", "crtdefs.h", "vcruntime.h",
))
PLATFORM_PREFIXES = ("sys/", "mach/", "linux/", "asm/", "pthread/",
                     "windows/", "bits/", "winnt", "winsock")

# R4：quoted include 的相对/绝对路径。
WINDOWS_ABS_RE = re.compile(r"^[A-Za-z]:[\\/]")

# R5：gtest TU 自带 main / 运行时跳过 / 恒真恒假断言（沿用旧实现判定集合）。
MAIN_RE = re.compile(r"^\s*int\s+main\s*\(", re.M)
SKIP_PATTERNS = (
    (re.compile(r"\bGTEST_SKIP\s*\("), "运行时 GTEST_SKIP()"),
    (re.compile(r"\bDISABLED_[A-Za-z0-9_]*\s*\("),
     "DISABLED_ 宏调用（被 gtest 跳过）"),
    (re.compile(r"\bTEST(?:_F)?\s*\([^)\n]*\bDISABLED_[A-Za-z0-9_]+"),
     "DISABLED_ 前缀测试名（被 gtest 静默跳过）"),
    (re.compile(r'(?:printf|fprintf|std::cout|std::cerr)\b[^;]{0,300}'
                r'"[^"]*(?:SKIP|跳过|skip)'),
     "打印运行时跳过文案"),
)
TAUTOLOGY_PATTERNS = (
    (re.compile(r"\b(?:EXPECT|ASSERT)_TRUE\s*\(\s*(?:true|1|!0)\s*\)"),
     "恒真断言 EXPECT_TRUE(true)"),
    (re.compile(r"\b(?:EXPECT|ASSERT)_FALSE\s*\(\s*(?:false|0|!1)\s*\)"),
     "恒真断言 EXPECT_FALSE(false)"),
    (re.compile(r"\|\|\s*true\b"), "恒真表达式 `|| true`"),
    (re.compile(r"&&\s*true\b"), "恒真表达式 `&& true`"),
    (re.compile(r"\b(?:EXPECT|ASSERT)_(?:EQ|NE)\s*\(\s*([A-Za-z_]\w*)\s*,"
                r"\s*\1\s*\)"), "同操作数 EXPECT_EQ(x, x)（恒真）"),
    (re.compile(r"\b(?:EXPECT|ASSERT)_TRUE\s*\(\s*([A-Za-z_]\w*)\s*==\s*"
                r"\1\s*\)"), "同操作数 EXPECT_TRUE(x == x)（恒真）"),
    (re.compile(r"\bassert\s*\(\s*(?:true|1)\s*\)"), "恒真 assert(true)"),
    (re.compile(r"\bstatic_assert\s*\(\s*(?:true|1)\s*,"),
     "恒真 static_assert(true, ...)"),
)
# R5/R6：TEST 与断言宏（去注释后匹配，避免文档注释里的示例被误判）。
TEST_MACRO_RE = re.compile(r"\bTEST(?:_F)?\s*\(")
ASSERT_MACRO_RE = re.compile(r"\b(?:EXPECT|ASSERT)_[A-Z_]+\s*\(")

# R7：负向用例 NEG-EXPECT / NEG-LINE 与措辞无关守卫。
NEG_EXPECT_RE = re.compile(r"^[ \t]*//[ \t]*NEG-EXPECT:[ \t]*(.+?)[ \t]*$", re.M)
NEG_LINE_RE = re.compile(r"//[ \t]*NEG-LINE\b")
NEG_WORDING_BANNED = re.compile(
    r"\b(?:gcc|g\+\+|clang|clang\+\+|msvc|cc1plus|mingw)\b|"
    r"\bnote\s*:|\bwarning\s*:|<source>|in expansion of", re.IGNORECASE)

# R8：已删除的旧测试资产（新架构不再使用）。
DELETED_ASSETS = (
    (re.compile(r"api_probe", re.IGNORECASE),
     "引用已删除的 tests/api_probe 资产"),
    (re.compile(r"conformance\.hpp", re.IGNORECASE),
     "引用已删除的 tests/api_probe/conformance.hpp"),
    (re.compile(r"CONFORMANCE-ROW"),
     "引用已废弃的 CONFORMANCE-ROW 探针体系"),
    (re.compile(r"conformance_guard", re.IGNORECASE),
     "引用已删除的 tools/conformance_guard.py"),
    (re.compile(r"\boracle/", re.IGNORECASE),
     "引用已删除的 oracle/ 双标准差分资产"),
    (re.compile(r"\b_stdref\b", re.IGNORECASE),
     "引用已删除的 *_stdref.cpp 参考侧资产"),
)


class ScanResult(object):
    """一次扫描的登记簿：按规则分组的违规 + 各类被检文件清单。"""

    def __init__(self):
        self.violations = dict((rid, []) for rid in RULE_IDS)
        self.gtest = []                 # gtest TU（单元 + 集成 + 回归）
        self.aux = []                   # 辅助 TU（非 _test.cpp）
        self.negative = []              # 负向用例
        self.regression = []            # 回归目录下的 .cpp（gtest + 辅助）
        self.std14 = []                 # C++14 标准模式目录下的 .cpp（gtest + 辅助）

    def add(self, rule, rel, lineno, why):
        loc = rel if lineno is None else "%s:%d" % (rel, lineno)
        self.violations[rule].append("%s: %s" % (loc, why))

    def total(self):
        return sum(len(items) for items in self.violations.values())

    def files_checked(self):
        # regression 的 .cpp 已分别计入 gtest/aux（不重复计数）。
        return len(self.gtest) + len(self.aux) + len(self.negative)


# ---------------------------------------------------------------------------
# 逐文件规则
# ---------------------------------------------------------------------------
def _is_platform_header(header):
    h = header.lower().replace("\\", "/")
    return h in PLATFORM_HEADERS or any(h.startswith(p) for p in PLATFORM_PREFIXES)


def check_includes(res, rel, raw):
    """R1 cxx14 include 白名单、R3 平台头、R4 相对/绝对路径。"""
    # HUNT-R3：续行合并后解析，`#include \\` + 头名不得绕过 R1/R3/R4。
    for lineno, header, quote in parse_includes(raw):
        if header.startswith(PKG + "/"):
            if header not in TOP_PUBLIC_HEADERS \
                    and not AGGREGATE_RE.match(header):
                res.add("R1", rel, lineno,
                        "只许 include 伞头 %s / 顶层公开头 / 模块聚合头 %s/<m>/<m>.hpp；"
                        "禁止细头/detail：%s"
                        % (UMBRELLA, PKG, header))
        if _is_platform_header(header):
            res.add("R3", rel, lineno,
                    "禁止系统/平台头：%s（测试必须跨平台语义一致）" % header)
        if quote == '"' and (".." in header or header.startswith("/")
                             or WINDOWS_ABS_RE.match(header)):
            res.add("R4", rel, lineno,
                    '禁止相对/绝对路径 include："%s"' % header)


def _is_capability_guard(line):
    """公开能力宏守卫的精确形态（仅 `#if defined(M) && M`；#else/#endif 不拦）。"""
    return bool(CAPABILITY_GUARD_RE and CAPABILITY_GUARD_RE.match(line))


def check_platform_branch(res, rel, stripped):
    """R2 平台/编译器/语言标准分支与 pragma 抑制（在去注释文本上匹配）。"""
    for lineno, line in enumerate(stripped.splitlines(), 1):
        if not PREPROC_BRANCH_RE.match(line):
            continue
        if _is_capability_guard(line):
            continue
        res.add("R2", rel, lineno,
                "禁止测试内的条件编译分支（#if/#ifdef/#ifndef/#elif）；"
                "仅允许 `#if defined(<能力宏>) && <能力宏>` 形态的公开能力守卫")
    for m in PRAGMA_RE.finditer(stripped):
        res.add("R2", rel, line_of(stripped, m.start()),
                "禁止 #pragma 编译器抑制/平台开关")
    for m in COMPILER_MACRO_RE.finditer(stripped):
        res.add("R2", rel, line_of(stripped, m.start()),
                "禁止编译器/语言标准探测宏：%s" % m.group(0))


def check_gtest(res, rel, raw, stripped):
    """R5 gtest TU 纪律、R6 非空测试。"""
    if not TEST_MACRO_RE.search(stripped):
        res.add("R6", rel, None, "没有任何 TEST()/TEST_F()（空测试 = 假 PASS）")
    if not ASSERT_MACRO_RE.search(stripped):
        res.add("R6", rel, None,
                "没有任何 EXPECT_/ASSERT_ 断言（空测试 = 假 PASS）")
    m = MAIN_RE.search(stripped)
    if m:
        res.add("R5", rel, line_of(stripped, m.start()),
                "禁止自带 main()（gtest_main 提供入口）")
    for pattern, why in TAUTOLOGY_PATTERNS:
        for m in pattern.finditer(stripped):
            res.add("R5", rel, line_of(stripped, m.start()), why)
    for pattern, why in SKIP_PATTERNS:
        for m in pattern.finditer(raw):
            res.add("R5", rel, line_of(raw, m.start()), why)


def check_negative(res, rel, raw):
    """R7 负向用例规格（NEG-EXPECT 恰 1 条 + NEG-LINE + 措辞无关）。"""
    expects = NEG_EXPECT_RE.findall(raw)
    if len(expects) != 1:
        res.add("R7", rel, None,
                "NEG-EXPECT 必须恰有 1 条（实际 %d 条）" % len(expects))
    else:
        banned = NEG_WORDING_BANNED.search(expects[0])
        if banned:
            res.add("R7", rel, None,
                    "NEG-EXPECT 绑定编译器文案 %r；负向正则必须措辞无关"
                    "（只描述语言语义）" % banned.group(0))
    if not NEG_LINE_RE.search(raw):
        res.add("R7", rel, None, "缺少 NEG-LINE 标记")


def check_deleted_assets(res, rel, raw):
    """R8 不得引用已删除的旧测试资产。"""
    for pattern, why in DELETED_ASSETS:
        for m in pattern.finditer(raw):
            res.add("R8", rel, line_of(raw, m.start()), why)


# ---------------------------------------------------------------------------
# 扫描
# ---------------------------------------------------------------------------
def _walk_cpp(root):
    return iter_files(root, (".cpp",)) if os.path.isdir(root) else []


def _scope_files(root, modules, kind):
    """返回某个测试类别下待检的 .cpp 绝对路径。

    kind = unit/integration/negative/regression/std14；回归与 C++14 标准模式目录
    按模块子目录组织，因此与 unit 一样支持 --module 过滤。
    """
    sub = {"unit": UNIT_DIR, "integration": INTEGRATION_DIR,
           "negative": NEGATIVE_DIR, "regression": REGRESSION_DIR,
           "std14": STD14_DIR}[kind]
    base = os.path.join(root, sub)
    if modules and kind != "integration":
        out = []
        for module in modules:
            out.extend(_walk_cpp(os.path.join(base, module)))
        return sorted(out)
    return _walk_cpp(base)


def scan(root, modules=None):
    """扫描新测试架构，返回 :class:`ScanResult`。

    modules 缺省 = 全量（单元 + 集成 + 回归 + 负向 + C++14 标准模式）；给定
    --module 时只查该模块的单元/回归/C++14 标准模式测试与负向用例（集成测试
    无法按模块归属，模块模式不纳入）。
    """
    res = ScanResult()
    unit_files = _scope_files(root, modules, "unit")
    integ_files = [] if modules else _scope_files(root, None, "integration")
    neg_files = _scope_files(root, modules, "negative")
    regr_files = _scope_files(root, modules, "regression")
    std14_files = _scope_files(root, modules, "std14")
    regr_set = set(regr_files)
    std14_set = set(std14_files)

    for path in unit_files + integ_files + regr_files + std14_files:
        rel = rel_posix(path, root)
        if path in regr_set:
            res.regression.append(rel)
        if path in std14_set:
            res.std14.append(rel)
        raw = read_text(path)
        stripped = strip_code(raw)
        check_includes(res, rel, raw)
        check_platform_branch(res, rel, stripped)
        check_deleted_assets(res, rel, raw)
        if path.endswith(GTEST_SUFFIX):
            res.gtest.append(rel)
            check_gtest(res, rel, raw, stripped)
        else:
            res.aux.append(rel)

    for path in neg_files:
        rel = rel_posix(path, root)
        raw = read_text(path)
        stripped = strip_code(raw)
        res.negative.append(rel)
        check_includes(res, rel, raw)
        check_platform_branch(res, rel, stripped)
        check_deleted_assets(res, rel, raw)
        check_negative(res, rel, raw)
    return res


# ---------------------------------------------------------------------------
# 报告
# ---------------------------------------------------------------------------
def report(root, res, gate_mode=True, verbose=False):
    """打印检查报告并返回进程退出码（违规 1 / 全绿 0）。"""
    total = res.total()
    print("== 测试纯净度门禁（新测试架构；profile=%s）" % PROF.name)
    print("   仓库根：%s" % root)
    print("   扫描：gtest TU %d 个（%s、%s、%s、%s）；辅助 TU %d 个；负向用例"
          " %d 个（%s/**/*.cpp）；合计 %d 个 .cpp（其中回归目录 %d 个、"
          "C++14 标准模式目录 %d 个）"
          % (len(res.gtest), UNIT_DIR, INTEGRATION_DIR, REGRESSION_DIR,
             STD14_DIR or "<未声明>", len(res.aux), len(res.negative),
             NEGATIVE_DIR, res.files_checked(), len(res.regression),
             len(res.std14)))
    print("   白名单：无（零 allowlist；违规只能改测试）")
    if verbose:
        print("   扫描清单：")
        for label, files in (("gtest", res.gtest), ("aux", res.aux),
                             ("negative", res.negative)):
            for rel in files:
                print("     [%-8s] %s" % (label, rel))
    if total:
        print("\n违规明细（共 %d 处）：" % total)
        for rid, _title in RULES:
            for item in res.violations[rid]:
                print("  [%s] %s" % (rid, item))
        print("")
    results = Results()
    for rid, title in RULES:
        bad = res.violations[rid]
        hint = "；".join(bad[:3]) + ("；…" if len(bad) > 3 else "")
        results.add("%s %s" % (rid, title), "违规 %d 处" % len(bad),
                    not bad, hint, klass=("A" if bad else None))
    print("\n   规则计数：%s" % "  ".join(
        "%s=%d" % (rid, len(res.violations[rid])) for rid in RULE_IDS))
    print("   门禁模式：%s（违规退出 1，全绿退出 0）"
          % ("--gate" if gate_mode else "手工（同一判定口径）"))
    rc = results.summary()
    return EXIT_OK if rc == 0 else EXIT_FAIL


# ---------------------------------------------------------------------------
# 自检：合成树正例/反例（每类违规都必须被判 FAIL；干净树必须 PASS）
# ---------------------------------------------------------------------------
_CLEAN_GTEST = """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveSmoke, Basic)
{
    EXPECT_EQ(2, 1 + 1);
}
"""

_CLEAN_AUX = """\
#include <cxx14/move/move.hpp>

int move_probe_aux = 0;
"""

_CLEAN_NEGATIVE = """\
// NEG-EXPECT: no matching function
// NEG-LINE
#include <cxx14/move/move.hpp>

int main()
{
    return 0;
}
"""


_CLEAN_STD14_GTEST = """\
#include <cxx14/type_traits/type_traits.hpp>
#include <gtest/gtest.h>

static_assert(CXX14_TEST_STD_LEVEL >= 201402L, "must be C++14 standard mode");

TEST(TypeTraitsCxx14Purity, Clean)
{
    EXPECT_EQ(3, 1 + 2);
}
"""

_BAD_STD14_PREPROC = """\
#include <cxx14/type_traits/type_traits.hpp>
#include <gtest/gtest.h>

#if __cplusplus >= 201402L
TEST(TypeTraitsCxx14Purity, BadBranch)
{
    EXPECT_EQ(3, 1 + 2);
}
#endif
"""

_CLEAN_CAPABILITY_GUARD = """\
#include <cxx14/chrono/chrono.hpp>
#include <gtest/gtest.h>

#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && CXX14_CHRONO_HAS_STEADY_CLOCK
TEST(ChronoSteadyGuard, Available)
{
    EXPECT_EQ(1, 1);
}
#else
TEST(ChronoSteadyGuard, Absent)
{
    EXPECT_EQ(1, 1);
}
#endif
"""


def _build_clean_tree(root):
    """全部规则都合规的合成树（正例：单元 gtest + 辅助 TU + 集成 + 负向）。"""
    write_text(os.path.join(root, "tests/unit/move/move_smoke_test.cpp"), _CLEAN_GTEST)
    write_text(os.path.join(root, "tests/unit/move/move_smoke_tu1.cpp"), _CLEAN_AUX)
    write_text(os.path.join(root, "tests/unit/chrono/chrono_guard_test.cpp"),
               _CLEAN_CAPABILITY_GUARD)
    write_text(os.path.join(root, "tests/integration/move_algo_test.cpp"), _CLEAN_GTEST)
    write_text(os.path.join(root, "tests/regression/move/hunt_r1_c1_01_test.cpp"),
               _CLEAN_GTEST)
    write_text(os.path.join(root, "tests/negative/move/neg_swap_nocopy.cpp"), _CLEAN_NEGATIVE)


# (相对路径, 内容)；每条规则至少一个反例文件。
_BAD_FIXTURES = (
    # R1：detail 细头 / 模块内细头
    ("tests/unit/move/detail_include_test.cpp", """\
#include <cxx14/move/detail/impl.hpp>
#include <gtest/gtest.h>

TEST(MoveDetailInclude, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    # R2：条件编译分支 + 编译器探测宏
    ("tests/unit/move/platform_branch_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

#if defined(_MSC_VER)
#define MOVE_PLATFORM 1
#endif

TEST(MovePlatformBranch, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    # R2：能力宏守卫的错误形态（#ifdef / 非唯一允许形态）仍必须 FAIL
    ("tests/unit/move/bad_guard_test.cpp", """\
#include <cxx14/chrono/chrono.hpp>
#include <gtest/gtest.h>

#ifdef CXX14_CHRONO_HAS_STEADY_CLOCK
TEST(ChronoBadGuard, Ifdef)
{
    EXPECT_EQ(2, 1 + 1);
}
#endif
"""),
    # R2：pragma 编译器抑制
    ("tests/unit/move/pragma_test.cpp", """\
#pragma GCC diagnostic ignored "-Wunused"
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MovePragma, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    # R3：系统/平台头
    ("tests/unit/move/sys_header_test.cpp", """\
#include <pthread.h>
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveSysHeader, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    # R4：相对路径 quoted include
    ("tests/unit/move/relative_include_test.cpp", """\
#include "../move/impl.hpp"
#include <gtest/gtest.h>

TEST(MoveRelativeInclude, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    # R5：自带 main / GTEST_SKIP / DISABLED_ / 恒真断言
    ("tests/unit/move/own_main_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveOwnMain, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}

int main()
{
    return 0;
}
"""),
    ("tests/unit/move/runtime_skip_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveRuntimeSkip, Bad)
{
    GTEST_SKIP();
    EXPECT_EQ(2, 1 + 1);
}
"""),
    ("tests/unit/move/disabled_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveDisabled, DISABLED_Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    ("tests/unit/move/tautology_test.cpp", """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveTautology, Bad)
{
    EXPECT_TRUE(true);
}
"""),
    # R6：空测试（无 TEST/断言）
    ("tests/unit/move/empty_test.cpp", """\
/* 空测试：既无 TEST() 也无断言。 */
int move_empty_probe = 0;
"""),
    # 辅助 TU（非 _test.cpp）：只受 R1–R4 约束，不要求 TEST/断言。
    ("tests/unit/move/aux_detail_tu1.cpp", """\
#include <cxx14/move/detail/impl.hpp>

int move_aux_bad = 0;
"""),
    # R7：负向规格缺失 / 措辞绑定
    ("tests/negative/move/neg_bad_spec.cpp", """\
#include <cxx14/move/move.hpp>
"""),
    ("tests/negative/move/neg_bad_wording.cpp", """\
// NEG-EXPECT: gcc: error: no matching function
// NEG-LINE
#include <cxx14/move/move.hpp>
"""),
    # 回归目录同样纳入 R1–R8（不是扫描盲区）。
    ("tests/regression/move/hunt_r1_c1_02_test.cpp", """\
#include <cxx14/move/detail/impl.hpp>
#include <gtest/gtest.h>

// REGRESSION: HUNT-R1-C1-02
TEST(MoveRegressionDetailInclude, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    # R8：已删资产引用
    ("tests/unit/move/deleted_asset_test.cpp", """\
/* 旧 assets：api_probe/conformance.hpp + CONFORMANCE-ROW 已删除。 */
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveDeletedAsset, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
)


def _build_bad_tree(root):
    for rel, text in _BAD_FIXTURES:
        write_text(os.path.join(root, rel), text)


def _std14_scope_checks(tmp, checks):
    """C++14 标准模式目录的扫描自证：纳入扫描、不因目录放宽 R1/R2。"""
    clean = os.path.join(tmp, "std14_clean")
    write_text(os.path.join(
        clean, STD14_DIR, "type_traits/type_traits_cxx14_clean_test.cpp"),
        _CLEAN_STD14_GTEST)
    res = scan(clean, None)
    checks.expect("C++14 标准模式目录纳入扫描：1 个 TU、0 违规",
                  len(res.std14) == 1 and res.total() == 0,
                  "std14=%s 违规 %d" % (res.std14, res.total()))
    mod_res = scan(clean, ["type_traits"])
    checks.expect("C++14 标准模式目录 --module 过滤生效",
                  len(mod_res.std14) == 1 and mod_res.total() == 0,
                  "std14=%s" % mod_res.std14)
    bad = os.path.join(tmp, "std14_bad")
    write_text(os.path.join(
        bad, STD14_DIR, "type_traits/type_traits_cxx14_branch_test.cpp"),
        _BAD_STD14_PREPROC)
    write_text(os.path.join(
        bad, STD14_DIR, "type_traits/detail_include_test.cpp"),
        "#include <cxx14/type_traits/detail/impl.hpp>\n")
    bad_res = scan(bad, None)
    checks.expect("C++14 标准模式目录不是纯净度盲区：预处理分支/探测宏仍判 R2",
                  any("cxx14/" in x for x in bad_res.violations["R2"]),
                  "R2=%s" % bad_res.violations["R2"][:2])
    checks.expect("C++14 标准模式目录仍受 R1（禁 detail/细头）约束",
                  any("cxx14/" in x for x in bad_res.violations["R1"]),
                  "R1=%s" % bad_res.violations["R1"][:2])


def selftest():
    """合成树自证：每类违规都判 FAIL；干净合成树判 PASS（退出 0）。"""
    checks = SelfChecks()

    tmp = tempfile.mkdtemp(prefix="test-purity-selftest-")
    try:
        clean = os.path.join(tmp, "clean")
        _build_clean_tree(clean)
        clean_res = scan(clean, None)
        checks.expect("干净合成树 0 违规", clean_res.total() == 0,
               "违规 %d 处：%s" % (clean_res.total(),
                                  [x for r in RULE_IDS
                                   for x in clean_res.violations[r]][:3]))
        checks.expect("干净合成树文件计数（4 gtest + 1 辅助 + 1 负向）",
                      (len(clean_res.gtest), len(clean_res.aux),
                       len(clean_res.negative)) == (4, 1, 1),
                      "%d/%d/%d" % (len(clean_res.gtest), len(clean_res.aux),
                                    len(clean_res.negative)))
        checks.expect("干净合成树回归目录纳入扫描（1 个 .cpp）",
                      len(clean_res.regression) == 1,
                      "regression=%s" % clean_res.regression)
        checks.expect(
            "公开能力宏守卫 `#if defined(M) && M` 放行 R2",
            not any("chrono_guard_test" in x
                    for x in clean_res.violations["R2"]),
            "；".join(clean_res.violations["R2"][:3]))
        module_res = scan(clean, ["move"])
        checks.expect("干净合成树 --module move 0 违规", module_res.total() == 0,
               "%d 处" % module_res.total())
        with contextlib.redirect_stdout(io.StringIO()):
            clean_rc = report(clean, clean_res, gate_mode=True)
        checks.expect("干净合成树 --gate 退出 0", clean_rc == 0, "rc=%d" % clean_rc)

        _std14_scope_checks(tmp, checks)

        bad = os.path.join(tmp, "bad")
        _build_bad_tree(bad)
        # HUNT-R3 回归：续行 include 细头必须命中 R1。
        write_text(os.path.join(bad, "tests/unit/demo/bad_cont_include_test.cpp"),
                   "#include \\\n<cxx14/demo/extra.hpp>\n"
                   "TEST(DemoCont, X) { EXPECT_EQ(1, 1); }\n")
        bad_res = scan(bad, None)
        got = set(rid for rid in RULE_IDS if bad_res.violations[rid])
        for rid, title in RULES:
            checks.expect("违规合成树命中 %s" % title, rid in got, "未命中 %s" % rid)
        checks.expect("违规合成树覆盖全部 %d 类规则" % len(RULE_IDS),
               got == set(RULE_IDS), "实际 %s" % sorted(got))
        checks.expect("R5 同时命中 GTEST_SKIP 与 DISABLED_",
               any("GTEST_SKIP" in x for x in bad_res.violations["R5"])
               and any("DISABLED_" in x for x in bad_res.violations["R5"]),
               "；".join(bad_res.violations["R5"][:4]))
        checks.expect(
            "能力宏守卫的错误形态仍命中 R2",
            any("bad_guard_test" in x for x in bad_res.violations["R2"]),
            "；".join(bad_res.violations["R2"][:3]))
        checks.expect("R1 续行 include 细头不得绕过（HUNT-R3 回归）",
                      any("bad_cont_include" in x
                          for x in bad_res.violations["R1"]),
                      "；".join(bad_res.violations["R1"][:3]))
        checks.expect("R7 绑定编译器文案被拒",
               any("gcc" in x for x in bad_res.violations["R7"]),
               "；".join(bad_res.violations["R7"][:2]))
        checks.expect("回归目录纳入 R1 检查（不是扫描盲区）",
               any("tests/regression/" in x or "regression/" in x
                   for x in bad_res.violations["R1"]),
               "；".join(bad_res.violations["R1"][:3]))
        checks.expect("辅助 TU 纳入 R1 检查但不报 R6",
               any("aux_detail_tu1" in x for x in bad_res.violations["R1"])
               and not any("aux_detail_tu1" in x
                           for x in bad_res.violations["R6"]),
               "R1=%s R6=%s" % (bad_res.violations["R1"][:2],
                                bad_res.violations["R6"][:2]))
        with contextlib.redirect_stdout(io.StringIO()):
            bad_rc = report(bad, bad_res, gate_mode=True)
        checks.expect("违规合成树 --gate 退出 1", bad_rc == 1, "rc=%d" % bad_rc)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    return checks.report("干净合成树 PASS + 每类违规 FAIL + 退出码 0/1；"
                         "C++14 标准模式目录纳入扫描且规则不放宽")


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def main():
    configure_stdio()
    ap = argparse.ArgumentParser(
        description="测试纯净度门禁（新架构：include 白名单/无平台分支/gtest "
                    "纪律/恒真断言/负向规格/已删资产）")
    ap.add_argument("--repo", default=None,
                    help="仓库根或 src 目录（默认：本工具上一级）")
    ap.add_argument("--gate", action="store_true",
                    help="门禁模式（CTest 契约：违规退出 1；判定口径与手工相同）")
    ap.add_argument("--module", default="",
                    help="只检查某个模块（tests/unit/<模块>/、"
                         "tests/regression/<模块>/、tests/cxx14/<模块>/ 与 "
                         "tests/negative/<模块>/；集成测试不纳入模块模式）")
    ap.add_argument("--selftest", action="store_true",
                    help="合成树正例/反例自检（不扫描真实仓库）")
    ap.add_argument("--json", action="store_true",
                    help="输出机器可读 JSON（不打印人工报告）")
    ap.add_argument("--verbose", action="store_true",
                    help="打印被检文件清单")
    args = ap.parse_args()

    if args.selftest:
        return selftest()

    layout = resolve_repo(args.repo or ".", PKG, tool="test_purity")
    root = layout.root
    modules = None
    if args.module:
        if args.module not in MODULES:
            print("test_purity: ERROR: 未知模块 %s（可选：%s）"
                  % (args.module, ", ".join(MODULES)))
            return EXIT_USAGE
        modules = [args.module]
    for sub in (UNIT_DIR, NEGATIVE_DIR, REGRESSION_DIR):
        if not os.path.isdir(os.path.join(layout.src, sub)):
            print("test_purity: ERROR: 测试目录缺失：%s（拒绝空扫描 = 假 PASS）"
                  % os.path.join(layout.src, sub))
            return EXIT_USAGE

    res = scan(root, modules)
    rc = EXIT_OK if res.total() == 0 else EXIT_FAIL
    if args.json:
        payload = {
            "tool": "test_purity",
            "profile": PROF.name,
            "repo": root,
            "scope": {
                "unit_dir": UNIT_DIR,
                "integration_dir": INTEGRATION_DIR,
                "negative_dir": NEGATIVE_DIR,
                "regression_dir": REGRESSION_DIR,
                "std14_dir": STD14_DIR,
                "modules": modules or list(MODULES),
                "gtest_tus": len(res.gtest),
                "aux_tus": len(res.aux),
                "negative_cases": len(res.negative),
                "regression_files": len(res.regression),
                "std14_files": len(res.std14),
            },
            "rules": [
                {"id": rid, "title": title,
                 "violations": list(res.violations[rid])}
                for rid, title in RULES
            ],
            "files_checked": res.files_checked(),
            "violations": res.total(),
            "ok": res.total() == 0,
            "exit": rc,
        }
        print(json.dumps(payload, ensure_ascii=False, indent=2))
        return rc
    return report(root, res, gate_mode=args.gate, verbose=args.verbose)


if __name__ == "__main__":
    sys.exit(main())
