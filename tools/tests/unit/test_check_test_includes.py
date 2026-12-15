# -*- coding: utf-8 -*-
"""tools/check_test_includes.py 单元测试：允许头集合 + 测试 include 粒度规则。

覆盖口径：直接导入 ``tools/check_test_includes.py``，用 ``tmp_path`` 合成
``include/<pkg>`` 与 ``tests/`` 目录树，断言允许头集合、违规定位（含行号与
detail/ 目录规则）、CLI PASS/FAIL 输出与 ``--selftest`` 入口。
"""

from __future__ import print_function

import os
import runpy
import sys

import pytest

import check_test_includes

PKG = check_test_includes.PROF.package
UMBRELLA = check_test_includes.PROF.umbrella
TOP_INCLUDES = {"%s/%s" % (PKG, name)
                for name in check_test_includes.PROF.top_allowed_files}


# ---------------------------------------------------------------------------
# 合成目录树辅助
# ---------------------------------------------------------------------------
def _write(path, text=""):
    path = str(path)
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(path, "w", encoding="utf-8") as fh:
        fh.write(text)
    return path


def _repo(tmp_path, extra_fine=True):
    """合成仓库：include/<pkg>/demo/demo.hpp 聚合头 + 可选细头。"""
    root = os.path.join(str(tmp_path), "repo")
    inc = os.path.join(root, "include", PKG)
    _write(os.path.join(inc, "demo", "demo.hpp"))
    if extra_fine:
        _write(os.path.join(inc, "demo", "extra.hpp"))
    return root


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
# allowed_headers
# ---------------------------------------------------------------------------
def test_allowed_headers_includes_umbrella_tops_and_aggregates(tmp_path):
    root = _repo(tmp_path)
    # include/<pkg>/other/ 存在但缺少 other/other.hpp -> 不算聚合头。
    _write(os.path.join(root, "include", PKG, "other", "extra.hpp"))
    allowed = check_test_includes.allowed_headers(
        os.path.join(root, "include"), PKG)
    assert UMBRELLA in allowed
    assert TOP_INCLUDES <= allowed
    assert "%s/demo/demo.hpp" % PKG in allowed
    assert "%s/other/other.hpp" % PKG not in allowed


def test_allowed_headers_missing_include_root(tmp_path):
    allowed = check_test_includes.allowed_headers(
        os.path.join(str(tmp_path), "no-such-include"), PKG)
    assert allowed == ({UMBRELLA} | TOP_INCLUDES)


# ---------------------------------------------------------------------------
# scan：合规与各类违规
# ---------------------------------------------------------------------------
def test_scan_clean_tree(tmp_path):
    root = _repo(tmp_path)
    _write(os.path.join(root, "tests", "ok_test.cpp"), (
        "#include <{pkg}/{pkg}.hpp>\n"
        "#include <{pkg}/version.hpp>\n"
        "#include <{pkg}/demo/demo.hpp>\n"
        '#include "{pkg}/demo/extra.hpp"\n'
        "#include <vector>\n"
        "#include <other/x.hpp>\n"
    ).format(pkg=PKG))
    _write(os.path.join(root, "tests", "notes.in"), "")
    bad, total, allowed = check_test_includes.scan(
        root, os.path.join(root, "include"), os.path.join(root, "tests"))
    assert bad == []
    # 只统计 <pkg/...> 的角括号 include；quoted/非本包不计数。
    assert total == 3
    assert "%s/demo/demo.hpp" % PKG in allowed


def test_scan_flags_fine_header_with_lineno(tmp_path):
    root = _repo(tmp_path)
    _write(os.path.join(root, "tests", "foo_test.cpp"), (
        "#include <{pkg}/demo/extra.hpp>\n"
        "#include <{pkg}/demo/demo.hpp>\n"
        "#include <gtest/gtest.h>\n"
    ).format(pkg=PKG))
    bad, total, _allowed = check_test_includes.scan(
        root, os.path.join(root, "include"), os.path.join(root, "tests"))
    assert bad == [("tests/foo_test.cpp", 1, "%s/demo/extra.hpp" % PKG)]
    assert total == 2


def test_scan_flags_test_in_detail_dir(tmp_path):
    root = _repo(tmp_path)
    _write(os.path.join(root, "tests", "detail", "bad_test.cpp"),
           "#include <%s/demo/extra.hpp>\n" % PKG)
    bad, total, _allowed = check_test_includes.scan(
        root, os.path.join(root, "include"), os.path.join(root, "tests"))
    assert bad == [("tests/detail/bad_test.cpp", 0, "<测试位于 detail/ 目录>")]
    # detail/ 目录规则命中后不再解析该文件的 include。
    assert total == 0


def test_scan_flags_continuation_include(tmp_path):
    root = _repo(tmp_path)
    _write(os.path.join(root, "tests", "cont_test.cpp"),
           "#include \\\n<%s/demo/extra.hpp>\n" % PKG)
    bad, total, _allowed = check_test_includes.scan(
        root, os.path.join(root, "include"), os.path.join(root, "tests"))
    assert bad == [("tests/cont_test.cpp", 1, "%s/demo/extra.hpp" % PKG)]
    assert total == 1


def test_scan_flags_macro_include(tmp_path):
    root = _repo(tmp_path)
    _write(os.path.join(root, "tests", "macro_test.cpp"),
           "#define BAD_HDR <%s/demo/extra.hpp>\n#include BAD_HDR\n" % PKG)
    bad, total, _allowed = check_test_includes.scan(
        root, os.path.join(root, "include"), os.path.join(root, "tests"))
    assert bad == [("tests/macro_test.cpp", 2, "%s/demo/extra.hpp" % PKG)]
    assert total == 1


# ---------------------------------------------------------------------------
# --selftest 与 CLI 入口
# ---------------------------------------------------------------------------
def test_selftest_passes(capsys):
    rc = check_test_includes.selftest()
    out = capsys.readouterr().out
    assert rc == 0
    assert "SELFTEST PASS" in out
    assert "正例 + 反例 + 续行回归" in out


def test_main_reports_pass(tmp_path, capsys, monkeypatch):
    root = _repo(tmp_path)
    _write(os.path.join(root, "tests", "ok_test.cpp"),
           "#include <%s/demo/demo.hpp>\n" % PKG)
    monkeypatch.setattr(sys, "argv",
                        ["check_test_includes.py", "--repo", root])
    rc = check_test_includes.main()
    out = capsys.readouterr().out
    assert rc == 0
    assert "== 测试包含粒度守卫：检查 1 条 %s include" % PKG in out
    assert "小结：PASS" in out


def test_main_reports_violation_with_lineno(tmp_path, capsys, monkeypatch):
    root = _repo(tmp_path)
    _write(os.path.join(root, "tests", "foo_test.cpp"),
           "#include <%s/demo/extra.hpp>\n" % PKG)
    monkeypatch.setattr(sys, "argv",
                        ["check_test_includes.py", "--repo", root])
    rc = check_test_includes.main()
    out = capsys.readouterr().out
    assert rc == 1
    assert ("FAIL tests/foo_test.cpp:1: %s/demo/extra.hpp"
            "（只允许伞头或模块聚合头）" % PKG) in out
    assert "小结：FAIL 1 条" in out


def test_main_reports_detail_dir_violation(tmp_path, capsys, monkeypatch):
    root = _repo(tmp_path)
    _write(os.path.join(root, "tests", "detail", "bad_test.cpp"),
           "// 仅含注释。\n")
    monkeypatch.setattr(sys, "argv",
                        ["check_test_includes.py", "--repo", root])
    rc = check_test_includes.main()
    out = capsys.readouterr().out
    assert rc == 1
    assert "FAIL tests/detail/bad_test.cpp（<测试位于 detail/ 目录>）" in out


def test_main_selftest_flag(capsys, monkeypatch):
    monkeypatch.setattr(sys, "argv",
                        ["check_test_includes.py", "--selftest"])
    rc = check_test_includes.main()
    out = capsys.readouterr().out
    assert rc == 0
    assert "SELFTEST PASS" in out


def test_script_entry_point_as_main(tmp_path):
    root = _repo(tmp_path)
    script = os.path.join(check_test_includes._HERE,
                          "check_test_includes.py")
    assert _run_script_as_main(script, ["--repo", root]) == 0
