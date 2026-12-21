# -*- coding: utf-8 -*-
"""Unit tests for ``tools/probe_std_deps.py`` (S1-S12 checks).

All compilers, nm and cross toolchains are faked via ``monkeypatch``; tests
use only temporary synthetic trees and never touch the network.
"""
from __future__ import print_function

import hashlib
import io
import json
import os
import runpy
import sys
import types

import pytest
from support import write_text as _write

_TOOLS_DIR = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))


def _load_tool_module():
    """Import ``tools/probe_std_deps.py`` under its coverage source name."""
    import importlib.util

    name = "tools/probe_std_deps.py"
    path = os.path.join(_TOOLS_DIR, "probe_std_deps.py")
    spec = importlib.util.spec_from_file_location(name, path)
    removed = [entry for entry in sys.path
               if os.path.abspath(entry or os.curdir) == _TOOLS_DIR]
    for entry in removed:
        sys.path.remove(entry)
    try:
        module = importlib.util.module_from_spec(spec)
        sys.modules[name] = module
        spec.loader.exec_module(module)
    finally:
        for entry in removed:
            sys.path.insert(0, entry)
    return module


probe = _load_tool_module()


# ---------------------------------------------------------------------------
# helpers
# ---------------------------------------------------------------------------
def _router(handler):
    """Fake ``probe.run``: record commands, dispatch on the command argv."""
    calls = []

    def fake_run(cmd, cwd=None):
        calls.append(list(cmd))
        return handler(cmd)

    return fake_run, calls


def _results():
    return probe.Result()


def _rows(results):
    return {row["item"]: row for row in results.rows}


# ---------------------------------------------------------------------------
# guarded defines
# ---------------------------------------------------------------------------
def test_guarded_define_names_covers_directive_matrix():
    code = "\n".join([
        "#ifndef __OK",
        "# define __OK 1",
        "# define __ALSO 2",
        "#endif",
        "#ifndef __FLIP",
        "# define __FLIP_BEFORE 3",
        "#else",
        "# define __FLIP_ELSE 4",
        "#endif",
        "#ifdef __D",
        "# define __E 5",
        "#endif",
        "#if 1",
        "# define __F 6",
        "#elif 2",
        "# define __F2 7",
        "#endif",
        "#endif",
        "#else",
        "#elif 3",
        "#ifndef",
        "# define __G 8",
        "#endif",
        "#define __TOP 9",
    ])
    allowed = probe.guarded_define_names(code)
    assert allowed == {"__OK", "__ALSO"}


def test_guarded_define_names_unknown_directive_branch(monkeypatch):
    class _Match(object):
        def __init__(self, kind):
            self.kind = kind

        def group(self, index):
            return self.kind if index == 1 else ""

    class _Regex(object):
        def match(self, line):
            if line.strip() == "#custom":
                return _Match("custom")
            return None

    monkeypatch.setattr(probe, "DIRECTIVE_RE", _Regex())
    assert probe.guarded_define_names("#custom\n#define X 1\n") == set()


# ---------------------------------------------------------------------------
# header classification
# ---------------------------------------------------------------------------
def test_classify_header_all_kinds():
    assert probe.classify_header("cxx14/x.hpp", "cxx14/demo.hpp")[0] == "OWN"
    assert probe.classify_header("cxx14/x.hpp", "vector")[0] == "STD"
    assert probe.classify_header("cxx14/x.hpp", "stdio.h")[0] == "C89"

    kind, ok, hint = probe.classify_header("cxx14/demo/x.hpp", "stdint.h")
    assert (kind, ok) == ("C99", False) and "C99" in hint
    kind, ok, _hint = probe.classify_header(
        "cxx14/detail/platform/compiler/stdint.hpp", "inttypes.h")
    assert (kind, ok) == ("C99", True)

    kind, ok, _hint = probe.classify_header(
        "cxx14/detail/platform/compiler/atomic_backend.hpp", "atomic")
    assert (kind, ok) == ("MSVC_STD", True)
    kind, ok, _hint = probe.classify_header("cxx14/demo/x.hpp", "atomic")
    assert (kind, ok) == ("UNKNOWN", False)

    assert probe.classify_header("cxx14/x.hpp", "unwind.h")[0] == "FORBIDDEN"

    for name in ("pthread.h", "intrin.h", "sys/types.h", "windows.h"):
        kind, ok, _hint = probe.classify_header("cxx14/demo/x.hpp", name)
        assert (kind, ok) == ("PLATFORM", False), name
        kind, ok, _hint = probe.classify_header(
            "cxx14/detail/platform/os/x.hpp", name)
        assert (kind, ok) == ("PLATFORM", True), name


# ---------------------------------------------------------------------------
# scan (S1-S6)
# ---------------------------------------------------------------------------
_SCAN_FILES = {
    "cxx14.hpp": (
        "#include <cxx14/demo/bad.hpp>\n"
        "#include <vector>\n"
        "#include <stdio.h>\n"
        "#include <stdint.h>\n"
        "#include <atomic>\n"
        "#include <unwind.h>\n"
        "#include <sys/types.h>\n"
        "#include <process.h>\n"
        "#include <shared_ptr.hpp>\n"
        '#include "local.hpp"\n'),
    "demo/bad.hpp": (
        "#include <pthread.h>\n"
        "#include <stdbool.h>\n"
        "#define leaked_macro 1\n"
        "#define CXX14_GOOD 1\n"
        "#define _CXX14_GUARD 1\n"
        "static int glibcxx_token = _GLIBCXX_FOO;\n"
        "namespace cxx14 { typedef __gnu_cxx::__mutex m; }\n"),
    "detail/platform/compiler/atomic_backend.hpp": (
        "#include <atomic>\n"
        "#include <stdint.h>\n"
        "#define __compat_alias 1\n"
        "#define _GLIBCXX_INTERNAL 1\n"
        "#define CXX14_OK 1\n"
        "namespace cxx14 {\n"
        "inline void f() {\n"
        "  __builtin_trap(); __sync_synchronize(); __atomic_load_n(0, 0);\n"
        "  __attribute__((unused)) int x = 0; (void)x;\n"
        "  __cxa_throw(0, 0, 0);\n"
        "}\n"
        "typedef int m; // std::__addressof\n"
        "}\n"),
    "demo/guarded_vocab.hpp": (
        "#ifndef __host_vocab\n"
        "# define __host_vocab 1\n"
        "#endif\n"
        "#define __restored 1\n"
        "#undef __restored\n"
        "#define __bad_public 2\n"),
    "detail/bitset/bitset_impl.hpp": "#include <inttypes.h>\n",
}


def test_scan_both_layouts_and_all_findings(tmp_path, monkeypatch):
    root = tmp_path / "repo"
    for rel, text in _SCAN_FILES.items():
        _write(root / "include" / "cxx14" / rel, text)

    owner_rel = "cxx14/detail/platform/compiler/atomic_backend.hpp"
    monkeypatch.setattr(probe, "GNU_STYLE_OWNERS", (owner_rel,))
    # Force a GNU-style owner hit as well (owner branch of the S4 report).
    with open(str(root / "include" / owner_rel), "a", encoding="utf-8") as fh:
        fh.write("namespace cxx14 { using std::__addressof; }\n")

    results = _results()
    headers = probe.scan(str(root), results)
    assert "cxx14/demo/bad.hpp" in headers
    rows = _rows(results)

    s1 = rows["S1 include 分类（UNKNOWN/平台/ABI 头违规）"]
    assert s1["ok"] is False
    assert "unwind.h" in s1["hint"]
    assert "atomic_backend.hpp" not in s1["hint"]
    assert "MSVC 专属 C++11 标准头" in s1["detail"]
    assert s1["klass"] == "A"

    s2 = rows["S2 libstdc++ 专有宏/名字（应为 0）"]
    assert s2["ok"] is False
    assert "_GLIBCXX_FOO" in s2["hint"]

    s3 = rows["S3 public 头 #define 一律 CXX14_ 前缀"]
    assert s3["ok"] is False
    assert "leaked_macro" in s3["hint"] and "__bad_public" in s3["hint"]
    assert "__compat_alias" not in s3["hint"]
    assert "__restored" not in s3["hint"]
    assert "__host_vocab" not in s3["hint"]
    assert s3["klass"] == "A"

    s4 = rows["S4 本库 GNU 风格设施（应为 0，禁止信息项掩盖）"]
    assert s4["ok"] is False
    assert "uses_gnu" not in s4["hint"]  # not in this fixture
    assert "bad.hpp" in s4["hint"]

    s5 = rows["S5 平台头只出现在平台 owner 目录"]
    assert s5["ok"] is False
    assert "cxx14/demo/bad.hpp" in s5["hint"]

    s6 = rows["S6 C99 头只在定宽类型头 owner 目录"]
    assert s6["ok"] is False
    assert "cxx14/demo/bad.hpp" in s6["hint"]

    # src/ layout is auto-detected too.
    src_root = tmp_path / "srcrepo"
    _write(src_root / "src" / "include" / "cxx14" / "ok.hpp", "")
    results = _results()
    probe.scan(str(src_root), results)
    assert _rows(results)["S1 include 分类（UNKNOWN/平台/ABI 头违规）"]["ok"] is True


def test_scan_missing_include_dirs(tmp_path):
    results = _results()
    assert probe.scan(str(tmp_path), results) is None
    rows = _rows(results)
    assert rows["S1 头文件扫描"]["ok"] is False


def test_scan_clean_tree_uses_owner_macros(tmp_path, monkeypatch):
    root = tmp_path / "clean"
    _write(root / "include" / "cxx14" / "detail" / "platform" / "compiler"
           / "ok.hpp",
           "#include <pthread.h>\n#define __allowed_compat 1\n")
    monkeypatch.setattr(probe, "GNU_STYLE_OWNERS", ())
    results = _results()
    probe.scan(str(root), results)
    rows = _rows(results)
    assert rows["S1 include 分类（UNKNOWN/平台/ABI 头违规）"]["ok"] is True
    assert rows["S3 public 头 #define 一律 CXX14_ 前缀"]["ok"] is True
    assert rows["S3 public 头 #define 一律 CXX14_ 前缀"]["detail"].count("平台 owner 宏") == 1


# ---------------------------------------------------------------------------
# compiler discovery / TU helpers
# ---------------------------------------------------------------------------
def test_find_cxx_argument_and_path(tmp_path, monkeypatch):
    assert probe.find_cxx("/custom/g++") == "/custom/g++"
    bindir = tmp_path / "bin"
    _write(bindir / "g++", "")
    monkeypatch.setenv("PATH", str(bindir) + os.pathsep)
    assert probe.find_cxx(None) == str(bindir / "g++")
    monkeypatch.setenv("PATH", str(tmp_path / "empty"))
    assert probe.find_cxx(None) == "g++"


def test_run_forwards_timeout(monkeypatch):
    captured = {}

    def fake_underlying(cmd, timeout=300, cwd=None, env=None):
        captured.update(cmd=cmd, timeout=timeout, cwd=cwd)
        return (0, "ok")

    monkeypatch.setattr(probe, "_run", fake_underlying)
    assert probe.run(["g++", "-v"], cwd="/tmp") == (0, "ok")
    assert captured == {"cmd": ["g++", "-v"], "timeout": 600, "cwd": "/tmp"}


def test_compile_tu_writes_and_classifies(tmp_path, monkeypatch):
    monkeypatch.setattr(probe, "run",
                        lambda cmd, cwd=None: (0, "note\nwarning: x\n"))
    rc, warns, out = probe.compile_tu("/fake/g++", "/inc", "int main() {}\n",
                                      str(tmp_path), "tu.cpp", ["-DX"])
    assert rc == 0
    assert warns == ["warning: x"]
    assert "warning" in out
    text = (tmp_path / "tu.cpp").read_text()
    assert text == "int main() {}\n"


def test_compiler_target_and_is_mingw(monkeypatch):
    monkeypatch.setattr(probe, "run", lambda cmd, cwd=None: (0, "x86_64-linux\n"))
    assert probe.compiler_target("/fake/g++") == "x86_64-linux"
    monkeypatch.setattr(probe, "run", lambda cmd, cwd=None: (1, "boom"))
    assert probe.compiler_target("/fake/g++") == ""

    monkeypatch.setattr(probe, "compiler_target",
                        lambda cxx: "x86_64-w64-mingw32")
    assert probe._is_mingw("/fake/g++") is True
    monkeypatch.setattr(probe, "compiler_target",
                        lambda cxx: "x86_64-w64-windows-gnu")
    assert probe._is_mingw("/fake/g++") is True
    monkeypatch.setattr(probe, "compiler_target",
                        lambda cxx: "x86_64-w64-mingw32-w64")
    assert probe._is_mingw("/fake/g++") is True
    monkeypatch.setattr(probe, "compiler_target", lambda cxx: "x86_64-linux-gnu")
    assert probe._is_mingw("/fake/g++") is False


def test_classify_link_symbols_matrix():
    assert probe.classify_link_symbols([], True) == ([], None, "")
    assert probe.classify_link_symbols(["_ZNSs4sizeEv", "__cxa_throw"],
                                       False)[1] is None
    bad, klass, hint = probe.classify_link_symbols(
        ["__gnu_cxx::__mutex", "_ZSt9something"], mingw=True)
    assert klass == "A" and "__gnu_cxx" in hint and "_ZSt" in hint
    bad, klass, hint = probe.classify_link_symbols(
        ["_ZNSt7__cxx1112basic_string"], mingw=False)
    assert klass == "A" and "宿主标准库实现符号" in hint
    bad, klass, hint = probe.classify_link_symbols(
        ["_ZSt19__throw_logic_errorPKc"], mingw=True)
    assert klass == "C" and "MinGW" in hint


# ---------------------------------------------------------------------------
# S6/S7 link check
# ---------------------------------------------------------------------------
def test_link_check_compile_failure(tmp_path, monkeypatch):
    _write(tmp_path / "include" / "cxx14" / "cxx14.hpp", "")
    monkeypatch.setattr(probe, "run", lambda cmd, cwd=None: (2, "error: boom"))
    results = _results()
    probe.link_check(str(tmp_path), "/fake/g++", results, str(tmp_path))
    assert _rows(results)["S6 link-check 编译伞头 TU"]["ok"] is False


def test_link_check_nm_missing(tmp_path, monkeypatch):
    _write(tmp_path / "include" / "cxx14" / "cxx14.hpp", "")

    def handler(cmd):
        if cmd[0] == "/fake/g++":
            return (0, "")
        return (1, "nm: not found")

    monkeypatch.setattr(probe, "run", _router(handler)[0])
    results = _results()
    probe.link_check(str(tmp_path), "/fake/g++", results, str(tmp_path))
    assert _rows(results)["S6 link-check nm"]["ok"] is False


def test_link_check_symbols_parse(tmp_path, monkeypatch):
    _write(tmp_path / "include" / "cxx14" / "cxx14.hpp", "")

    def handler(cmd):
        if cmd[0] == "nm":
            return (0, "  U _ZSt9something@GLIBC\n\n U __cxa_throw\n")
        if cmd[0] == "/fake/g++" and "-dumpmachine" in cmd:
            return (0, "x86_64-linux-gnu")
        return (0, "")

    monkeypatch.setattr(probe, "run", _router(handler)[0])
    results = _results()
    probe.link_check(str(tmp_path), "/fake/g++", results, str(tmp_path))
    row = _rows(results)["S7 伞头 TU 不引入 libstdc++ 扩展/实现符号（nm -u）"]
    assert row["ok"] is False and row["klass"] == "A"
    assert "宿主标准库实现符号" in row["hint"]


def test_link_check_mingw_environment_difference(tmp_path, monkeypatch):
    _write(tmp_path / "include" / "cxx14" / "cxx14.hpp", "")

    def handler(cmd):
        if cmd[0] == "nm":
            return (0, " U _ZSt19__throw_logic_errorPKc\n")
        if cmd[0] == "/fake/g++" and "-dumpmachine" in cmd:
            return (0, "x86_64-w64-mingw32")
        return (0, "")

    monkeypatch.setattr(probe, "run", _router(handler)[0])
    results = _results()
    probe.link_check(str(tmp_path), "/fake/g++", results, str(tmp_path))
    row = _rows(results)["S7 伞头 TU 不引入 libstdc++ 扩展/实现符号（nm -u）"]
    assert row["ok"] is False and row["klass"] == "C"
    assert "C 类未验证" in row["detail"]


# ---------------------------------------------------------------------------
# libstdc++ detection / S7 hostile include
# ---------------------------------------------------------------------------
def test_detect_libstdcxx_variants(tmp_path, monkeypatch):
    def handler_factory(nm_out, nm_rc, pre_out, pre_rc):
        def handler(cmd):
            if "nm" == cmd[0]:
                return (nm_rc, nm_out)
            if "-E" in cmd:
                return (pre_rc, pre_out)
            return (0, "")
        return handler

    monkeypatch.setattr(probe, "run", _router(
        handler_factory("", 1, "", 1))[0])
    assert probe.detect_libstdcxx("/fake/g++", str(tmp_path)) is False

    monkeypatch.setattr(probe, "run",
                        _router(lambda cmd: (1, "boom"))[0])
    assert probe.detect_libstdcxx("/fake/g++", str(tmp_path)) is False

    monkeypatch.setattr(probe, "run", _router(
        handler_factory(" U _ZNSs4sizeEv", 0, "", 0))[0])
    assert probe.detect_libstdcxx("/fake/g++", str(tmp_path)) is True

    monkeypatch.setattr(probe, "run", _router(
        handler_factory("nothing", 0,
                        "int libstdcxx_marker = 1;\n", 0))[0])
    assert probe.detect_libstdcxx("/fake/g++", str(tmp_path)) is True

    monkeypatch.setattr(probe, "run", _router(
        handler_factory("nothing", 0,
                        "int libstdcxx_marker = 0;\n", 0))[0])
    assert probe.detect_libstdcxx("/fake/g++", str(tmp_path)) is False


def test_hostile_check_outcomes(tmp_path, monkeypatch):
    _write(tmp_path / "include" / "cxx14" / "cxx14.hpp", "")
    calls = []

    def fake_run(cmd, cwd=None):
        calls.append(list(cmd))
        return (0, "")

    monkeypatch.setattr(probe, "run", fake_run)
    results = _results()
    probe.hostile_check(str(tmp_path), "/fake/g++", results, str(tmp_path))
    row = _rows(results)["S7 与宿主 libstdc++ 内部头双向共存（0 警告 0 错误）"]
    assert row["ok"] is True
    assert len(calls) == 12
    assert any("hostile_bits_gthr_h" in " ".join(call) for call in calls)

    def failing_run(cmd, cwd=None):
        if "bits/gthr.h" in " ".join(cmd):
            return (1, "error: boom\n")
        return (0, "warning: noisy formatter\n")

    monkeypatch.setattr(probe, "run", failing_run)
    results = _results()
    probe.hostile_check(str(tmp_path), "/fake/g++", results, str(tmp_path))
    row = _rows(results)["S7 与宿主 libstdc++ 内部头双向共存（0 警告 0 错误）"]
    assert row["ok"] is False
    assert "bits/gthr.h" in row["hint"]


# ---------------------------------------------------------------------------
# S8/S9 degraded compile
# ---------------------------------------------------------------------------
def test_degraded_compile_checks(monkeypatch):
    responses = [
        (0, [], ""),
        (1, ["warning: w"], "warning: w\nerror: e"),
        (1, [], "error: first line"),
    ]
    calls = []

    def fake_compile_tu(cxx, inc, body, tmpdir, name, extra=None):
        calls.append((name, extra))
        return responses[len(calls) - 1]

    monkeypatch.setattr(probe, "compile_tu", fake_compile_tu)
    results = _results()
    probe.degraded_compile_checks("/repo", "/fake/g++", results, "/tmp")
    rows = _rows(results)
    assert len(rows) == 3
    assert len(calls) == 3
    statuses = [row["ok"] for row in results.rows]
    assert statuses == [True, False, False]


# ---------------------------------------------------------------------------
# S12 single-order policy
# ---------------------------------------------------------------------------
def _single_order_repo(tmp_path, positive_run_ok=True, positive_compile_ok=True):
    root = tmp_path / "repo"
    inc = root / "include" / "cxx14"
    _write(inc / "atomic" / "atomic.hpp",
           "// memory_order comment must be ignored\n"
           "namespace cxx14 {\n"
           "void use() { memory_order_seq_cst; atomic_load_explicit; "
           "atomic_thread_fence; atomic_signal_fence; }\n"
           "void keep() { int remove_volatile = 0; (void)remove_volatile; }\n"
           "volatile int v;\n"
           "}\n")
    _write(inc / "concurrency" / "mutex.hpp", "int ok = 0;\n")
    return root


def test_single_order_check_missing_tree(tmp_path):
    results = _results()
    probe.single_order_check(str(tmp_path), "/fake/g++", results, str(tmp_path))
    assert results.rows[0]["ok"] is False


def test_single_order_check_static_negative_positive(tmp_path, monkeypatch):
    root = _single_order_repo(tmp_path)

    def handler(cmd):
        if "-fsyntax-only" in cmd:
            if len(handler.negatives) < 2:
                handler.negatives.append(cmd)
                return (0, "")          # negative compiled -> violation
            handler.negatives.append(cmd)
            if len(handler.negatives) == 3:
                return (1, "fatal: unrelated\n")  # wrong reason
            return (1, "error: memory_order not a member\n")
        if "-o" in cmd:
            return (0, "")              # positive compile
        return (0, "SINGLE_ORDER_OK 4\n")

    handler.negatives = []
    monkeypatch.setattr(probe, "run", handler)
    results = _results()
    probe.single_order_check(str(root), "/fake/g++", results, str(tmp_path))
    rows = _rows(results)
    s12a = rows["S12a 静态扫描（memory_order/explicit/fence=0）"]
    assert s12a["ok"] is False
    assert "volatile" not in s12a["hint"]
    assert "remove_volatile" not in s12a["hint"]
    # S12b has: two passed negatives, then one wrong-reason negative.
    s12b = rows["S12b 负向编译（order/explicit/fence 必须失败）"]
    assert s12b["ok"] is False
    s12c = rows["S12c 新 API 正向冒烟（原子/flag/指针）"]
    assert s12c["ok"] is True


def test_single_order_volatile_is_supported_not_a_static_violation(tmp_path, monkeypatch):
    root = tmp_path / "repo"
    inc = root / "include" / "cxx14"
    _write(inc / "atomic" / "atomic.hpp",
           "namespace cxx14 { volatile int v; }\n")

    def handler(cmd):
        if "-fsyntax-only" in cmd:
            return (1, "error: not supported\n")
        if "-o" in cmd:
            return (0, "")
        return (0, "SINGLE_ORDER_OK 4\n")

    monkeypatch.setattr(probe, "run", handler)
    results = _results()
    probe.single_order_check(str(root), "/fake/g++", results, str(tmp_path))
    rows = _rows(results)
    assert rows["S12a 静态扫描（memory_order/explicit/fence=0）"]["ok"] is True
    assert rows["S12c 新 API 正向冒烟（原子/flag/指针）"]["ok"] is True


def test_single_order_check_positive_compile_failure(tmp_path, monkeypatch):
    root = _single_order_repo(tmp_path)

    def handler(cmd):
        if "-fsyntax-only" in cmd:
            return (1, "error: memory_order\n")
        return (1, "link error\n")

    monkeypatch.setattr(probe, "run", handler)
    results = _results()
    probe.single_order_check(str(root), "/fake/g++", results, str(tmp_path))
    rows = _rows(results)
    assert rows["S12c 新 API 正向冒烟"]["ok"] is False
    assert "编译/链接失败" in rows["S12c 新 API 正向冒烟"]["detail"]


def test_single_order_check_positive_run_failure(tmp_path, monkeypatch):
    root = _single_order_repo(tmp_path)

    def handler(cmd):
        if "-fsyntax-only" in cmd:
            return (1, "error: memory_order\n")
        if "-o" in cmd:
            return (0, "")
        return (1, "")

    monkeypatch.setattr(probe, "run", handler)
    results = _results()
    probe.single_order_check(str(root), "/fake/g++", results, str(tmp_path))
    assert _rows(results)["S12c 新 API 正向冒烟（原子/flag/指针）"]["ok"] is False


# ---------------------------------------------------------------------------
# S11 header self-containment + cross checks
# ---------------------------------------------------------------------------
def test_header_selfcontained_variants(tmp_path, monkeypatch):
    root = tmp_path / "repo"
    inc = root / "include" / "cxx14"
    _write(inc / "good.hpp", "")
    _write(inc / "bad.hpp", "")
    _write(inc / "warn.hpp", "")
    _write(inc / "detail" / "platform" / "os" / "win32" / "clock.hpp", "")
    _write(inc / "detail" / "platform" / "os" / "posix_only.hpp", "")
    cross_calls = []

    def fake_compile_tu(cxx, include, body, tmpdir, name, extra=None):
        if "bad.hpp" in body:
            return (1, [], "error: missing include\n")
        if "warn.hpp" in body:
            return (0, ["warning: w"], "warning: w\n")
        if "posix_only.hpp" in body:
            return (1, [], "#error not windows\nerror: #error guard\n")
        return (0, [], "")

    monkeypatch.setattr(probe, "compile_tu", fake_compile_tu)
    monkeypatch.setattr(probe, "_windows_cross_check",
                        lambda repo_root, results, tmpdir: cross_calls.append(1))
    results = _results()
    probe.header_selfcontained_check(str(root), "/fake/g++", results,
                                     str(tmp_path))
    row = _rows(results)["S11 每个头文件自足（单头 include 编译，零跳过）"]
    assert row["ok"] is False
    assert "不自足(A)" in row["hint"] and "平台专属未验证(C)" in row["hint"]
    assert row["klass"] == "A"
    assert cross_calls == [1]


def test_header_selfcontained_clean_and_unverified_only(tmp_path, monkeypatch):
    root = tmp_path / "repo"
    inc = root / "include" / "cxx14"
    _write(inc / "good.hpp", "")
    monkeypatch.setattr(probe, "compile_tu",
                        lambda *a, **k: (0, [], ""))
    monkeypatch.setattr(probe, "_windows_cross_check",
                        lambda repo_root, results, tmpdir: None)
    results = _results()
    probe.header_selfcontained_check(str(root), "/fake/g++", results,
                                     str(tmp_path))
    row = _rows(results)["S11 每个头文件自足（单头 include 编译，零跳过）"]
    assert row["ok"] is True and row["klass"] is None

    _write(inc / "detail" / "platform" / "os" / "posix_only.hpp", "")

    def guarded_compile(cxx, include, body, tmpdir, name, extra=None):
        if "posix_only.hpp" in body:
            return (1, [], "error: #error platform guard\n")
        return (0, [], "")

    monkeypatch.setattr(probe, "compile_tu", guarded_compile)
    results = _results()
    probe.header_selfcontained_check(str(root), "/fake/g++", results,
                                     str(tmp_path))
    row = _rows(results)["S11 每个头文件自足（单头 include 编译，零跳过）"]
    assert row["ok"] is False and row["klass"] == "C"
    assert "平台专属未验证(C)" in row["hint"]


def test_find_mingw_cxx(monkeypatch, tmp_path):
    explicit = tmp_path / "mingw-g++"
    _write(explicit, "")
    os.chmod(str(explicit), 0o755)
    monkeypatch.setenv("CXX14_MINGW_GXX", str(explicit))
    assert probe._find_mingw_cxx() == str(explicit)

    monkeypatch.setenv("CXX14_MINGW_GXX", str(tmp_path / "missing"))
    monkeypatch.setattr(probe.shutil, "which",
                        lambda name: "/opt/" + name
                        if name == "x86_64-w64-mingw32-g++" else None)
    assert probe._find_mingw_cxx() == "/opt/x86_64-w64-mingw32-g++"

    monkeypatch.setenv("CXX14_MINGW_GXX", "")
    monkeypatch.setattr(probe.shutil, "which", lambda name: None)
    assert probe._find_mingw_cxx() is None


def test_windows_cross_check_without_compiler(monkeypatch):
    monkeypatch.setattr(probe, "_find_mingw_cxx", lambda: None)
    results = _results()
    probe._windows_cross_check("/repo", results, "/tmp")
    row = results.rows[0]
    assert row["ok"] is False and row["klass"] == "C"
    assert "未验证（C）" in row["detail"]


def test_windows_cross_check_states(monkeypatch):
    monkeypatch.setattr(probe, "_find_mingw_cxx", lambda: "/fake/mingw")
    monkeypatch.setenv("CXX14_MINGW_FLAGS", "-DFLAG '-DSP ACE'")
    header = probe.WINDOWS_OS_HEADERS[0]

    def fake_compile(cxx, inc, body, tmpdir, name, extra=None):
        if header in body:
            return (0, [], "")
        if probe.WINDOWS_OS_HEADERS[1] in body:
            return (0, ["warning: w"], "warning: w\n")
        return (1, [], "#error guard\nerror: #error guard\n")

    monkeypatch.setattr(probe, "compile_tu", fake_compile)
    results = _results()
    probe._windows_cross_check("/repo", results, "/tmp")
    row = results.rows[0]
    assert row["ok"] is False and row["klass"] == "A"
    assert "未验证 1" in row["detail"]

    # Only UNVERIFIED -> C class.
    monkeypatch.setattr(
        probe, "compile_tu",
        lambda *a, **k: (1, [], "#error guard\nerror: #error guard\n"))
    results = _results()
    probe._windows_cross_check("/repo", results, "/tmp")
    row = results.rows[0]
    assert row["ok"] is False and row["klass"] == "C"

    # All PASS -> None class (and no CXX14_MINGW_FLAGS -> shlex skipped).
    monkeypatch.delenv("CXX14_MINGW_FLAGS", raising=False)
    monkeypatch.setattr(probe, "compile_tu", lambda *a, **k: (0, [], ""))
    results = _results()
    probe._windows_cross_check("/repo", results, "/tmp")
    row = results.rows[0]
    assert row["ok"] is True and row["klass"] is None

    # Plain compile failure -> A class.
    monkeypatch.setattr(
        probe, "compile_tu", lambda *a, **k: (1, [], "error: real failure\n"))
    results = _results()
    probe._windows_cross_check("/repo", results, "/tmp")
    row = results.rows[0]
    assert row["ok"] is False and row["klass"] == "A"


# ---------------------------------------------------------------------------
# S11c MSVC native evidence
# ---------------------------------------------------------------------------
def test_find_msvc_cxx(monkeypatch, tmp_path):
    explicit = tmp_path / "cl"
    _write(explicit, "")
    monkeypatch.setenv("CXX14_MSVC_CXX", str(explicit))
    assert probe._find_msvc_cxx() == str(explicit)

    monkeypatch.setenv("CXX14_MSVC_CXX", "clang-cl")
    monkeypatch.setattr(probe.shutil, "which",
                        lambda name: "/opt/" + name if name == "clang-cl" else None)
    assert probe._find_msvc_cxx() == "/opt/clang-cl"

    monkeypatch.setenv("CXX14_MSVC_CXX", "ghost-compiler")
    monkeypatch.setattr(probe.shutil, "which", lambda name: None)
    assert probe._find_msvc_cxx() is None

    monkeypatch.setenv("CXX14_MSVC_CXX", "")
    monkeypatch.setattr(probe.shutil, "which",
                        lambda name: "/opt/cl" if name == "cl" else None)
    assert probe._find_msvc_cxx() == "/opt/cl"

    monkeypatch.setattr(probe.shutil, "which", lambda name: None)
    assert probe._find_msvc_cxx() is None


def test_sha256_file_and_evidence_path(tmp_path):
    path = _write(tmp_path / "data.bin", "payload")
    digest = hashlib.sha256(b"payload").hexdigest()
    assert probe._sha256_file(path) == digest
    expected = os.path.join(_TOOLS_DIR, probe.MSVC_EVIDENCE_NAME)
    assert probe._msvc_evidence_path("/repo") == expected


def test_msvc_toolchain_usable(monkeypatch):
    calls = []

    def fake_run(cmd, cwd=None):
        calls.append(list(cmd))
        return (0, "")

    monkeypatch.setattr(probe, "run", fake_run)
    assert probe._msvc_toolchain_usable("/fake/cl", "/tmp") is True
    assert "/nologo" in calls[0]
    assert probe._msvc_toolchain_usable("/fake/mycc", "/tmp") is True
    assert "-fsyntax-only" in calls[1]

    monkeypatch.setattr(probe, "run", lambda cmd, cwd=None: (1, "boom"))
    assert probe._msvc_toolchain_usable("/fake/cl", "/tmp") is False


def test_compile_msvc_header_frontends(monkeypatch, tmp_path):
    calls = []

    def fake_run(cmd, cwd=None):
        calls.append(list(cmd))
        if len(calls) == 1:
            return (0, "ok\n")
        if len(calls) == 2:
            return (1, " warning C2\n warning C3\n error C1\n")
        return (0, "warning: gcc form\n")

    monkeypatch.setattr(probe, "run", fake_run)
    rc, nwarn, msg = probe._compile_msvc_header("/fake/cl", "/repo", "h.hpp",
                                                str(tmp_path))
    assert (rc, nwarn) == (0, 0) and msg == ""
    assert "/nologo" in calls[0] and "/utf-8" in calls[0]

    rc, nwarn, msg = probe._compile_msvc_header("/fake/cl", "/repo", "h.hpp",
                                                str(tmp_path))
    assert nwarn == 2 and "warning C2" in msg

    rc, nwarn, msg = probe._compile_msvc_header("/usr/bin/g++", "/repo",
                                                "h.hpp", str(tmp_path))
    assert "-fsyntax-only" in calls[2] and "gcc form" in msg


def test_record_msvc_evidence(monkeypatch, tmp_path):
    import platform as real_platform

    monkeypatch.setattr(probe, "_find_msvc_cxx", lambda: None)
    assert probe.record_msvc_evidence(str((tmp_path / "repo"))) == 1

    root = tmp_path / "repo"
    for rel in probe.WINDOWS_MSVC_HEADERS:
        _write(root / "include" / rel, "// compiled header\n")
    monkeypatch.setattr(probe, "_find_msvc_cxx", lambda: "/fake/cl")
    monkeypatch.setattr(probe, "_compile_msvc_header",
                        lambda cxx, repo, rel, tmpdir: (0, 0, ""))
    evidence = tmp_path / "evidence.json"
    monkeypatch.setattr(probe, "_msvc_evidence_path",
                        lambda repo_root: str(evidence))
    monkeypatch.setattr(real_platform, "node", lambda: "test-node")
    assert probe.record_msvc_evidence(str(root)) == 0
    data = json.loads(evidence.read_text())
    assert data["machine"] == "test-node"
    for rel in probe.WINDOWS_MSVC_HEADERS:
        item = data["headers"][rel]
        assert item["result"] == "pass"
        assert item["sha256"] == hashlib.sha256(
            (root / "include" / rel).read_bytes()).hexdigest()

    monkeypatch.setattr(probe, "_compile_msvc_header",
                        lambda cxx, repo, rel, tmpdir: (1, 2, "bad"))
    assert probe.record_msvc_evidence(str(root)) == 1


def test_record_msvc_evidence_relative_path(monkeypatch, tmp_path):
    root = tmp_path / "repo"
    for rel in probe.WINDOWS_MSVC_HEADERS:
        _write(root / "include" / rel, "// header\n")
    monkeypatch.setattr(probe, "_find_msvc_cxx", lambda: "/fake/cl")
    monkeypatch.setattr(probe, "_compile_msvc_header",
                        lambda cxx, repo, rel, tmpdir: (0, 0, ""))
    monkeypatch.setattr(probe, "_msvc_evidence_path",
                        lambda repo_root: "evidence.json")
    monkeypatch.chdir(tmp_path)
    assert probe.record_msvc_evidence(str(root)) == 0
    assert (tmp_path / "evidence.json").is_file()


def test_msvc_native_check_native_compiler(monkeypatch):
    monkeypatch.setattr(probe, "_find_msvc_cxx", lambda: "/fake/cl")
    monkeypatch.setattr(probe, "_msvc_toolchain_usable",
                        lambda cxx, tmpdir: True)
    monkeypatch.setattr(probe, "_compile_msvc_header",
                        lambda cxx, repo, rel, tmpdir: (0, 0, ""))
    results = _results()
    probe._msvc_native_check("/repo", results, "/tmp")
    row = results.rows[0]
    assert row["ok"] is True and row["klass"] is None
    assert "原生编译器=cl" in row["detail"]

    monkeypatch.setattr(probe, "_compile_msvc_header",
                        lambda cxx, repo, rel, tmpdir: (1, 2, "bad"))
    results = _results()
    probe._msvc_native_check("/repo", results, "/tmp")
    row = results.rows[0]
    assert row["ok"] is False and row["klass"] == "A"


def test_msvc_native_check_evidence_paths(monkeypatch, tmp_path):
    root = tmp_path / "repo"
    for rel in probe.WINDOWS_MSVC_HEADERS:
        _write(root / "include" / rel, "// header content\n")
    evidence = tmp_path / "evidence.json"
    monkeypatch.setattr(probe, "_find_msvc_cxx", lambda: "/fake/cl")
    monkeypatch.setattr(probe, "_msvc_toolchain_usable",
                        lambda cxx, tmpdir: False)
    monkeypatch.setattr(probe, "_msvc_evidence_path",
                        lambda repo_root: str(evidence))

    results = _results()
    probe._msvc_native_check(str(root), results, "/tmp")
    row = results.rows[0]
    assert row["ok"] is False and row["klass"] == "C"
    assert "缺少" in row["detail"]

    _write(evidence, "{not json")
    results = _results()
    probe._msvc_native_check(str(root), results, "/tmp")
    row = results.rows[0]
    assert row["ok"] is False and "无法解析" in row["detail"]

    _write(evidence, json.dumps({"headers": {}}))
    results = _results()
    probe._msvc_native_check(str(root), results, "/tmp")
    row = results.rows[0]
    assert row["ok"] is False and "证据缺项" in row["hint"]

    rel_missing = probe.WINDOWS_MSVC_HEADERS[-1]
    (root / "include" / rel_missing).unlink()
    _write(evidence, json.dumps({"headers": {rel_missing: {
        "sha256": "whatever", "result": "pass"}}}))
    results = _results()
    probe._msvc_native_check(str(root), results, "/tmp")
    row = results.rows[0]
    assert row["ok"] is False and "证据缺项" in row["hint"]
    _write(root / "include" / rel_missing, "// header content\n")

    rel = probe.WINDOWS_MSVC_HEADERS[0]
    good_sha = hashlib.sha256(
        (root / "include" / rel).read_bytes()).hexdigest()
    _write(evidence, json.dumps({"headers": {rel: {
        "sha256": "stale", "result": "pass"}}}))
    results = _results()
    probe._msvc_native_check(str(root), results, "/tmp")
    assert "证据过期" in results.rows[0]["hint"]

    _write(evidence, json.dumps({"headers": {rel: {
        "sha256": good_sha, "result": "fail"}}}))
    results = _results()
    probe._msvc_native_check(str(root), results, "/tmp")
    assert "录制结果为失败" in results.rows[0]["hint"]

    _write(evidence, json.dumps({
        "machine": "host", "compiler": "/opt/clang-cl",
        "recorded_at": "now",
        "headers": {rel: {"sha256": good_sha, "result": "pass"}}}))
    results = _results()
    probe._msvc_native_check(str(root), results, "/tmp")
    row = results.rows[0]
    assert row["ok"] is True and row["klass"] is None


# ---------------------------------------------------------------------------
# S10 libc++ cross check
# ---------------------------------------------------------------------------
def test_libcxx_cross_check_no_root(monkeypatch, tmp_path):
    monkeypatch.delenv("CXX14_LIBCXX_ROOT", raising=False)
    monkeypatch.setattr(probe.os.path, "isdir", lambda path: False)
    results = _results()
    probe.libcxx_cross_check(results, str(tmp_path))
    row = results.rows[0]
    assert row["ok"] is False and row["klass"] == "C"


def test_libcxx_cross_check_system_root(monkeypatch, tmp_path):
    monkeypatch.delenv("CXX14_LIBCXX_ROOT", raising=False)
    monkeypatch.setattr(probe.os.path, "isdir",
                        lambda path: path in ("/usr/include/c++/v1", "/"))
    monkeypatch.setenv("PATH", str(tmp_path / "empty-bin"))
    results = _results()
    probe.libcxx_cross_check(results, str(tmp_path))
    row = results.rows[0]
    assert row["ok"] is False and "找不到 clang++" in row["detail"]


def test_libcxx_cross_check_invalid_root(monkeypatch, tmp_path):
    monkeypatch.setenv("CXX14_LIBCXX_ROOT", str(tmp_path / "missing"))
    results = _results()
    probe.libcxx_cross_check(results, str(tmp_path))
    row = results.rows[0]
    assert row["ok"] is False and row["klass"] == "C"


def _libcxx_root(tmp_path):
    root = tmp_path / "libcxx-root"
    _write(root / "usr" / "include" / "c++" / "v1" / "vector", "")
    # First libdir has no libc++ (loop must continue), second one has it.
    (root / "usr" / "lib" / "x86_64-linux-gnu").mkdir(parents=True)
    _write(root / "usr" / "lib64" / "libc++.so.1", "")
    return root


def test_libcxx_cross_check_no_clang(monkeypatch, tmp_path):
    root = _libcxx_root(tmp_path)
    tmpdir = tmp_path / "tmpdir"
    tmpdir.mkdir()
    monkeypatch.setenv("CXX14_LIBCXX_ROOT", str(root))
    monkeypatch.setenv("PATH", str(tmp_path / "empty-bin"))
    results = _results()
    probe.libcxx_cross_check(results, str(tmpdir))
    row = results.rows[0]
    assert row["ok"] is False and "找不到 clang++" in row["detail"]


def test_libcxx_cross_check_missing_headers(monkeypatch, tmp_path):
    root = tmp_path / "bad-root"
    (root).mkdir()
    bindir = tmp_path / "bin"
    _write(bindir / "clang++", "")
    tmpdir = tmp_path / "tmpdir"
    tmpdir.mkdir()
    monkeypatch.setenv("CXX14_LIBCXX_ROOT", str(root))
    monkeypatch.setenv("PATH", str(bindir))
    results = _results()
    probe.libcxx_cross_check(results, str(tmpdir))
    row = results.rows[0]
    assert row["ok"] is False
    assert "找不到 libc++ 头/库" in row["detail"]


def test_libcxx_cross_check_compile_and_run(monkeypatch, tmp_path):
    root = _libcxx_root(tmp_path)
    bindir = tmp_path / "bin"
    _write(bindir / "clang++", "")
    tmpdir = tmp_path / "tmpdir"
    tmpdir.mkdir()
    monkeypatch.setenv("CXX14_LIBCXX_ROOT", str(root))
    monkeypatch.setenv("PATH", str(bindir))

    def handler_compile_fail(cmd):
        return (1, "compile error\n")

    monkeypatch.setattr(probe, "run", _router(handler_compile_fail)[0])
    results = _results()
    probe.libcxx_cross_check(results, str(tmpdir))
    row = results.rows[0]
    assert row["ok"] is False and "编译/链接失败" in row["detail"]

    def handler_run_fail(cmd):
        if cmd[0].endswith("clang++"):
            return (0, "")
        return (1, "")

    monkeypatch.setattr(probe, "run", _router(handler_run_fail)[0])
    results = _results()
    probe.libcxx_cross_check(results, str(tmpdir))
    assert results.rows[0]["ok"] is False

    def handler_ok(cmd):
        if cmd[0].endswith("clang++"):
            return (0, "")
        return (0, "LIBCXX_CROSS_OK 41\n")

    monkeypatch.setattr(probe, "run", _router(handler_ok)[0])
    results = _results()
    probe.libcxx_cross_check(results, str(tmpdir))
    row = results.rows[0]
    assert row["ok"] is True


# ---------------------------------------------------------------------------
# selftest
# ---------------------------------------------------------------------------
def test_selftest_passes(capsys):
    assert probe.selftest() == 0
    out = capsys.readouterr().out
    assert "S7 MinGW" in out
    assert "无放行参数" in out


# ---------------------------------------------------------------------------
# main
# ---------------------------------------------------------------------------
def _main_argv(monkeypatch, argv):
    monkeypatch.setattr(sys, "argv", ["probe_std_deps.py"] + list(argv))


def test_main_selftest(monkeypatch):
    _main_argv(monkeypatch, ["--selftest"])
    monkeypatch.setattr(probe, "selftest", lambda: 9)
    assert probe.main() == 9


def test_main_record_msvc_evidence(monkeypatch, tmp_path):
    _main_argv(monkeypatch, ["--record-msvc-evidence"])
    layout = types.SimpleNamespace(src=str(tmp_path))
    monkeypatch.setattr(probe, "resolve_repo", lambda *a, **k: layout)
    monkeypatch.setattr(probe, "record_msvc_evidence", lambda src: 4)
    assert probe.main() == 4


def _patch_main_pipeline(monkeypatch, tmp_path):
    layout = types.SimpleNamespace(src=str(tmp_path))
    calls = []
    monkeypatch.setattr(probe, "resolve_repo", lambda *a, **k: layout)
    monkeypatch.setattr(probe, "scan", lambda root, results: calls.append("scan"))
    monkeypatch.setattr(probe, "find_cxx", lambda cxx: "/fake/g++")
    monkeypatch.setattr(probe, "link_check",
                        lambda *a: calls.append("link"))
    monkeypatch.setattr(probe, "degraded_compile_checks",
                        lambda *a: calls.append("degraded"))
    monkeypatch.setattr(probe, "header_selfcontained_check",
                        lambda *a: calls.append("selfcontained"))
    monkeypatch.setattr(probe, "single_order_check",
                        lambda *a: calls.append("single"))
    monkeypatch.setattr(probe, "libcxx_cross_check",
                        lambda results, tmpdir: calls.append("libcxx"))
    monkeypatch.setattr(probe, "_msvc_native_check",
                        lambda *a: calls.append("msvc"))
    monkeypatch.setattr(probe, "detect_libstdcxx",
                        lambda cxx, tmpdir: True)
    monkeypatch.setattr(probe, "hostile_check",
                        lambda *a: calls.append("hostile"))
    return calls


def test_main_full_pipeline(monkeypatch, tmp_path, capsys):
    calls = _patch_main_pipeline(monkeypatch, tmp_path)
    json_path = tmp_path / "out.json"
    _main_argv(monkeypatch, ["--repo", str(tmp_path), "--cxx", "g++",
                             "--link-check", "--json", str(json_path), "--gate"])
    assert probe.main() == 0
    assert "hostile" not in calls
    assert json.loads(json_path.read_text())["rows"] == []


def test_main_hostile_libstdcxx(monkeypatch, tmp_path):
    calls = _patch_main_pipeline(monkeypatch, tmp_path)
    _main_argv(monkeypatch, ["--repo", str(tmp_path), "--hostile",
                             "--no-degraded", "--no-selfcontained",
                             "--no-single-order"])
    assert probe.main() == 0
    assert "hostile" in calls


def test_main_skip_flags_and_non_libstdcxx(monkeypatch, tmp_path):
    calls = _patch_main_pipeline(monkeypatch, tmp_path)
    monkeypatch.setattr(probe, "detect_libstdcxx",
                        lambda cxx, tmpdir: False)
    _main_argv(monkeypatch, ["--repo", str(tmp_path), "--no-degraded",
                             "--no-selfcontained", "--no-single-order",
                             "--hostile"])
    assert probe.main() == 0
    assert "degraded" not in calls
    assert "selfcontained" not in calls
    assert "single" not in calls
    assert "hostile" not in calls


def test_module_main_entrypoint(monkeypatch, tmp_path):
    monkeypatch.setenv("PATH", str(tmp_path))
    _main_argv(monkeypatch, ["--selftest"])
    fake_out = io.StringIO()
    monkeypatch.setattr(sys, "stdout", fake_out)
    monkeypatch.setattr(sys, "stderr", io.StringIO())
    with pytest.raises(SystemExit) as excinfo:
        runpy.run_path(probe.__file__, run_name="__main__")
    assert excinfo.value.code == 0
    assert "selftest" in fake_out.getvalue()
