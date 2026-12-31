"""Integration CLI tests: gates/test_cross_platform/run_negative_tests.py（合成仓库 + 假编译器）。

用可执行的 fake g++（Python 脚本）隔离真实编译：脚本按用例内容合成
「-E 预处理 / -c 编译」输出，从而在真子进程里端到端验证 PASS / COMPILED /
WRONG-REASON / MISCONFIG、--list、--selftest 与用法错误。真实 g++ 的等价路径
单列为 external（不受 fake 影响，环境缺 g++ 时跳过）。
"""

import os
import shutil

import pytest
from support import write_text as _write

GOOD_CASE = (
    "// NEG-EXPECT: invalid conversion\n"
    "int main()\n"
    "{\n"
    '  int __v = "not an int"; // NEG-LINE\n'
    "  return __v;\n"
    "}\n"
)

FAKE_CXX = r'''#!/usr/bin/env python3
"""Fake g++ for run_negative_tests integration tests (synthetic diagnostics)."""
import sys


def _read(path):
    try:
        with open(path, encoding="utf-8", errors="replace") as fh:
            return fh.read()
    except OSError:
        return ""


def _fail(msg):
    sys.stdout.write(msg)
    sys.exit(1)


args = sys.argv[1:]
if "--version" in args:
    sys.stdout.write("fake-g++ 1.0 (integration fixture)\n")
    sys.exit(0)

if "-E" in args:
    src = args[args.index("-E") + 1]
    text = _read(src)
    if "does/not/exist.hpp" in text:
        _fail("%s:1:10: fatal error: does/not/exist.hpp: "
              "No such file or directory\n" % src)
    sys.exit(0)

if "-c" in args:
    src = args[args.index("-c") + 1]
    lines = _read(src).splitlines()

    def find(needle):
        for lineno, line in enumerate(lines, 1):
            if needle in line:
                return lineno
        return None

    negline = find("NEG-LINE")
    expect_line = find("NEG-EXPECT")
    expect = lines[expect_line - 1] if expect_line else ""
    bad = find('int __a = "bad";')
    if bad is not None:
        _fail("%s:%d:5: error: invalid conversion from 'const char*' to "
              "'int'\n" % (src, bad))
    if "is private" in expect:
        _fail("%s:%d:5: error: '__no_such_name' was not declared in this "
              "scope\n" % (src, negline))
    if "invalid conversion" in expect or "cannot convert" in expect:
        _fail("%s:%d:5: error: invalid conversion from 'const char*' to "
              "'int'\n" % (src, negline))
    if "nullptr" in expect:
        # 负向编译恒定 -std=c++98：nullptr 必须报 not declared；非 c++98
        # 时放行使其编过，让 selftest 反向锁死该约定。
        if "-std=c++98" in args:
            _fail("%s:%d:14: error: 'nullptr' was not declared in this "
                  "scope\n" % (src, negline))
        sys.exit(0)
    # 默认「静默编过」：用于构造 COMPILED 反例
    sys.exit(0)

_fail("fake-g++: unsupported invocation %r\n" % (args,))
'''


@pytest.fixture
def fake_cxx(tmp_path):
    path = str(tmp_path / "bin" / "fake-g++")
    _write(path, FAKE_CXX)
    os.chmod(path, 0o755)
    return path


def _mk_repo(tmp_path, cases, name="repo"):
    root = str(tmp_path / name)
    _write(os.path.join(root, "include", "cxx14", "cxx14.hpp"),
           "// umbrella\n")
    _write(os.path.join(root, "cmake", ".keep"), "")
    for rel, text in cases:
        _write(os.path.join(root, "tests", "negative", rel), text)
    os.makedirs(os.path.join(root, "tests", "negative"), exist_ok=True)
    return root


def _cli(run_cli, tools_dir, *args):
    return run_cli([os.path.join(tools_dir, "test_cross_platform", "run_negative_tests.py")]
                   + list(args))


def test_cli_pass_with_fake_compiler(run_cli, tools_dir, fake_cxx, tmp_path):
    repo = _mk_repo(tmp_path, [("demo/ok.cpp", GOOD_CASE)])
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--cxx", fake_cxx)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "PASS" in proc.stdout
    assert "fake-g++ 1.0" in proc.stdout


def test_cli_compiled_is_failure(run_cli, tools_dir, fake_cxx, tmp_path):
    repo = _mk_repo(tmp_path, [(
        "demo/compiled.cpp",
        "// NEG-EXPECT: no matching function\n"
        "int main() { return 0; } // NEG-LINE\n")])
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--cxx", fake_cxx)
    assert proc.returncode == 1
    assert "本应编译失败" in proc.stdout


def test_cli_wrong_reason_is_failure(run_cli, tools_dir, fake_cxx, tmp_path):
    repo = _mk_repo(tmp_path, [(
        "demo/wrong.cpp",
        "// NEG-EXPECT: is private\n"
        "int main() { return __no_such_name; } // NEG-LINE\n")])
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--cxx", fake_cxx)
    assert proc.returncode == 1
    assert "未命中 NEG-EXPECT" in proc.stdout


def test_cli_misconfig_bad_include(run_cli, tools_dir, fake_cxx, tmp_path):
    repo = _mk_repo(tmp_path, [(
        "demo/bad_include.cpp",
        "#include <cxx14/does/not/exist.hpp> // NEG-LINE\n"
        "// NEG-EXPECT: not declared\n"
        "int main() { return 0; }\n")])
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--cxx", fake_cxx)
    assert proc.returncode == 1
    assert "前置错误" in proc.stdout


def test_cli_list_cases(run_cli, tools_dir, fake_cxx, tmp_path):
    repo = _mk_repo(tmp_path, [("demo/ok.cpp", GOOD_CASE)])
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--cxx", fake_cxx,
                "--list")
    assert proc.returncode == 0
    assert "NEG-LINE=" in proc.stdout
    assert "共 1 项" in proc.stdout


def test_cli_empty_case_set_fails_without_filter(run_cli, tools_dir, fake_cxx,
                                                tmp_path):
    repo = _mk_repo(tmp_path, [])
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--cxx", fake_cxx)
    assert proc.returncode == 1
    assert "负向用例: 0 项" in proc.stdout
    assert "拒绝空集 PASS" in proc.stdout
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--cxx", fake_cxx,
                "--filter", "nope")
    assert proc.returncode == 0


def test_cli_missing_compiler_usage_error(run_cli, tools_dir, tmp_path):
    repo = _mk_repo(tmp_path, [("demo/ok.cpp", GOOD_CASE)])
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--cxx",
                str(tmp_path / "no-such-cxx"))
    assert proc.returncode == 2
    assert "ERROR" in proc.stdout


def test_cli_bad_cxxflags_usage_error(run_cli, tools_dir, fake_cxx, tmp_path):
    repo = _mk_repo(tmp_path, [("demo/ok.cpp", GOOD_CASE)])
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--cxx", fake_cxx,
                "--cxxflags", '"unbalanced')
    assert proc.returncode == 2
    assert "无法解析" in proc.stdout


def test_cli_selftest_with_fake_compiler(run_cli, tools_dir, fake_cxx):
    proc = _cli(run_cli, tools_dir, "--selftest", "--cxx", fake_cxx)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "SELFTEST PASS" in proc.stdout


def test_cli_flat_root_level_case_is_failure(run_cli, tools_dir, fake_cxx,
                                            tmp_path):
    repo = _mk_repo(tmp_path, [(
        "flat.cpp",
        "// NEG-EXPECT: no matching\n// NEG-LINE\nint main() { return 0; }\n")])
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--cxx", fake_cxx)
    assert proc.returncode == 1
    assert "子目录" in proc.stdout


@pytest.mark.external
def test_cli_real_compiler_pass(run_cli, tools_dir, tmp_path):
    """真实 g++ 的廉价端到端：单个合成负向用例真实编译失败且诊断命中。"""
    cxx = shutil.which("g++")
    if not cxx:
        pytest.skip("g++ 不可用")
    repo = _mk_repo(tmp_path, [(
        "demo/real.cpp",
        "#include <cxx14/cxx14.hpp>\n"
        "// NEG-EXPECT: invalid conversion|cannot convert|conversion from\n"
        "int main()\n"
        "{\n"
        '  int __v = "not an int"; // NEG-LINE\n'
        "  return __v;\n"
        "}\n")])
    proc = _cli(run_cli, tools_dir, "--repo", repo, "--cxx", cxx)
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "PASS" in proc.stdout
