#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""测试纯净度门禁（test purity guard）——把「黑盒铁律」与「假绿来源」机器化。

扫描范围（与重构前实现一致；legacy 语料属 Phase 2 重写，不进入本门禁）：
  * 公开 gtest TU：``tests/unit/<模块>/**/<名>_test.cpp``（模块清单来自项目档案）；
  * oracle 参考侧：``tests/unit/<模块>/oracle/**``（任意扩展名；其中
    ``*_stdref.cpp`` 额外要求不得 include 项目头，保证双标准差分不是自我比较）；
  * 负向用例：``tests/negative/<模块>/**/*.cpp``。

规则（任一违规 = FAIL，门禁退出 1）：
  ① include detail：测试 TU 只允许伞头 ``<cxx14/cxx14.hpp>`` 或模块聚合头
     ``<cxx14/<模块>/<模块>.hpp>``；禁止 ``<cxx14/detail/...>`` 与
     ``<cxx14/<模块>/detail/...>``（白盒测试一律 FAIL）。
  ② 恒真/恒假断言：EXPECT_TRUE(true)、EXPECT_FALSE(false)、``|| true``、
     ``&& true``、同操作数 ``EXPECT_EQ(x, x)``、``assert(true)``、
     ``static_assert(true, ...)`` 等「永不失败」断言 → FAIL（假绿）。
  ③ 自带 main：gtest TU 不得自带 ``int main(...)``（与 gtest_main 冲突且绕过框架）。
  ④ 运行时跳过：GTEST_SKIP / DISABLED_（TEST 名与 DISABLED_ 宏调用）/
     printf|cout 打印 SKIP/跳过 文案 → FAIL（跳过不得冒充通过）。
  ⑤ 相对路径 include：quoted include 含 ``..``、绝对路径、``include/`` → FAIL
     （黑盒测试只经公开头；相对路径还破坏可移植性）。
  ⑥ 负向用例 NEG-EXPECT 必须恰有 1 条且措辞无关：不得绑定 gcc/clang/msvc/
     cc1plus/mingw 等编译器标识与 note:/warning:/<source>/in expansion of 等
     诊断排版 token（只描述语言语义），且必须带 NEG-LINE 标记。
  附加（旧实现同款，防止空测试/假差分）：
     ⑦ gtest TU 必须同时有 TEST()/TEST_F() 与 EXPECT_/ASSERT_ 断言；
     ⑧ 负向用例必须恰有 1 条 NEG-EXPECT 且含 NEG-LINE；
     ⑨ oracle 参考侧 ``*_stdref.cpp`` 不得 include ``cxx14/...``。

实现约定：共享逻辑复用 ``tools/gate/``（profile/layout/source/results），项目事实
（包名/模块/测试目录）来自 ``tools/gate/profiles/<name>.json``；本工具零 allowlist
——违规只能改测试，不存在按文件登记放行（legacy 语料不在扫描范围，属范围声明而非
白名单；Phase 2 重写后该范围说明随之删除）。

用法：
  python3 tools/test_purity.py --repo . --gate
  python3 tools/test_purity.py --repo . --selftest
  python3 tools/test_purity.py --repo . --module variadic --gate
  python3 tools/test_purity.py --repo . --json
退出码：0 = 合规；1 = 有违规；2 = 用法/环境错误（缺测试目录、未知模块等）。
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

from gate import profile                                    # noqa: E402
from gate.layout import (EXIT_FAIL, EXIT_OK, EXIT_USAGE,    # noqa: E402
                         resolve_repo)
from gate.results import Results                            # noqa: E402
from gate.source import (INCLUDE_ANY_RE, iter_files,        # noqa: E402
                         line_of, read_text, rel_posix, write_text)

PROF = profile.load()

# -- 项目事实（项目档案；档案未声明的测试体系命名约定在此集中声明） ----------
PKG = PROF.package
UNIT_DIR = PROF.test("unit_dir", "tests/unit")
NEGATIVE_DIR = PROF.test("negative_dir", "tests/negative")
MODULES = PROF.modules + [PKG]          # 伞头模块目录 <pkg> 同样承载公开测试
ORACLE_DIRNAME = "oracle"               # 双标准差分参考侧目录
GTEST_SUFFIX = "_test.cpp"              # gtest TU 命名（gtest_main 提供入口）
STDREF_SUFFIX = "_stdref.cpp"           # C++14 参考侧 TU 命名
# 旧实现已明确跳过、Phase 2 重写的 legacy 语料（仅用于报告范围说明）。
LEGACY_SKIP_DIRS = ("tests/integration/composite",)

# 规则编号 → 标题（顺序即输出顺序；FAIL 明细按此分组）。
RULES = (
    ("R1", "① 测试只许 include 伞头/模块聚合头（禁 detail 白盒）"),
    ("R2", "② 禁恒真/恒假断言（假绿）"),
    ("R3", "③ gtest TU 不得自带 main()"),
    ("R4", "④ 禁运行时跳过/禁用测试（GTEST_SKIP/DISABLED_/SKIP 文案）"),
    ("R5", "⑤ 禁相对路径/绝对路径 quoted include"),
    ("R6", "⑥ NEG-EXPECT 必须措辞无关（不绑定编译器文案）"),
    ("R7", "⑦ gtest TU 必须非空（TEST() + EXPECT_/ASSERT_ 断言）"),
    ("R8", "⑧ 负向用例必须恰有 1 条 NEG-EXPECT 且带 NEG-LINE"),
    ("R9", "⑨ oracle 参考侧不得 include 项目头（独立 std:: 实现）"),
)
RULE_IDS = tuple(rid for rid, _title in RULES)

# ① detail include：<pkg>/detail/... 与 <pkg>/<模块>/detail/...
DETAIL_INCLUDE_RE = re.compile(
    r"^%s/(?:%s/|[^/]+/%s/)" % (re.escape(PKG), re.escape(PROF.detail_dir),
                                 re.escape(PROF.detail_dir)))
PKG_INCLUDE_PREFIX = PKG + "/"

# ③ 自带 main（gtest TU 专用；负向用例允许 main）。
MAIN_RE = re.compile(r"^\s*int\s+main\s*\(", re.M)

# ⑦ 空测试：必须存在 TEST()/TEST_F() 与 EXPECT_/ASSERT_ 断言。
TEST_MACRO_RE = re.compile(r"\bTEST(_F)?\s*\(")
ASSERT_MACRO_RE = re.compile(r"\b(?:EXPECT|ASSERT)_[A-Z_]+\s*\(")

# ② 恒真/恒假断言（误报率优先：只匹配无争议的形态；与旧实现判定集合一致）。
TAUTOLOGY_PATTERNS = (
    (re.compile(r"\b(?:EXPECT|ASSERT)_TRUE\s*\(\s*(?:true|1|!0)\s*\)"),
     "恒真断言 EXPECT_TRUE(true)"),
    (re.compile(r"\b(?:EXPECT|ASSERT)_FALSE\s*\(\s*(?:false|0|!1)\s*\)"),
     "恒真断言 EXPECT_FALSE(false)"),
    (re.compile(r"\|\|\s*true\b"), "恒真表达式 `|| true`"),
    (re.compile(r"&&\s*true\b"), "恒真表达式 `&& true`"),
    (re.compile(r"\b(?:EXPECT|ASSERT)_(?:EQ|NE)\s*\(\s*([A-Za-z_]\w*)\s*,\s*\1\s*\)"),
     "同操作数 EXPECT_EQ(x, x)（恒真）"),
    (re.compile(r"\b(?:EXPECT|ASSERT)_TRUE\s*\(\s*([A-Za-z_]\w*)\s*==\s*\1\s*\)"),
     "同操作数 EXPECT_TRUE(x == x)（恒真）"),
    (re.compile(r"\bassert\s*\(\s*(?:true|1)\s*\)"), "恒真 assert(true)"),
    (re.compile(r"\bstatic_assert\s*\(\s*(?:true|1)\s*,"),
     "恒真 static_assert(true, ...)"),
)

# ④ 运行时跳过/禁用（raw 文本，与旧实现一致；新增 gtest 的 DISABLED_ 测试名形态）。
SKIP_PATTERNS = (
    (re.compile(r"\bGTEST_SKIP\s*\("), "运行时 GTEST_SKIP()"),
    (re.compile(r"\bDISABLED_[A-Za-z0-9_]*\s*\("),
     "DISABLED_ 宏调用（被 gtest 跳过）"),
    (re.compile(r"\bTEST(?:_F)?\s*\([^)\n]*\bDISABLED_[A-Za-z0-9_]+"),
     "DISABLED_ 前缀测试名（被 gtest 静默跳过）"),
    (re.compile(r'printf\s*\([^;]{0,300}"[^"]*(?:SKIP|跳过|skip)'),
     "打印运行时跳过文案"),
    (re.compile(r'std::cout\s*<<[^;]{0,300}"[^"]*(?:SKIP|跳过|skip)'),
     "打印运行时跳过文案"),
)

# ⑥ 负向用例规格：NEG-EXPECT 恰 1 条 + NEG-LINE 标记 + 措辞无关。
NEG_EXPECT_RE = re.compile(r"^[ \t]*//[ \t]*NEG-EXPECT:[ \t]*(.+?)[ \t]*$", re.M)
NEG_LINE_RE = re.compile(r"//[ \t]*NEG-LINE\b")
# 负向正则只描述语言语义：禁止绑定编译器标识与诊断排版 token。
NEG_WORDING_BANNED = re.compile(
    r"\b(?:gcc|g\+\+|clang|clang\+\+|msvc|cc1plus|mingw)\b|"
    r"\bnote\s*:|\bwarning\s*:|<source>|in expansion of", re.IGNORECASE)


class ScanResult(object):
    """一次扫描的登记簿：按规则分组的违规 + 各类被检文件清单。"""

    def __init__(self):
        self.violations = dict((rid, []) for rid in RULE_IDS)
        self.gtest = []                 # 公开 gtest TU（仓库相对路径）
        self.oracle = []                # oracle 参考侧文件
        self.negative = []              # 负向用例

    def add(self, rule, rel, lineno, why):
        """登记一条违规；lineno 为 None 表示文件级（无行号）。"""
        loc = rel if lineno is None else "%s:%d" % (rel, lineno)
        self.violations[rule].append("%s: %s" % (loc, why))

    def total(self):
        return sum(len(items) for items in self.violations.values())

    def files_checked(self):
        return len(self.gtest) + len(self.oracle) + len(self.negative)


def _iter_all(root):
    """root 下全部文件（排序）。oracle 侧与旧实现一致：不过滤扩展名。

    ``gate.source.iter_files`` 的 exts 语义是「后缀元组」，空后缀 ``""`` 对任意
    文件名恒成立，等价于不过滤。
    """
    return iter_files(root, ("",))


# ---------------------------------------------------------------------------
# 逐文件规则
# ---------------------------------------------------------------------------
def check_includes(res, rel, text, is_stdref=False):
    """① detail include、⑤ 相对/绝对路径 include、⑨ oracle 参考侧独立性。"""
    for m in INCLUDE_ANY_RE.finditer(text):
        quote, header = m.group(1), m.group(2)
        lineno = line_of(text, m.start())
        if DETAIL_INCLUDE_RE.match(header):
            res.add("R1", rel, lineno,
                    "测试 TU 禁止 include detail 头：%s（黑盒只经公开聚合头）"
                    % header)
        if is_stdref and header.startswith(PKG_INCLUDE_PREFIX):
            res.add("R9", rel, lineno,
                    "oracle 参考侧不得 include 项目头（必须独立 std:: 实现）：%s"
                    % header)
        if quote == '"' and (".." in header or header.startswith("/")
                             or header.startswith("include/")
                             or "/include/" in header):
            res.add("R5", rel, lineno,
                    '禁止相对路径/绝对路径 include："%s"（黑盒只经公开头）'
                    % header)


def check_gtest(res, rel, text):
    """② 恒真断言、③ 自带 main、④ 运行时跳过、⑦ 空测试（gtest TU 专用）。"""
    if not TEST_MACRO_RE.search(text):
        res.add("R7", rel, None, "没有任何 TEST()/TEST_F()（空测试 = 假 PASS）")
    if not ASSERT_MACRO_RE.search(text):
        res.add("R7", rel, None,
                "没有任何 EXPECT_/ASSERT_ 断言（空测试 = 假 PASS）")
    m = MAIN_RE.search(text)
    if m:
        res.add("R3", rel, line_of(text, m.start()),
                "禁止自带 main()（gtest_main 提供入口）")
    for pattern, why in TAUTOLOGY_PATTERNS:
        for m in pattern.finditer(text):
            res.add("R2", rel, line_of(text, m.start()), why)
    for pattern, why in SKIP_PATTERNS:
        for m in pattern.finditer(text):
            res.add("R4", rel, line_of(text, m.start()), why)


def check_negative(res, rel, text):
    """负向用例：① detail include、⑥ NEG-EXPECT 措辞无关、⑧ 负向规格。"""
    for m in INCLUDE_ANY_RE.finditer(text):
        if DETAIL_INCLUDE_RE.match(m.group(2)):
            res.add("R1", rel, line_of(text, m.start()),
                    "负向用例禁止 include detail 头：%s" % m.group(2))
    expects = NEG_EXPECT_RE.findall(text)
    if len(expects) != 1:
        res.add("R8", rel, None,
                "NEG-EXPECT 必须恰有 1 条（实际 %d 条）" % len(expects))
    else:
        banned = NEG_WORDING_BANNED.search(expects[0])
        if banned:
            res.add("R6", rel, None,
                    "NEG-EXPECT 绑定编译器文案 %r；负向正则必须措辞无关"
                    "（只描述语言语义）" % banned.group(0))
    if not NEG_LINE_RE.search(text):
        res.add("R8", rel, None, "缺少 NEG-LINE 标记")


# ---------------------------------------------------------------------------
# 扫描
# ---------------------------------------------------------------------------
def scan(root, modules=None):
    """扫描 root 下的公开测试体系，返回 :class:`ScanResult`。

    modules 缺省 = 项目档案模块清单 + 伞头模块；``--module`` 可只查一个模块。
    """
    res = ScanResult()
    chosen = list(modules) if modules else list(MODULES)
    unit_root = os.path.join(root, UNIT_DIR)
    negative_root = os.path.join(root, NEGATIVE_DIR)
    for module in chosen:
        module_unit = os.path.join(unit_root, module)
        if os.path.isdir(module_unit):
            oracle_root = os.path.join(module_unit, ORACLE_DIRNAME)
            for path in iter_files(module_unit, (".cpp",)):
                # oracle 侧单独扫描（只做 include/oracle 独立性检查）。
                if path.startswith(oracle_root + os.sep):
                    continue
                if not path.endswith(GTEST_SUFFIX):
                    continue
                rel = rel_posix(path, root)
                res.gtest.append(rel)
                text = read_text(path)
                check_includes(res, rel, text)
                check_gtest(res, rel, text)
            if os.path.isdir(oracle_root):
                for path in _iter_all(oracle_root):
                    rel = rel_posix(path, root)
                    res.oracle.append(rel)
                    check_includes(res, rel, read_text(path),
                                   is_stdref=path.endswith(STDREF_SUFFIX))
        module_negative = os.path.join(negative_root, module)
        if os.path.isdir(module_negative):
            for path in iter_files(module_negative, (".cpp",)):
                rel = rel_posix(path, root)
                res.negative.append(rel)
                check_negative(res, rel, read_text(path))
    return res


# ---------------------------------------------------------------------------
# 报告（results.Results：逐规则 PASS/FAIL 行 + 统一小结）
# ---------------------------------------------------------------------------
def report(root, res, gate_mode=True, verbose=False):
    """打印检查报告并返回进程退出码（违规 1 / 全绿 0）。"""
    total = res.total()
    print("== 测试纯净度门禁（黑盒铁律机器化；profile=%s）" % PROF.name)
    print("   仓库根：%s" % root)
    print("   扫描：gtest TU %d 个（%s/**%s）；oracle 参考侧 %d 个；"
          "负向用例 %d 个（%s/**/*.cpp）；合计 %d 个文件"
          % (len(res.gtest), UNIT_DIR, GTEST_SUFFIX, len(res.oracle),
             len(res.negative), NEGATIVE_DIR, res.files_checked()))
    print("   范围：仅公开测试体系；legacy 语料 %s 跳过（Phase 2 重写）"
          % ", ".join(LEGACY_SKIP_DIRS))
    print("   白名单：无（零 allowlist；违规只能改测试，范围由项目档案声明）")
    if verbose:
        print("   扫描清单：")
        for label, files in (("gtest", res.gtest), ("oracle", res.oracle),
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
def _write(path, text):
    write_text(path, text)


_CLEAN_GTEST = """\
#include <cxx14/move/move.hpp>
#include <gtest/gtest.h>

TEST(MoveSmoke, Basic)
{
    EXPECT_EQ(2, 1 + 1);
}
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


def _build_clean_tree(root):
    """全部规则都合规的合成树（正例）。"""
    _write(os.path.join(root, "tests/unit/move/move_smoke_test.cpp"),
           _CLEAN_GTEST)
    _write(os.path.join(root, "tests/unit/move/oracle/move_smoke_cases.hpp"),
           "/* 参考侧用例数据：无 include */\n")
    _write(os.path.join(root, "tests/unit/move/oracle/move_smoke_stdref.cpp"),
           '#include <utility>\n#include "move_smoke_cases.hpp"\n'
           "int move_probe = 0;\n")
    _write(os.path.join(root, "tests/negative/move/neg_swap_nocopy.cpp"),
           _CLEAN_NEGATIVE)


_BAD_FIXTURES = (
    # (相对路径, 内容)
    ("tests/unit/move/detail_include_test.cpp", """\
#include <cxx14/move/detail/impl.hpp>
#include <gtest/gtest.h>

TEST(MoveDetailInclude, Bad)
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
    ("tests/unit/move/relative_include_test.cpp", """\
#include "../move/impl.hpp"
#include <gtest/gtest.h>

TEST(MoveRelativeInclude, Bad)
{
    EXPECT_EQ(2, 1 + 1);
}
"""),
    ("tests/unit/move/empty_test.cpp", """\
/* 空测试：既无 TEST() 也无断言。 */
int move_empty_probe = 0;
"""),
    ("tests/unit/move/oracle/bad_stdref.cpp", """\
#include <cxx14/move/move.hpp>
int move_probe = 0;
"""),
    ("tests/negative/move/neg_bad_wording.cpp", """\
// NEG-EXPECT: gcc: error: no matching function
// NEG-LINE
#include <cxx14/move/move.hpp>
"""),
    ("tests/negative/move/neg_bad_spec.cpp", """\
#include <cxx14/move/move.hpp>
"""),
    ("tests/negative/move/neg_detail_include.cpp", """\
// NEG-EXPECT: no matching function
// NEG-LINE
#include <cxx14/detail/platform/platform.hpp>
"""),
)


def _build_bad_tree(root):
    """每类违规至少一处（反例）；R4 同时覆盖 GTEST_SKIP 与 DISABLED_ 测试名。"""
    for rel, text in _BAD_FIXTURES:
        _write(os.path.join(root, rel), text)


def selftest():
    """合成树自证：每类违规都判 FAIL；干净合成树判 PASS（退出 0）。"""
    checks = []

    def expect(label, cond, detail=""):
        checks.append((label, bool(cond), detail))

    tmp = tempfile.mkdtemp(prefix="test-purity-selftest-")
    try:
        clean = os.path.join(tmp, "clean")
        _build_clean_tree(clean)
        clean_res = scan(clean, ["move"])
        expect("干净合成树 0 违规", clean_res.total() == 0,
               "违规 %d 处：%s" % (clean_res.total(),
                                  [x for r in RULE_IDS
                                   for x in clean_res.violations[r]][:3]))
        expect("干净合成树文件计数（1 gtest + 2 oracle + 1 负向）",
               (len(clean_res.gtest), len(clean_res.oracle),
                len(clean_res.negative)) == (1, 2, 1),
               "%d/%d/%d" % (len(clean_res.gtest), len(clean_res.oracle),
                             len(clean_res.negative)))
        with contextlib.redirect_stdout(io.StringIO()):
            clean_rc = report(clean, clean_res, gate_mode=True)
        expect("干净合成树 --gate 退出 0", clean_rc == 0, "rc=%d" % clean_rc)

        bad = os.path.join(tmp, "bad")
        _build_bad_tree(bad)
        bad_res = scan(bad, ["move"])
        got = set(rid for rid in RULE_IDS if bad_res.violations[rid])
        for rid, title in RULES:
            expect("违规合成树命中 %s" % title, rid in got,
                   "未命中 %s" % rid)
        expect("违规合成树覆盖全部 %d 类规则" % len(RULE_IDS),
               got == set(RULE_IDS), "实际 %s" % sorted(got))
        # 每条规则至少一条消息；负向措辞/规格两条独立消息。
        expect("R2 恒真断言消息非空", len(bad_res.violations["R2"]) >= 1)
        expect("R4 同时命中 GTEST_SKIP 与 DISABLED_",
               any("GTEST_SKIP" in x for x in bad_res.violations["R4"])
               and any("DISABLED_" in x for x in bad_res.violations["R4"]),
               "；".join(bad_res.violations["R4"][:4]))
        expect("R6 绑定编译器文案被拒",
               any("gcc" in x for x in bad_res.violations["R6"]),
               "；".join(bad_res.violations["R6"][:2]))
        expect("R8 NEG-EXPECT 缺失/NEG-LINE 缺失各报一条",
               len(bad_res.violations["R8"]) >= 2,
               "；".join(bad_res.violations["R8"][:3]))
        with contextlib.redirect_stdout(io.StringIO()):
            bad_rc = report(bad, bad_res, gate_mode=True)
        expect("违规合成树 --gate 退出 1", bad_rc == 1, "rc=%d" % bad_rc)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)

    failed = [c for c in checks if not c[1]]
    if failed:
        print("SELFTEST FAIL: %d/%d 用例失败"
              % (len(failed), len(checks)))
        for label, _ok, detail in failed:
            print("  - %s%s" % (label, ("（%s）" % detail) if detail else ""))
        return EXIT_FAIL
    print("SELFTEST PASS: %d/%d 用例通过（干净合成树 PASS + 每类违规 FAIL + "
          "退出码 0/1）" % (len(checks), len(checks)))
    return EXIT_OK


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def main():
    ap = argparse.ArgumentParser(
        description="测试纯净度门禁（黑盒铁律机器化：detail include/恒真断言/"
                    "自带 main/运行时跳过/相对路径 include/NEG-EXPECT 措辞无关）")
    ap.add_argument("--repo", default=None,
                    help="仓库根或 src 目录（默认：本工具上一级）")
    ap.add_argument("--gate", action="store_true",
                    help="门禁模式（CTest 契约：违规退出 1；判定口径与手工相同）")
    ap.add_argument("--module", default="",
                    help="只检查某个模块（tests/unit/<模块>/ 与 "
                         "tests/negative/<模块>/）")
    ap.add_argument("--selftest", action="store_true",
                    help="合成树正例/反例自检（不扫描真实仓库）")
    ap.add_argument("--json", action="store_true",
                    help="输出机器可读 JSON（不打印人工报告）")
    ap.add_argument("--verbose", action="store_true",
                    help="打印被检文件清单")
    args = ap.parse_args()

    if args.selftest:
        return selftest()

    repo = resolve_repo(args.repo, PKG, tool="test_purity")
    root = repo.root
    modules = None
    if args.module:
        if args.module not in MODULES:
            print("test_purity: ERROR: 未知模块 %s（可选：%s）"
                  % (args.module, ", ".join(MODULES)))
            return EXIT_USAGE
        modules = [args.module]
    for sub in (UNIT_DIR, NEGATIVE_DIR):
        if not os.path.isdir(os.path.join(root, sub)):
            print("test_purity: ERROR: 测试目录缺失：%s（拒绝空扫描 = 假 PASS）"
                  % os.path.join(root, sub))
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
                "negative_dir": NEGATIVE_DIR,
                "modules": modules or list(MODULES),
                "gtest_tus": len(res.gtest),
                "oracle_files": len(res.oracle),
                "negative_cases": len(res.negative),
                "legacy_skipped": list(LEGACY_SKIP_DIRS),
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
