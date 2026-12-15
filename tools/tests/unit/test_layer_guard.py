# -*- coding: utf-8 -*-
"""layer_guard.py 单元测试。

覆盖：规则装载、include 解析（去注释/字符串/续行/宏间接）、目标解析、
路径分层、owner 路径规则、仓库扫描、结果/报告、--selftest 与 CLI 入口。

合成 include 树一律建在 ``tmp_path`` 下；不依赖真实仓库头文件与外部工具。
"""
from __future__ import print_function

import json
import os
import runpy
import sys

import pytest

import layer_guard


# ---------------------------------------------------------------------------
# fixture 辅助
# ---------------------------------------------------------------------------
RULES = {
    "version": 1,
    "layers": [
        {"name": "platform_backend",
         "match": ["cxx14/detail/platform/os/posix/",
                   "cxx14/detail/platform/os/win32/"],
         "owner_root": "cxx14/detail/platform/os/"},
        {"name": "platform_select", "match": ["cxx14/detail/platform/select/"]},
        {"name": "platform_facade",
         "match": ["cxx14/detail/platform/platform.hpp",
                   "cxx14/detail/platform/os/backend.hpp"]},
        {"name": "platform_support", "match": ["cxx14/detail/platform/"]},
        {"name": "detail", "match": ["cxx14/detail/"]},
        {"name": "public_module", "match": ["cxx14/"]},
    ],
    "rules": [
        {"id": "L8_public_to_platform_internal", "from": "public_module",
         "deny": ["platform_backend", "platform_select"],
         "reason": "公共模块只能消费平台薄入口/支撑层"},
        {"id": "L9_facade_to_backend", "from": "platform_facade",
         "deny": ["platform_backend"],
         "reason": "facade 只能委派自身 owner_root 内的后端子目录",
         "owner_scope": True},
        {"id": "L10_detail_to_public", "from": "detail",
         "deny": ["public_module"], "reason": "detail 不得反包含公共面"},
    ],
}


def _write(path, text):
    """写文件并自动建父目录。"""
    parent = os.path.dirname(str(path))
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(str(path), "w", encoding="utf-8") as fh:
        fh.write(text)
    return str(path)


def build_repo(tmp_path, rules=RULES):
    """合成仓库：include/cxx14 树 + tools/config/layer_rules.json。"""
    repo = tmp_path / "repo"
    inc = repo / "include"
    _write(inc / "cxx14" / "cxx14.hpp",
           "#include <cxx14/demo/demo.hpp>\n"
           "#include <cstddef>\n")
    _write(inc / "cxx14" / "demo" / "demo.hpp",
           "#include <cxx14/detail/platform/support.hpp>\n")
    _write(inc / "cxx14" / "detail" / "platform" / "support.hpp", "")
    _write(inc / "cxx14" / "detail" / "platform" / "platform.hpp",
           "#include <cxx14/detail/platform/os/posix/clock.hpp>\n"
           "#include <cxx14/detail/platform/select/backend.hpp>\n")
    _write(inc / "cxx14" / "detail" / "platform" / "select" / "backend.hpp",
           "#include <cxx14/detail/platform/platform.hpp>\n")
    _write(inc / "cxx14" / "detail" / "platform" / "os" / "backend.hpp",
           "#include <cxx14/detail/platform/os/posix/clock.hpp>\n"
           "#include <cxx14/missing.hpp>\n")
    _write(inc / "cxx14" / "detail" / "platform" / "os" / "posix"
           / "clock.hpp", "")
    _write(inc / "cxx14" / "detail" / "other.hpp",
           "#include <cxx14/cxx14.hpp>\n")
    _write(inc / "cxx14" / "bad" / "bad.hpp",
           "#include <cxx14/detail/platform/os/posix/clock.hpp>\n"
           "#include <cxx14/detail/platform/select/backend.hpp>\n")
    rules_path = _write(repo / "tools" / "config" / "layer_rules.json",
                        json.dumps(rules, indent=2))
    return str(repo), rules_path


# ---------------------------------------------------------------------------
# 规则装载 / 路径
# ---------------------------------------------------------------------------
def test_include_root_ok(tmp_path):
    repo = tmp_path / "repo"
    (repo / "include").mkdir(parents=True)
    assert layer_guard.include_root(str(repo)) == os.path.abspath(
        str(repo / "include"))


def test_include_root_missing(tmp_path):
    repo = tmp_path / "no-include"
    repo.mkdir()
    with pytest.raises(SystemExit) as exc:
        layer_guard.include_root(str(repo))
    assert "include/" in str(exc.value)


def test_load_rules_explicit(tmp_path):
    rules_path = _write(tmp_path / "rules.json", json.dumps(RULES))
    loaded, path = layer_guard.load_rules(str(tmp_path), rules_path)
    assert path == rules_path
    assert loaded["rules"][0]["id"] == "L8_public_to_platform_internal"


def test_load_rules_missing_file(tmp_path):
    with pytest.raises(SystemExit) as exc:
        layer_guard.load_rules(str(tmp_path), str(tmp_path / "nope.json"))
    assert "找不到规则文件" in str(exc.value)


def test_load_rules_missing_keys(tmp_path):
    rules_path = _write(tmp_path / "rules.json", json.dumps({"version": 1}))
    with pytest.raises(SystemExit) as exc:
        layer_guard.load_rules(str(tmp_path), rules_path)
    assert "缺少字段" in str(exc.value)


# ---------------------------------------------------------------------------
# include 解析 / 目标解析
# ---------------------------------------------------------------------------
def test_parse_includes_basic():
    assert layer_guard.parse_includes(
        "#include <cxx14/a.hpp>\n#include <cxx14/b.hpp>\n") == [
        (1, "cxx14/a.hpp"), (2, "cxx14/b.hpp")]


def test_parse_includes_strips_comments_and_strings():
    text = ('// #include <cxx14/line.hpp>\n'
            '/* #include <cxx14/block.hpp>\n'
            '   #include <cxx14/block2.hpp> */\n'
            'static const char *s = "#include <cxx14/str.hpp>";\n'
            "#include <cxx14/real.hpp>\n")
    assert layer_guard.parse_includes(text) == [(5, "cxx14/real.hpp")]


def test_parse_includes_quoted_header():
    assert layer_guard.parse_includes(
        '#include "cxx14/quote.hpp"\n') == [(1, "cxx14/quote.hpp")]


def test_parse_includes_backslash_continuation():
    assert layer_guard.parse_includes(
        "#include \\\n<cxx14/cont.hpp>\n") == [(1, "cxx14/cont.hpp")]


def test_parse_includes_macro_indirection():
    text = ("#define HDR <cxx14/macro.hpp>\n"
            "#include HDR\n")
    assert layer_guard.parse_includes(text) == [(2, "cxx14/macro.hpp")]


def test_resolve_target_package_and_relative():
    assert layer_guard.resolve_target(
        "cxx14/demo/a.hpp", "cxx14/other/b.hpp") == "cxx14/other/b.hpp"
    assert layer_guard.resolve_target(
        "cxx14/demo/a.hpp", "./sub/b.hpp") == "cxx14/demo/sub/b.hpp"
    assert layer_guard.resolve_target(
        "cxx14/demo/a.hpp", "../b.hpp") == "cxx14/b.hpp"
    assert layer_guard.resolve_target(
        "cxx14/demo/a.hpp", "vector") is None


# ---------------------------------------------------------------------------
# 分层 / owner 规则
# ---------------------------------------------------------------------------
def test_classify_first_match_wins():
    layers = RULES["layers"]
    assert layer_guard.classify(
        "cxx14/detail/platform/os/posix/clock.hpp", layers) == \
        "platform_backend"
    assert layer_guard.classify(
        "cxx14/detail/platform/support.hpp", layers) == "platform_support"
    assert layer_guard.classify("cxx14/atomic/atomic.hpp", layers) == \
        "public_module"
    assert layer_guard.classify("other/x.hpp", layers) is None


def test_layer_owner_root():
    layers = RULES["layers"]
    assert layer_guard.layer_owner_root(
        layers, "platform_backend") == "cxx14/detail/platform/os/"
    assert layer_guard.layer_owner_root(layers, "platform_select") is None
    assert layer_guard.layer_owner_root(layers, "no_such_layer") is None


def test_in_owner_scope():
    layers = RULES["layers"]
    assert layer_guard.in_owner_scope(
        "cxx14/detail/platform/os/backend.hpp", "platform_backend", layers)
    assert not layer_guard.in_owner_scope(
        "cxx14/detail/platform/platform.hpp", "platform_backend", layers)
    assert not layer_guard.in_owner_scope(
        "cxx14/detail/platform/os/backend.hpp", "platform_select", layers)


# ---------------------------------------------------------------------------
# 仓库扫描
# ---------------------------------------------------------------------------
def test_scan_repo_detects_all_cases(tmp_path):
    repo, rules_path = build_repo(tmp_path)
    rules, _path = layer_guard.load_rules(repo, rules_path)
    inc = layer_guard.include_root(repo)
    headers, edges, violations, missing, owner_allowed = \
        layer_guard.scan_repo(inc, rules)

    rels = [rel for rel, _path in headers]
    assert rels == sorted(rels)
    assert "cxx14/bad/bad.hpp" in rels
    # <cstddef> 非本库头：不产生边；缺失目标进 missing。
    assert len(edges) == 9
    assert all("cstddef" not in e["target"] for e in edges)
    assert missing == [
        ("cxx14/detail/platform/os/backend.hpp", 2, "cxx14/missing.hpp")]

    got = sorted((v["file"], v["line"], v["rule"]) for v in violations)
    assert got == [
        ("cxx14/bad/bad.hpp", 1, "L8_public_to_platform_internal"),
        ("cxx14/bad/bad.hpp", 2, "L8_public_to_platform_internal"),
        ("cxx14/detail/other.hpp", 1, "L10_detail_to_public"),
        ("cxx14/detail/platform/platform.hpp", 1, "L9_facade_to_backend"),
    ]
    # 边字段口径。
    edge = [e for e in edges
            if e["file"] == "cxx14/bad/bad.hpp" and e["line"] == 1][0]
    assert edge["from"] == "public_module"
    assert edge["to"] == "platform_backend"
    # owner 路径内部委派：os/backend.hpp -> os/posix/。
    assert owner_allowed == [{
        "rule": "L9_facade_to_backend",
        "file": "cxx14/detail/platform/os/backend.hpp",
        "line": 1,
        "target": "cxx14/detail/platform/os/posix/clock.hpp",
        "from": "platform_facade",
        "to": "platform_backend",
        "owner_root": "cxx14/detail/platform/os/",
    }]
    # 未命中 deny 的边不产生违规（platform.hpp -> select/）。
    assert not any(v["target"] == "cxx14/detail/platform/select/backend.hpp"
                   and v["file"] == "cxx14/detail/platform/platform.hpp"
                   for v in violations)


def test_scan_repo_clean_tree(tmp_path):
    repo = tmp_path / "clean"
    _write(repo / "include" / "cxx14" / "demo" / "demo.hpp",
           "#include <cxx14/detail/platform/support.hpp>\n")
    _write(repo / "include" / "cxx14" / "detail" / "platform"
           / "support.hpp", "")
    rules = {
        "version": 1,
        "layers": [{"name": "public_module", "match": ["cxx14/"]}],
        "rules": [{"id": "L8", "from": "public_module",
                   "deny": ["platform_select"], "reason": "x"}],
    }
    headers, edges, violations, missing, owner_allowed = \
        layer_guard.scan_repo(str(repo / "include"), rules)
    assert len(headers) == 2
    assert len(edges) == 1
    assert violations == []
    assert missing == []
    assert owner_allowed == []


# ---------------------------------------------------------------------------
# 结果 / 报告
# ---------------------------------------------------------------------------
def test_scan_result_defaults_and_json(tmp_path):
    headers = [("cxx14/a.hpp", "/x/a.hpp")]
    edges = [{"file": "cxx14/a.hpp", "line": 1, "target": "t",
              "from": "public_module", "to": "platform_backend"}]
    violations = [{"rule": "L8", "file": "cxx14/a.hpp", "line": 1,
                   "target": "t", "from": "public_module",
                   "to": "platform_backend", "reason": "r"}]
    missing = [("cxx14/a.hpp", 2, "cxx14/missing.hpp")]
    res = layer_guard.ScanResult(headers, edges, violations, missing, "rules")
    assert res.owner_allowed == []
    assert res.fail is True
    payload = res.as_json()
    assert payload["generated_by"] == "layer_guard"
    assert payload["headers"] == 1
    assert payload["edges"] == 1
    assert payload["violations"] == 1
    assert payload["owner_scoped_allowed"] == 0
    assert payload["missing_targets"] == [
        {"file": "cxx14/a.hpp", "line": 2,
         "target": "cxx14/missing.hpp"}]
    assert payload["status"] == "FAIL"

    ok = layer_guard.ScanResult([], [], [], [], "rules")
    assert ok.fail is False
    assert ok.as_json()["status"] == "PASS"


def test_print_report_pass(capsys):
    res = layer_guard.ScanResult([("cxx14/a.hpp", "/x/a.hpp")], [], [], [],
                                 "rules/layer.json")
    assert layer_guard.print_report(res) == 0
    out = capsys.readouterr().out
    assert "layer_guard" in out
    assert "PASS" in out


def test_print_report_fail_verbose(capsys):
    violations = [
        {"rule": "L8_public_to_platform_internal", "file": "cxx14/a.hpp",
         "line": 1, "target": "cxx14/detail/platform/os/posix/x.hpp",
         "from": "public_module", "to": "platform_backend", "reason": "r8"},
        {"rule": "L9_facade_to_backend", "file": "cxx14/b.hpp",
         "line": 3, "target": "cxx14/detail/platform/os/win32/x.hpp",
         "from": "platform_facade", "to": "platform_backend", "reason": "r9"},
    ]
    missing = [("cxx14/c.hpp", 2, "cxx14/missing.hpp")]
    owner_allowed = [{"rule": "L9_facade_to_backend", "file": "cxx14/d.hpp",
                      "line": 1, "target": "t", "from": "platform_facade",
                      "to": "platform_backend",
                      "owner_root": "cxx14/detail/platform/os/"}]
    edges = [{"file": "cxx14/a.hpp", "line": 1, "target": "t",
              "from": "public_module", "to": "platform_backend"}]
    res = layer_guard.ScanResult(
        [("cxx14/a.hpp", "/x"), ("cxx14/b.hpp", "/y")], edges, violations,
        missing, "rules", owner_allowed)
    assert layer_guard.print_report(res, verbose=True) == 1
    out = capsys.readouterr().out
    assert "owner 路径内部委派" in out
    assert "规则命中分布" in out
    assert "L8_public_to_platform_internal" in out
    assert "悬空 include" in out
    assert "全部 include 边" in out
    assert "FAIL" in out


# ---------------------------------------------------------------------------
# selftest
# ---------------------------------------------------------------------------
def test_selftest_runs(capsys):
    assert layer_guard.selftest() == 0
    out = capsys.readouterr().out
    assert "PASS 15/15" in out


def test_selftest_verbose(capsys):
    assert layer_guard.selftest(verbose=True) == 0
    out = capsys.readouterr().out
    assert "owner:" in out


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def test_main_selftest(monkeypatch):
    monkeypatch.setattr(layer_guard, "configure_stdio", lambda: None)
    monkeypatch.setattr(sys, "argv", ["layer_guard.py", "--selftest"])
    assert layer_guard.main() == 0


def test_main_selftest_verbose(monkeypatch):
    monkeypatch.setattr(layer_guard, "configure_stdio", lambda: None)
    monkeypatch.setattr(sys, "argv",
                        ["layer_guard.py", "--selftest", "--verbose"])
    assert layer_guard.main() == 0


def test_main_repo_with_json(monkeypatch, tmp_path, capsys):
    repo, rules_path = build_repo(tmp_path)
    out_json = str(tmp_path / "out.json")
    monkeypatch.setattr(layer_guard, "configure_stdio", lambda: None)
    monkeypatch.setattr(sys, "argv", [
        "layer_guard.py", "--repo", repo, "--rules", rules_path,
        "--json", out_json, "--verbose", "--gate"])
    assert layer_guard.main() == 1
    assert os.path.isfile(out_json)
    with open(out_json, encoding="utf-8") as fh:
        payload = json.load(fh)
    assert payload["status"] == "FAIL"
    assert payload["violations"] == 4
    out = capsys.readouterr().out
    assert "全部 include 边" in out
    assert "JSON" in out


def test_main_repo_without_json(monkeypatch, tmp_path, capsys):
    repo = tmp_path / "clean-repo"
    _write(repo / "include" / "cxx14" / "demo" / "demo.hpp",
           "#include <cxx14/detail/platform/support.hpp>\n")
    _write(repo / "include" / "cxx14" / "detail" / "platform"
           / "support.hpp", "")
    rules_path = _write(repo / "tools" / "config" / "layer_rules.json",
                        json.dumps({
                            "version": 1,
                            "layers": [{"name": "public_module",
                                        "match": ["cxx14/"]}],
                            "rules": [{"id": "L8", "from": "public_module",
                                       "deny": ["platform_select"],
                                       "reason": "x"}],
                        }))
    monkeypatch.setattr(layer_guard, "configure_stdio", lambda: None)
    monkeypatch.setattr(sys, "argv", [
        "layer_guard.py", "--repo", str(repo), "--rules", rules_path])
    assert layer_guard.main() == 0
    out = capsys.readouterr().out
    assert "PASS" in out


def test_main_profile_option(monkeypatch, tmp_path):
    repo, rules_path = build_repo(tmp_path)
    profile_path = _write(tmp_path / "profile.json", json.dumps({
        "name": "cxx14", "package": "cxx14",
        "umbrella": "cxx14/cxx14.hpp",
        "top_allowed_files": ["cxx14.hpp"],
    }))
    monkeypatch.setattr(layer_guard, "configure_stdio", lambda: None)
    monkeypatch.setattr(layer_guard, "PROF", layer_guard.PROF)
    monkeypatch.setattr(sys, "argv", [
        "layer_guard.py", "--repo", repo, "--rules", rules_path,
        "--profile", profile_path])
    assert layer_guard.main() == 1
    assert layer_guard.PROF.package == "cxx14"


def test_main_default_repo(monkeypatch, tmp_path):
    """未给 --repo 时回退到 ``<工具目录>/..`` 仓库根。"""
    tools = tmp_path / "tools"
    _write(tools / "config" / "layer_rules.json", json.dumps(RULES))
    _write(tmp_path / "include" / "cxx14" / "cxx14.hpp", "")
    monkeypatch.setattr(layer_guard, "configure_stdio", lambda: None)
    monkeypatch.setattr(layer_guard, "_HERE", str(tools))
    monkeypatch.setattr(sys, "argv", ["layer_guard.py"])
    assert layer_guard.main() == 0


def test_main_module_entrypoint(monkeypatch, capsys):
    """``python3 tools/layer_guard.py --selftest`` 的 __main__ 分支。"""
    import gate.console

    tools_dir = os.path.dirname(os.path.abspath(layer_guard.__file__))
    saved_path = list(sys.path)
    monkeypatch.setattr(gate.console, "configure_stdio", lambda: None)
    monkeypatch.setattr(sys, "argv", ["layer_guard.py", "--selftest"])
    sys.path[:] = [p for p in sys.path
                   if os.path.abspath(p or ".") != tools_dir]
    try:
        with pytest.raises(SystemExit) as exc:
            runpy.run_path(layer_guard.__file__, run_name="__main__")
        assert exc.value.code == 0
    finally:
        sys.path[:] = saved_path
    assert "PASS 15/15" in capsys.readouterr().out
