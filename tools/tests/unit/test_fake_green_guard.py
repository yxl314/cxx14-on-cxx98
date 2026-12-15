# -*- coding: utf-8 -*-
"""Unit tests for tools/fake_green_guard.py.

目标：对 `target_name` / `expected_targets` / `parse_ctest_files` /
`read_cache*` / `Guard.run` 的每条分支做单测，并用合成仓库 + 合成构建目录
（tmp_path）覆盖 PASS/FAIL/环境错误（退出 2）与 selftest。Checker 本身不做
真实编译，故全部测试不依赖 cmake/编译器，快速且确定。
"""
from __future__ import print_function

import os
import runpy
import sys

import pytest

_TESTS = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
_TOOLS = os.path.dirname(_TESTS)
_REPO = os.path.dirname(_TOOLS)
for _p in (_REPO, _TOOLS):
    if _p not in sys.path:
        sys.path.insert(0, _p)

import fake_green_guard as fgg  # noqa: E402

STD14_KEY = "CXX14_STD14_TESTS_ENABLED"
INFRA_KEY = "CXX14_ENABLE_INFRA_TESTS"


# ---------------------------------------------------------------------------
# 合成 fixture（本文件自包含：不依赖其它 agent 的 fixture/conftest 资产）
# ---------------------------------------------------------------------------
def _write(path, text):
    path = os.fspath(path)
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)
    return path


def _mk_repo(tmp_path, name="repo", unit=True, integration=False,
             regression=False, aux=False, std14=False, extra=()):
    """合成仓库树：include/cxx14 + cmake 标记 + 可选测试源。"""
    root = str(tmp_path / name)
    _write(os.path.join(root, "include", "cxx14", "cxx14.hpp"), "// umbrella\n")
    _write(os.path.join(root, "cmake", ".keep"), "")
    if unit:
        _write(os.path.join(root, "tests", "unit", "demo",
                            "demo_smoke_test.cpp"), "// unit\n")
        if aux:
            _write(os.path.join(root, "tests", "unit", "demo",
                                "demo_smoke_tu1.cpp"), "int demo_aux = 0;\n")
    if integration:
        _write(os.path.join(root, "tests", "integration",
                            "demo_flow_test.cpp"), "// int\n")
    if regression:
        _write(os.path.join(root, "tests", "regression", "demo",
                            "hunt_r1_c1_01_test.cpp"), "// reg\n")
    if std14:
        _write(os.path.join(root, "tests", "cxx14", "demo",
                            "std14_demo_test.cpp"), "// std14\n")
    for rel, text in extra:
        _write(os.path.join(root, rel), text)
    return root


def _mk_build(root, tests=(), testfile=True, cache="", name="build"):
    bu = os.path.join(root, name)
    os.makedirs(bu)
    if testfile:
        _write(os.path.join(bu, "CTestTestfile.cmake"),
               'subdirs("tests")\n' + "\n".join(tests) + "\n")
    if cache is not None:
        _write(os.path.join(bu, "CMakeCache.txt"), cache)
    return bu


def _registered(*names):
    return ['add_test(%s "x")' % n for n in names]


def _cache(infra=False, std14=None):
    text = "%s:BOOL=%s\n" % (INFRA_KEY, "ON" if infra else "OFF")
    if std14 is not None:
        text += "%s:INTERNAL=%s\n" % (STD14_KEY, "TRUE" if std14 else "FALSE")
    return text


# ---------------------------------------------------------------------------
# 目标名推导
# ---------------------------------------------------------------------------
def test_target_name_prefix_separators_and_suffix():
    assert (fgg.Guard.target_name("unit/demo/demo_smoke_test.cpp")
            == "cxx14_test_unit_demo_demo_smoke_test")
    # 双 / 规范化（CMake 2.8 GLOB_RECURSE 产出）
    assert (fgg.Guard.target_name("unit//demo///x_test.cpp")
            == "cxx14_test_unit_demo_x_test")
    # 非 .cpp 后缀：不裁剪
    assert fgg.Guard.target_name("unit/demo/x") == "cxx14_test_unit_demo_x"


# ---------------------------------------------------------------------------
# 期望集合推导
# ---------------------------------------------------------------------------
def test_expected_targets_three_subdirs_aux_and_std14_gate(tmp_path,
                                                           monkeypatch):
    root = _mk_repo(tmp_path, integration=True, regression=True, aux=True,
                    std14=True)
    guard = fgg.Guard(root)
    exp = guard.expected_targets()
    assert "cxx14_test_unit_demo_demo_smoke_test" in exp
    assert "cxx14_test_integration_demo_flow_test" in exp
    assert "cxx14_test_regression_demo_hunt_r1_c1_01_test" in exp
    # 辅助 TU 不是用例
    assert "cxx14_test_unit_demo_demo_smoke_tu1" not in exp
    # std14 cache 关闭：tests/cxx14 源不进期望集合
    assert "cxx14_test_cxx14_demo_std14_demo_test" not in exp
    # cache 打开：条件纳入
    guard.std14 = True
    exp_on = guard.expected_targets()
    assert "cxx14_test_cxx14_demo_std14_demo_test" in exp_on
    # 档案未配置 std14 目录（空）：即使开关打开也不纳入
    monkeypatch.setattr(fgg, "STD14_DIR", "")
    assert ("cxx14_test_cxx14_demo_std14_demo_test"
            not in guard.expected_targets())


def test_expected_targets_excludes_are_skipped(tmp_path):
    root = _mk_repo(tmp_path, extra=[
        ("tests/unit/demo/demo_extra_test.cpp", "// extra\n")])
    exp = fgg.Guard(
        root, excludes=["unit/demo/demo_extra_test.cpp"]).expected_targets()
    assert "cxx14_test_unit_demo_demo_extra_test" not in exp
    assert "cxx14_test_unit_demo_demo_smoke_test" in exp
    # 未排除时进入期望集合
    assert ("cxx14_test_unit_demo_demo_extra_test"
            in fgg.Guard(root).expected_targets())


# ---------------------------------------------------------------------------
# CTest 登记解析
# ---------------------------------------------------------------------------
def test_parse_ctest_files_recurses_and_parses_name_forms(tmp_path):
    root = _mk_repo(tmp_path)
    build = _mk_build(root, tests=[
        'add_test(NAME cxx14_test_unit_form "x")',
        'add_test("cxx14_test_quoted" "x")',
        'add_test(negative_tests "x")',
    ])
    _write(os.path.join(build, "sub", "CTestTestfile.cmake"),
           'add_test(cxx14_test_sub "x")\n')
    # 非 CTestTestfile 文件名不参与解析
    _write(os.path.join(build, "sub", "Other.cmake"),
           'add_test(cxx14_test_ignored "x")\n')
    guard = fgg.Guard(root, build_dir=build)
    assert guard.parse_ctest_files() == {
        "cxx14_test_unit_form", "cxx14_test_quoted", "negative_tests",
        "cxx14_test_sub"}


# ---------------------------------------------------------------------------
# CMakeCache 读取
# ---------------------------------------------------------------------------
def test_read_cache_missing_off_on_and_unreadable(tmp_path, monkeypatch):
    root = _mk_repo(tmp_path)
    empty = _mk_build(root, name="build_empty")          # CTestTestfile + 空 cache
    off = _mk_build(root, cache=_cache(False), name="build_off")
    on = _mk_build(root, cache=_cache(True), name="build_on")
    assert fgg.Guard(root, empty).read_cache() is False
    assert fgg.Guard(root, off).read_cache() is False
    assert fgg.Guard(root, on).read_cache() is True
    # build_dir 缺省 / 无 cache 文件 -> None
    assert fgg.Guard(root).read_cache() is None
    nope = os.path.join(str(tmp_path), "not-a-build")
    os.makedirs(nope)
    assert fgg.Guard(root, nope).read_cache() is None
    # cache 文件存在但读取失败 -> None（防御分支）
    monkeypatch.setattr(fgg, "read_text", lambda path, default=None: None)
    assert fgg.Guard(root, on).read_cache() is None


def test_read_cache_flag_variants(tmp_path, monkeypatch):
    root = _mk_repo(tmp_path)
    no_cache = _mk_build(root, cache=None, name="b_nocache")
    cache = _mk_build(root, cache=_cache(True, std14=True), name="b_cache")
    guard = fgg.Guard(root, no_cache)
    assert guard.read_cache_flag("") is None              # 空选项
    assert guard.read_cache_flag(STD14_KEY) is None       # 无 cache 文件
    guard = fgg.Guard(root, cache)
    assert guard.read_cache_flag(STD14_KEY) is True       # INTERNAL=TRUE
    assert guard.read_cache_flag(INFRA_KEY) is True       # BOOL=ON
    assert guard.read_cache_flag("CXX14_NOT_IN_CACHE") is None
    # 读取失败 -> None（防御分支）
    monkeypatch.setattr(fgg, "read_text", lambda path, default=None: None)
    assert guard.read_cache_flag(INFRA_KEY) is None


# ---------------------------------------------------------------------------
# run()：环境错误（退出 2）
# ---------------------------------------------------------------------------
@pytest.mark.parametrize("kind", ["no-build-dir", "missing-dir",
                                  "missing-testfile", "missing-cache"])
def test_run_env_errors_exit_2(tmp_path, capsys, kind):
    root = _mk_repo(tmp_path)
    if kind == "no-build-dir":
        rc = fgg.Guard(root).run()
    elif kind == "missing-dir":
        rc = fgg.Guard(root, os.path.join(root, "absent")).run()
    elif kind == "missing-testfile":
        build = _mk_build(root, testfile=False)
        rc = fgg.Guard(root, build).run()
    else:
        build = _mk_build(root, cache=None)
        rc = fgg.Guard(root, build).run()
    assert rc == 2
    assert "环境错误" in capsys.readouterr().out


# ---------------------------------------------------------------------------
# run()：PASS / FAIL 各分支
# ---------------------------------------------------------------------------
@pytest.mark.parametrize("gate", [True, False])
def test_run_pass_with_aux_and_regression(tmp_path, capsys, gate, monkeypatch):
    monkeypatch.setattr(fgg, "_GATE_MODE", gate)
    root = _mk_repo(tmp_path, regression=True, aux=True)
    build = _mk_build(root, _registered(
        "cxx14_test_unit_demo_demo_smoke_test",
        "cxx14_test_regression_demo_hunt_r1_c1_01_test"))
    guard = fgg.Guard(root, build)
    assert guard.run() == 0
    assert not guard.violations
    assert "SUMMARY violations=0" in capsys.readouterr().out


def test_run_pass_std14_registered(tmp_path):
    root = _mk_repo(tmp_path, std14=True)
    build = _mk_build(root, _registered(
        "cxx14_test_unit_demo_demo_smoke_test",
        "cxx14_test_cxx14_demo_std14_demo_test"), cache=_cache(std14=True))
    guard = fgg.Guard(root, build)
    assert guard.run() == 0
    assert not guard.violations


def test_run_fails_when_no_test_sources(tmp_path):
    root = _mk_repo(tmp_path, unit=False)
    build = _mk_build(root, _registered("negative_tests"))
    guard = fgg.Guard(root, build)
    assert guard.run() == 1
    assert any("测试源为 0" in v for v in guard.violations)


def test_run_fails_when_nothing_registered(tmp_path):
    root = _mk_repo(tmp_path)
    build = _mk_build(root, tests=[])
    guard = fgg.Guard(root, build)
    assert guard.run() == 1
    assert any("登记用例数为 0" in v for v in guard.violations)


def test_run_fails_on_unregistered_source_and_phantom(tmp_path):
    root = _mk_repo(tmp_path)
    build = _mk_build(root, _registered("cxx14_test_unit_demo_ghost_test"))
    guard = fgg.Guard(root, build)
    assert guard.run() == 1
    text = "\n".join(guard.violations)
    assert "未登记" in text
    assert "幽灵" in text


@pytest.mark.parametrize("registered_gates", [True, False])
def test_run_infra_gate_registration(tmp_path, registered_gates):
    root = _mk_repo(tmp_path)
    names = ["cxx14_test_unit_demo_demo_smoke_test"]
    if registered_gates:
        names += list(fgg.INFRA_GATE_TESTS)
    build = _mk_build(root, _registered(*names), cache=_cache(True))
    guard = fgg.Guard(root, build)
    rc = guard.run()
    if registered_gates:
        assert rc == 0
        assert not guard.violations
    else:
        assert rc == 1
        assert any("门禁用例未登记" in v for v in guard.violations)


# ---------------------------------------------------------------------------
# finish()/cleanup()
# ---------------------------------------------------------------------------
def test_finish_combinations(tmp_path, capsys, monkeypatch):
    guard = fgg.Guard(_mk_repo(tmp_path))
    guard.infra = True
    guard.std14 = True
    monkeypatch.setattr(fgg, "_GATE_MODE", True)
    assert guard.finish() == 0
    assert "infra=ON" in capsys.readouterr().out
    guard.add("违规")
    assert guard.finish() == 1
    # 非门禁模式：违规不改变退出码
    monkeypatch.setattr(fgg, "_GATE_MODE", False)
    assert guard.finish() == 0
    # env_error 优先于 gate 模式
    assert guard.finish(env_error=True) == 2
    guard.cleanup()          # 兼容接口：无副作用


def test_env_error_helper(tmp_path):
    guard = fgg.Guard(_mk_repo(tmp_path))
    assert guard._env_error("boom") == 2
    assert guard.violations == ["环境错误：boom"]


# ---------------------------------------------------------------------------
# selftest 与内部 fixture 辅助
# ---------------------------------------------------------------------------
def test_run_selftest_returns_zero(capsys):
    assert fgg.run_selftest() == 0
    assert "SELFTEST PASS" in capsys.readouterr().out


def test_selftest_fixture_helpers_extra_branches(tmp_path):
    # aux_tu=False（辅助 TU 分支的 False 侧）
    fgg._fixture_sources(os.path.join(str(tmp_path), "aux_off"),
                         True, False, True, True)
    # with_unit=False（不写单元源）
    fgg._fixture_sources(os.path.join(str(tmp_path), "no_unit"),
                         False, True, False, False)
    # with_build=False：只返回路径，不写构建目录
    root, build = fgg._fixture(str(tmp_path), "no_build", with_build=False)
    assert os.path.isdir(root)
    assert not os.path.isdir(build)


# ---------------------------------------------------------------------------
# main()/CLI 装配
# ---------------------------------------------------------------------------
def test_main_selftest_path(monkeypatch):
    calls = []
    monkeypatch.setattr(sys, "argv", ["fake_green_guard.py", "--selftest"])
    monkeypatch.setattr(fgg, "run_selftest", lambda: calls.append(True) or 0)
    assert fgg.main() == 0
    assert calls == [True]


def test_main_guard_pass_path(tmp_path, monkeypatch):
    root = _mk_repo(tmp_path)
    build = _mk_build(root, _registered(
        "cxx14_test_unit_demo_demo_smoke_test"))
    monkeypatch.setattr(sys, "argv", [
        "fake_green_guard.py", "--repo", root, "--build-dir", build, "--gate",
        "--no-compile", "--exclude", "unit/demo/demo_extra_test.cpp"])
    assert fgg.main() == 0


def test_main_without_gate_mode_returns_zero_on_violation(tmp_path,
                                                          monkeypatch):
    root = _mk_repo(tmp_path, unit=False)
    build = _mk_build(root, _registered("negative_tests"))
    monkeypatch.setattr(sys, "argv", [
        "fake_green_guard.py", "--repo", root, "--build-dir", build])
    assert fgg.main() == 0


def test_module_level_sys_path_bootstrap():
    """模块级 ``if _HERE not in sys.path: insert`` 的 True 分支。

    正常 import 时 conftest 已把 tools/ 放入 sys.path（False 分支）；这里从
    sys.path 移除后用同一份源码 exec 一次，让 ``_HERE`` 未被登记 -> 执行插入。
    """
    here = fgg._HERE
    path = os.path.join(here, "fake_green_guard.py")
    saved = sys.path[:]
    sys.path[:] = [p for p in sys.path
                   if os.path.abspath(p or ".") != here]
    try:
        with open(path, encoding="utf-8") as fh:
            src = fh.read()
        namespace = {"__name__": "fake_green_guard_bootstrap",
                     "__file__": path}
        exec(compile(src, path, "exec"), namespace)
        assert here in sys.path
    finally:
        sys.path[:] = saved


def test_module_entrypoint_runs_main_under_dunder_main(monkeypatch, capsys):
    """执行 ``if __name__ == "__main__"`` 分支（其余分支由 import 覆盖）。"""
    monkeypatch.setattr(sys, "argv", ["fake_green_guard.py", "--help"])
    with pytest.raises(SystemExit) as exc:
        runpy.run_module("fake_green_guard", run_name="__main__")
    assert exc.value.code == 0
    assert "--build-dir" in capsys.readouterr().out
