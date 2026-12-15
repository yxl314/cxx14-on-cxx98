# -*- coding: utf-8 -*-
"""layer_guard / platform_guard CLI 集成测试（subprocess + 合成仓库）。

只使用 Python 标准库门禁，不依赖 clang/cmake 等真实外部工具。
"""
from __future__ import print_function

import json
import os


# ---------------------------------------------------------------------------
# 合成仓库
# ---------------------------------------------------------------------------
def _write(path, text):
    parent = os.path.dirname(str(path))
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(str(path), "w", encoding="utf-8") as fh:
        fh.write(text)
    return str(path)


def _layer_rules():
    return {
        "version": 1,
        "layers": [
            {"name": "platform_backend",
             "match": ["cxx14/detail/platform/os/posix/"],
             "owner_root": "cxx14/detail/platform/os/"},
            {"name": "platform_select",
             "match": ["cxx14/detail/platform/select/"]},
            {"name": "platform_facade",
             "match": ["cxx14/detail/platform/platform.hpp"]},
            {"name": "platform_support",
             "match": ["cxx14/detail/platform/"]},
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
        ],
    }


def make_layer_repo(tmp_path, bad=True):
    repo = tmp_path / "layer-repo"
    inc = repo / "include"
    _write(inc / "cxx14" / "cxx14.hpp",
           "#include <cxx14/demo/demo.hpp>\n")
    _write(inc / "cxx14" / "demo" / "demo.hpp",
           "#include <cxx14/detail/platform/support.hpp>\n")
    _write(inc / "cxx14" / "detail" / "platform" / "support.hpp", "")
    _write(inc / "cxx14" / "detail" / "platform" / "platform.hpp",
           "#include <cxx14/detail/platform/select/backend.hpp>\n"
           "#include <cxx14/detail/platform/support.hpp>\n"
           + ("#include <cxx14/detail/platform/os/posix/clock.hpp>\n"
              if bad else ""))
    _write(inc / "cxx14" / "detail" / "platform" / "os" / "posix"
           / "clock.hpp", "")
    _write(inc / "cxx14" / "detail" / "platform" / "select" / "backend.hpp",
           "")
    if bad:
        _write(inc / "cxx14" / "bad" / "bad.hpp",
               "#include <cxx14/detail/platform/os/posix/clock.hpp>\n")
    rules = _write(repo / "tools" / "config" / "layer_rules.json",
                   json.dumps(_layer_rules(), indent=2))
    return str(repo), rules


def make_platform_repo(tmp_path, bad=True):
    repo = tmp_path / "platform-repo"
    inc = repo / "include" / "cxx14"
    if bad:
        _write(inc / "demo" / "bad.hpp",
               "#include <windows.h>\n"
               "#if defined(_WIN32)\n"
               "#endif\n"
               "static inline void f(void) __attribute__((unused));\n")
    else:
        _write(inc / "demo" / "clean.hpp", "#include <cstddef>\n")
    _write(repo / "tests" / "t.cpp", "int x;\n")
    return str(repo)


# ---------------------------------------------------------------------------
# layer_guard CLI
# ---------------------------------------------------------------------------
def test_layer_guard_selftest(run_cli):
    result = run_cli(["tools/layer_guard.py", "--selftest"])
    assert result.returncode == 0, result.stderr
    assert "PASS 15/15" in result.stdout


def test_layer_guard_selftest_verbose(run_cli):
    result = run_cli(["tools/layer_guard.py", "--selftest", "--verbose"])
    assert result.returncode == 0, result.stderr
    assert "owner:" in result.stdout


def test_layer_guard_cli_fail_and_json(run_cli, tmp_path):
    repo, rules = make_layer_repo(tmp_path, bad=True)
    out_json = str(tmp_path / "layer.json")
    result = run_cli(["tools/layer_guard.py", "--repo", repo,
                      "--rules", rules, "--gate", "--json", out_json])
    assert result.returncode == 1, result.stderr
    assert "L8_public_to_platform_internal" in result.stdout
    assert "L9_facade_to_backend" in result.stdout
    assert "FAIL" in result.stdout
    with open(out_json, encoding="utf-8") as fh:
        payload = json.load(fh)
    assert payload["status"] == "FAIL"
    assert payload["violations"] == 2
    assert payload["generated_by"] == "layer_guard"
    assert payload["headers"] == 7


def test_layer_guard_cli_pass(run_cli, tmp_path):
    repo, rules = make_layer_repo(tmp_path, bad=False)
    result = run_cli(["tools/layer_guard.py", "--repo", repo,
                      "--rules", rules])
    assert result.returncode == 0, result.stderr
    assert "PASS" in result.stdout
    assert "违规命中：0" in result.stdout


def test_layer_guard_cli_missing_include(run_cli, tmp_path):
    empty = tmp_path / "empty"
    empty.mkdir()
    result = run_cli(["tools/layer_guard.py", "--repo", str(empty),
                      "--rules", str(tmp_path / "rules.json")])
    assert result.returncode != 0
    assert "ERROR" in result.stderr


def test_layer_guard_cli_missing_rules(run_cli, tmp_path):
    repo, _rules = make_layer_repo(tmp_path, bad=False)
    result = run_cli(["tools/layer_guard.py", "--repo", repo,
                      "--rules", str(tmp_path / "nope.json")])
    assert result.returncode != 0
    assert "找不到规则文件" in result.stderr


# ---------------------------------------------------------------------------
# platform_guard CLI
# ---------------------------------------------------------------------------
def test_platform_guard_selftest(run_cli):
    result = run_cli(["tools/platform_guard.py", "--selftest"])
    assert result.returncode == 0, result.stderr
    assert "自检完成" in result.stdout
    assert "FAIL 0 项" in result.stdout


def test_platform_guard_cli_fail_and_json(run_cli, tmp_path):
    repo = make_platform_repo(tmp_path, bad=True)
    out_json = str(tmp_path / "platform.json")
    result = run_cli(["tools/platform_guard.py", "--repo", repo,
                      "--gate", "--json", out_json])
    assert result.returncode == 1, result.stderr
    assert "违规合计" in result.stdout
    assert "raw_macro" in result.stdout
    with open(out_json, encoding="utf-8") as fh:
        payload = json.load(fh)
    assert payload["tool"] == "platform_guard"
    assert payload["status"] == "FAIL"
    assert payload["violations"] >= 3
    assert payload["include_root"].endswith(os.path.join("platform-repo",
                                                         "include"))
    rows = {row["rule"]: row for row in payload["rows"]}
    assert rows["raw_macro"]["unallowed"] >= 1
    assert rows["system_header"]["unallowed"] >= 1
    assert rows["attribute"]["unallowed"] >= 1
    assert payload["violation_examples"]


def test_platform_guard_cli_pass(run_cli, tmp_path):
    repo = make_platform_repo(tmp_path, bad=False)
    result = run_cli(["tools/platform_guard.py", "--repo", repo])
    assert result.returncode == 0, result.stderr
    assert "违规合计 0 处" in result.stdout
    assert "PASS" in result.stdout


def test_platform_guard_cli_missing_repo(run_cli, tmp_path):
    empty = tmp_path / "empty"
    empty.mkdir()
    result = run_cli(["tools/platform_guard.py", "--repo", str(empty)])
    assert result.returncode != 0
    assert "ERROR" in result.stderr
    assert "platform_guard" in result.stderr


def test_platform_guard_cli_old_layout(run_cli, tmp_path):
    """旧布局 <repo>/src/include/<pkg> 也应能定位。"""
    repo = tmp_path / "old-repo"
    _write(repo / "src" / "include" / "cxx14" / "demo" / "clean.hpp",
           "#include <cstddef>\n")
    result = run_cli(["tools/platform_guard.py", "--repo", str(repo)])
    assert result.returncode == 0, result.stderr
    assert os.path.join("src", "include") in result.stdout
