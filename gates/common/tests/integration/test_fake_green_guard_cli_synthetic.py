"""Integration CLI tests: gates/anti_fake_green/fake_green_guard.py（合成仓库/构建目录，真子进程）。

不运行 cmake/编译器：本门禁纯文本对账，合成 CTestTestfile.cmake + CMakeCache.txt
即可端到端验证 PASS/FAIL/环境错误/--selftest 的 CLI 契约。
"""
from __future__ import print_function

import os
from support import assert_selftest_passes, write_text as _write


def _mk_repo(tmp_path, regression=False, unit=True, name="repo", extra=()):
    root = str(tmp_path / name)
    _write(os.path.join(root, "include", "cxx14", "cxx14.hpp"), "// umbrella\n")
    _write(os.path.join(root, "cmake", ".keep"), "")
    if unit:
        _write(os.path.join(root, "tests", "unit", "demo",
                            "demo_smoke_test.cpp"), "// unit\n")
    if regression:
        _write(os.path.join(root, "tests", "regression", "demo",
                            "r1_test.cpp"), "// reg\n")
    for rel, body in extra:
        _write(os.path.join(root, rel), body)
    return root


def _mk_build(root, tests, infra=False, cache=True, cache_extra=""):
    build = os.path.join(root, "build")
    os.makedirs(build, exist_ok=True)
    _write(os.path.join(build, "CTestTestfile.cmake"),
           'subdirs("tests")\n' + "\n".join(tests) + "\n")
    if cache:
        _write(os.path.join(build, "CMakeCache.txt"),
               ("CXX14_ENABLE_INFRA_TESTS:BOOL=%s\n"
                "CXX14_STD14_TESTS_ENABLED:INTERNAL=FALSE\n"
                % ("ON" if infra else "OFF")) + cache_extra)
    return build


def _cli(run_cli, tools_dir, *args):
    return run_cli([os.path.join(tools_dir, "anti_fake_green", "fake_green_guard.py")] + list(args))


def test_cli_pass_synthetic_repo(run_cli, tools_dir, tmp_path):
    root = _mk_repo(tmp_path, regression=True)
    build = _mk_build(root, [
        'add_test(cxx14_test_unit_demo_demo_smoke_test "x")',
        'add_test(cxx14_test_regression_demo_r1_test "x")',
    ])
    proc = _cli(run_cli, tools_dir, "--repo", root, "--build-dir", build,
                "--gate")
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "SUMMARY violations=0" in proc.stdout
    assert "PASS" in proc.stdout


def test_cli_unregistered_source_fails_gate(run_cli, tools_dir, tmp_path):
    root = _mk_repo(tmp_path)
    build = _mk_build(root, ['add_test(negative_tests "x")'])
    proc = _cli(run_cli, tools_dir, "--repo", root, "--build-dir", build,
                "--gate")
    assert proc.returncode == 1
    assert "未登记" in proc.stdout


def test_cli_phantom_registration_fails_gate(run_cli, tools_dir, tmp_path):
    root = _mk_repo(tmp_path)
    build = _mk_build(root, [
        'add_test(cxx14_test_unit_demo_demo_smoke_test "x")',
        'add_test(cxx14_test_unit_demo_ghost_test "x")',
    ])
    proc = _cli(run_cli, tools_dir, "--repo", root, "--build-dir", build,
                "--gate")
    assert proc.returncode == 1
    assert "幽灵" in proc.stdout


def test_cli_infra_gate_missing_fails(run_cli, tools_dir, tmp_path):
    root = _mk_repo(tmp_path)
    build = _mk_build(root, [
        'add_test(cxx14_test_unit_demo_demo_smoke_test "x")',
    ], infra=True)
    proc = _cli(run_cli, tools_dir, "--repo", root, "--build-dir", build,
                "--gate")
    assert proc.returncode == 1
    assert "门禁用例未登记" in proc.stdout


def test_cli_infra_gate_registered_passes(run_cli, tools_dir, tmp_path):
    root = _mk_repo(tmp_path)
    build = _mk_build(root, [
        'add_test(cxx14_test_unit_demo_demo_smoke_test "x")',
        'add_test(negative_tests "x")',
        'add_test(test_purity_guard "x")',
        'add_test(tools_audit_guard "x")',
    ], infra=True)
    proc = _cli(run_cli, tools_dir, "--repo", root, "--build-dir", build,
                "--gate")
    assert proc.returncode == 0, proc.stdout
    assert "infra=ON" in proc.stdout


def test_cli_env_error_without_build_dir(run_cli, tools_dir, tmp_path):
    root = _mk_repo(tmp_path)
    proc = _cli(run_cli, tools_dir, "--repo", root, "--gate")
    assert proc.returncode == 2
    assert "环境错误" in proc.stdout
    assert "必须提供 --build-dir" in proc.stdout


def test_cli_env_error_missing_build_dir(run_cli, tools_dir, tmp_path):
    root = _mk_repo(tmp_path)
    proc = _cli(run_cli, tools_dir, "--repo", root, "--build-dir",
                os.path.join(root, "absent"), "--gate")
    assert proc.returncode == 2
    assert "构建目录不存在" in proc.stdout


def test_cli_no_gate_returns_zero_on_violation(run_cli, tools_dir, tmp_path):
    root = _mk_repo(tmp_path, unit=False)
    build = _mk_build(root, ['add_test(negative_tests "x")'])
    proc = _cli(run_cli, tools_dir, "--repo", root, "--build-dir", build)
    assert proc.returncode == 0
    assert "测试源为 0" in proc.stdout


def test_cli_selftest(run_cli, tools_dir):
    proc = _cli(run_cli, tools_dir, "--selftest")
    assert_selftest_passes(proc)


def test_cli_cache_injection_and_isolated_source_fail(run_cli, tools_dir,
                                                     tmp_path):
    root = _mk_repo(tmp_path, extra=[
        ("tests/unit/demo/orphan_probe.cpp", "int orphan = 0;\n")])
    build = _mk_build(
        root, ['add_test(cxx14_test_unit_demo_demo_smoke_test "x")'],
        cache_extra="CXX14_TEST_STD_LEVEL:INTERNAL=201402L\n")
    proc = _cli(run_cli, tools_dir, "--repo", root, "--build-dir", build,
                "--gate")
    assert proc.returncode == 1
    assert "注入变量" in proc.stdout
    assert "未归属" in proc.stdout
    assert "orphan_probe" in proc.stdout
