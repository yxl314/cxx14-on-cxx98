# -*- coding: utf-8 -*-
"""tools/api_surface.py CLI 单元 + 集成测试。

单元：参数解析、输出写出、self-test 两条路径、extract 过滤与 main 主循环。
集成：用 synthetic mini 仓库（fake libclang/preprocessor）跑完整 CLI 流程，
产出 CSV/JSONL/Markdown，不依赖真实 GCC 头或 clang。
"""

from __future__ import print_function

import importlib.util
import json
import os
import runpy
import sys

import pytest

import api_inventory
import api_surface
from api_surface_lib import common, decl, macros
from clang_fixture import (CursorBase, Kind as _Kind, Location as _Loc,
                           TypeRef as _Type,
                           WalkPreorderTU as _TU)


# ---------------------------------------------------------------------------
# 基础写出
# ---------------------------------------------------------------------------
def test_write_creates_parent(tmp_path):
    path = tmp_path / "a" / "b.txt"
    api_surface._write(str(path), "hello")
    assert path.read_text(encoding="utf-8") == "hello"


def test_write_without_parent(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    api_surface._write("plain.txt", "x")
    assert (tmp_path / "plain.txt").read_text(encoding="utf-8") == "x"


# ---------------------------------------------------------------------------
# self-test
# ---------------------------------------------------------------------------
def _selftest_rows():
    return [
        {"name": "g", "constraints": ["cond"]},
        {"name": "g"},
        {"name": "Base", "abstract": True},
        {"name": "Derived", "bases": [{"name": "cxx14::Base"}]},
        {"name": "f", "pure": True},
        {"name": "E", "enum_values": ["A=1", "B=2"]},
        {"name": "x", "kind": "field"},
        {"name": "m", "default_args": {"v": "1"}},
    ]


def _patch_extraction(monkeypatch):
    monkeypatch.setattr(common, "load_inventory", lambda repo: {"modules": {}})
    monkeypatch.setattr(common, "load_surface_config", lambda repo: {})
    monkeypatch.setattr(decl, "build_hub", lambda *a, **k: {})
    monkeypatch.setattr(decl, "extract", lambda *a: _selftest_rows())
    monkeypatch.setattr(macros, "_clang", lambda: "clang++")
    monkeypatch.setattr(macros, "_base_args", lambda *a, **k: [])
    monkeypatch.setattr(macros, "_run", lambda *a: "#define CXX14_FEATURE 1\n")


def test_extraction_selftest_all_pass(monkeypatch, tmp_path):
    _patch_extraction(monkeypatch)
    checks = api_surface._extraction_selftest(str(tmp_path))
    assert len(checks) == 9
    assert all(ok for _, ok in checks)


def test_extraction_selftest_failure(monkeypatch, tmp_path):
    _patch_extraction(monkeypatch)
    monkeypatch.setattr(decl, "extract", lambda *a: [])
    checks = api_surface._extraction_selftest(str(tmp_path))
    assert any(not ok for _, ok in checks)


def test_selftest_returns_zero(monkeypatch, tmp_path):
    _patch_extraction(monkeypatch)
    monkeypatch.setattr(common, "HERE", str(tmp_path / "tools"))
    assert api_surface._selftest(str(tmp_path)) == 0
    assert (tmp_path / "build" / "api-surface-selftest.csv").is_file()


def test_selftest_returns_one(monkeypatch, tmp_path):
    monkeypatch.setattr(common, "HERE", str(tmp_path / "tools"))
    monkeypatch.setattr(common, "load_inventory", lambda repo: {"modules": {}})
    monkeypatch.setattr(api_surface, "_extraction_selftest",
                        lambda repo: [("broken", False)])
    assert api_surface._selftest(str(tmp_path)) == 1


# ---------------------------------------------------------------------------
# _extract_one
# ---------------------------------------------------------------------------
def _inv_config():
    inventory = {"modules": {"algorithm": {}}}
    config = {"target": {"root": "cxx14"}}
    return inventory, config


def test_extract_one_filters_and_sorts(monkeypatch, tmp_path):
    inventory, config = _inv_config()
    decl_rows = [
        {"module": "atomic", "qualname": "b", "surface": "target",
         "kind": "function", "signature": "", "source_file": "", "line": 0},
        {"module": "unmapped", "qualname": "u", "surface": "target",
         "kind": "function", "signature": "", "source_file": "", "line": 0},
        {"module": "algorithm", "qualname": "a", "surface": "target",
         "kind": "function", "signature": "", "source_file": "", "line": 0},
    ]
    monkeypatch.setattr(decl, "build_hub", lambda *a, **k: {})
    monkeypatch.setattr(decl, "extract", lambda *a: list(decl_rows))
    monkeypatch.setattr(macros, "extract", lambda *a, **k: [])
    rows, unmapped = api_surface._extract_one(str(tmp_path), "target",
                                              inventory, config, [])
    assert unmapped == 1
    assert [row["module"] for row in rows] == ["algorithm", "atomic"]
    # --module 过滤
    rows, _ = api_surface._extract_one(str(tmp_path), "target", inventory,
                                       config, ["atomic"])
    assert [row["module"] for row in rows] == ["atomic"]
    # 保留 unmapped
    rows, unmapped = api_surface._extract_one(str(tmp_path), "target",
                                              inventory, config, [],
                                              include_unmapped=True)
    assert unmapped == 1
    assert "unmapped" in [row["module"] for row in rows]


def test_extract_one_merges_macro_rows(monkeypatch, tmp_path):
    inventory, config = _inv_config()
    monkeypatch.setattr(decl, "build_hub", lambda *a, **k: {})
    monkeypatch.setattr(decl, "extract", lambda *a: [])
    monkeypatch.setattr(macros, "extract", lambda *a, **k: [
        {"module": "algorithm", "qualname": "M", "surface": "target",
         "kind": "macro", "signature": "", "source_file": "", "line": 0}])
    rows, unmapped = api_surface._extract_one(str(tmp_path), "target",
                                              inventory, config, [])
    assert unmapped == 0
    assert [row["kind"] for row in rows] == ["macro"]


# ---------------------------------------------------------------------------
# _write_outputs
# ---------------------------------------------------------------------------
def _args(**overrides):
    base = dict(repo=".", surface="all", module=[], out_dir="out",
                data_dir="data", formats="csv,jsonl,md",
                reference_std="c++14", classify_cxx98=False,
                include_unmapped=False, selftest=False)
    base.update(overrides)
    return type("Args", (), base)


def _out_row(module="algorithm"):
    row = common.base_row("target", module)
    row.update({"kind": "function", "name": "f", "qualname": "cxx14::f",
                "signature": "void f()"})
    return row


def test_write_outputs_relative_dirs(tmp_path):
    args = _args()
    out_dir = api_surface._write_outputs(str(tmp_path), "target",
                                         [_out_row()], args,
                                         {"csv", "jsonl", "md"})
    assert out_dir == os.path.join(str(tmp_path), "out")
    assert (tmp_path / "out" / "target.csv").is_file()
    assert (tmp_path / "data" / "target.jsonl").is_file()
    assert (tmp_path / "out" / "target" / "algorithm.md").is_file()


def test_write_outputs_absolute_dirs(tmp_path):
    out = tmp_path / "abs-out"
    data = tmp_path / "abs-data"
    args = _args(out_dir=str(out), data_dir=str(data))
    api_surface._write_outputs(str(tmp_path), "reference", [_out_row()], args,
                               {"csv", "jsonl"})
    assert (out / "reference.csv").is_file()
    assert (data / "reference.jsonl").is_file()
    assert not (out / "reference").exists()


def test_write_outputs_markdown_only(tmp_path):
    args = _args()
    api_surface._write_outputs(str(tmp_path), "target", [], args, {"md"})
    assert not (tmp_path / "out" / "target.csv").exists()
    assert not (tmp_path / "data").exists()
    assert (tmp_path / "out" / "target").is_dir()


def test_write_outputs_no_formats(tmp_path):
    args = _args()
    api_surface._write_outputs(str(tmp_path), "target", [], args, set())
    assert (tmp_path / "out").is_dir()
    assert not (tmp_path / "data").exists()


# ---------------------------------------------------------------------------
# main
# ---------------------------------------------------------------------------
def test_main_selftest(monkeypatch, tmp_path):
    monkeypatch.setattr(api_surface, "_selftest", lambda repo: 7)
    assert api_surface.main(["--selftest", "--repo", str(tmp_path)]) == 7


def _patch_main(monkeypatch, extracted):
    calls = {}

    monkeypatch.setattr(common, "load_inventory", lambda repo: {})
    monkeypatch.setattr(common, "load_surface_config", lambda repo: {})

    def fake_extract_one(repo, surface, inventory, config, modules,
                         include_unmapped=False, reference_std=None,
                         include_headers=None):
        calls.setdefault("surfaces", []).append(surface)
        calls.setdefault("reference_std", []).append(reference_std)
        return [dict(row) for row in extracted], 2

    monkeypatch.setattr(api_surface, "_extract_one", fake_extract_one)
    return calls


def test_main_all_surfaces(monkeypatch, tmp_path):
    calls = _patch_main(monkeypatch, [_out_row()])
    rc = api_surface.main([
        "--repo", str(tmp_path),
        "--out-dir", str(tmp_path / "out"),
        "--data-dir", str(tmp_path / "data"),
        "--formats", "csv,jsonl,md",
    ])
    assert rc == 0
    assert calls["surfaces"] == ["reference", "target"]
    assert (tmp_path / "out" / "summary.md").is_file()
    assert (tmp_path / "out" / "reference.csv").is_file()
    assert (tmp_path / "data" / "target.jsonl").is_file()
    summary = (tmp_path / "out" / "summary.md").read_text(encoding="utf-8")
    assert "## reference" in summary


def test_main_single_surface_no_md(monkeypatch, tmp_path):
    _patch_main(monkeypatch, [_out_row()])
    rc = api_surface.main([
        "--repo", str(tmp_path),
        "--surface", "target",
        "--out-dir", str(tmp_path / "out"),
        "--data-dir", str(tmp_path / "data"),
        "--formats", "csv,,jsonl",
    ])
    assert rc == 0
    assert (tmp_path / "out" / "target.csv").is_file()
    assert not (tmp_path / "out" / "summary.md").exists()


def test_main_relative_output_dirs(monkeypatch, tmp_path):
    _patch_main(monkeypatch, [])
    rc = api_surface.main([
        "--repo", str(tmp_path),
        "--surface", "reference",
        "--out-dir", "out",
        "--formats", "md",
    ])
    assert rc == 0
    assert (tmp_path / "out" / "summary.md").is_file()


def test_main_module_filter_passthrough(monkeypatch, tmp_path):
    captured = {}
    monkeypatch.setattr(common, "load_inventory", lambda repo: {})
    monkeypatch.setattr(common, "load_surface_config", lambda repo: {})

    def fake_extract_one(repo, surface, inventory, config, modules,
                         include_unmapped=False, reference_std=None,
                         include_headers=None):
        captured["modules"] = modules
        captured["include_unmapped"] = include_unmapped
        captured["reference_std"] = reference_std
        return [], 0

    monkeypatch.setattr(api_surface, "_extract_one", fake_extract_one)
    api_surface.main(["--repo", str(tmp_path), "--surface", "target",
                      "--module", "algorithm", "--module", "atomic",
                      "--include-unmapped", "--formats", ""])
    assert captured["modules"] == ["algorithm", "atomic"]
    assert captured["include_unmapped"] is True


# ---------------------------------------------------------------------------
# 集成：synthetic mini 仓库 + fake libclang / 预处理器
# ---------------------------------------------------------------------------
class _Obj(object):
    def __init__(self, **kwargs):
        self.__dict__.update(kwargs)


class _Cursor(CursorBase):
    """synthetic libclang cursor，仅实现 decl 抽取所需接口。"""

    def __init__(self, spelling, kind, file_name, line=1, column=1,
                 result_type="void", type_spelling="void ()", children=(),
                 tokens=(), abstract=False, enum_value=None):
        self.spelling = spelling
        self.kind = _Kind(kind)
        self.location = _Loc(file_name, line, column)
        self.result_type = _Type(result_type)
        self.type = _Type(type_spelling)
        self.semantic_parent = _Obj(spelling="cxx14")
        self.access_specifier = "AccessSpecifier.PUBLIC"
        self._children = list(children)
        self._tokens = list(tokens)
        self.enum_value = enum_value
        self.enum_type = _Type("int")
        self.underlying_typedef_type = _Type("int")
        self.is_abstract_record = lambda: abstract
        for name in ("is_static_method", "is_const_method", "is_virtual_method",
                     "is_pure_virtual_method", "is_explicit_method",
                     "is_deleted_method", "is_default_method"):
            setattr(self, name, lambda: False)

    def get_usr(self):
        return "usr:" + self.spelling

    def get_tokens(self):
        return iter(_Obj(spelling=text) for text in self._tokens)

    def is_definition(self):
        return True


def _write_repo_config(repo):
    config_dir = os.path.join(repo, "tools", "config")
    os.makedirs(config_dir, exist_ok=True)
    inventory = {
        "modules": {
            "algorithm": {
                "std": ["algorithm"],
                "target": ["cxx14/algorithm/algorithm.hpp"],
                "files": ["bits/stl_algo.h"],
            },
            "atomic": {
                "std": ["atomic"],
                "target": ["cxx14/atomic/atomic.hpp"],
                "files": ["bits/atomic_base.h"],
            },
            "detail": {"skip": True, "std": [], "target": []},
        },
        "filters": {"skip_segment_prefixes": ["_"], "skip_segments": ["detail"]},
    }
    surface = {
        "reference": {"root": "std",
                      "allow_qualified_names": ["std::placeholders::_*"],
                      "global_file_patterns": ["/stdint.h$"],
                      "macro_allow": ["INT*_MAX"],
                      "macro_exclude": ["^_GLIBCXX_"],
                      "macro_system_files": ["stdint.h"],
                      "macro_system_allow": ["^INT.*_MAX$"],
                      "inline_namespaces": [],
                      "module_files_extra": {}},
        "target": {"root": "cxx14", "allow_qualified_names": [],
                   "macro_allow": ["CXX14_*"],
                   "macro_exclude": ["^CXX14_.*_HPP$"],
                   "macro_module_prefixes": {"CXX14_ATOMIC_": "atomic"},
                   "inline_namespaces": []},
    }
    with open(os.path.join(config_dir, "api_inventory.json"), "w",
              encoding="utf-8") as handle:
        json.dump(inventory, handle, ensure_ascii=False)
    with open(os.path.join(config_dir, "api_surface.json"), "w",
              encoding="utf-8") as handle:
        json.dump(surface, handle, ensure_ascii=False)


def _synthetic_cursors(repo):
    target_header = os.path.join(repo, "include", "cxx14", "algorithm",
                                 "algorithm.hpp")
    detail_header = os.path.join(repo, "include", "cxx14", "detail",
                                 "impl.hpp")
    outside = os.path.join(repo, "elsewhere", "x.hpp")
    ref_header = "/usr/include/c++/6/bits/stl_algo.h"
    param = _Cursor("v", "PARM_DECL", target_header, type_spelling="int",
                    tokens=["int", "v", "=", "1"])
    return [
        _Cursor("cxx14", "NAMESPACE", target_header),
        _Cursor("f", "FUNCTION_DECL", target_header, result_type="int",
                type_spelling="int (int)", tokens=["void", "f", "(", "int",
                                                   ")"],
                children=[param]),
        _Cursor("Widget", "CLASS_DECL", target_header, abstract=True),
        _Cursor("E", "ENUM_DECL", target_header,
                children=[_Cursor("A", "ENUM_CONSTANT_DECL", target_header,
                                  enum_value=0)]),
        _Cursor("alias_t", "TYPEDEF_DECL", target_header),
        _Cursor("g", "FUNCTION_TEMPLATE", target_header,
                tokens=["template", "<", "typename", "T", ">", "void", "g",
                        "(", "T", ")"]),
        _Cursor("_hidden", "FUNCTION_DECL", target_header),
        _Cursor("f", "FUNCTION_DECL", detail_header),
        _Cursor("f", "FUNCTION_DECL", outside),
        _Cursor("std_f", "FUNCTION_DECL", ref_header),
        _Cursor("std_f", "FUNCTION_DECL", "/usr/include/stdint.h"),
        _Cursor("no_file", "FUNCTION_DECL", "<built-in>"),
    ]


def _patch_synthetic_repo(monkeypatch, repo):
    _write_repo_config(repo)
    os.makedirs(os.path.join(repo, "include", "cxx14", "algorithm"),
                exist_ok=True)
    os.makedirs(os.path.join(repo, "include", "cxx14", "detail"),
                exist_ok=True)
    monkeypatch.setattr(
        api_inventory, "_parse",
        lambda *args: _TU(_synthetic_cursors(repo)))
    monkeypatch.setattr(
        api_inventory, "_parent_parts",
        lambda cursor: ["std"] if "/bits/" in
        cursor.location.file.name.replace(os.sep, "/") else ["cxx14"])
    monkeypatch.setattr(
        api_surface.macros, "_run",
        lambda clang, args, source, mode: (
            "#define CXX14_ATOMIC_FLAG 1\n"
            "#define _PRIVATE 2\n"
            "#define CXX14_ALGORITHM_HPP 3\n"
            if mode == "-dM" else
            '# 1 "%s"\n#define CXX14_ATOMIC_FLAG 1\n'
            '# 2 "%s"\n#define _PRIVATE 2\n'
            '# 3 "%s"\n#define CXX14_ALGORITHM_HPP 3\n'
            % (os.path.join(repo, "include", "cxx14", "atomic",
                            "atomic.hpp"),
               os.path.join(repo, "include", "cxx14", "algorithm",
                            "algorithm.hpp"),
               os.path.join(repo, "include", "cxx14", "algorithm",
                            "algorithm.hpp"))))
    monkeypatch.setattr(api_surface.macros, "_clang", lambda: "clang++")
    monkeypatch.setattr(api_surface.macros, "_base_args",
                        lambda *a, **k: [])


def test_integration_cli_all_formats(monkeypatch, tmp_path, capsys):
    repo = str(tmp_path / "repo")
    _patch_synthetic_repo(monkeypatch, repo)
    rc = api_surface.main([
        "--repo", repo,
        "--surface", "target",
        "--out-dir", str(tmp_path / "out"),
        "--data-dir", str(tmp_path / "data"),
        "--formats", "csv,jsonl,md",
    ])
    assert rc == 0
    out = capsys.readouterr().out
    assert "== API surface: target" in out
    csv_path = tmp_path / "out" / "target.csv"
    assert csv_path.is_file()
    csv_text = csv_path.read_text(encoding="utf-8")
    assert "f" in csv_text
    assert "Widget" in csv_text
    jsonl_lines = (tmp_path / "data" / "target.jsonl").read_text(
        encoding="utf-8").splitlines()
    assert jsonl_lines
    parsed = [json.loads(line) for line in jsonl_lines]
    assert any(row["kind"] == "macro" for row in parsed)
    assert all(row["surface"] == "target" for row in parsed)
    markdown = (tmp_path / "out" / "target" / "algorithm.md").read_text(
        encoding="utf-8")
    assert "公开面" in markdown
    assert (tmp_path / "out" / "summary.md").is_file()


def test_integration_cli_reference_and_filters(monkeypatch, tmp_path):
    repo = str(tmp_path / "repo")
    _patch_synthetic_repo(monkeypatch, repo)
    rc = api_surface.main([
        "--repo", repo,
        "--surface", "reference",
        "--module", "algorithm",
        "--out-dir", str(tmp_path / "out"),
        "--data-dir", str(tmp_path / "data"),
        "--formats", "csv,jsonl,md",
    ])
    assert rc == 0
    rows = [json.loads(line) for line in
            (tmp_path / "data" / "reference.jsonl").read_text(
                encoding="utf-8").splitlines()]
    assert rows == [] or all(row["module"] == "algorithm" for row in rows)


def test_integration_cli_include_unmapped(monkeypatch, tmp_path):
    repo = str(tmp_path / "repo")
    _patch_synthetic_repo(monkeypatch, repo)
    api_surface.main([
        "--repo", repo,
        "--surface", "target",
        "--include-unmapped",
        "--out-dir", str(tmp_path / "out"),
        "--data-dir", str(tmp_path / "data"),
        "--formats", "jsonl",
    ])
    rows = [json.loads(line) for line in
            (tmp_path / "data" / "target.jsonl").read_text(
                encoding="utf-8").splitlines()]
    assert any(row["module"] == "unmapped" for row in rows)


# ---------------------------------------------------------------------------
# 导入期 sys.path 兜底
# ---------------------------------------------------------------------------
def test_import_inserts_tools_dir_into_sys_path(tmp_path):
    tools_dir = os.path.dirname(api_surface.__file__)
    saved = list(sys.path)
    try:
        sys.path[:] = [entry for entry in sys.path
                       if os.path.abspath(entry or ".") != os.path.abspath(
                           tools_dir)]
        assert os.path.abspath(tools_dir) not in [os.path.abspath(entry or ".")
                                                   for entry in sys.path]
        spec = importlib.util.spec_from_file_location(
            "api_surface_fresh", api_surface.__file__)
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        assert os.path.abspath(tools_dir) in [os.path.abspath(entry or ".")
                                              for entry in sys.path]
    finally:
        sys.path[:] = saved


# ---------------------------------------------------------------------------
# __main__ 入口
# ---------------------------------------------------------------------------
def test_main_guard_via_runpy(monkeypatch, tmp_path):
    _patch_extraction(monkeypatch)
    monkeypatch.setattr(common, "HERE", str(tmp_path / "tools"))
    monkeypatch.setattr(sys, "argv", [
        "api_surface.py", "--selftest", "--repo", str(tmp_path)])
    with pytest.raises(SystemExit) as excinfo:
        runpy.run_path(api_surface.__file__, run_name="__main__")
    assert excinfo.value.code == 0


def test_args_parser_defaults():
    args = api_surface._args([])
    assert args.repo == "."
    assert args.surface == "all"
    assert args.module == []
    assert args.formats == "csv,jsonl,md"
    assert args.include_unmapped is False
    assert args.selftest is False
    assert args.reference_std == "c++14"
    assert args.classify_cxx98 is False


# ---------------------------------------------------------------------------
# C++98 参考面与 inherited/delta 标注入口
# ---------------------------------------------------------------------------
def _plan_args(**overrides):
    base = dict(repo=".", surface="all", module=[], out_dir="out",
                data_dir="data", formats="csv,jsonl,md",
                reference_std="c++14", classify_cxx98=False,
                include_unmapped=False, selftest=False)
    base.update(overrides)
    return type("Args", (), base)


def test_surface_plan_default_and_target():
    assert api_surface._surface_plan(_plan_args()) == [
        ("reference", "reference", "c++14"), ("target", "target", None)]
    assert api_surface._surface_plan(_plan_args(surface="target")) == [
        ("target", "target", None)]


def test_surface_plan_cxx98():
    assert api_surface._surface_plan(_plan_args(reference_std="c++98")) == [
        ("reference-cxx98", "reference", "c++98"), ("target", "target", None)]
    assert api_surface._surface_plan(
        _plan_args(surface="reference",
                   reference_std="c++98")) == [
        ("reference-cxx98", "reference", "c++98")]


def test_main_classify_cxx98(monkeypatch, tmp_path):
    monkeypatch.setattr(api_surface.cxx98, "run", lambda repo: 5)
    assert api_surface.main(["--repo", str(tmp_path),
                             "--classify-cxx98"]) == 5


def test_run_surfaces_cxx98(monkeypatch, tmp_path):
    calls = []

    monkeypatch.setattr(api_surface, "cxx98_header_set",
                        lambda repo, inventory: ["algorithm", "new"],
                        raising=False)
    monkeypatch.setattr(api_surface.macros, "cxx98_header_set",
                        lambda repo, inventory: ["algorithm", "new"])

    def fake_extract_one(repo, base_surface, inventory, config, modules,
                         include_unmapped=False, reference_std=None,
                         include_headers=None):
        calls.append((base_surface, reference_std, include_headers))
        return [], 0

    monkeypatch.setattr(api_surface, "_extract_one", fake_extract_one)
    args = _plan_args(surface="reference", reference_std="c++98",
                      formats="csv", out_dir=str(tmp_path / "out"),
                      data_dir=str(tmp_path / "data"))
    assert api_surface._run_surfaces(str(tmp_path), args, {}, {}, {"csv"}) == 0
    assert calls == [("reference", "c++98", ["algorithm", "new"])]
    assert (tmp_path / "out" / "reference-cxx98.csv").is_file()


def test_extract_one_reference_std_overrides(monkeypatch, tmp_path):
    captured = {}

    def fake_build_hub(repo, surface, inventory, config, std=None,
                       includes=None):
        captured["hub"] = (surface, std, includes)
        return {}

    monkeypatch.setattr(decl, "build_hub", fake_build_hub)
    monkeypatch.setattr(decl, "extract", lambda repo, hub: [])
    def fake_macros_extract(*args, **kwargs):
        captured["macro_kwargs"] = kwargs
        return []

    monkeypatch.setattr(macros, "extract", fake_macros_extract)
    rows, unmapped = api_surface._extract_one(
        str(tmp_path), "reference", {}, {}, [], reference_std="c++98",
        include_headers=["new"])
    assert captured["hub"] == ("reference", "c++98", ["new"])
    assert captured["macro_kwargs"]["include_headers"] == ["new"]
    assert rows == [] and unmapped == 0


def test_extract_one_target_ignores_headers(monkeypatch, tmp_path):
    captured = {}

    def fake_build_hub(repo, surface, inventory, config, std=None,
                       includes=None):
        captured["hub"] = (surface, std, includes)
        return {}

    monkeypatch.setattr(decl, "build_hub", fake_build_hub)
    monkeypatch.setattr(decl, "extract", lambda repo, hub: [])
    monkeypatch.setattr(macros, "extract", lambda *a, **k: [])
    api_surface._extract_one(str(tmp_path), "target", {}, {}, [],
                             reference_std="c++98",
                             include_headers=["ignored"])
    assert captured["hub"] == ("target", "c++98", None)
