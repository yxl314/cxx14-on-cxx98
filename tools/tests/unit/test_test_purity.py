# -*- coding: utf-8 -*-
"""tools/test_purity.py 单元测试：R1–R8 规则、扫描范围、报告与 CLI 入口。

覆盖口径：直接导入 ``tools/test_purity.py``，逐规则构造合成源码文本/合成
测试树（``tmp_path``），断言 R1–R8 的 PASS/FAIL 分支、``--module`` 过滤、
``report`` 的 gate/verbose/json 分支、``--selftest`` 与 ``__main__`` 入口。
"""

from __future__ import print_function

import importlib.util
import json
import os
import runpy
import sys

import pytest

import gate.profile as gate_profile
import test_purity

PKG = test_purity.PKG
UNIT_DIR = test_purity.UNIT_DIR
INTEGRATION_DIR = test_purity.INTEGRATION_DIR
NEGATIVE_DIR = test_purity.NEGATIVE_DIR
REGRESSION_DIR = test_purity.REGRESSION_DIR
STD14_DIR = test_purity.STD14_DIR
MODULES = list(test_purity.MODULES)


# ---------------------------------------------------------------------------
# 合成目录树 / 执行辅助
# ---------------------------------------------------------------------------
def _write(path, text=""):
    path = str(path)
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)
    return path


def _clean_tree(tmp_path):
    root = os.path.join(str(tmp_path), "clean")
    test_purity._build_clean_tree(root)
    return root


def _bad_tree(tmp_path):
    root = os.path.join(str(tmp_path), "bad")
    test_purity._build_bad_tree(root)
    return root


def _cli_repo(tmp_path, with_tests=True):
    """CLI 用合成仓库：include/<pkg>/ + cmake 标记 + 三类必需测试目录。"""
    root = os.path.join(str(tmp_path), "repo")
    os.makedirs(os.path.join(root, "cmake"))
    _write(os.path.join(root, "include", PKG, "cxx14.hpp"), "")
    if with_tests:
        for sub in (UNIT_DIR, NEGATIVE_DIR, REGRESSION_DIR):
            os.makedirs(os.path.join(root, sub), exist_ok=True)
    return root


def _run_main(monkeypatch, argv):
    monkeypatch.setattr(sys, "argv", ["test_purity.py"] + list(argv))
    return test_purity.main()


def _run_script_as_main(script_path, argv=()):
    """以 ``__main__`` 执行脚本（覆盖 __main__ 分支与 sys.path 补目录分支）。"""
    tools_dir = os.path.dirname(os.path.abspath(script_path))
    saved_path = list(sys.path)
    saved_argv = list(sys.argv)

    def _same_tools(entry):
        if not entry:
            return False
        return (os.path.normcase(os.path.realpath(entry))
                == os.path.normcase(os.path.realpath(tools_dir)))

    sys.path[:] = [p for p in sys.path if not _same_tools(p)]
    sys.argv = [script_path] + list(argv)
    try:
        with pytest.raises(SystemExit) as excinfo:
            runpy.run_path(script_path, run_name="__main__")
        return excinfo.value.code
    finally:
        sys.path[:] = saved_path
        sys.argv = saved_argv


# ---------------------------------------------------------------------------
# ScanResult
# ---------------------------------------------------------------------------
def test_scan_result_registry_and_counts():
    res = test_purity.ScanResult()
    assert res.total() == 0
    assert res.files_checked() == 0
    res.add("R1", "a_test.cpp", 3, "原因")
    res.add("R6", "b_test.cpp", None, "空测试")
    assert res.violations["R1"] == ["a_test.cpp:3: 原因"]
    assert res.violations["R6"] == ["b_test.cpp: 空测试"]
    assert res.total() == 2
    res.gtest.append("b_test.cpp")
    res.aux.append("aux.cpp")
    res.negative.append("neg.cpp")
    res.regression.append("reg.cpp")
    res.std14.append("std14.cpp")
    assert res.files_checked() == 3


# ---------------------------------------------------------------------------
# 规则辅助函数
# ---------------------------------------------------------------------------
def test_is_platform_header():
    assert test_purity._is_platform_header("pthread.h")
    assert test_purity._is_platform_header("windows.h")
    assert test_purity._is_platform_header("SYS\\Types.H")
    assert test_purity._is_platform_header("mach/mach.h")
    assert not test_purity._is_platform_header("vector")
    assert not test_purity._is_platform_header("cxx14/move/move.hpp")


def test_is_capability_guard():
    guard = ("#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && "
             "CXX14_CHRONO_HAS_STEADY_CLOCK")
    assert test_purity._is_capability_guard(guard)
    assert not test_purity._is_capability_guard("#ifdef CXX14_TT_CXX11")
    assert not test_purity._is_capability_guard(
        "#if defined(CXX14_UNKNOWN_GUARD) && CXX14_UNKNOWN_GUARD")


def test_check_includes_rules():
    res = test_purity.ScanResult()
    raw = (
        "#include <{pkg}/version.hpp>\n"          # R1 放行（顶层公开头）
        "#include <{pkg}/move/move.hpp>\n"        # R1 放行（模块聚合头）
        "#include <{pkg}/move/detail/impl.hpp>\n"  # R1 detail 细头
        "#include <{pkg}/move/move_fine.hpp>\n"   # R1 模块内细头
        "#include <pthread.h>\n"                  # R3 显式平台头
        "#include <sys/types.h>\n"                # R3 目录前缀
        '#include "../move/impl.hpp"\n'           # R4 相对路径
        '#include "/abs/path.hpp"\n'              # R4 绝对路径
        '#include "C:/win/path.hpp"\n'            # R4 Windows 盘符
        "#include <gtest/gtest.h>\n"              # 无规则命中
    ).format(pkg=PKG)
    test_purity.check_includes(res, "unit/a_test.cpp", raw)
    assert len(res.violations["R1"]) == 2
    assert all("move/" in item for item in res.violations["R1"])
    assert len(res.violations["R3"]) == 2
    assert len(res.violations["R4"]) == 3
    assert res.violations["R2"] == []


def test_check_platform_branch_rules():
    res = test_purity.ScanResult()
    stripped = (
        "#if defined(_MSC_VER)\n"
        "int x = 1;\n"
        "#endif\n"
        "#pragma GCC diagnostic ignored \"-Wunused\"\n"
        "int y = __cplusplus;\n"
    )
    test_purity.check_platform_branch(res, "unit/a_test.cpp", stripped)
    reasons = "\n".join(res.violations["R2"])
    assert "条件编译分支" in reasons
    assert "#pragma" in reasons
    assert "_MSC_VER" in reasons and "__cplusplus" in reasons
    assert len(res.violations["R2"]) == 4

    clean = test_purity.ScanResult()
    guard = ("#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && "
             "CXX14_CHRONO_HAS_STEADY_CLOCK")
    test_purity.check_platform_branch(clean, "unit/b_test.cpp", guard)
    assert clean.violations["R2"] == []


def test_check_gtest_requires_test_and_assertion():
    res = test_purity.ScanResult()
    test_purity.check_gtest(res, "unit/empty_test.cpp", "int x = 0;\n",
                            "int x = 0;\n")
    assert any("没有任何 TEST()/TEST_F()" in item
               for item in res.violations["R6"])
    res2 = test_purity.ScanResult()
    test_purity.check_gtest(
        res2, "unit/no_assert_test.cpp",
        "TEST(Foo, Bar) { int x = 1; }\n", "TEST(Foo, Bar) { int x = 1; }\n")
    assert any("没有任何 EXPECT_/ASSERT_ 断言" in item
               for item in res2.violations["R6"])
    res3 = test_purity.ScanResult()
    test_purity.check_gtest(res3, "unit/ok_test.cpp",
                            "TEST(Foo, Bar) { EXPECT_EQ(2, 1 + 1); }\n",
                            "TEST(Foo, Bar) { EXPECT_EQ(2, 1 + 1); }\n")
    assert res3.violations["R6"] == []


def test_check_gtest_own_main():
    res = test_purity.ScanResult()
    src = ("TEST(Foo, Bar) { EXPECT_EQ(2, 1 + 1); }\n"
           "int main() { return 0; }\n")
    test_purity.check_gtest(res, "unit/own_main_test.cpp", src, src)
    assert any("禁止自带 main()" in item for item in res.violations["R5"])


_TAUTOLOGY_SRC = """\
TEST(Foo, Bar) {
    EXPECT_TRUE(true);
    EXPECT_FALSE(false);
    bool a = flag || true;
    bool b = flag && true;
    EXPECT_EQ(val, val);
    EXPECT_TRUE(val == val);
    assert(true);
    static_assert(true, "恒真");
    EXPECT_EQ(1, 1);
}
"""


def test_check_gtest_tautology_patterns():
    res = test_purity.ScanResult()
    test_purity.check_gtest(res, "unit/tautology_test.cpp",
                            _TAUTOLOGY_SRC, _TAUTOLOGY_SRC)
    assert len(res.violations["R5"]) == 8
    reasons = "\n".join(res.violations["R5"])
    for token in ("EXPECT_TRUE(true)", "EXPECT_FALSE(false)", "|| true",
                  "&& true", "EXPECT_EQ(x, x)", "EXPECT_TRUE(x == x)",
                  "assert(true)", "static_assert(true"):
        assert token in reasons


_SKIP_SRC = """\
TEST(SkipCase, Runtime) {
    GTEST_SKIP();
}
void DISABLED_Helper() {}
TEST(SkipCase, DISABLED_Ignored) { EXPECT_EQ(1, 1); }
void log_skip() { printf("SKIP: not supported"); }
"""


def test_check_gtest_skip_patterns():
    res = test_purity.ScanResult()
    test_purity.check_gtest(res, "unit/skip_test.cpp",
                            _SKIP_SRC, _SKIP_SRC)
    assert len(res.violations["R5"]) == 4
    reasons = "\n".join(res.violations["R5"])
    assert "GTEST_SKIP()" in reasons
    assert "DISABLED_ 宏调用" in reasons
    assert "DISABLED_ 前缀测试名" in reasons
    assert "打印运行时跳过文案" in reasons


def test_check_negative_spec():
    clean = test_purity.ScanResult()
    test_purity.check_negative(
        clean, "negative/a.cpp",
        "// NEG-EXPECT: no matching function\n// NEG-LINE\n")
    assert clean.violations["R7"] == []

    missing = test_purity.ScanResult()
    test_purity.check_negative(missing, "negative/b.cpp", "#include <x>\n")
    assert len(missing.violations["R7"]) == 2
    reasons = "\n".join(missing.violations["R7"])
    assert "实际 0 条" in reasons and "缺少 NEG-LINE" in reasons

    twice = test_purity.ScanResult()
    test_purity.check_negative(
        twice, "negative/c.cpp",
        "// NEG-EXPECT: a\n// NEG-EXPECT: b\n// NEG-LINE\n")
    assert any("实际 2 条" in item for item in twice.violations["R7"])

    banned = test_purity.ScanResult()
    test_purity.check_negative(
        banned, "negative/d.cpp",
        "// NEG-EXPECT: gcc: error: no match\n// NEG-LINE\n")
    assert any("绑定编译器文案 'gcc'" in item
               for item in banned.violations["R7"])


def test_check_deleted_assets_all_patterns():
    res = test_purity.ScanResult()
    raw = (
        "// tests/api_probe/ 与 conformance.hpp\n"
        "// CONFORMANCE-ROW 探针\n"
        "// tools/conformance_guard.py\n"
        "// oracle/ 差分资产与 _stdref.cpp\n"
    )
    test_purity.check_deleted_assets(res, "unit/a_test.cpp", raw)
    assert len(res.violations["R8"]) == 6


# ---------------------------------------------------------------------------
# scan：干净/违规/模块过滤/std14 目录
# ---------------------------------------------------------------------------
def test_scan_clean_tree(tmp_path):
    root = _clean_tree(tmp_path)
    res = test_purity.scan(root, None)
    assert res.total() == 0
    assert len(res.gtest) == 4
    assert len(res.aux) == 1
    assert len(res.negative) == 1
    assert len(res.regression) == 1
    assert res.std14 == []
    assert res.files_checked() == 6


def test_scan_clean_tree_module_filter(tmp_path):
    root = _clean_tree(tmp_path)
    res = test_purity.scan(root, ["move"])
    assert res.total() == 0
    # 模块模式只查 unit/regression/negative/std14，集成测试不纳入。
    assert len(res.gtest) == 2
    assert len(res.aux) == 1
    assert len(res.negative) == 1
    assert all(INTEGRATION_DIR not in rel for rel in res.gtest)


def test_scan_bad_tree_hits_all_rules(tmp_path):
    root = _bad_tree(tmp_path)
    res = test_purity.scan(root, None)
    assert res.total() > 0
    hit = {rid for rid in test_purity.RULE_IDS if res.violations[rid]}
    assert hit == set(test_purity.RULE_IDS)


def test_scan_std14_dir_included_and_filtered(tmp_path):
    root = os.path.join(str(tmp_path), "std14")
    _write(os.path.join(root, STD14_DIR, "type_traits/std14_clean_test.cpp"),
           test_purity._CLEAN_STD14_GTEST)
    res = test_purity.scan(root, None)
    assert len(res.std14) == 1
    assert res.total() == 0
    mod_res = test_purity.scan(root, ["type_traits"])
    assert len(mod_res.std14) == 1
    assert mod_res.total() == 0


def test_scope_files_and_walk_cpp(tmp_path):
    root = _clean_tree(tmp_path)
    # 集成测试不按模块过滤（modules 参数对 integration 无效）。
    integ = test_purity._scope_files(root, ["move"], "integration")
    assert any(INTEGRATION_DIR in path for path in integ)
    unit = test_purity._scope_files(root, ["move"], "unit")
    assert unit and all("move" in path for path in unit)
    assert test_purity._walk_cpp(os.path.join(root, "missing")) == []


# ---------------------------------------------------------------------------
# report
# ---------------------------------------------------------------------------
def test_report_clean_and_verbose(tmp_path, capsys):
    root = _clean_tree(tmp_path)
    res = test_purity.scan(root, None)
    rc = test_purity.report(root, res, gate_mode=True, verbose=True)
    out = capsys.readouterr().out
    assert rc == 0
    assert "规则计数：" in out and "R1=0" in out
    assert "门禁模式：--gate" in out
    assert "扫描清单：" in out
    assert "[gtest" in out and "[negative" in out


def test_report_violations_and_details(capsys):
    res = test_purity.ScanResult()
    for index in range(4):
        res.add("R1", "unit/bad_%d_test.cpp" % index, index + 1, "R1 原因")
    res.add("R5", "unit/skip_test.cpp", 2, "GTEST_SKIP")
    rc = test_purity.report("repo", res, gate_mode=False)
    out = capsys.readouterr().out
    assert rc == 1
    assert "违规明细（共 5 处）" in out
    assert "[R1] unit/bad_0_test.cpp:1: R1 原因" in out
    assert "；…" in out
    assert "门禁模式：手工（同一判定口径）" in out


# ---------------------------------------------------------------------------
# CAPABILITY_GUARD_RE：档案未声明能力宏时的 else 分支
# ---------------------------------------------------------------------------
class _FakeProfile(object):
    """最小档案桩：test.* 全部走默认值（因而能力宏清单为空）。"""

    name = "fake-profile"
    package = PKG
    modules = ["move"]
    umbrella = PKG + "/" + PKG + ".hpp"
    detail_dir = "detail"
    top_allowed_files = frozenset([PKG + ".hpp"])

    def test(self, key, default=None):
        return default


def test_capability_guard_regex_disabled_without_profile_guards(monkeypatch):
    monkeypatch.setattr(gate_profile, "load",
                        lambda *args, **kwargs: _FakeProfile())
    path = os.path.join(test_purity._HERE, "test_purity.py")
    spec = importlib.util.spec_from_file_location(
        "test_purity_without_capability_guards", path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    assert module.CAPABILITY_GUARDS == ()
    assert module.CAPABILITY_GUARD_RE is None
    assert module._is_capability_guard(
        "#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && "
        "CXX14_CHRONO_HAS_STEADY_CLOCK") is False


# ---------------------------------------------------------------------------
# main / CLI
# ---------------------------------------------------------------------------
def test_selftest_passes(capsys):
    rc = test_purity.selftest()
    out = capsys.readouterr().out
    assert rc == 0
    assert "SELFTEST PASS" in out


def test_main_clean_repo(tmp_path, capsys, monkeypatch):
    root = _cli_repo(tmp_path)
    rc = _run_main(monkeypatch, ["--repo", root, "--gate"])
    out = capsys.readouterr().out
    assert rc == 0
    assert "测试纯净度门禁（新测试架构；profile=" in out
    assert "白名单：无" in out
    assert "门禁模式：--gate" in out


def test_main_violation_repo_verbose(tmp_path, capsys, monkeypatch):
    root = _cli_repo(tmp_path)
    _write(os.path.join(root, UNIT_DIR, "move/detail_include_test.cpp"),
           "#include <%s/move/detail/impl.hpp>\n"
           "TEST(MoveDetailInclude, Bad) { EXPECT_EQ(2, 1 + 1); }\n" % PKG)
    rc = _run_main(monkeypatch, ["--repo", root, "--verbose"])
    out = capsys.readouterr().out
    assert rc == 1
    assert "违规明细" in out
    assert "扫描清单：" in out
    assert "门禁模式：手工（同一判定口径）" in out


def test_main_module_filter_and_unknown_module(tmp_path, capsys, monkeypatch):
    root = _cli_repo(tmp_path)
    rc = _run_main(monkeypatch, ["--repo", root, "--module", "move"])
    assert rc == 0
    capsys.readouterr()
    rc = _run_main(monkeypatch, ["--repo", root, "--module", "nope"])
    out = capsys.readouterr().out
    assert rc == test_purity.EXIT_USAGE
    assert "未知模块 nope" in out


def test_main_missing_test_dirs(tmp_path, capsys, monkeypatch):
    root = _cli_repo(tmp_path, with_tests=False)
    rc = _run_main(monkeypatch, ["--repo", root])
    out = capsys.readouterr().out
    assert rc == test_purity.EXIT_USAGE
    assert "测试目录缺失" in out


def test_main_json_clean(tmp_path, capsys, monkeypatch):
    root = _cli_repo(tmp_path)
    rc = _run_main(monkeypatch, ["--repo", root, "--json", "--module", "move"])
    out = capsys.readouterr().out
    payload = json.loads(out)
    assert rc == 0
    assert payload["ok"] is True and payload["exit"] == 0
    assert payload["scope"]["modules"] == ["move"]
    assert [rule["id"] for rule in payload["rules"]] == list(
        test_purity.RULE_IDS)


def test_main_json_violation(tmp_path, capsys, monkeypatch):
    root = _cli_repo(tmp_path)
    _write(os.path.join(root, UNIT_DIR, "move/detail_include_test.cpp"),
           "#include <%s/move/detail/impl.hpp>\n" % PKG)
    rc = _run_main(monkeypatch, ["--repo", root, "--json"])
    payload = json.loads(capsys.readouterr().out)
    assert rc == test_purity.EXIT_FAIL
    assert payload["ok"] is False and payload["exit"] == 1
    assert payload["violations"] > 0
    assert payload["scope"]["modules"] == list(MODULES)
    assert payload["files_checked"] == 1


def test_main_selftest_flag(capsys, monkeypatch):
    rc = _run_main(monkeypatch, ["--selftest"])
    out = capsys.readouterr().out
    assert rc == 0
    assert "SELFTEST PASS" in out


def test_script_entry_point_as_main(tmp_path):
    root = _cli_repo(tmp_path)
    script = os.path.join(test_purity._HERE, "test_purity.py")
    assert _run_script_as_main(script, ["--repo", root]) == 0
