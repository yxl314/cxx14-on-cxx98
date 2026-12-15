# -*- coding: utf-8 -*-
"""Unit tests for ``tools/api_guard.py``.

The clang-query / clang / compile_commands interactions are faked through
``subprocess`` monkeypatching and ``tmp_path``: no real compiler is required.
"""
from __future__ import print_function

import json
import os
import runpy
import stat
import sys
import types

import pytest

_TOOLS_DIR = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))


def _load_tool_module():
    """Import ``tools/api_guard.py`` under its mandated coverage source name."""
    import importlib.util

    path = os.path.join(_TOOLS_DIR, "api_guard.py")
    spec = importlib.util.spec_from_file_location("tools/api_guard.py", path)
    removed = [entry for entry in sys.path
               if os.path.abspath(entry or os.curdir) == _TOOLS_DIR]
    for entry in removed:
        sys.path.remove(entry)
    try:
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
    finally:
        for entry in removed:
            sys.path.insert(0, entry)
    return module


api_guard = _load_tool_module()


# ---------------------------------------------------------------------------
# helpers
# ---------------------------------------------------------------------------
def _write(path, text):
    path = str(path)
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(text)
    return path


def _touch_executable(path):
    _write(path, "#!/bin/sh\nexit 0\n")
    os.chmod(path, os.stat(path).st_mode | stat.S_IXUSR)
    return str(path)


def _fake_subprocess(popen=None, run=None):
    """A stand-in for the ``subprocess`` module used by api_guard."""
    import subprocess as real

    fake = types.SimpleNamespace(
        PIPE=real.PIPE,
        STDOUT=real.STDOUT,
        TimeoutExpired=real.TimeoutExpired,
    )
    if popen is not None:
        fake.Popen = popen
    if run is not None:
        fake.run = run
    return fake


class _FakeProc(object):
    """Minimal Popen double."""

    def __init__(self, output=b"", returncode=0, communicate_error=None):
        self._output = output
        self.returncode = returncode
        self._communicate_error = communicate_error
        self.killed = False
        self.calls = 0

    def communicate(self, timeout=None):
        self.calls += 1
        if self._communicate_error is not None:
            error = self._communicate_error
            self._communicate_error = None
            raise error
        return self._output, None

    def kill(self):
        self.killed = True


class _FakePopenFactory(object):
    """Popen replacement recording commands and returning a fake proc."""

    def __init__(self, proc_factory):
        self.proc_factory = proc_factory
        self.commands = []
        self.procs = []

    def __call__(self, cmd, stdout=None, stderr=None):
        self.commands.append(list(cmd))
        proc = self.proc_factory(cmd)
        self.procs.append(proc)
        return proc


# ---------------------------------------------------------------------------
# config / discovery
# ---------------------------------------------------------------------------
def test_load_rules_success_and_missing(tmp_path):
    rules = {"version": 1, "rules": []}
    config = tmp_path / "tools" / "config" / "api_rules.json"
    _write(config, json.dumps(rules))
    got, path = api_guard.load_rules(str(tmp_path))
    assert got == rules
    assert path == str(config)

    explicit = tmp_path / "explicit_rules.json"
    _write(explicit, json.dumps({"rules": []}))
    got, path = api_guard.load_rules(str(tmp_path), str(explicit))
    assert got == {"rules": []} and path == str(explicit)

    with pytest.raises(SystemExit):
        api_guard.load_rules(str(tmp_path / "deep" / "no-config"))

    _write(tmp_path / "bad_rules.json", "{}")
    with pytest.raises(SystemExit):
        api_guard.load_rules(str(tmp_path), str(tmp_path / "bad_rules.json"))


def test_find_include(tmp_path):
    repo = tmp_path / "repo"
    (repo / "include" / "cxx14").mkdir(parents=True)
    rel, inc = api_guard.find_include(str(repo))
    assert rel == os.path.abspath(str(repo))
    assert inc == os.path.join(rel, "include")
    with pytest.raises(SystemExit):
        api_guard.find_include(str(tmp_path / "nope"))


def test_find_clang_query(tmp_path, monkeypatch):
    good = _touch_executable(tmp_path / "my-clang-query")
    assert api_guard.find_clang_query(good) == good

    plain = _write(tmp_path / "plain-clang-query", "")
    assert api_guard.find_clang_query(plain) is None
    assert api_guard.find_clang_query(str(tmp_path / "nope")) is None

    monkeypatch.setattr(api_guard.shutil, "which",
                        lambda name: "/opt/" + name
                        if name == "clang-query-19" else None)
    assert api_guard.find_clang_query() == "/opt/clang-query-19"

    monkeypatch.setattr(api_guard.shutil, "which", lambda name: None)
    assert api_guard.find_clang_query() is None


def test_host_platform_and_resolve(monkeypatch):
    import platform as real_platform

    monkeypatch.setattr(real_platform, "system", lambda: "Windows")
    assert api_guard.host_platform() == "windows"
    monkeypatch.setattr(real_platform, "system", lambda: "Linux")
    assert api_guard.host_platform() == "posix"

    monkeypatch.setattr(api_guard, "host_platform", lambda: "posix")
    assert api_guard.resolve_platform("windows") == "windows"
    assert api_guard.resolve_platform("posix") == "posix"
    assert api_guard.resolve_platform("auto") == "posix"
    assert api_guard.resolve_platform(None) == "posix"


def test_parse_compile_db_arguments(tmp_path):
    assert api_guard.parse_compile_db(None) == ([], "")

    missing = tmp_path / "missing.json"
    with pytest.raises(SystemExit):
        api_guard.parse_compile_db(str(missing))

    broken = _write(tmp_path / "broken.json", "{nope")
    with pytest.raises(SystemExit):
        api_guard.parse_compile_db(broken)

    for payload in ('{}', '[]', '"text"'):
        path = _write(tmp_path / "shape.json", payload)
        with pytest.raises(SystemExit):
            api_guard.parse_compile_db(path)

    entry = {
        "file": "a.cpp",
        "arguments": [
            "clang", "-D_DEBUG", "-U_NDEBUG", "-I", "inc",
            "-isystem", "/sys", "-iquote", "quote", "-idirafter", "after",
            "-target", "x86_64-pc-windows", "--target=win32",
            "-std=c++14", "-fms-extensions", "-m64", "-fno-rtti", "-fPIC",
            "-isystem", "tail-isystem", "-I", "tail-inc",
        ],
    }
    path = _write(tmp_path / "compile_commands.json", json.dumps([entry]))
    flags, source = api_guard.parse_compile_db(path)
    assert source == "a.cpp"
    assert flags == [
        "-D_DEBUG", "-U_NDEBUG", "-I", "inc", "-isystem", "/sys",
        "-iquote", "quote", "-idirafter", "after",
        "-target", "x86_64-pc-windows", "--target=win32",
        "-std=c++14", "-fms-extensions", "-m64", "-fno-rtti", "-fPIC",
        "-isystem", "tail-isystem", "-I", "tail-inc",
    ]


def test_parse_compile_db_clang_cl_command(tmp_path):
    entry = {
        "file": "win.cpp",
        "command": ("clang-cl /D_WIN32 /D_WIN64 /I inc /std:c++98 "
                    "/fms-compatibility /Fms-another /U LEGACY /O2 "
                    "/Iinline-inc /Dinline-def /Uinline-undef src.cpp"),
    }
    path = _write(tmp_path / "compile_commands.json", json.dumps([entry]))
    flags, source = api_guard.parse_compile_db(path)
    assert source == "win.cpp"
    assert flags == [
        "-D_WIN32", "-D_WIN64", "-I", "inc",
        "-fms-compatibility", "-fms-another", "-U", "LEGACY",
        "-Iinline-inc", "-Dinline-def", "-Uinline-undef",
    ]


def test_parse_compile_db_command_fallback_and_empty(tmp_path):
    entry = {"file": "x.cpp", "command": 'clang-cl "unterminated'}
    path = _write(tmp_path / "cc.json", json.dumps([entry]))
    with pytest.raises(SystemExit):
        api_guard.parse_compile_db(path)

    entry = {"file": "x.cpp", "arguments": []}
    path = _write(tmp_path / "cc2.json", json.dumps([entry]))
    with pytest.raises(SystemExit):
        api_guard.parse_compile_db(path)

    entry = {"file": "x.cpp"}
    path = _write(tmp_path / "cc3.json", json.dumps([entry]))
    with pytest.raises(SystemExit):
        api_guard.parse_compile_db(path)


def test_find_clang(tmp_path, monkeypatch):
    query_dir = tmp_path / "toolchain"
    query = _touch_executable(query_dir / "clang-query")
    clang = _touch_executable(query_dir / "clang")
    assert api_guard.find_clang(query) == str(clang)

    lonely = _touch_executable(tmp_path / "lonely" / "clang-query")
    monkeypatch.setattr(api_guard.shutil, "which",
                        lambda name: "/usr/bin/" + name
                        if name == "clang++" else None)
    assert api_guard.find_clang(lonely) == "/usr/bin/clang++"

    monkeypatch.setattr(api_guard.shutil, "which", lambda name: None)
    assert api_guard.find_clang(lonely) is None


def test_windows_preflight_paths(tmp_path, monkeypatch):
    monkeypatch.setattr(api_guard, "find_clang", lambda query: None)
    assert api_guard.windows_preflight("/fake/clang-query", []) is False

    monkeypatch.setattr(api_guard, "find_clang", lambda query: "/fake/clang")

    def raising_popen(cmd, stdout=None, stderr=None):
        raise OSError("cannot exec")

    monkeypatch.setattr(api_guard, "subprocess",
                        _fake_subprocess(popen=raising_popen))
    assert api_guard.windows_preflight("/fake/clang-query", []) is False

    factory = _FakePopenFactory(
        lambda cmd: _FakeProc(output=b"line1\nline2\nerr\n", returncode=1))
    monkeypatch.setattr(api_guard, "subprocess",
                        _fake_subprocess(popen=factory))
    assert api_guard.windows_preflight("/fake/clang-query", ["-D_X"]) is False

    factory = _FakePopenFactory(lambda cmd: _FakeProc(output=b"", returncode=0))
    monkeypatch.setattr(api_guard, "subprocess",
                        _fake_subprocess(popen=factory))
    assert api_guard.windows_preflight("/fake/clang-query", ["-D_X"]) is True
    assert "-D_X" in factory.commands[0]


# ---------------------------------------------------------------------------
# clang-query execution
# ---------------------------------------------------------------------------
def test_query_error_variants():
    assert api_guard._query_error("all good", 0) == ""
    assert api_guard._query_error("x.cpp:3:4: error: bad", 0) == \
        "x.cpp:3:4: error: bad"
    assert api_guard._query_error("error: broken matcher", 0) == \
        "error: broken matcher"
    assert api_guard._query_error("fatal error: no include", 0) == \
        "fatal error: no include"
    assert api_guard._query_error("error parsing matcher: foo", 0) == \
        "error parsing matcher: foo"
    assert api_guard._query_error("matcher: error parsing matcher x", 0) == \
        "matcher: error parsing matcher x"
    assert api_guard._query_error("first line\nsecond", 2) == \
        "clang-query rc=2: first line"
    assert api_guard._query_error("\n\n", 3) == "clang-query rc=3（无输出）"


def test_run_query_success_parses_matches(monkeypatch, tmp_path):
    output = "\n".join([
        "Match #1:",
        "/inc/a.hpp:3:2: note: \"root\" binds here",
        "/inc/a.hpp:1:1: note: expanded from macro 'FOO'",
        "/inc/a.hpp:1:2: note: expanded from macro 'NOEND",
        "Match #2:",
        "/bad:xx:1: note: \"root\" binds here",
        "abc:def: note: \"root\" binds here",
        "/inc/c.hpp:2:2: note: expanded from macro 'X'",
        "Match #3:",
        "rel/a.hpp:2:3: note: \"root\" binds here",
        "justtext: note: expanded from macro 'M'",
        "/p:q:1: note: expanded from macro 'M2'",
        "Match #4:",
        "/inc/d.hpp:9:9: note: \"root\" binds here",
        "plain trailing line",
    ]).encode()
    factory = _FakePopenFactory(
        lambda cmd: _FakeProc(output=output, returncode=0))
    monkeypatch.setattr(api_guard, "subprocess",
                        _fake_subprocess(popen=factory))

    hits, error = api_guard.run_query("/fake/clang-query", "/tmp/probe.cpp",
                                      "/tmp/include", "callExpr()",
                                      extra_args=["-DEXTRA"], std="c++11")
    assert error == ""
    assert hits[0] == ("/inc/a.hpp", 3, 2,
                       [("/inc/a.hpp", 1, 1, "FOO"),
                        ("/inc/a.hpp", 1, 2, "")])
    assert hits[1] == ("rel/a.hpp", 2, 3, [])
    assert hits[2] == ("/inc/d.hpp", 9, 9, [])
    cmd = factory.commands[0]
    assert "-std=c++11" in cmd and "-DEXTRA" in cmd
    assert "match callExpr()" in cmd


def test_run_query_oserror_raises(monkeypatch):
    def raising_popen(cmd, stdout=None, stderr=None):
        raise OSError("no clang-query")

    monkeypatch.setattr(api_guard, "subprocess",
                        _fake_subprocess(popen=raising_popen))
    with pytest.raises(SystemExit):
        api_guard.run_query("/fake/clang-query", "/tmp/probe.cpp",
                            "/tmp/include", "matcher")


def test_run_query_timeout(monkeypatch):
    import subprocess as real

    timeout = real.TimeoutExpired(cmd=["clang-query"], timeout=1)
    proc = _FakeProc(output=b"partial output", communicate_error=timeout)
    monkeypatch.setattr(api_guard, "subprocess",
                        _fake_subprocess(popen=_FakePopenFactory(
                            lambda cmd: proc)))
    hits, error = api_guard.run_query("/fake/clang-query", "/tmp/probe.cpp",
                                      "/tmp/include", "matcher")
    assert hits == []
    assert "超时" in error and "partial output" in error
    assert proc.killed is True
    assert proc.calls == 2


def test_run_query_timeout_cleanup_failure(monkeypatch):
    import subprocess as real

    exc = real.TimeoutExpired(cmd=["clang-query"], timeout=1)

    class _BrokenProc(_FakeProc):
        def communicate(self, timeout=None):
            self.calls += 1
            if self.calls == 1:
                raise exc
            raise RuntimeError("cleanup failed")

    proc = _BrokenProc()
    monkeypatch.setattr(api_guard, "subprocess",
                        _fake_subprocess(popen=_FakePopenFactory(
                            lambda cmd: proc)))
    hits, error = api_guard.run_query("/fake/clang-query", "/tmp/probe.cpp",
                                      "/tmp/include", "matcher")
    assert hits == []
    assert "超时" in error


def test_run_query_error_returncode(monkeypatch):
    factory = _FakePopenFactory(
        lambda cmd: _FakeProc(output=b"matcher exploded", returncode=2))
    monkeypatch.setattr(api_guard, "subprocess",
                        _fake_subprocess(popen=factory))
    hits, error = api_guard.run_query("/fake/clang-query", "/tmp/probe.cpp",
                                      "/tmp/include", "matcher")
    assert hits == []
    assert "rc=2" in error


def test_parse_root_binding_and_expansion_variants():
    assert api_guard._parse_root_binding(
        'x.hpp:12:3: note: "root" binds here') == ("x.hpp", 12, 3)
    assert api_guard._parse_root_binding("no note here") is None
    assert api_guard._parse_root_binding(
        'x.hpp:ab:3: note: "root" binds here') is None
    assert api_guard._parse_root_binding(
        'justname: note: "root" binds here') is None

    assert api_guard._parse_expansion(
        "y.hpp:1:2: note: expanded from macro 'M'") == ("y.hpp", 1, 2, "M")
    assert api_guard._parse_expansion(
        "y.hpp:1:2: note: expanded from macro 'M") == ("y.hpp", 1, 2, "")
    assert api_guard._parse_expansion("plain") is None
    assert api_guard._parse_expansion(
        "justname: note: expanded from macro 'M'") is None
    assert api_guard._parse_expansion(
        "y.hpp:x:2: note: expanded from macro 'M'") is None


def test_parse_query_output_consecutive_roots():
    """连续两条 root 行（无 Match 分隔）各自独立成命中。"""
    text = "\n".join([
        'a.cpp:1:2: note: "root" binds here',
        'b.cpp:3:4: note: "root" binds here',
        "b.cpp:5:6: note: expanded from macro 'M'",
        "c.cpp:7:8: note: expanded from macro 'N'",
    ])
    assert api_guard._parse_query_output(text) == [
        ("a.cpp", 1, 2, []),
        ("b.cpp", 3, 4, [("b.cpp", 5, 6, "M"), ("c.cpp", 7, 8, "N")]),
    ]


def test_timeout_error_kills_proc():
    proc = _FakeProc(output=b"partial output")
    text = api_guard._timeout_error(proc)
    assert proc.killed is True
    assert "超时" in text and "partial output" in text


# ---------------------------------------------------------------------------
# probes / hit normalisation
# ---------------------------------------------------------------------------
def test_write_probes_umbrella_and_modules(tmp_path):
    include = tmp_path / "include"
    _write(include / "cxx14" / "a.hpp", "// a\n")
    _write(include / "cxx14" / "b.hpp", "// b\n")
    _write(include / "cxx14" / "notes.txt", "ignored\n")

    out = tmp_path / "umbrella-out"
    os.makedirs(str(out))
    probes = api_guard.write_probes(str(include), str(out), "umbrella")
    assert [name for name, _path in probes] == ["umbrella"]
    assert "<cxx14/cxx14.hpp>" in open(probes[0][1]).read()

    out2 = tmp_path / "modules-out"
    os.makedirs(str(out2))
    probes = api_guard.write_probes(str(include), str(out2), "modules")
    names = [name for name, _path in probes]
    assert names == ["umbrella", "module:a", "module:b"]
    assert "<cxx14/a.hpp>" in open(probes[1][1]).read()


def test_normalize_hit_kinds(tmp_path):
    cwd = str(tmp_path)
    include = str(tmp_path / "include")
    probe = _write(tmp_path / "probe.cpp", "")
    probes = [("u", probe)]

    assert api_guard.normalize_hit(probe, cwd, include, probes) == \
        ("probe", "probe:u")
    assert api_guard.normalize_hit(
        os.path.join(include, "cxx14", "x.hpp"), cwd, include, probes) == \
        ("include", "cxx14/x.hpp")
    assert api_guard.normalize_hit("relative/system.hpp", cwd, include,
                                   probes) == ("other", "relative/system.hpp")


# ---------------------------------------------------------------------------
# scan / classification
# ---------------------------------------------------------------------------
def _rules_fixture():
    return {
        "version": 1,
        "compile": {"std": "c++11", "extra_args": ["-DCFG"]},
        "rules": [
            {
                "id": "r1",
                "symbol": "sym1",
                "reason": "because",
                "owner_paths": ["cxx14/detail/"],
                "queries": [{"label": "q1", "matcher": "matcher-1"},
                            {"matcher": "matcher-2"}],
            },
            {
                "id": "r2",
                "symbol": "sym2",
                "platforms": ["windows"],
                "owner_paths": ["cxx14/win/"],
                "queries": [{"label": "q3", "matcher": "matcher-3"}],
            },
        ],
    }


def test_scan_hits_errors_and_dedup(tmp_path, monkeypatch):
    include = str(tmp_path / "include")
    probe_a = _write(tmp_path / "probe_a.cpp", "")
    probe_b = _write(tmp_path / "probe_b.cpp", "")
    probes = [("a", probe_a), ("b", probe_b)]
    rules = _rules_fixture()
    calls = []

    def fake_run_query(clang_query, probe, include_dir, matcher,
                       extra_args=None, std=None):
        calls.append((os.path.basename(probe), matcher,
                      tuple(extra_args or []), std))
        if matcher == "matcher-1":
            return ([
                (os.path.join(include, "cxx14", "public.hpp"), 1, 1,
                 [(os.path.join(include, "cxx14", "detail", "platform.hpp"),
                   2, 2, "MACRO"),
                  ("/usr/include/other.hpp", 3, 3, "SYS")]),
                (os.path.join(include, "cxx14", "detail", "ok.hpp"), 4, 5,
                 [("/usr/include/system.hpp", 1, 1, "SYSMACRO")]),
                ("/usr/include/other.hpp", 1, 1, []),
            ], "")
        if matcher == "matcher-2":
            if os.path.basename(probe) == "probe_b.cpp":
                return ([], "boom")
            # Duplicate of the first hit above: same rule/probe/file/line/col.
            return ([(os.path.join(include, "cxx14", "public.hpp"), 1, 1, [])],
                    "")
        if matcher == "matcher-3":
            return ([], "boom")
        return ([], "")

    monkeypatch.setattr(api_guard, "run_query", fake_run_query)
    hits, errors = api_guard.scan(str(tmp_path), include, "/fake/cq", probes,
                                  rules, extra_args=["-DCLI"])

    # Two distinct hits per probe; matcher-2 duplicates are deduplicated.
    assert len(hits) == 4
    public = [h for h in hits if h["file"] == "cxx14/public.hpp"][0]
    assert public["owned"] is True
    assert public["kind"] == "include"
    assert public["expansions"] == [
        {"file": "cxx14/detail/platform.hpp", "line": 2, "col": 2,
         "macro": "MACRO", "owned": True},
    ]
    owned_hit = [h for h in hits if h["file"] == "cxx14/detail/ok.hpp"][0]
    assert owned_hit["owned"] is True
    assert owned_hit["expansions"] == []
    # probe_a: r2 error; probe_b: r1 and r2 report the same "boom" -> dedup.
    assert len(errors) == 2
    assert {item["rule"] for item in errors} == {"r1", "r2"}
    assert {item["probe"] for item in errors} == {"a", "b"}
    assert "-DCFG" in calls[0][2] and "-DCLI" in calls[0][2]
    assert calls[0][3] == "c++11"


def test_scan_rules_without_compile_block(tmp_path, monkeypatch):
    include = str(tmp_path / "include")
    probe = _write(tmp_path / "probe.cpp", "")
    rules = {"rules": [{"id": "r", "owner_paths": [],
                        "queries": [{"label": "q", "matcher": "m"}]}]}
    captured = {}

    def fake_run_query(clang_query, probe_path, include_dir, matcher,
                       extra_args=None, std=None):
        captured.update(extra_args=extra_args, std=std)
        return ([(include + "/cxx14/other.hpp", 1, 1, [])], "")

    monkeypatch.setattr(api_guard, "run_query", fake_run_query)
    hits, errors = api_guard.scan(str(tmp_path), include, "/fake/cq",
                                  [("p", probe)], rules)
    assert captured == {"extra_args": [], "std": "c++98"}
    assert errors == []
    assert hits[0]["owned"] is False


def test_scan_propagates_system_exit(tmp_path, monkeypatch):
    include = str(tmp_path / "include")
    probe = _write(tmp_path / "probe.cpp", "")
    rules = {"rules": [{"id": "r", "queries": [{"label": "q",
                                                "matcher": "m"}]}]}

    def fake_run_query(*args, **kwargs):
        raise SystemExit("boom")

    monkeypatch.setattr(api_guard, "run_query", fake_run_query)
    with pytest.raises(SystemExit):
        api_guard.scan(str(tmp_path), include, "/fake/cq", [("p", probe)],
                       rules)


def test_scan_compile_config_defaults_and_extra():
    assert api_guard._scan_compile_config({}, ["-DX"]) == ("c++98", ["-DX"])
    assert api_guard._scan_compile_config(
        {"compile": {"std": "c++17", "extra_args": ["-DA"]}},
        ["-DB"]) == ("c++17", ["-DA", "-DB"])
    assert api_guard._scan_compile_config(
        {"compile": None}, None) == ("c++98", [])


def test_dedup_hits_keeps_first_occurrence():
    first = {"rule": "r", "probe": "p", "file": "f", "line": 1, "col": 2}
    duplicate = dict(first, expansions=[{"macro": "M"}])
    assert api_guard._dedup_hits([first, duplicate]) == [first]


def test_classify_hits():
    hits = [{"owned": True, "id": 1}, {"owned": False, "id": 2},
            {"owned": True, "id": 3}]
    owned, violations = api_guard.classify_hits(hits)
    assert [h["id"] for h in owned] == [1, 3]
    assert [h["id"] for h in violations] == [2]


def test_rule_applicability_and_partition():
    rules = {"rules": [
        {"id": "any", "queries": []},
        {"id": "win", "platforms": ["Windows"], "queries": []},
        {"id": "posix", "platforms": ["posix"], "queries": []},
    ]}
    assert api_guard.is_applicable(rules["rules"][0], "posix") is True
    assert api_guard.is_applicable(rules["rules"][1], "posix") is False
    assert api_guard.is_applicable(rules["rules"][1], "windows") is True

    applicable, na = api_guard.partition_rules(rules, "posix")
    assert [r["id"] for r in applicable] == ["any", "posix"]
    assert [r["id"] for r in na] == ["win"]

    uncovered = api_guard.uncovered_rules(rules, "posix", {"posix"})
    assert uncovered == []
    uncovered = api_guard.uncovered_rules(rules, "posix")
    assert [r["id"] for r in uncovered] == ["any", "posix"]
    uncovered = api_guard.uncovered_rules(rules, "windows")
    assert [r["id"] for r in uncovered] == ["any", "win"]
    uncovered = api_guard.uncovered_rules(rules, "windows", {"windows"})
    assert uncovered == []


def test_print_report_fail_branches(capsys):
    rules = {"rules": [
        {"id": "r1", "symbol": "sym1", "owner_paths": ["owned/"],
         "queries": []},
        {"id": "r2", "symbol": "sym2", "platforms": ["windows"],
         "owner_paths": [], "queries": []},
    ]}
    hits = [
        {"rule": "r1", "query": "q1", "probe": "p", "kind": "include",
         "file": "owned/x.hpp", "line": 1, "col": 1, "owned": True,
         "expansions": [], "reason": ""},
        {"rule": "r2", "query": "q2", "probe": "p", "kind": "include",
         "file": "public/x.hpp", "line": 2, "col": 2, "owned": False,
         "expansions": [], "reason": "why"},
    ]
    owned, violations = api_guard.classify_hits(hits)
    na = api_guard.partition_rules(rules, "posix")[1]
    uncovered = api_guard.uncovered_rules(rules, "posix")
    errors = [{"rule": "r1", "query": "q1", "probe": "p",
               "error": "clang-query rc=2: boom"}]
    rc = api_guard.print_report(hits, owned, violations, uncovered, na, rules,
                                "/rules.json", "modules", verbose=True,
                                platform="posix", query_errors=errors)
    out = capsys.readouterr().out
    assert rc == 1
    assert "[OWN]" in out and "[HIT]" in out
    assert "未覆盖平台规则" in out
    assert "查询/解析错误" in out
    assert "N/A r2" in out
    assert "小结：FAIL" in out


def test_print_report_pass_branches(capsys):
    rules = {"rules": [{"id": "r1", "symbol": "s", "queries": []}]}
    rc = api_guard.print_report([], [], [], [], [], rules, "/rules.json",
                                "umbrella", verbose=False)
    out = capsys.readouterr().out
    assert rc == 0
    assert "小结：PASS" in out
    assert "owner=-" in out


def test_result_json_fail_and_pass():
    rules = {"rules": [
        {"id": "r1", "queries": []},
        {"id": "r2", "platforms": ["windows"], "queries": []},
    ]}
    na = [rules["rules"][1]]
    payload = api_guard.result_json(
        [{"hit": 1}], [{"owned": 1}], [{"bad": 1}], [], na, rules,
        "/rules.json", "modules", platform="posix", compile_db="cc.json",
        query_errors=[{"error": "x"}])
    assert payload["status"] == "FAIL"
    assert payload["rules_applicable"] == ["r1"]
    assert payload["rules_na_platform"] == ["r2"]
    assert payload["query_error_count"] == 1
    assert payload["compile_db"] == "cc.json"
    assert payload["platform"] == "posix"

    pass_payload = api_guard.result_json([], [], [], [], [], rules,
                                         "/rules.json", "umbrella", platform=None)
    assert pass_payload["status"] == "PASS"
    assert pass_payload["platform"] == api_guard.host_platform()
    assert pass_payload["compile_db"] == ""


def test_write_creates_parent_dirs(tmp_path, monkeypatch):
    nested = tmp_path / "a" / "b" / "file.txt"
    api_guard._write(str(nested), "x")
    assert nested.read_text() == "x"
    monkeypatch.chdir(tmp_path)
    api_guard._write("plain.txt", "y")
    assert (tmp_path / "plain.txt").read_text() == "y"


def test_rejects_unknown_allowlist(monkeypatch):
    assert api_guard._rejects_unknown_allowlist() is True

    class _FakeParser(object):
        def parse_args(self, argv):
            return types.SimpleNamespace()

    monkeypatch.setattr(api_guard, "_build_parser", lambda: _FakeParser())
    assert api_guard._rejects_unknown_allowlist() is False


# ---------------------------------------------------------------------------
# selftest
# ---------------------------------------------------------------------------
def test_selftest_runs_all_cases(monkeypatch, capsys):
    calls = []

    def fake_scan(cwd, include_dir, clang_query, probes, rules,
                  extra_args=None):
        calls.append((cwd, include_dir, clang_query, probes,
                      len(rules.get("rules", [])), extra_args))
        return ([], [])

    monkeypatch.setattr(api_guard, "scan", fake_scan)
    subprocess_calls = []

    def fake_run(cmd, stdout=None, stderr=None):
        subprocess_calls.append(list(cmd))
        return types.SimpleNamespace(
            returncode=2,
            stdout="未验证=FAIL 未找到 clang-query".encode("utf-8"))

    monkeypatch.setattr(api_guard, "subprocess",
                        _fake_subprocess(run=fake_run))
    rc = api_guard.selftest("/fake/clang-query")
    out = capsys.readouterr().out
    assert rc in (0, 1)
    assert "selftest" in out
    assert len(calls) >= 3
    assert len(subprocess_calls) == 2
    assert any("--platform" in call for call in subprocess_calls)


# ---------------------------------------------------------------------------
# main
# ---------------------------------------------------------------------------
def _main_argv(monkeypatch, argv):
    monkeypatch.setattr(sys, "argv", ["api_guard.py"] + list(argv))


def test_default_repo_and_covered_platforms(monkeypatch):
    assert api_guard._default_repo("explicit") == "explicit"
    assert api_guard._default_repo(None) == os.path.join(api_guard._HERE, "..")

    monkeypatch.setattr(api_guard, "host_platform", lambda: "posix")
    assert api_guard._covered_platforms("posix") == {"posix"}
    assert api_guard._covered_platforms("windows") == {"windows"}


def test_prepare_extra_args_variants(monkeypatch):
    args = types.SimpleNamespace(compile_db=None)
    assert api_guard._prepare_extra_args(args, "posix", "/fake/cq") == []

    args.compile_db = "cc.json"
    assert api_guard._prepare_extra_args(args, "posix", "/fake/cq") is None

    args.compile_db = None
    monkeypatch.setattr(api_guard, "parse_compile_db", lambda path: (["-D_X"], ""))
    monkeypatch.setattr(api_guard, "windows_preflight",
                        lambda cq, extra: True)
    assert api_guard._prepare_extra_args(args, "windows", "/fake/cq") == ["-D_X"]


def test_main_selftest_missing_tool(monkeypatch, capsys):
    _main_argv(monkeypatch, ["--selftest"])
    monkeypatch.setattr(api_guard, "find_clang_query", lambda explicit=None: None)
    assert api_guard.main() == 2
    assert "未找到 clang-query" in capsys.readouterr().out


def test_main_selftest_runs(monkeypatch):
    _main_argv(monkeypatch, ["--selftest", "--verbose"])
    monkeypatch.setattr(api_guard, "find_clang_query",
                        lambda explicit=None: "/fake/cq")
    monkeypatch.setattr(api_guard, "selftest",
                        lambda clang_query, verbose=False: 5)
    assert api_guard.main() == 5


def test_main_missing_tool(monkeypatch, tmp_path, capsys):
    _main_argv(monkeypatch, [])
    monkeypatch.setattr(api_guard, "find_clang_query", lambda explicit=None: None)
    monkeypatch.setattr(api_guard, "resolve_platform", lambda value: "posix")
    monkeypatch.setattr(api_guard, "find_include",
                        lambda repo: (str(tmp_path), str(tmp_path / "include")))
    assert api_guard.main() == 2
    assert "未找到 clang-query" in capsys.readouterr().out


def test_main_windows_compile_db_error(monkeypatch, tmp_path):
    _main_argv(monkeypatch, ["--platform", "windows", "--compile-db", "x.json"])
    monkeypatch.setattr(api_guard, "find_clang_query",
                        lambda explicit=None: "/fake/cq")
    monkeypatch.setattr(api_guard, "resolve_platform", lambda value: "windows")
    monkeypatch.setattr(api_guard, "find_include",
                        lambda repo: (str(tmp_path), str(tmp_path / "include")))

    def bad_parse(path):
        raise SystemExit("parse fail")

    monkeypatch.setattr(api_guard, "parse_compile_db", bad_parse)
    assert api_guard.main() == 2


def test_main_windows_preflight_failure(monkeypatch, tmp_path):
    _main_argv(monkeypatch, ["--platform", "windows"])
    monkeypatch.setattr(api_guard, "find_clang_query",
                        lambda explicit=None: "/fake/cq")
    monkeypatch.setattr(api_guard, "resolve_platform", lambda value: "windows")
    monkeypatch.setattr(api_guard, "find_include",
                        lambda repo: (str(tmp_path), str(tmp_path / "include")))
    monkeypatch.setattr(api_guard, "parse_compile_db", lambda path: ([], ""))
    monkeypatch.setattr(api_guard, "windows_preflight",
                        lambda cq, extra: False)
    assert api_guard.main() == 2


def test_main_compile_db_requires_windows(monkeypatch, tmp_path, capsys):
    _main_argv(monkeypatch, ["--compile-db", "cc.json"])
    monkeypatch.setattr(api_guard, "find_clang_query",
                        lambda explicit=None: "/fake/cq")
    monkeypatch.setattr(api_guard, "resolve_platform", lambda value: "posix")
    monkeypatch.setattr(api_guard, "find_include",
                        lambda repo: (str(tmp_path), str(tmp_path / "include")))
    assert api_guard.main() == 2
    assert "--compile-db" in capsys.readouterr().out


def _patch_pipeline(monkeypatch, tmp_path, violations, json_out=None,
                    platform="posix"):
    rules = {"rules": [{"id": "r1", "symbol": "s", "queries": []}]}
    monkeypatch.setattr(api_guard, "find_clang_query",
                        lambda explicit=None: "/fake/cq")
    monkeypatch.setattr(api_guard, "resolve_platform",
                        lambda value: platform)
    monkeypatch.setattr(api_guard, "find_include",
                        lambda repo: (str(tmp_path), str(tmp_path / "include")))
    monkeypatch.setattr(api_guard, "host_platform", lambda: "posix")
    monkeypatch.setattr(api_guard, "load_rules",
                        lambda repo, explicit=None: (rules, "/rules.json"))
    monkeypatch.setattr(api_guard, "write_probes",
                        lambda include_dir, outdir, tu: [("u", "probe.cpp")])
    monkeypatch.setattr(api_guard, "parse_compile_db", lambda path: ([], ""))
    monkeypatch.setattr(api_guard, "windows_preflight",
                        lambda cq, extra: True)
    monkeypatch.setattr(api_guard, "scan", lambda *a, **k: ([], []))
    owned = [] if not violations else [{"owned": True, "id": "o"}]
    monkeypatch.setattr(api_guard, "classify_hits",
                        lambda hits: (owned, violations))
    monkeypatch.setattr(api_guard, "uncovered_rules",
                        lambda rules, plat, covered=None: [])
    monkeypatch.setattr(api_guard, "partition_rules",
                        lambda rules, plat: (rules["rules"], []))
    return rules


def test_main_pipeline_pass(monkeypatch, tmp_path, capsys):
    json_path = tmp_path / "api_guard.json"
    _main_argv(monkeypatch, ["--json", str(json_path), "--tu", "modules",
                             "--repo", str(tmp_path)])
    _patch_pipeline(monkeypatch, tmp_path, [])
    assert api_guard.main() == 0
    payload = json.loads(json_path.read_text())
    assert payload["status"] == "PASS"
    out = capsys.readouterr().out
    assert "JSON" in out


def test_main_pipeline_violation(monkeypatch, tmp_path):
    _main_argv(monkeypatch, ["--gate"])
    violation = {"rule": "r1", "query": "q", "probe": "u", "kind": "include",
                 "file": "cxx14/bad.hpp", "line": 1, "col": 2, "owned": False,
                 "expansions": [], "reason": "why"}
    _patch_pipeline(monkeypatch, tmp_path, [violation])
    assert api_guard.main() == 1


def test_main_windows_pipeline_success(monkeypatch, tmp_path):
    _main_argv(monkeypatch, ["--platform", "windows", "--compile-db", "cc.json"])
    rules = _patch_pipeline(monkeypatch, tmp_path, [], platform="windows")
    monkeypatch.setattr(api_guard, "rules_fixture", rules, raising=False)
    assert api_guard.main() == 0


def test_main_default_repo(monkeypatch, tmp_path):
    seen = {}

    def fake_find_include(repo):
        seen["repo"] = repo
        return str(tmp_path), str(tmp_path / "include")

    _main_argv(monkeypatch, [])
    monkeypatch.setattr(api_guard, "find_clang_query",
                        lambda explicit=None: "/fake/cq")
    monkeypatch.setattr(api_guard, "resolve_platform", lambda value: "posix")
    monkeypatch.setattr(api_guard, "find_include", fake_find_include)
    monkeypatch.setattr(api_guard, "host_platform", lambda: "posix")
    monkeypatch.setattr(api_guard, "load_rules",
                        lambda repo, explicit=None: ({"rules": []}, "/r"))
    monkeypatch.setattr(api_guard, "write_probes",
                        lambda include_dir, outdir, tu: [])
    monkeypatch.setattr(api_guard, "scan", lambda *a, **k: ([], []))
    monkeypatch.setattr(api_guard, "classify_hits", lambda hits: ([], []))
    monkeypatch.setattr(api_guard, "uncovered_rules",
                        lambda rules, plat, covered=None: [])
    monkeypatch.setattr(api_guard, "partition_rules", lambda rules, plat: ([], []))
    assert api_guard.main() == 0
    assert seen["repo"] == os.path.join(api_guard._HERE, "..")


def test_module_main_entrypoint(monkeypatch, tmp_path):
    monkeypatch.setenv("PATH", str(tmp_path))
    _main_argv(monkeypatch, ["--selftest"])
    fake_out = __import__("io").StringIO()
    monkeypatch.setattr(sys, "stdout", fake_out)
    monkeypatch.setattr(sys, "stderr", __import__("io").StringIO())
    with pytest.raises(SystemExit) as excinfo:
        runpy.run_path(api_guard.__file__, run_name="__main__")
    assert excinfo.value.code == 2
    assert "clang-query" in fake_out.getvalue()
