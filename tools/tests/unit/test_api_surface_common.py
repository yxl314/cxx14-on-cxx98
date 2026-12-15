# -*- coding: utf-8 -*-
"""tools/api_surface_lib/common.py 单元测试。

覆盖配置加载、路径/文本规范化、模板与 enable_if 解析、名字过滤、
CSV/JSONL 写出与基础行 schema 等纯函数。
"""

from __future__ import print_function

import json
import os
import types

import pytest

from api_surface_lib import common


# ---------------------------------------------------------------------------
# 轻量 fake cursor
# ---------------------------------------------------------------------------
class _Obj(types.SimpleNamespace):
    """SimpleNamespace 子类，便于按需覆盖属性。"""


def _cursor_with(kind_name=None, **attrs):
    cursor = _Obj(**attrs)
    if kind_name is not None:
        cursor.kind = _Obj(name=kind_name)
    return cursor


class _Raising(object):
    def __init__(self, exc=RuntimeError("boom")):
        self._exc = exc

    def __getattr__(self, name):
        raise self._exc


# ---------------------------------------------------------------------------
# 配置加载
# ---------------------------------------------------------------------------
def test_load_json_reads_utf8_file(tmp_path):
    path = tmp_path / "conf.json"
    path.write_text('{"模块": "值"}', encoding="utf-8")
    assert common.load_json(str(path)) == {"模块": "值"}


def test_load_inventory_and_surface_config(tmp_path):
    config_dir = tmp_path / "tools" / "config"
    config_dir.mkdir(parents=True)
    (config_dir / "api_inventory.json").write_text(
        json.dumps({"modules": {"algorithm": {}}}), encoding="utf-8")
    repo = str(tmp_path)
    assert common.load_inventory(repo) == {"modules": {"algorithm": {}}}
    # api_surface.json 不存在 -> {}
    assert common.load_surface_config(repo) == {}
    (config_dir / "api_surface.json").write_text(
        json.dumps({"reference": {"root": "std"}}), encoding="utf-8")
    assert common.load_surface_config(repo) == {"reference": {"root": "std"}}


@pytest.mark.parametrize("config, surface, expected", [
    ({"target": {"root": "cxx14"}}, "target", {"root": "cxx14"}),
    ({"default": {"root": "any"}}, "target", {"root": "any"}),
    ({}, "target", {}),
    ({"target": None, "default": {"root": "any"}}, "target", {"root": "any"}),
])
def test_surface_cfg(config, surface, expected):
    assert common.surface_cfg(config, surface) == expected


# ---------------------------------------------------------------------------
# cursor 属性兼容
# ---------------------------------------------------------------------------
def test_kind_name_success_and_failure():
    assert common.kind_name(_cursor_with(kind_name="FUNCTION_DECL")) == \
        "FUNCTION_DECL"
    assert common.kind_name(_Raising()) == ""


def test_safe_attr_success_and_failure():
    cursor = _Obj(spelling="foo")
    assert common.safe_attr(cursor, "spelling") == "foo"
    assert common.safe_attr(_Raising(), "spelling", "fallback") == "fallback"
    assert common.safe_attr(_Raising(), "spelling") is None


def test_is_class_kind():
    assert common.is_class_kind("CLASS_DECL")
    assert common.is_class_kind("UNION_DECL")
    assert not common.is_class_kind("FUNCTION_DECL")
    assert not common.is_class_kind("")


# ---------------------------------------------------------------------------
# 路径 / 空白规范化
# ---------------------------------------------------------------------------
def test_display_path_under_repo(tmp_path):
    repo = str(tmp_path)
    path = os.path.join(repo, "include", "cxx14", "algorithm.hpp")
    assert common.display_path(repo, path) == "include/cxx14/algorithm.hpp"
    # 不在 repo 下的路径原样返回
    assert common.display_path(repo, "/elsewhere/x.hpp") == "/elsewhere/x.hpp"
    # repo 或 path 为空
    assert common.display_path("", path) == path
    assert common.display_path(repo, "") == ""


def test_display_path_normalizes_separators(tmp_path):
    repo = str(tmp_path)
    path = os.path.join(repo, "a", "b.hpp")
    assert common.display_path(repo + os.sep, path) == "a/b.hpp"


def test_normalize_space():
    assert common.normalize_space("  a \n\t b  ") == "a b"
    assert common.normalize_space(None) == ""
    assert common.normalize_space("") == ""


def test_read_bytes_ok_and_missing(tmp_path):
    path = tmp_path / "data.bin"
    path.write_bytes(b"abc")
    assert common.read_bytes(str(path)) == b"abc"
    assert common.read_bytes(str(tmp_path / "missing.bin")) == b""


# ---------------------------------------------------------------------------
# source_text / token_text
# ---------------------------------------------------------------------------
def _source_cursor(path, start, end):
    return _Obj(
        location=_Obj(file=_Obj(name=path)),
        extent=_Obj(start=_Obj(offset=start), end=_Obj(offset=end)),
    )


def test_source_text_filters_preprocessor_lines(tmp_path):
    path = tmp_path / "a.hpp"
    content = "int x;\n#define FOO 1\n   #include <x>\nint y;\n"
    path.write_text(content, encoding="utf-8")
    cursor = _source_cursor(str(path), 0, len(content))
    assert common.source_text(cursor) == "int x; int y;"


def test_source_text_uses_cache(tmp_path):
    path = tmp_path / "a.hpp"
    content = "int x;\n"
    path.write_text(content, encoding="utf-8")
    cache = {str(path): content.encode("utf-8")}
    cursor = _source_cursor(str(path), 0, len(content))
    assert common.source_text(cursor, cache) == "int x;"
    assert common.source_text(cursor, cache) == "int x;"


def test_source_text_cache_populated(tmp_path):
    path = tmp_path / "a.hpp"
    path.write_text("int x;\n", encoding="utf-8")
    cache = {}
    cursor = _source_cursor(str(path), 0, 7)
    assert common.source_text(cursor, cache) == "int x;"
    assert cache[str(path)] == b"int x;\n"


def test_source_text_bad_offsets_returns_empty():
    cursor = _Obj(location=_Raising(), extent=_Raising())
    assert common.source_text(cursor) == ""


def test_source_text_bad_offsets_with_cache():
    cursor = _Obj(location=_Raising(), extent=_Raising())
    assert common.source_text(cursor, {}) == ""


def test_source_text_invalid_utf8_replaced(tmp_path):
    path = tmp_path / "a.hpp"
    path.write_bytes(b"int \xff x;\n")
    cursor = _source_cursor(str(path), 0, 8)
    assert common.source_text(cursor) == "int \ufffd x;"


def test_token_text_success_and_failure():
    cursor = _Obj(get_tokens=lambda: [_Obj(spelling="int"), _Obj(spelling="x")])
    assert common.token_text(cursor) == "int x"
    assert common.token_text(_Raising()) == ""


# ---------------------------------------------------------------------------
# 模板 / enable_if 解析
# ---------------------------------------------------------------------------
def test_find_balanced_found_and_missing():
    assert common._find_balanced("a<b>", 1) == ("b", 4)
    assert common._find_balanced("a<b>", 5) == ("", -1)
    assert common._find_balanced("a[b]", 1, "[", "]") == ("b", 4)


def test_template_params_variants():
    assert common.template_params(
        "template <typename T, typename = int> void f(T)") == \
        "typename T, typename = int"
    assert common.template_params("void f(int)") == ""
    assert common.template_params(None) == ""
    # 只有 template< 没有闭合
    assert common.template_params("template <typename T") == ""


def test_enable_if_constraints_variants():
    text = ("template <class T> typename enable_if<is_integral<T>::value, "
            "T>::type f(T)")
    assert common.enable_if_constraints(text) == [
        "is_integral<T>::value, T"]
    # enable_if 后面不是 < -> 跳过
    assert common.enable_if_constraints("int enable_if_value;") == []
    # enable_if 位于串尾（pos >= len）
    assert common.enable_if_constraints("void enable_if") == []
    # 空尖括号不记录
    assert common.enable_if_constraints("enable_if<> f()") == []
    # 多个条件
    assert common.enable_if_constraints(
        "enable_if<a>::type enable_if<b>::type") == ["a", "b"]
    # enable_if 与 < 之间有空白
    assert common.enable_if_constraints("enable_if \n <a>") == ["a"]
    assert common.enable_if_constraints(None) == []


def test_constraint_key():
    assert common.constraint_key("enable_if<a>::type") == "a"
    assert common.constraint_key("void f()") == ""


def test_split_top_level_variants():
    assert common.split_top_level("int, pair<int, int>, double") == [
        "int", "pair<int, int>", "double"]
    assert common.split_top_level("") == []
    assert common.split_top_level(None) == []
    assert common.split_top_level("a; b; c", ";") == ["a", "b", "c"]
    # 尾部分隔符 -> tail 为空
    assert common.split_top_level("a,") == ["a"]
    # 括号深度归零（包含右括号多于左括号）
    assert common.split_top_level("a),b") == ["a)", "b"]
    # 多种括号
    assert common.split_top_level("[a, b], {c}") == ["[a, b]", "{c}"]


def test_qualified_name():
    assert common.qualified_name(["a", "b"], "c") == "a::b::c"
    assert common.qualified_name([], "c") == "c"
    assert common.qualified_name([""], "c") == "c"


# ---------------------------------------------------------------------------
# 名字过滤
# ---------------------------------------------------------------------------
def test_allow_name():
    config = {"allow_qualified_names": ["std::placeholders::_*"]}
    assert common.allow_name(config, "reference", "std::placeholders::_1")
    assert not common.allow_name(config, "reference", "std::vector")
    assert not common.allow_name({}, "reference", "anything")


@pytest.mark.parametrize("name, expected", [
    ("", True),
    ("_private", True),
    ("(anonymous)", True),
    ("foo", False),
    ("anonymous_union", True),
    ("unnamed", True),
    ("operator new at line 3", True),
    ("cxx14::vector", False),
])
def test_skip_symbol_name(name, expected):
    assert common.skip_symbol_name(name) is expected


def test_skip_parts_defaults():
    assert common.skip_parts([], {}) is False
    assert common.skip_parts(["vector"], {}) is False
    assert common.skip_parts(["detail"], {}) is True
    assert common.skip_parts(["_impl"], {}) is True
    assert common.skip_parts(["__impl"], {}) is True
    assert common.skip_parts([""], {}) is True
    assert common.skip_parts(["anonymous"], {}) is True
    assert common.skip_parts(["unnamed"], {}) is True


def test_skip_parts_custom_filters():
    filters = {"skip_segment_prefixes": ["internal"], "skip_segments": ["impl"]}
    assert common.skip_parts(["internal_x"], filters) is True
    assert common.skip_parts(["impl"], filters) is True
    assert common.skip_parts(["detail"], filters) is False
    assert common.skip_parts(["_x"], filters) is False


def test_matches_any():
    assert common.matches_any("INT8_MAX", ["^INT.*_MAX$"])
    assert not common.matches_any("INT8_MAX", ["^UINT"])
    # 非法正则 -> 退回 fnmatch
    assert common.matches_any("literal[", ["literal["])
    assert not common.matches_any("other", ["literal["])


def test_macro_excluded():
    config = {"macro_exclude": ["^_GLIBCXX_"]}
    assert common.macro_excluded("_GLIBCXX_VECTOR", config)
    assert not common.macro_excluded("CXX14_VERSION", config)
    assert not common.macro_excluded("anything", {})


# ---------------------------------------------------------------------------
# CSV / JSONL
# ---------------------------------------------------------------------------
def test_csv_cell_types():
    assert common.csv_cell(None) == ""
    assert common.csv_cell(True) == "1"
    assert common.csv_cell(False) == "0"
    assert common.csv_cell(["a", "b"]) == "a; b"
    assert common.csv_cell(("a", "b")) == "a; b"
    assert common.csv_cell({"b": 1, "a": 2}) == '{"a": 2, "b": 1}'
    assert common.csv_cell(42) == "42"
    assert common.csv_cell("text") == "text"


def test_write_csv_roundtrip(tmp_path):
    rows = [{"surface": "target", "module": "algorithm", "name": "f",
             "params": ["int"], "virtual": True, "default_args": {"a": 1}}]
    path = tmp_path / "out" / "surface.csv"
    common.write_csv(str(path), rows)
    lines = path.read_text(encoding="utf-8").splitlines()
    assert lines[0] == ",".join(common.COLUMNS)
    assert lines[1].startswith("target,algorithm,,,f,")
    assert "1" in lines[1].split(",")  # virtual=True -> 1
    # 自定义列
    custom = tmp_path / "custom.csv"
    common.write_csv(str(custom), [{"name": "x"}], columns=["name"])
    assert custom.read_text(encoding="utf-8") == "name\nx\n"


def test_write_csv_without_parent(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    common.write_csv("plain.csv", [{"name": "x"}])
    assert (tmp_path / "plain.csv").is_file()


def test_write_jsonl(tmp_path):
    rows = [{"name": "a"}, {"name": "b"}]
    path = tmp_path / "data" / "surface.jsonl"
    common.write_jsonl(str(path), rows)
    assert path.read_text(encoding="utf-8").splitlines() == [
        '{"name": "a"}', '{"name": "b"}']


def test_write_jsonl_without_parent(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    common.write_jsonl("plain.jsonl", [{"name": "x"}])
    assert (tmp_path / "plain.jsonl").is_file()


# ---------------------------------------------------------------------------
# base_row / sort_key
# ---------------------------------------------------------------------------
def test_base_row_defaults():
    row = common.base_row("target", "algorithm")
    assert row["surface"] == "target"
    assert row["module"] == "algorithm"
    assert row["modules"] == ["algorithm"]
    assert row["access"] == "public"
    assert row["visibility"] == "public"
    assert row["params"] == []
    assert row["default_args"] == {}
    assert row["redeclarations"] == 0
    # 无模块 -> modules 为空
    empty = common.base_row("reference", "")
    assert empty["module"] == ""
    assert empty["modules"] == []


def test_sort_key_orders_rows():
    first = common.sort_key({"surface": "reference", "module": "atomic",
                             "kind": "function", "qualname": "a"})
    second = common.sort_key({"surface": "reference", "module": "chrono",
                              "kind": "function", "qualname": "a"})
    assert first < second
    # 缺字段时使用默认值
    assert common.sort_key({}) == ("", "", "", "", "", "", 0)
