# -*- coding: utf-8 -*-
"""Unit/integration tests for tools/coverage_report.py.

No real lcov/gcov/clang tooling is used: every collector is faked with
synthetic ``.info`` / ``.gcov.json.gz`` data under ``tmp_path`` and subprocess /
tool discovery is monkeypatched.  The CLI (``main``) is driven in-process so
coverage can see its branches; a few subprocess smoke tests cover the real
entry point.
"""
from __future__ import print_function

import gzip
import json
import os
import runpy
import subprocess
import sys

import pytest
from support import write_text as write_file

import coverage_report as cr


@pytest.fixture(autouse=True)
def _reset_statement_cache():
    """_STMT_TEXT_CACHE is keyed by id(lines); clear it between tests.

    NOTE: keying by ``id(lines)`` is a latent bug -- after a source-line list is
    garbage-collected its id can be reused by a different file's list, making
    is_decision_point() return a stale answer.  Reported, not fixed here.
    """
    cr._STMT_TEXT_CACHE.clear()
    yield
    cr._STMT_TEXT_CACHE.clear()


# ---------------------------------------------------------------------------
# helpers
# ---------------------------------------------------------------------------
def _proc(returncode=0, stdout="", stderr=""):
    return subprocess.CompletedProcess(["cmd"], returncode, stdout, stderr)


def _write_info(path, entries):
    """entries: [(abs_path, [(lineno, count)], [(lineno, block, branch, taken)])]"""
    chunks = ["TN:"]
    for abs_path, lines, branches in entries:
        chunks.append("SF:" + abs_path)
        for lineno, count in lines:
            chunks.append("DA:%d,%d" % (lineno, count))
        for lineno, block, branch, taken in branches:
            chunks.append("BRDA:%d,%s,%s,%s" % (lineno, block, branch, taken))
        chunks.append("end_of_record")
    write_file(path, "\n".join(chunks) + "\n")


def _write_gz_json(path, data):
    with gzip.open(path, "wt", encoding="utf-8") as fp:
        fp.write(json.dumps(data))


ALGO_SRC = """\
int f(int x) {
  if (x) {
    return 1;
  }
  return 0;
}
"""


def build_repo(tmp_path, headers=None, docs=None, tests=None, name="repo"):
    """headers/docs/tests are {relpath: text}."""
    root = tmp_path / name
    os.makedirs(str(root), exist_ok=True)
    for rel, text in (headers or {}).items():
        write_file(str(root / rel), text)
    for rel, text in (docs or {}).items():
        write_file(str(root / "docs" / "test-contract" / rel), text)
    for rel, text in (tests or {}).items():
        write_file(str(root / rel), text)
    return str(root)


def full_coverage_files(repo, skip=()):
    """Fake ``files`` mapping covering one 1-line header per public module."""
    files = {}
    for mod in cr.PUBLIC_MODULES:
        if mod in skip:
            continue
        rel = "include/%s/%s/%s.hpp" % (cr.PROF.package, mod, mod)
        abs_path = os.path.join(repo, rel.replace("/", os.sep))
        files[abs_path] = {"lines": {1: 1}, "branches": {}}
    return files


# ---------------------------------------------------------------------------
# utilities: die / detect_platform / find_tool / run / tool_version
# ---------------------------------------------------------------------------
def test_die_exits_with_code(capsys):
    with pytest.raises(SystemExit) as exc:
        cr.die("boom")
    assert exc.value.code == 2
    assert "ERROR: boom" in capsys.readouterr().err
    with pytest.raises(SystemExit) as exc:
        cr.die("bad", 1)
    assert exc.value.code == 1


@pytest.mark.parametrize("platform,arg,expected", [
    ("linux", "auto", "linux"),
    ("linux", "", "linux"),
    ("linux", None, "linux"),
    ("win32", "windows", "windows"),
    ("darwin", "macos", "macos"),
    ("freebsd", "auto", "freebsd"),
])
def test_detect_platform_ok(monkeypatch, platform, arg, expected):
    monkeypatch.setattr(sys, "platform", platform)
    assert cr.detect_platform(arg) == expected


def test_detect_platform_unknown_argument(monkeypatch, capsys):
    monkeypatch.setattr(sys, "platform", "linux")
    with pytest.raises(SystemExit) as exc:
        cr.detect_platform("aix")
    assert exc.value.code == 2
    assert "只接受 auto/linux/windows/macos" in capsys.readouterr().err


def test_detect_platform_mismatch(monkeypatch, capsys):
    monkeypatch.setattr(sys, "platform", "win32")
    with pytest.raises(SystemExit) as exc:
        cr.detect_platform("linux")
    assert exc.value.code == 2
    assert "不一致" in capsys.readouterr().err


def test_find_tool_not_found(monkeypatch):
    monkeypatch.setattr(cr.shutil, "which", lambda name: None)
    assert cr.find_tool(["geninfo"]) == (None, {})


def test_find_tool_ignores_non_file_candidates(tmp_path, monkeypatch):
    monkeypatch.setattr(cr.shutil, "which", lambda name: None)
    assert cr.find_tool([], [str(tmp_path / "missing")]) == (None, {})


def test_find_tool_plain_path(tmp_path, monkeypatch):
    tool = tmp_path / "bin" / "geninfo"
    write_file(str(tool), "#!/bin/sh\n")
    os.chmod(str(tool), 0o755)
    monkeypatch.setattr(cr.shutil, "which",
                        lambda name: str(tool) if name == "geninfo" else None)
    path, env = cr.find_tool(["geninfo", "gcov"])
    assert path == str(tool)
    assert env == {}


def test_find_tool_local_usr_prefix_without_perl(tmp_path):
    tool = tmp_path / "prefix" / "usr" / "bin" / "geninfo"
    write_file(str(tool), "#!/bin/sh\n")
    os.chmod(str(tool), 0o755)
    path, env = cr.find_tool([], [str(tool)])
    assert path == str(tool)
    assert env == {}


def test_find_tool_local_usr_prefix_with_perl(tmp_path, monkeypatch):
    prefix = tmp_path / "prefix"
    tool = prefix / "usr" / "bin" / "geninfo"
    write_file(str(tool), "#!/bin/sh\n")
    os.chmod(str(tool), 0o755)
    libdir = prefix / "usr" / "lib" / "lcov"
    os.makedirs(str(libdir))
    perl_dir = prefix / "usr" / "share" / "perl5"
    os.makedirs(str(perl_dir))
    arch_dir = prefix / "usr" / "lib" / "x86_64-linux-gnu" / "perl5" / "5.36"
    os.makedirs(str(arch_dir))
    # a matching glob path that is a regular file (isdir false branch)
    bogus = prefix / "usr" / "lib" / "bogus" / "perl5" / "file"
    write_file(str(bogus), "")
    monkeypatch.setenv("PERL5LIB", "/existing")
    path, env = cr.find_tool([], [str(tool)])
    assert path == str(tool)
    assert env["PATH"].startswith(str(prefix / "usr" / "bin") + os.pathsep)
    parts = env["PERL5LIB"].split(os.pathsep)
    assert str(libdir) in parts
    assert str(perl_dir) in parts
    assert str(arch_dir) in parts
    assert "/existing" in parts
    # unset PERL5LIB: no trailing separator
    monkeypatch.delenv("PERL5LIB", raising=False)
    _path, env2 = cr.find_tool([], [str(tool)])
    assert not env2["PERL5LIB"].endswith(os.pathsep)


def test_run_executes_command(tmp_path):
    p = cr.run([sys.executable, "-c",
                "import os;print(os.environ.get('COV_X'))"],
               env_extra={"COV_X": "42"}, cwd=str(tmp_path))
    assert p.returncode == 0
    assert p.stdout.strip() == "42"


def test_tool_version_stdout_stderr_and_empty(tmp_path):
    out = tmp_path / "out.sh"
    write_file(str(out), "#!/bin/sh\necho 'geninfo: LCOV version 2.0'\n")
    os.chmod(str(out), 0o755)
    assert cr.tool_version(str(out), {}) == "geninfo: LCOV version 2.0"

    err = tmp_path / "err.sh"
    write_file(str(err), "#!/bin/sh\necho 'version 1.16' >&2\n")
    os.chmod(str(err), 0o755)
    assert cr.tool_version(str(err), {}) == "version 1.16"

    empty = tmp_path / "empty.sh"
    write_file(str(empty), "#!/bin/sh\nexit 0\n")
    os.chmod(str(empty), 0o755)
    assert cr.tool_version(str(empty), {}) == ""


# ---------------------------------------------------------------------------
# capture_lcov
# ---------------------------------------------------------------------------
def _fake_geninfo(monkeypatch, version="geninfo: LCOV version 2.0"):
    monkeypatch.setattr(cr, "find_tool",
                        lambda names, extra=(): ("/fake/geninfo", {}))
    monkeypatch.setattr(cr, "tool_version", lambda path, env: version)


def test_capture_lcov_no_tool(monkeypatch):
    monkeypatch.setattr(cr, "find_tool", lambda names, extra=(): (None, {}))
    assert cr.capture_lcov("/repo", "/build", "/build/coverage.info") is False


def test_capture_lcov_modern_success(tmp_path, monkeypatch, capsys):
    _fake_geninfo(monkeypatch)
    info_path = str(tmp_path / "coverage.info")
    calls = []

    def fake_run(cmd, env_extra=None, cwd=None):
        calls.append(cmd)
        write_file(info_path, "TN:\n")
        return _proc()

    monkeypatch.setattr(cr, "run", fake_run)
    assert cr.capture_lcov("/repo", "/build", info_path, verbose=True) is True
    assert len(calls) == 1
    assert "--filter" in calls[0] and "exception" in calls[0]
    assert "lcov backend" in capsys.readouterr().out


def test_capture_lcov_unparsable_version_still_modern(tmp_path, monkeypatch):
    _fake_geninfo(monkeypatch, version="custom build")
    info_path = str(tmp_path / "coverage.info")
    calls = []

    def fake_run(cmd, env_extra=None, cwd=None):
        calls.append(cmd)
        write_file(info_path, "TN:\n")
        return _proc()

    monkeypatch.setattr(cr, "run", fake_run)
    assert cr.capture_lcov("/repo", "/build", info_path) is True
    assert calls[0][-2:] == ["--filter", "exception"]


def test_capture_lcov_old_version_attempts(tmp_path, monkeypatch):
    _fake_geninfo(monkeypatch, version="geninfo: LCOV version 1.16")
    info_path = str(tmp_path / "coverage.info")
    calls = []

    def fake_run(cmd, env_extra=None, cwd=None):
        calls.append(cmd)
        write_file(info_path, "TN:\n")
        return _proc()

    monkeypatch.setattr(cr, "run", fake_run)
    assert cr.capture_lcov("/repo", "/build", info_path) is True
    assert len(calls) == 1
    assert "--filter" not in calls[0]
    assert "--rc" in calls[0] and "geninfo_no_exception_branch=1" in calls[0]


@pytest.mark.parametrize("error_text", [
    "geninfo: unknown option --branch-coverage",
    "geninfo: unrecognized option",
    "failed with --branch-coverage problem",
])
def test_capture_lcov_retries_on_unsupported_option(tmp_path, monkeypatch,
                                                     error_text):
    _fake_geninfo(monkeypatch)
    info_path = str(tmp_path / "coverage.info")
    state = {"n": 0}

    def fake_run(cmd, env_extra=None, cwd=None):
        state["n"] += 1
        if state["n"] == 1:
            return _proc(returncode=1, stderr=error_text)
        write_file(info_path, "TN:\n")
        return _proc()

    monkeypatch.setattr(cr, "run", fake_run)
    assert cr.capture_lcov("/repo", "/build", info_path) is True
    assert state["n"] == 2


def test_capture_lcov_generic_failure_breaks(tmp_path, monkeypatch, capsys):
    _fake_geninfo(monkeypatch)
    info_path = str(tmp_path / "coverage.info")
    calls = []

    def fake_run(cmd, env_extra=None, cwd=None):
        calls.append(cmd)
        return _proc(returncode=1, stderr="fatal: out of memory")

    monkeypatch.setattr(cr, "run", fake_run)
    assert cr.capture_lcov("/repo", "/build", info_path, verbose=True) is False
    assert len(calls) == 1
    assert "降级 gcov" in capsys.readouterr().out


def test_capture_lcov_does_not_break_on_success_with_empty_file(tmp_path,
                                                               monkeypatch):
    _fake_geninfo(monkeypatch)
    info_path = str(tmp_path / "coverage.info")
    calls = []

    def fake_run(cmd, env_extra=None, cwd=None):
        calls.append(cmd)
        write_file(info_path, "")
        return _proc(stderr="--branch-coverage complaint")

    monkeypatch.setattr(cr, "run", fake_run)
    assert cr.capture_lcov("/repo", "/build", info_path) is False
    # all 5 attempts consumed because the error mentions --branch-coverage
    assert len(calls) == 5


# ---------------------------------------------------------------------------
# parse_info
# ---------------------------------------------------------------------------
def test_parse_info_branches(tmp_path):
    info_path = str(tmp_path / "coverage.info")
    write_file(info_path, "\n".join([
        "TN:",
        "",
        "DA:1,9",                       # before any SF -> ignored
        "SF:/abs/a.hpp",
        "DA:1,5",
        "DA:2,0",
        "DA:bad,1",                     # ValueError -> ignored
        "DA:3",                         # too few fields -> ignored
        "BRDA:1,0,0,3",
        "BRDA:1,0,1,-",                 # '-' -> taken 0
        "BRDA:2,1,0,4",
        "BRDA:2,1,0,7",                 # max() merge
        "BRDA:1,e0,0,1",                # throw edge (block) -> skip
        "BRDA:1,0,e1,1",                # throw edge (branch) -> skip
        "BRDA:3,0,0",                   # too few fields -> ignored
        "BRDA:x,0,0,1",                 # ValueError -> ignored
        "BRDA:2,1,1,",                  # empty taken -> 0
        "garbage line",
        "SF:/abs/a.hpp",                # duplicate SF -> same dict
        "DA:4,2",
        "SF:/abs/b.hpp",
        "DA:1,1",
        "",
    ]))
    files = cr.parse_info(info_path)
    assert set(files) == {"/abs/a.hpp", "/abs/b.hpp"}
    assert files["/abs/a.hpp"]["lines"] == {1: 5, 2: 0, 4: 2}
    assert files["/abs/a.hpp"]["branches"] == {
        (1, "0", "0"): 3, (1, "0", "1"): 0,
        (2, "1", "0"): 7, (2, "1", "1"): 0,
    }
    assert files["/abs/b.hpp"]["lines"] == {1: 1}


# ---------------------------------------------------------------------------
# capture_gcov / _merge_gcov_json
# ---------------------------------------------------------------------------
def test_capture_gcov_no_tool(monkeypatch):
    monkeypatch.setattr(cr.shutil, "which", lambda name: None)
    assert cr.capture_gcov("/build") is None


def test_capture_gcov_no_gcda(tmp_path, monkeypatch):
    monkeypatch.setattr(cr.shutil, "which", lambda name: "/fake/gcov")
    build = tmp_path / "build"
    os.makedirs(str(build))
    assert cr.capture_gcov(str(build)) == {}


def test_capture_gcov_merges_json(tmp_path, monkeypatch):
    monkeypatch.setattr(cr.shutil, "which", lambda name: "/fake/gcov")
    build = tmp_path / "build"
    write_file(str(build / "sub" / "unit.gcda"), "")
    write_file(str(build / "sub" / "readme.txt"), "")
    write_file(str(build / "root.gcda"), "")
    payload = {"files": [{"file": "/abs/unit.hpp",
                          "lines": [{"line_number": 1, "count": 2,
                                     "branches": []}]}]}
    calls = []

    def fake_run(cmd, env_extra=None, cwd=None):
        calls.append(cmd)
        _write_gz_json(os.path.join(cwd, "unit.gcov.json.gz"), payload)
        _write_gz_json(os.path.join(cwd, "unit2.gcov.json.gz"), payload)
        return _proc()

    monkeypatch.setattr(cr, "run", fake_run)
    files = cr.capture_gcov(str(build))
    assert len(calls) == 2
    assert files["/abs/unit.hpp"]["lines"] == {1: 2}
    assert all("-o" in cmd and "-j" in cmd for cmd in calls)


def test_capture_gcov_failure_is_skipped(tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(cr.shutil, "which", lambda name: "/fake/gcov")
    build = tmp_path / "build"
    write_file(str(build / "unit.gcda"), "")
    monkeypatch.setattr(cr, "run",
                        lambda cmd, env_extra=None, cwd=None:
                        _proc(returncode=1, stderr="gcov exploded"))
    assert cr.capture_gcov(str(build), verbose=True) == {}
    assert "gcov 失败" in capsys.readouterr().out


def test_capture_gcov_failure_quiet(tmp_path, monkeypatch):
    monkeypatch.setattr(cr.shutil, "which", lambda name: "/fake/gcov")
    build = tmp_path / "build"
    write_file(str(build / "unit.gcda"), "")
    monkeypatch.setattr(cr, "run",
                        lambda cmd, env_extra=None, cwd=None:
                        _proc(returncode=1, stderr="gcov exploded"))
    assert cr.capture_gcov(str(build)) == {}


def test_capture_gcov_success_but_no_json(tmp_path, monkeypatch, capsys):
    monkeypatch.setattr(cr.shutil, "which", lambda name: "/fake/gcov")
    build = tmp_path / "build"
    write_file(str(build / "unit.gcda"), "")
    monkeypatch.setattr(cr, "run",
                        lambda cmd, env_extra=None, cwd=None: _proc())
    assert cr.capture_gcov(str(build), verbose=True) == {}
    assert "gcov 失败" in capsys.readouterr().out


def test_merge_gcov_json_bad_files(tmp_path):
    files = {}
    cr._merge_gcov_json(str(tmp_path / "missing.gz"), files)
    write_file(str(tmp_path / "notgzip.gz"), "not gzip")
    cr._merge_gcov_json(str(tmp_path / "notgzip.gz"), files)
    bad_json = str(tmp_path / "badjson.gz")
    with gzip.open(bad_json, "wt", encoding="utf-8") as fp:
        fp.write("{not json")
    cr._merge_gcov_json(bad_json, files)
    empty = str(tmp_path / "empty.gz")
    _write_gz_json(empty, {"no-files": True})
    cr._merge_gcov_json(empty, files)
    assert files == {}


def test_merge_gcov_json_formats(tmp_path):
    path = str(tmp_path / "data.gcov.json.gz")
    data = {"files": [
        {"file": "", "lines": []},                      # no filename -> skip
        {"file": "/abs/old.hpp",
         "branches": [{"line_number": 1, "count": 3},
                      {"line_number": 1, "count": 5}],
         "lines": [{"line_number": 0, "count": 9},      # <= 0 -> skip
                   {"line_number": 1, "count": 2}]},
        {"file": "/abs/new.hpp",
         "lines": [{"line_number": 1, "count": 1,
                    "branches": [
                        {"count": 1},
                        {"count": 0, "throw": True},    # exception edge
                        {"count": 2},
                    ]},
                   {"line_number": 2, "count": 1}]},     # no branches key
    ]}
    _write_gz_json(path, data)
    files = {}
    cr._merge_gcov_json(path, files)
    assert files["/abs/old.hpp"]["branches"] == {
        (1, "g0", "0"): 3, (1, "g0", "1"): 5}
    assert files["/abs/old.hpp"]["lines"] == {1: 2}
    # the throw edge is skipped *before* the index counter increments
    assert files["/abs/new.hpp"]["branches"] == {
        (1, "g0", "0"): 1, (1, "g0", "1"): 2}
    assert files["/abs/new.hpp"]["lines"] == {1: 1, 2: 1}
    # merge again -> max() over existing counters
    cr._merge_gcov_json(path, files)
    assert files["/abs/old.hpp"]["branches"][(1, "g0", "1")] == 5


# ---------------------------------------------------------------------------
# check_module_zero_executable / line_anchor
# ---------------------------------------------------------------------------
def test_check_module_zero_executable(tmp_path):
    repo = str(tmp_path / "repo")
    assert cr.check_module_zero_executable(repo, "error") is False
    write_file(os.path.join(repo, "tests", "unit", "error", "aux.cpp"), "")
    assert cr.check_module_zero_executable(repo, "error") is False
    write_file(os.path.join(repo, "tests", "unit", "error", "error_test.cpp"),
               "")
    assert cr.check_module_zero_executable(repo, "error") is True


def test_check_module_zero_executable_sibling_layout(tmp_path):
    write_file(str(tmp_path / "sub" / "tests" / "unit" / "error"
                    / "error_test.cpp"), "")
    repo = str(tmp_path / "sub" / "repo")
    os.makedirs(repo)
    assert cr.check_module_zero_executable(repo, "error") is True


def test_line_anchor_normalizes_whitespace():
    assert cr.line_anchor(None) == cr.line_anchor("")
    assert cr.line_anchor("  a   b \n") == cr.line_anchor("a b")
    assert cr.line_anchor("a b") != cr.line_anchor("a c")


# ---------------------------------------------------------------------------
# load_coverage_exceptions / is_excepted
# ---------------------------------------------------------------------------
HEADER_LINES = ["line one", "line two", "line three"]


def _header_entry(rel, line, text="line two", cls="", reason=""):
    anchor = cr.line_anchor(text)
    suffix = ""
    if cls or reason:
        suffix = " [%s] %s" % (cls, reason)
    return "%s:%d sha=%s%s" % (rel, line, anchor, suffix)


def test_load_coverage_exceptions_missing_file(tmp_path):
    assert cr.load_coverage_exceptions(str(tmp_path / "nope")) == ({}, [], {})
    assert cr.load_coverage_exceptions("") == ({}, [], {})


def test_load_coverage_exceptions_all_branches(tmp_path):
    repo = str(tmp_path / "repo")
    write_file(os.path.join(repo, "include", "cxx14", "mod", "header.hpp"),
               "\n".join(HEADER_LINES) + "\n")
    valid_rel = "cxx14/mod/header.hpp"
    exc_path = str(tmp_path / "exc.txt")
    write_file(exc_path, "\n".join([
        "# comment line",
        "",
        "module-zero-executable-lines: 聚合头，0 可执行行",
        _header_entry(valid_rel, 2, cls="平台", reason="理由文本"),
        _header_entry("cxx14\\mod\\header.hpp", 1, text="line one"),
        _header_entry("include/" + valid_rel, 3, text="line three"),
        _header_entry("cxx14/mod/missing.hpp", 1),
        _header_entry(valid_rel, 99),
        _header_entry(valid_rel, 0),
        "%s:2 sha=ffffffffffff" % valid_rel,           # anchor mismatch
        "this line is not a valid entry",
    ]))
    out, bad, directives = cr.load_coverage_exceptions(exc_path, repo)
    assert directives == {
        "module-zero-executable-lines": "聚合头，0 可执行行"}
    assert out[valid_rel][2] == "[平台] 理由文本"
    assert out[valid_rel][1] == "[]"
    assert out[valid_rel][3] == "[]"
    assert len(bad) == 5
    assert any("头文件不存在" in b for b in bad)
    assert any("行号越界" in b for b in bad)
    assert any("锚点失效" in b for b in bad)
    assert any("格式错误" in b for b in bad)


def test_load_coverage_exceptions_without_repo(tmp_path):
    exc_path = str(tmp_path / "exc.txt")
    write_file(exc_path, "\n".join([
        "module-zero-executable-lines: 原因",
        _header_entry("cxx14/mod/header.hpp", 1),
    ]))
    out, bad, directives = cr.load_coverage_exceptions(exc_path, None)
    assert out == {}
    assert any("无 --repo" in b for b in bad)
    assert directives["module-zero-executable-lines"] == "原因"


def test_load_coverage_exceptions_source_lines_branch_falsy_repo(tmp_path):
    """Cover the defensive ``if not repo`` inside source_lines()."""
    exc_path = str(tmp_path / "exc.txt")
    write_file(exc_path, _header_entry("cxx14/mod/header.hpp", 1) + "\n")

    class _FlakyRepo(object):
        def __init__(self):
            self.calls = 0

        def __bool__(self):
            self.calls += 1
            return self.calls == 1

    out, bad, _directives = cr.load_coverage_exceptions(
        exc_path, _FlakyRepo())
    assert out == {}
    assert any("头文件不存在" in b for b in bad)


def test_is_excepted():
    assert cr.is_excepted(None, "f", 1) is False
    assert cr.is_excepted({}, "f", 1) is False
    exceptions = {"f": {1: "reason"}}
    assert cr.is_excepted(exceptions, "f", 1) is True
    assert cr.is_excepted(exceptions, "f", 2) is False
    assert cr.is_excepted(exceptions, "g", 1) is False


# ---------------------------------------------------------------------------
# classify_file / disk_module_headers / aggregate
# ---------------------------------------------------------------------------
def test_classify_file_variants(tmp_path):
    include_root = str(tmp_path / "include")
    pkg = cr.PROF.package
    valid = os.path.join(include_root, pkg, "algorithm", "algorithm.hpp")
    assert cr.classify_file(valid, include_root) == (
        "algorithm", "%s/algorithm/algorithm.hpp" % pkg)
    detail = os.path.join(include_root, pkg, "algorithm", "detail", "x.hpp")
    assert cr.classify_file(detail, include_root) is None
    assert cr.classify_file(os.path.join(tmp_path, "outside.hpp"),
                            include_root) is None
    assert cr.classify_file(os.path.join(include_root, pkg, "x.hpp"),
                            include_root) is None
    assert cr.classify_file(
        os.path.join(include_root, "otherpkg", "algorithm", "a.hpp"),
        include_root) is None
    umbrella = os.path.join(include_root, pkg, "version.hpp", "x.hpp")
    assert cr.classify_file(umbrella, include_root) is None
    assert cr.classify_file(
        os.path.join(include_root, pkg, "nosuch", "x.hpp"),
        include_root) is None
    assert cr.classify_file(
        os.path.join(include_root, pkg, "algorithm", "readme.txt"),
        include_root) is None
    # backslashes are normalized (leading "/" keeps it absolute on posix)
    win = "/" + valid[1:].replace("/", "\\")
    win_root = "/" + include_root[1:].replace("/", "\\")
    assert cr.classify_file(win, win_root) == (
        "algorithm", "%s/algorithm/algorithm.hpp" % pkg)


def test_disk_module_headers_real_tree(tmp_path):
    repo = str(tmp_path / "repo")
    mod = os.path.join(repo, "include", cr.PROF.package, "algorithm")
    write_file(os.path.join(mod, "algorithm.hpp"), "")
    write_file(os.path.join(mod, "numeric.h"), "")
    write_file(os.path.join(mod, "README.txt"), "")
    write_file(os.path.join(mod, "sub", "extra.hpp"), "")
    write_file(os.path.join(mod, "sub", "UP.HPP"), "")
    write_file(os.path.join(mod, "detail", "hidden.hpp"), "")
    write_file(os.path.join(mod, "sub", "detail", "hidden2.hpp"), "")
    headers = cr.disk_module_headers(repo, "algorithm")
    assert headers == [
        "%s/algorithm/algorithm.hpp" % cr.PROF.package,
        "%s/algorithm/numeric.h" % cr.PROF.package,
        "%s/algorithm/sub/UP.HPP" % cr.PROF.package,
        "%s/algorithm/sub/extra.hpp" % cr.PROF.package,
    ]
    assert cr.disk_module_headers(repo, "nosuch") == []


def test_disk_module_headers_skips_detail_from_walk(tmp_path, monkeypatch):
    """The walk normally removes detail dirs; force a walk that yields them."""
    repo = str(tmp_path / "repo")

    def fake_walk(path):
        yield os.path.join(path, "detail"), [], ["hidden.hpp"]
        yield os.path.join(path, "sub", "detail"), [], ["hidden2.hpp"]
        yield path, [], ["ok.hpp"]

    monkeypatch.setattr(os, "walk", fake_walk)
    assert cr.disk_module_headers(repo, "algorithm") == [
        "%s/algorithm/ok.hpp" % cr.PROF.package]


def test_aggregate_filters_modules(tmp_path):
    repo = str(tmp_path / "repo")
    include_root = os.path.join(repo, "include")
    pkg = cr.PROF.package
    algo = os.path.join(include_root, pkg, "algorithm", "algorithm.hpp")
    bitset = os.path.join(include_root, pkg, "bitset", "bitset.hpp")
    outside = os.path.join(repo, "elsewhere", "x.hpp")
    detail = os.path.join(include_root, pkg, "algorithm", "detail", "x.hpp")
    files = {
        algo: {"lines": {1: 1}, "branches": {}},
        bitset: {"lines": {1: 0}, "branches": {}},
        outside: {"lines": {1: 1}, "branches": {}},
        detail: {"lines": {1: 1}, "branches": {}},
    }
    per_module = cr.aggregate(files, repo)
    assert per_module["algorithm"][
        "%s/algorithm/algorithm.hpp" % pkg]["lines"] == {1: 1}
    assert per_module["bitset"]
    assert all(not v for k, v in per_module.items()
               if k not in ("algorithm", "bitset"))
    only = cr.aggregate(files, repo, "algorithm")
    assert only["bitset"] == {}
    assert only["algorithm"]


# ---------------------------------------------------------------------------
# summarize
# ---------------------------------------------------------------------------
def _summarize_fixture(tmp_path, exceptions=None):
    repo = build_repo(tmp_path, headers={
        "include/cxx14/algorithm/algo.hpp": ALGO_SRC,
        "include/cxx14/algorithm/empty.hpp": "// empty\n",
        "include/cxx14/algorithm/none.hpp": "// none\n",
    })
    abs_algo = os.path.join(repo, "include", "cxx14", "algorithm", "algo.hpp")
    files = {
        abs_algo: {
            "lines": {1: 1, 2: 1, 3: 0, 4: 1},
            "branches": {
                (2, "0", "0"): 1,
                (2, "0", "1"): 0,
                (2, "0", "x"): 1,
                (2, "0", None): 1,
                (2, "1", "0"): 1,
                (2, "1", "1"): 0,
                (3, "g0", "e0"): 0,
                (4, "0", "0"): 0,
                (5, "0", "0"): 0,
            },
        },
        os.path.join(repo, "include", "cxx14", "algorithm", "empty.hpp"):
            {"lines": {}, "branches": {}},
    }
    per_module = cr.aggregate(files, repo)
    summary = cr.summarize(per_module, repo, "linux", exceptions)
    return repo, summary


def test_summarize_with_exceptions(tmp_path):
    exceptions = {"cxx14/algorithm/algo.hpp": {4: "reason", 5: "reason2"}}
    _repo, summary = _summarize_fixture(tmp_path, exceptions)
    s = summary["algorithm"]
    assert s["line_covered"] == 2
    assert s["line_total"] == 3
    assert s["branch_covered"] == 3
    assert s["branch_total"] == 4
    assert s["excepted_lines"] == 1
    assert s["excepted_branches"] == 2
    assert s["eh_bookkeeping_branches"] == 1
    assert s["raw_branch_covered"] == 4
    assert s["raw_branch_total"] == 9
    assert s["disk_headers"] == 3
    assert s["data_headers"] == 1
    assert s["nodata_headers"] == [
        "cxx14/algorithm/empty.hpp", "cxx14/algorithm/none.hpp"]
    rows = dict((r["file"], r) for r in s["files"])
    assert rows["cxx14/algorithm/algo.hpp"]["has_data"] is True
    assert rows["cxx14/algorithm/algo.hpp"]["line_covered"] == 2
    assert rows["cxx14/algorithm/empty.hpp"]["has_data"] is False
    assert rows["cxx14/algorithm/none.hpp"]["line_total"] == 0
    # modules without disk headers have an empty summary
    assert summary["atomic"]["line_total"] == 0
    assert summary["atomic"]["files"] == []


def test_summarize_without_exceptions(tmp_path):
    _repo, summary = _summarize_fixture(tmp_path, None)
    s = summary["algorithm"]
    assert s["line_covered"] == 3
    assert s["line_total"] == 4
    assert s["branch_covered"] == 3
    assert s["branch_total"] == 4
    assert s["excepted_lines"] == 0
    assert s["excepted_branches"] == 0
    assert s["eh_bookkeeping_branches"] == 3
    assert s["raw_branch_covered"] == 4
    assert s["raw_branch_total"] == 9


def test_pct():
    assert cr.pct(0, 0) == 0.0
    assert cr.pct(1, 4) == 25.0


# ---------------------------------------------------------------------------
# gcov <= 14 signature-continuation normalization
# ---------------------------------------------------------------------------
_SIG_SRC = (
    "inline int\n"                 # 1
    "foo() noexcept\n"             # 2  uncovered signature continuation
    "{\n"                          # 3
    "  return 1;\n"                # 4
    "}\n"                          # 5
    "int\n"                        # 6
    "bar() throw()\n"              # 7  uncovered signature continuation
    "  : m_(0)\n"                  # 8
    "{\n"                          # 9
    "  return 2;\n"                # 10
    "}\n"                          # 11
    "int\n"                        # 12
    "baz()\n"                      # 13 plain declarator: NOT normalized
    "{\n"                          # 14
    "  if (x)\n"                   # 15 control line: NOT normalized
    "  {\n"                        # 16
    "    return 3;\n"              # 17
    "  }\n"                        # 18
    "  return 4;\n"                # 19
    "}\n"                          # 20
    "void\n"                       # 21
    "qux() noexcept; // decl\n"     # 22 declaration: no body follows
)


def test_signature_continuation_lines_gcov14():
    lines = _SIG_SRC.splitlines()
    cov = {"lines": {2: 0, 3: 1, 4: 1, 7: 0, 9: 1, 10: 1, 13: 0, 14: 1,
                     15: 0, 16: 1, 17: 1, 18: 1, 19: 1, 20: 1, 22: 0},
           "branches": {}}
    assert cr.signature_continuation_lines(cov, lines) == {2, 7}


def test_signature_continuation_lines_edge_cases():
    lines = ["  foo() noexcept // note", "{", "}", "", ": m_", "{",
             "  bar() throw()", "int x;", "  baz() throw()", ": a(1) {", "}"]
    cov = {"lines": {1: 0, 7: 0, 9: 0}, "branches": {}}
    assert cr.signature_continuation_lines(cov, lines) == {1, 9}
    assert cr.signature_continuation_lines(cov, None) == set()
    assert cr.signature_continuation_lines({"lines": {1: 0, 99: 0}},
                                           ["x"]) == set()
    # covered lines and non-tail lines are never normalized
    assert cr.signature_continuation_lines(
        {"lines": {2: 1}}, ["foo() noexcept", "{"]) == set()
    # blank/comment lines between signature and body are skipped
    assert cr.signature_continuation_lines(
        {"lines": {1: 0}}, ["foo() noexcept", "", "// comment", "{"]) == {1}
    # signature at EOF with no body line is not normalized
    assert cr.signature_continuation_lines(
        {"lines": {1: 0}}, ["foo() noexcept"]) == set()


_SIG_HEADER = "inline int\nfoo() noexcept\n{\n  return 1;\n}\n"


def test_summarize_and_uncovered_ignore_signature_continuation(tmp_path):
    repo = build_repo(tmp_path, headers={
        "include/cxx14/algorithm/sig.hpp": _SIG_HEADER})
    per_module = {"algorithm": {"cxx14/algorithm/sig.hpp": {
        "lines": {2: 0, 3: 1, 4: 1}, "branches": {}}}}
    summary = cr.summarize(per_module, repo, "linux")
    assert summary["algorithm"]["line_total"] == 2
    assert summary["algorithm"]["line_covered"] == 2
    assert cr.uncovered_items(per_module, summary, repo, "algorithm",
                              200) == []
    assert cr.uncovered_structured(per_module, summary,
                                   repo, "algorithm") == []


def test_signature_normalization_keeps_real_uncovered_lines(tmp_path):
    repo = build_repo(tmp_path, headers={
        "include/cxx14/algorithm/sig2.hpp": _SIG_HEADER})
    per_module = {"algorithm": {"cxx14/algorithm/sig2.hpp": {
        "lines": {2: 0, 3: 0, 4: 0}, "branches": {}}}}
    summary = cr.summarize(per_module, repo, "linux")
    assert summary["algorithm"]["line_total"] == 2
    assert summary["algorithm"]["line_covered"] == 0
    got = list(cr.iter_uncovered(per_module, summary, repo, "algorithm"))
    assert [(r[0], r[1], r[2]) for r in got] == [
        ("cxx14/algorithm/sig2.hpp", 3, "line"),
        ("cxx14/algorithm/sig2.hpp", 4, "line")]


# ---------------------------------------------------------------------------
# read_source / snippet
# ---------------------------------------------------------------------------
def test_read_source(tmp_path):
    repo = str(tmp_path / "repo")
    write_file(os.path.join(repo, "include", "cxx14", "a.hpp"), "one\ntwo\n")
    assert cr.read_source(repo, "cxx14/a.hpp") == ["one", "two"]
    assert cr.read_source(repo, "cxx14/missing.hpp") is None


def test_snippet_variants():
    assert cr.snippet(None, 1) == ""
    lines = ["short", "x" * 200]
    assert cr.snippet(lines, 0) == ""
    assert cr.snippet(lines, 3) == ""
    assert cr.snippet(lines, 1) == "short"
    long = cr.snippet(lines, 2)
    assert len(long) == 160 and long.endswith("...")


# ---------------------------------------------------------------------------
# decision-point analysis
# ---------------------------------------------------------------------------
def test_statement_text_scans_and_caches():
    lines = ["int a =", "  1 +", "  2;"]
    assert cr._statement_text(lines, 2) == "1 + 2;"
    assert cr._statement_text(lines, 2) == "1 + 2;"      # cache hit
    assert cr._statement_text(["int a", "b"], 1) == "int a b"
    lines2 = ["int main() {", "  if (x) {", "    y();", "  }"]
    assert cr._statement_text(lines2, 2) == "if (x) {"
    assert cr._statement_text(lines2, 4) == "}"


def _dp(text):
    cr._STMT_TEXT_CACHE.clear()
    return cr.is_decision_point([text], 1)


def test_statement_text_cache_does_not_alias_reused_list_ids():
    cr._STMT_TEXT_CACHE.clear()
    first = ["if (x) {", "  y();", "}"]
    assert cr._statement_text(first, 2) == "y();"
    second = ["int z;", "int w;"]
    assert cr._statement_text(second, 2) == "int w;"


def test_is_decision_point_variants():
    lines = ["int main() {", "  if (x) {", "    return 1;", "  }",
             "  for (;;) {", "    break;", "  }", "  return 0;", "}"]
    assert cr.is_decision_point(None, 1) is False
    assert cr.is_decision_point(lines, 0) is False
    assert cr.is_decision_point(lines, 99) is False
    assert _dp("#define X if (y)") is False
    assert _dp("int x = 1; // if (y)") is False
    assert cr.is_decision_point(lines, 2) is True
    assert cr.is_decision_point(lines, 5) is True
    assert _dp("a && b;") is True
    assert _dp("a || b;") is True
    assert _dp("x = c ? 1 : 2;") is True
    assert _dp("switch (v) {") is True
    assert _dp("case 1:") is True
    assert _dp("default:") is True
    assert _dp("catch (e) {") is True
    assert _dp("plain statement;") is False


# ---------------------------------------------------------------------------
# iter_uncovered / uncovered_items / uncovered_structured
# ---------------------------------------------------------------------------
def _uncovered_fixture(tmp_path):
    repo = build_repo(tmp_path, headers={
        "include/cxx14/algorithm/algo.hpp": ALGO_SRC,
        "include/cxx14/algorithm/h2.hpp": "int h2;\n",
        "include/cxx14/algorithm/h3.hpp": "int h3;\n",
    })
    per_module = {"algorithm": {
        "cxx14/algorithm/algo.hpp": {
            "lines": {1: 1, 2: 0, 3: 0},
            "branches": {
                (1, "0", "0"): 0,
                (2, "0", "0"): 0,
                (2, "0", "1"): 1,
                (3, "0", "0"): 0,
            },
        },
    }}
    summary = {"algorithm": {"files": [
        {"file": "cxx14/algorithm/algo.hpp", "has_data": True},
        {"file": "cxx14/algorithm/h2.hpp", "has_data": False},
        {"file": "cxx14/algorithm/h3.hpp", "has_data": True},
    ], "line_total": 3, "disk_headers": 3}}
    exceptions = {"cxx14/algorithm/algo.hpp": {3: "reason"}}
    return repo, per_module, summary, exceptions


def test_iter_uncovered_yields_expected_items(tmp_path):
    repo, per_module, summary, exceptions = _uncovered_fixture(tmp_path)
    got = list(cr.iter_uncovered(per_module, summary, repo, "algorithm",
                                 exceptions))
    assert [(r[0], r[1], r[2]) for r in got] == [
        ("cxx14/algorithm/algo.hpp", 2, "line"),
        ("cxx14/algorithm/algo.hpp", 2, "branch 0/0"),
        ("cxx14/algorithm/h2.hpp", 0, "nodata"),
    ]
    assert got[0][3] == cr.read_source(repo, "cxx14/algorithm/algo.hpp")
    assert got[2][3] is None


def test_uncovered_items_variants(tmp_path):
    repo, per_module, summary, exceptions = _uncovered_fixture(tmp_path)
    items = cr.uncovered_items(per_module, summary, repo, "algorithm", 200,
                               exceptions)
    assert items[0] == ("cxx14/algorithm/algo.hpp:2", "line",
                        "if (x) {")
    assert items[1][1] == "branch 0/0"
    assert items[2][1].startswith("无覆盖率数据（")
    # truncation
    truncated = cr.uncovered_items(per_module, summary, repo, "algorithm", 1,
                                   exceptions)
    assert truncated[0] == items[0]
    assert truncated[1][0] == "..."
    assert "被截断" in truncated[1][1]
    # max_items=0 -> no truncation
    assert cr.uncovered_items(per_module, summary, repo, "algorithm", 0,
                              exceptions) == items


def test_uncovered_items_no_line_total(tmp_path):
    repo = build_repo(tmp_path)
    summary = {"algorithm": {"line_total": 0, "disk_headers": 4}}
    items = cr.uncovered_items({}, summary, repo, "algorithm", 200, None)
    assert len(items) == 1
    assert items[0][0] == "" and items[0][1] == "无覆盖率数据"


def test_uncovered_structured_variants(tmp_path):
    repo, per_module, summary, exceptions = _uncovered_fixture(tmp_path)
    out = cr.uncovered_structured(per_module, summary, repo, "algorithm",
                                  exceptions)
    assert out[0] == {"file": "cxx14/algorithm/algo.hpp", "line": 2,
                      "kind": "line", "snippet": "if (x) {"}
    assert out[2] == {"file": "cxx14/algorithm/h2.hpp", "line": 0,
                      "kind": "nodata", "snippet": ""}


# ---------------------------------------------------------------------------
# main(): argument / environment errors
# ---------------------------------------------------------------------------
def run_main(monkeypatch, argv):
    monkeypatch.setattr(sys, "argv", ["coverage_report.py"] + list(argv))
    return cr.main()


def test_main_requires_build_dir_or_info(monkeypatch, capsys):
    with pytest.raises(SystemExit) as exc:
        run_main(monkeypatch, [])
    assert exc.value.code == 2
    assert "必须给 --build-dir 或 --info" in capsys.readouterr().err


def test_main_build_dir_must_exist(tmp_path, monkeypatch, capsys):
    with pytest.raises(SystemExit) as exc:
        run_main(monkeypatch, ["--build-dir", str(tmp_path / "missing")])
    assert exc.value.code == 2
    assert "--build-dir 不存在" in capsys.readouterr().err


def test_main_info_must_exist(tmp_path, monkeypatch, capsys):
    with pytest.raises(SystemExit) as exc:
        run_main(monkeypatch, ["--info", str(tmp_path / "missing.info")])
    assert exc.value.code == 2
    assert "--info 文件不存在" in capsys.readouterr().err


def test_main_invalid_module(tmp_path, monkeypatch, capsys):
    info = tmp_path / "cov.info"
    write_file(str(info), "TN:\n")
    with pytest.raises(SystemExit) as exc:
        run_main(monkeypatch, ["--info", str(info), "--module", "nosuch"])
    assert exc.value.code == 2
    assert "--module 必须是" in capsys.readouterr().err


def test_main_platform_mismatch(tmp_path, monkeypatch, capsys):
    info = tmp_path / "cov.info"
    write_file(str(info), "TN:\n")
    target = "windows" if sys.platform != "win32" else "linux"
    with pytest.raises(SystemExit) as exc:
        run_main(monkeypatch, ["--info", str(info), "--platform", target])
    assert exc.value.code == 2
    assert "不一致" in capsys.readouterr().err


def test_main_explicit_exceptions_parse_error_dies(tmp_path, monkeypatch,
                                                   capsys):
    info = tmp_path / "cov.info"
    write_file(str(info), "TN:\n")
    exc_file = tmp_path / "bad.exceptions"
    write_file(str(exc_file), "not a valid exception line\n")
    with pytest.raises(SystemExit) as exc:
        run_main(monkeypatch, ["--info", str(info), "--exceptions",
                               str(exc_file)])
    assert exc.value.code == 2
    assert "无法解析" in capsys.readouterr().err


# ---------------------------------------------------------------------------
# main(): info-driven module reports / gates
# ---------------------------------------------------------------------------
def _module_repo(tmp_path, header=ALGO_SRC, extra_headers=None):
    headers = {"include/cxx14/error/error.hpp": header}
    headers.update(extra_headers or {})
    return build_repo(tmp_path, headers=headers)


def _error_abs(repo):
    return os.path.join(repo, "include", "cxx14", "error", "error.hpp")


def test_main_info_json_module_pass(tmp_path, monkeypatch, capsys):
    repo = _module_repo(tmp_path)
    info = str(tmp_path / "cov.info")
    _write_info(info, [(_error_abs(repo),
                        [(1, 1), (2, 1), (3, 1), (4, 1), (5, 1), (6, 1)],
                        [(2, "0", "0", 1), (2, "0", "1", 1)])])
    rc = run_main(monkeypatch, ["--repo", repo, "--info", info, "--module",
                                "error", "--format", "json"])
    assert rc == 0
    payload = json.loads(capsys.readouterr().out)
    assert payload["platform"] == "linux"
    assert payload["backend"] == "lcov(info)"
    mod = payload["modules"]["error"]
    assert mod["line"] == {"covered": 6, "total": 6, "percent": 100.0}
    assert mod["branch"] == {"covered": 2, "total": 2, "percent": 100.0}
    assert mod["uncovered"] == []
    assert mod["disk_headers"] == 1 and mod["data_headers"] == 1


def test_main_info_text_module_vacuum_pass(tmp_path, monkeypatch, capsys):
    repo = build_repo(
        tmp_path,
        docs={"error.coverage-exceptions":
              "module-zero-executable-lines: 聚合头，0 可执行行\n"},
        tests={"tests/unit/error/error_test.cpp":
               "TEST(Error, X) {}\n"})
    info = str(tmp_path / "cov.info")
    write_file(info, "TN:\n")
    rc = run_main(monkeypatch, ["--repo", repo, "--info", info,
                                "--module", "error", "--gate"])
    assert rc == 0
    out = capsys.readouterr().out
    assert "聚合头（0 可执行行，已登记；测试已交付）" in out
    assert "覆盖率门禁 PASS" in out
    assert "聚合头模块" in out


def test_main_module_directive_without_tests_fails(tmp_path, monkeypatch,
                                                   capsys):
    repo = build_repo(
        tmp_path,
        docs={"error.coverage-exceptions":
              "module-zero-executable-lines: 聚合头\n"})
    info = str(tmp_path / "cov.info")
    write_file(info, "TN:\n")
    rc = run_main(monkeypatch, ["--repo", repo, "--info", info,
                                "--module", "error", "--gate"])
    assert rc == 1
    assert "覆盖率门禁 FAIL" in capsys.readouterr().out


def test_main_info_module_no_data_fails(tmp_path, monkeypatch, capsys):
    repo = _module_repo(tmp_path)
    info = str(tmp_path / "cov.info")
    write_file(info, "TN:\n")
    rc = run_main(monkeypatch, ["--repo", repo, "--info", info,
                                "--module", "error", "--gate"])
    assert rc == 1
    out = capsys.readouterr().out
    assert "无覆盖率数据（模块测试尚未交付/未构建）" in out
    assert "无覆盖率数据" in out            # text note per module
    assert "覆盖率门禁 FAIL" in out


def test_main_info_module_line_shortfall_fails(tmp_path, monkeypatch, capsys):
    repo = _module_repo(
        tmp_path,
        extra_headers={"include/cxx14/error/error2.hpp": "int e2;\n"})
    info = str(tmp_path / "cov.info")
    _write_info(info, [(_error_abs(repo),
                        [(1, 1), (2, 1), (3, 1), (4, 1), (5, 1), (6, 0)],
                        [])])
    rc = run_main(monkeypatch, ["--repo", repo, "--info", info,
                                "--module", "error", "--gate",
                                "--max-items", "5"])
    assert rc == 1
    out = capsys.readouterr().out
    assert "line 83.33% < 100%" in out
    assert "头文件有数据 1/2" in out
    assert "无覆盖率数据（该头文件未被任何测试 TU 编译/实例化）" in out
    assert "error.hpp:6" in out


def test_main_info_module_branch_shortfall_fails(tmp_path, monkeypatch, capsys):
    repo = _module_repo(tmp_path)
    info = str(tmp_path / "cov.info")
    _write_info(info, [(_error_abs(repo),
                        [(1, 1), (2, 1), (3, 1), (4, 1), (5, 1), (6, 1)],
                        [(2, "0", "0", 1), (2, "0", "1", 0)])])
    rc = run_main(monkeypatch, ["--repo", repo, "--info", info,
                                "--module", "error", "--gate"])
    assert rc == 1
    out = capsys.readouterr().out
    assert "branch 50.00% < 100%" in out
    assert "branch 0/1" in out


# ---------------------------------------------------------------------------
# main(): full-repo reports / gates
# ---------------------------------------------------------------------------
def _full_repo_fixture(tmp_path, skip=(), extra_docs=None, extra_tests=None):
    headers = {}
    for mod in cr.PUBLIC_MODULES:
        if mod in skip:
            continue
        headers["include/%s/%s/%s.hpp" % (cr.PROF.package, mod, mod)] = \
            "int %s_value = 1;\n" % mod
    repo = build_repo(tmp_path, headers=headers, docs=extra_docs,
                      tests=extra_tests)
    files = []
    for mod in cr.PUBLIC_MODULES:
        if mod in skip:
            continue
        rel = "include/%s/%s/%s.hpp" % (cr.PROF.package, mod, mod)
        files.append((os.path.join(repo, rel.replace("/", os.sep)),
                      [(1, 1)], []))
    info = str(tmp_path / "cov.info")
    _write_info(info, files)
    return repo, info


def _empty_full_repo(tmp_path):
    repo = build_repo(tmp_path)
    info = str(tmp_path / "cov.info")
    write_file(info, "TN:\n")
    return repo, info


def test_main_full_gate_fail_more_than_eight(tmp_path, monkeypatch, capsys):
    repo, info = _empty_full_repo(tmp_path)
    rc = run_main(monkeypatch, ["--repo", repo, "--info", info, "--gate"])
    assert rc == 1
    out = capsys.readouterr().out
    assert "其余 9 个模块同上" in out
    assert "合计" in out
    assert "覆盖率门禁 FAIL：17 个模块未达 100%" in out


def test_main_full_report_without_gate(tmp_path, monkeypatch, capsys):
    repo, info = _empty_full_repo(tmp_path)
    rc = run_main(monkeypatch, ["--repo", repo, "--info", info])
    assert rc == 0
    out = capsys.readouterr().out
    assert "未加 --gate" in out and "仅报表" in out


def test_main_full_json_without_gate_has_no_hint(tmp_path, monkeypatch,
                                                capsys):
    repo, info = _empty_full_repo(tmp_path)
    rc = run_main(monkeypatch, ["--repo", repo, "--info", info,
                                "--format", "json"])
    assert rc == 0
    payload = json.loads(capsys.readouterr().out)
    assert len(payload["modules"]) == len(cr.PUBLIC_MODULES)
    assert "未加 --gate" not in json.dumps(payload)


def test_main_full_gate_pass(tmp_path, monkeypatch, capsys):
    repo, info = _full_repo_fixture(tmp_path)
    rc = run_main(monkeypatch, ["--repo", repo, "--info", info, "--gate"])
    assert rc == 0
    out = capsys.readouterr().out
    assert "覆盖率门禁 PASS：17 个模块 line/branch 均 100%" in out


def test_main_full_text_report_no_failures(tmp_path, monkeypatch, capsys):
    repo, info = _full_repo_fixture(tmp_path)
    rc = run_main(monkeypatch, ["--repo", repo, "--info", info])
    assert rc == 0
    out = capsys.readouterr().out
    assert "合计" in out
    assert "未加 --gate" not in out


def test_main_full_vacuum_and_exceptions(tmp_path, monkeypatch, capsys):
    repo, info = _full_repo_fixture(
        tmp_path, skip=("algorithm",),
        extra_docs={
            "algorithm.coverage-exceptions":
                "module-zero-executable-lines: 聚合头\n",
            "atomic.coverage-exceptions": "# 没有登记项\n",
        },
        extra_tests={"tests/unit/algorithm/algorithm_test.cpp":
                     "TEST(Algo, X) {}\n"})
    # a valid exception entry (line 2 has no gcov record) makes the text report
    # print the "例外登记：N 条" line without affecting the denominator
    atomic_rel = "cxx14/atomic/atomic.hpp"
    write_file(os.path.join(repo, "include", "cxx14", "atomic",
                            "atomic.hpp"),
               "int atomic_value = 1;\nint unused_shadow = 2;\n")
    write_file(os.path.join(repo, "docs", "test-contract",
                            "atomic.coverage-exceptions"),
               "%s:2 sha=%s [平台] 模板未实例化\n"
               % (atomic_rel, cr.line_anchor("int unused_shadow = 2;")))
    rc = run_main(monkeypatch, ["--repo", repo, "--info", info, "--gate",
                                "--verbose"])
    assert rc == 0
    out = capsys.readouterr().out
    assert "例外登记" in out
    assert "聚合头模块（0 可执行行，已登记）：algorithm" in out


def test_main_full_no_exceptions_fails(tmp_path, monkeypatch, capsys):
    repo, info = _full_repo_fixture(
        tmp_path, skip=("algorithm",),
        extra_docs={"algorithm.coverage-exceptions":
                    "module-zero-executable-lines: 聚合头\n"},
        extra_tests={"tests/unit/algorithm/algorithm_test.cpp":
                     "TEST(Algo, X) {}\n"})
    rc = run_main(monkeypatch, ["--repo", repo, "--info", info, "--gate",
                                "--no-exceptions"])
    assert rc == 1
    out = capsys.readouterr().out
    assert "覆盖率门禁 FAIL" in out


# ---------------------------------------------------------------------------
# main(): tool capture backends (all monkeypatched)
# ---------------------------------------------------------------------------
def _capture_repo(tmp_path):
    repo = _module_repo(tmp_path)
    build = tmp_path / "build"
    os.makedirs(str(build))
    return repo, str(build)


def test_main_auto_lcov_success(tmp_path, monkeypatch, capsys):
    repo, build = _capture_repo(tmp_path)
    monkeypatch.setattr(cr, "capture_lcov", lambda *a, **k: True)
    monkeypatch.setattr(cr, "parse_info", lambda path: {})
    rc = run_main(monkeypatch, ["--repo", repo, "--build-dir", build,
                                "--module", "error"])
    assert rc == 0          # report-only mode never fails
    assert "backend=lcov" in capsys.readouterr().out


def test_main_auto_lcov_fail_gcov_success(tmp_path, monkeypatch, capsys):
    repo, build = _capture_repo(tmp_path)
    monkeypatch.setattr(cr, "capture_lcov", lambda *a, **k: False)
    monkeypatch.setattr(cr, "capture_gcov", lambda *a, **k: {})
    rc = run_main(monkeypatch, ["--repo", repo, "--build-dir", build,
                                "--module", "error", "--gate"])
    assert rc == 1
    assert "backend=gcov" in capsys.readouterr().out


def test_main_auto_lcov_fail_gcov_missing(tmp_path, monkeypatch, capsys):
    repo, build = _capture_repo(tmp_path)
    monkeypatch.setattr(cr, "capture_lcov", lambda *a, **k: False)
    monkeypatch.setattr(cr, "capture_gcov", lambda *a, **k: None)
    with pytest.raises(SystemExit) as exc:
        run_main(monkeypatch, ["--repo", repo, "--build-dir", build])
    assert exc.value.code == 2
    assert "gcov 未安装" in capsys.readouterr().err


def test_main_backend_gcov_direct(tmp_path, monkeypatch, capsys):
    repo, build = _capture_repo(tmp_path)
    monkeypatch.setattr(cr, "capture_gcov", lambda *a, **k: {})
    rc = run_main(monkeypatch, ["--repo", repo, "--build-dir", build,
                                "--backend", "gcov", "--module", "error"])
    assert rc == 0
    assert "backend=gcov" in capsys.readouterr().out


def test_main_backend_lcov_fail_dies(tmp_path, monkeypatch, capsys):
    repo, build = _capture_repo(tmp_path)
    monkeypatch.setattr(cr, "capture_lcov", lambda *a, **k: False)
    with pytest.raises(SystemExit) as exc:
        run_main(monkeypatch, ["--repo", repo, "--build-dir", build,
                               "--backend", "lcov"])
    assert exc.value.code == 2
    assert "lcov 后端不可用" in capsys.readouterr().err


def test_main_files_none_final_die(tmp_path, monkeypatch, capsys):
    repo, build = _capture_repo(tmp_path)
    monkeypatch.setattr(cr, "capture_lcov", lambda *a, **k: True)
    monkeypatch.setattr(cr, "parse_info", lambda path: None)
    with pytest.raises(SystemExit) as exc:
        run_main(monkeypatch, ["--repo", repo, "--build-dir", build,
                               "--backend", "lcov"])
    assert exc.value.code == 2
    assert "无法采集覆盖率数据" in capsys.readouterr().err


# ---------------------------------------------------------------------------
# module entry point + CLI integration
# ---------------------------------------------------------------------------
def test_module_entrypoint_runs_as_main(repo_root, monkeypatch, capsys):
    script = os.path.join(repo_root, "tools", "coverage_report.py")
    tools_dir = os.path.dirname(script)
    monkeypatch.setattr(sys, "argv", [script])
    saved = list(sys.path)
    sys.path[:] = [p for p in saved
                   if os.path.abspath(p or os.getcwd()) != tools_dir]
    try:
        with pytest.raises(SystemExit) as exc:
            runpy.run_path(script, run_name="__main__")
    finally:
        sys.path[:] = saved
    assert exc.value.code == 2
    assert "必须给 --build-dir 或 --info" in capsys.readouterr().err


def _run_cli(repo_root, *args):
    return subprocess.run(
        [sys.executable, os.path.join(repo_root, "tools",
                                      "coverage_report.py")] + list(args),
        cwd=repo_root, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        text=True, timeout=300)


def test_cli_info_json(tmp_path, repo_root):
    repo = _module_repo(tmp_path)
    info = str(tmp_path / "cov.info")
    _write_info(info, [(_error_abs(repo), [(i, 1) for i in range(1, 7)], [])])
    proc = _run_cli(repo_root, "--repo", repo, "--info", info,
                    "--module", "error", "--format", "json")
    assert proc.returncode == 0
    payload = json.loads(proc.stdout)
    assert payload["modules"]["error"]["line"]["percent"] == 100.0


def test_cli_gate_fail(tmp_path, repo_root):
    repo, info = _empty_full_repo(tmp_path)
    proc = _run_cli(repo_root, "--repo", repo, "--info", info, "--gate")
    assert proc.returncode == 1
    assert "覆盖率门禁 FAIL" in proc.stdout
