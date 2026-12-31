"""Integration CLI tests for ``gates/source_cross_platform/probe_std_deps.py`` (S1-S12).

Static checks run against synthetic trees; compile/link checks use fake
``g++`` / ``nm`` executables, so no real toolchain or libc++ is required.
"""

import json
import os
import shutil
import sys
from support import executable as _executable
from support import write_text as _write

_GATES_DIR = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.dirname(os.path.abspath(__file__)))))
TOOLS_DIR = os.path.join(_GATES_DIR, "source_cross_platform")
REPO_ROOT = os.path.dirname(_GATES_DIR)
MSVC_HEADER = os.path.join(
    "include", "cxx14", "detail", "platform", "compiler", "msvc_atomic.hpp")


def _synthetic_repo(tmp_path):
    """Repo that matches the recorded MSVC evidence (avoids stale evidence)."""
    repo = tmp_path / "repo"
    source = os.path.join(REPO_ROOT, MSVC_HEADER)
    target = repo / MSVC_HEADER
    os.makedirs(os.path.dirname(str(target)), exist_ok=True)
    shutil.copyfile(source, str(target))
    _write(repo / "include" / "cxx14" / "cxx14.hpp", "int anchor;\n")
    return str(repo)


def _fake_compiler(tmp_path):
    fakebin = tmp_path / "fakebin"
    fakebin.mkdir()
    _executable(fakebin / "g++", "\n".join([
        "#!%s" % sys.executable,
        "import sys",
        "if '-dumpmachine' in sys.argv:",
        "    print('x86_64-linux-gnu')",
        "sys.exit(0)",
    ]))
    _executable(fakebin / "nm", "\n".join([
        "#!%s" % sys.executable,
        "import sys",
        "print('  U _ZSt9something@GLIBC')",
        "sys.exit(0)",
    ]))
    return str(fakebin)


def _run(run_cli, repo, extra=(), path="", env=None):
    merged = {"PATH": path, "CXX14_LIBCXX_ROOT": "/nonexistent-libcxx"}
    if env:
        merged.update(env)
    return run_cli(
        [os.path.join(TOOLS_DIR, "probe_std_deps.py"), "--repo", repo]
        + list(extra),
        cwd=repo, env=merged)


def test_probe_std_deps_cli_clean_repo_passes(run_cli, tmp_path):
    repo = _synthetic_repo(tmp_path)
    out_json = str(tmp_path / "out.json")
    result = _run(run_cli, repo,
                  ["--no-degraded", "--no-selfcontained", "--no-single-order",
                   "--json", out_json],
                  path=str(tmp_path / "empty-path"))
    assert result.returncode == 0, result.stderr + result.stdout
    assert "小结：8 项，FAIL 0 项" in result.stdout
    payload = json.loads(open(out_json, encoding="utf-8").read())
    rows = {row["item"]: row for row in payload["rows"]}
    assert rows["S1 include 分类（UNKNOWN/平台/ABI 头违规）"]["ok"] is True
    assert rows["S2 libstdc++ 专有宏/名字（应为 0）"]["ok"] is True
    assert rows["S10 libc++/libc++abi 交叉验证（真实结果，未验证=FAIL）"] \
        ["klass"] == "C"


def test_probe_std_deps_cli_violation_tree_fails(run_cli, tmp_path):
    repo = _synthetic_repo(tmp_path)
    _write(os.path.join(repo, "include", "cxx14", "leak.hpp"),
           "#include <pthread.h>\n#define leaked_macro 1\n")
    out_json = str(tmp_path / "out.json")
    result = _run(run_cli, repo,
                  ["--no-degraded", "--no-selfcontained", "--no-single-order",
                   "--json", out_json],
                  path=str(tmp_path / "empty-path"))
    assert result.returncode == 1
    payload = json.loads(open(out_json, encoding="utf-8").read())
    rows = {row["item"]: row for row in payload["rows"]}
    assert rows["S1 include 分类（UNKNOWN/平台/ABI 头违规）"]["ok"] is False
    assert rows["S3 public 头 #define 一律 CXX14_ 前缀"]["ok"] is False
    assert "leaked_macro" in rows["S3 public 头 #define 一律 CXX14_ 前缀"]["hint"]


def test_probe_std_deps_cli_link_check_with_fake_nm(run_cli, tmp_path):
    repo = _synthetic_repo(tmp_path)
    fakebin = _fake_compiler(tmp_path)
    out_json = str(tmp_path / "out.json")
    result = _run(run_cli, repo,
                  ["--link-check", "--no-degraded", "--no-selfcontained",
                   "--no-single-order", "--json", out_json],
                  path=fakebin)
    assert result.returncode == 1
    payload = json.loads(open(out_json, encoding="utf-8").read())
    rows = {row["item"]: row for row in payload["rows"]}
    s7 = rows["S7 伞头 TU 不引入 libstdc++ 扩展/实现符号（nm -u）"]
    assert s7["ok"] is False and s7["klass"] == "A"
    assert "_ZSt9something" in s7["hint"]


def test_probe_std_deps_cli_selftest(run_cli, tmp_path):
    repo = _synthetic_repo(tmp_path)
    result = _run(run_cli, repo, ["--selftest"],
                  path=str(tmp_path / "empty-path"))
    assert result.returncode == 0, result.stderr + result.stdout
    assert "[probe_std_deps selftest] 头文件" in result.stdout
    assert "PASS 15/15" in result.stdout
    assert "无放行参数" in result.stdout


def test_probe_std_deps_cli_rejects_removed_gate(run_cli, tmp_path):
    repo = _synthetic_repo(tmp_path)
    result = _run(run_cli, repo, ["--gate"],
                  path=str(tmp_path / "empty-path"))
    assert result.returncode == 2
    assert "--gate" in result.stderr


def test_probe_std_deps_cli_record_msvc_evidence_without_msvc(run_cli,
                                                             tmp_path):
    repo = _synthetic_repo(tmp_path)
    result = _run(run_cli, repo, ["--record-msvc-evidence"],
                  path=str(tmp_path / "empty-path"))
    assert result.returncode == 1
    assert "录制失败（C）" in result.stdout


def test_probe_std_deps_cli_invalid_repo(run_cli, tmp_path):
    empty = tmp_path / "empty"
    empty.mkdir()
    result = _run(run_cli, str(empty), [],
                  path=str(tmp_path / "empty-path"))
    assert result.returncode != 0
    assert "无法定位仓库" in result.stdout + result.stderr
