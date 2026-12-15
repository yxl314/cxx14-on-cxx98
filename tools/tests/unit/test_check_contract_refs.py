# -*- coding: utf-8 -*-
"""Unit/integration tests for tools/check_contract_refs.py.

Synthetic contract docs / test TUs live under ``tmp_path`` only.  CLI tests use
subprocess; every branch-bearing helper is exercised directly with hand-built
markdown tables so the checks are deterministic and independent of the real
repository's contract state.
"""
from __future__ import print_function

import json
import os
import runpy
import subprocess
import sys

import pytest

import check_contract_refs as ccr


# ---------------------------------------------------------------------------
# synthetic repo helpers
# ---------------------------------------------------------------------------
CLEAN_CONTRACT = """\
# demo 模块测试契约

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | demo |

## 1. 接口契约表

### 1.1 主接口（A 类）

| # | 接口签名 | 类 | 标准条款 | 测试用例 |
|---|---|---|---|---|
| A1 | `demo::f()` | A | [demo] | `demo_test.cpp:TEST(Demo, F)` |
| A2 | `demo::g()` | B | [demo] | `demo_test.cpp:TEST(Demo, G)` |

### 1.2 B 类边界

| # | 契约点 | 类 | 边界说明 |
|---|---|---|---|
| B1 | 边界一 | B | 宿主 ABI 决定 |
| B2 | 边界二 | B | 实现定义 |

### 1.3 C/D 类（不提供）

| # | 接口 | 类 | 判定依据 |
|---|---|---|---|
| C1 | `demo::removed()` | C | 标准未提供 |
| D1 | `demo::deprecated()` | D | 已移除 |

## 2. oracle 双标准差分清单

| # | 组 | 用例 |
|---|---|---|
| 1 | 关系不变量 | `x` |
"""

CLEAN_TEST = """\
#include <gtest/gtest.h>

// CONTRACT: demo:A1
TEST(Demo, F) { EXPECT_EQ(2, 1 + 1); }

// CONTRACT: demo:A2
TEST(Demo, G) { EXPECT_EQ(3, 1 + 2); }

// CONTRACT: demo:B1
TEST(Demo, Boundary) { EXPECT_EQ(4, 2 + 2); }
"""


def write_file(path, text):
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as fp:
        fp.write(text)


def build_repo(tmp_path, contract=CLEAN_CONTRACT, unit_test=CLEAN_TEST,
               integration_test=None, extra_docs=None, extra_files=None,
               name="repo"):
    """Create a repo-shaped synthetic tree under ``tmp_path``.

    ``cmake/`` is mandatory: resolve_repo() only treats a directory as the repo
    root (instead of its parent) when the marker dir exists.
    """
    root = tmp_path / name
    os.makedirs(str(root / "cmake"), exist_ok=True)
    os.makedirs(str(root / "include" / "cxx14"), exist_ok=True)
    if contract is not None:
        write_file(str(root / "docs" / "test-contract" / "demo.md"), contract)
    if unit_test is not None:
        write_file(str(root / "tests" / "unit" / "demo" / "demo_test.cpp"),
                   unit_test)
    if integration_test is not None:
        write_file(str(root / "tests" / "integration" / "demo_flow_test.cpp"),
                   integration_test)
    for rel, text in (extra_docs or {}).items():
        write_file(str(root / "docs" / "test-contract" / rel), text)
    for rel, text in (extra_files or {}).items():
        write_file(str(root / rel), text)
    return str(root)


# ---------------------------------------------------------------------------
# small helper functions
# ---------------------------------------------------------------------------
def test_natural_key_orders_numerically():
    rows = ["A10", "A2", "A1", "10", "2"]
    assert sorted(rows, key=ccr._natural_key) == ["2", "10", "A1", "A2", "A10"]
    # fallback branch: identifier not matching <letters><digits>
    assert ccr._natural_key("weird!") == (1, "weird!", 0, "weird!")


def test_section_one_missing():
    assert ccr._section_one(["# title", "## other", "text"]) is None


def test_section_one_stops_at_section_two():
    lines = ["# t", "## 1. 接口契约表", "| # |", "## 2. oracle", "after"]
    assert ccr._section_one(lines) == ["| # |"]


def test_section_one_stops_at_generic_h2():
    lines = ["## §1 契约", "a", "### 1.1 sub", "## Appendix", "b"]
    assert ccr._section_one(lines) == ["a", "### 1.1 sub"]


def test_section_one_to_eof():
    lines = ["## 1 接口契约表", "a", "b"]
    assert ccr._section_one(lines) == ["a", "b"]


def test_section_one_does_not_match_section_ten():
    lines = ["## 10. other", "## 1. real", "row"]
    assert ccr._section_one(lines) == ["row"]


def test_tables_with_heading_groups_and_context():
    section = [
        "intro text",
        "### 1.1 A 类",
        "| # | a |",
        "| A1 | b |",
        "",
        "text between",
        "### 1.2 B 类",
        "| # | c |",
    ]
    tables = ccr._tables_with_heading(section)
    assert [ctx for ctx, _rows in tables] == ["### 1.1 A 类", "### 1.2 B 类"]
    assert tables[0][1] == ["| # | a |", "| A1 | b |"]


def test_parse_class_tolerates_markdown_decoration():
    assert ccr._parse_class("**B**") == "B"
    assert ccr._parse_class("A（B 边界）") == "A"
    assert ccr._parse_class("B/C") == "B"
    assert ccr._parse_class("C（拒绝）") == "C"
    assert ccr._parse_class("") == ""
    assert ccr._parse_class("no class") == ""


def test_heading_class_variants():
    assert ccr._heading_class("### 1.3 C/D 类") == "C"
    assert ccr._heading_class("### 1.2 B 类边界") == "B"
    assert ccr._heading_class("### 1.1 主接口（A 类）") == "A"
    assert ccr._heading_class("### 1.9 其它") == ""


def test_class_column_variants():
    assert ccr._class_column(["#", "接口", "类"]) == 2
    assert ccr._class_column(["#", "接口", "分类"]) == 2
    assert ccr._class_column(["#", "接口", "判定"]) == 2
    assert ccr._class_column(["#", "接口", "A/B/C/D"]) == 2
    assert ccr._class_column(["#", "接口", "说明"]) is None


def test_table_meta_variants():
    assert ccr._table_meta("", []) is None
    assert ccr._table_meta("", ["| # |"]) is None
    assert ccr._table_meta("", ["| 项 | 内容 |", "|---|---|"]) is None
    assert ccr._table_meta("", ["| 编号 | 接口 | 类 |"]) == (2, False, "")
    assert ccr._table_meta("", ["| # | 契约点 | 类 |"]) == (2, True, "")
    assert ccr._table_meta("### 1.1 A 类",
                          ["| # | 接口 | 说明 |"]) == (None, False, "A")
    assert ccr._table_meta(
        "### 1.8 非标准内部/兼容设施（公开头内，非 C++14 面）",
        ["| # | 接口 | 类型 | 说明 | 测试 |"]) == (None, True, "")
    meta = (None, True, "")
    assert ccr._row_entry(["A27", "spinlock", "兼容设施", "x", "y"],
                          meta) == ("A27", {"class": "A", "required": False,
                                            "boundary": True})


def test_row_class_precedence():
    meta = (1, False, "")
    assert ccr._row_class(["A1", "**B**"], meta) == "B"
    # class column out of range -> heading class
    assert ccr._row_class(["A1"], (5, False, "A")) == "A"
    # no class column / no heading -> row id prefix
    assert ccr._row_class(["B-"], (None, False, "")) == "B"
    assert ccr._row_class(["x", "y"], (None, False, "")) == ""
    assert ccr._row_class(["B3"], (None, False, "")) == "B"
    assert ccr._row_class(["A10"], (None, False, "")) == "A"


def test_row_entry_variants():
    boundary_meta = (2, True, "")
    normal_meta = (2, False, "")
    assert ccr._row_entry([], normal_meta) is None
    assert ccr._row_entry(["-", "-", "-"], normal_meta) is None
    assert ccr._row_entry(["abc"], normal_meta) is None
    assert ccr._row_entry(["A1", "", ""], normal_meta) == (
        "A1", {"class": "A", "required": True, "boundary": False})
    assert ccr._row_entry(["B1", "x", "B"], boundary_meta) == (
        "B1", {"class": "B", "required": False, "boundary": True})
    assert ccr._row_entry(["A1", "x", "A"], normal_meta) == (
        "A1", {"class": "A", "required": True, "boundary": False})
    # valid row id but no class column/heading/prefix -> cannot determine class
    assert ccr._row_entry(["1", "x", ""], normal_meta) is None


def test_merge_entry_takes_stricter_union():
    rows = {}
    ccr._merge_entry(rows, "A1", {"class": "A", "required": True,
                                  "boundary": False})
    ccr._merge_entry(rows, "A1", {"class": "B", "required": False,
                                  "boundary": True})
    assert rows["A1"]["required"] is True
    assert rows["A1"]["boundary"] is False


def test_parse_table_with_and_without_meta():
    rows, meta = ccr._parse_table(
        "", ["| 项 | 内容 |", "|---|---|"], None)
    assert rows == {} and meta is None

    rows, meta = ccr._parse_table(
        "", ["| # | 接口 | 类 |", "|---|---|---|", "| A1 | f | A |"], None)
    assert rows["A1"]["required"] is True
    assert meta == (2, False, "")

    rows, meta2 = ccr._parse_table(
        "", ["| A2 | g | A |"], meta)
    assert rows["A2"]["required"] is True
    assert meta2 is meta

    assert ccr._parse_table("", [], None) == ({}, None)
    assert ccr._parse_table("", [], meta) == ({}, meta)


def test_is_table_start_variants():
    assert ccr._is_table_start("", [], None) is False
    assert ccr._is_table_start("", ["| # | 接口 |"], None) is True
    assert ccr._is_table_start("", ["| 编号 | 接口 |"], None) is True
    meta = (2, False, "")
    assert ccr._is_table_start("", ["| A2 | x | A |"], meta) is True
    assert ccr._is_table_start("", ["| 项 | x |"], meta) is False
    assert ccr._is_table_start("", ["| A2 | x | A |"], None) is False


# ---------------------------------------------------------------------------
# parse_contract(): rich synthetic contract document
# ---------------------------------------------------------------------------
RICH_CONTRACT = """\
# rich 契约

## 0. 概览

| 项 | 内容 |
|---|---|
| 模块 | rich |

## 1. 接口契约表

### 1.1 主接口（A 类，无类列）

| # | 接口签名 | 说明 |
|---|---|---|
| A10 | f10 | x |
| A2 | f2 | x |
| A1 | f1 | x |

### 1.2 B 类边界

| # | 契约点 | 类 | 边界说明 |
|---|---|---|---|
| B1 | e1 | B | x |
| A10 | dup | B | x |

同一小节的无表头续接表：

| B2 | e2 | B | y |

### 1.3 C/D 类

| # | 接口 | 类 | 标准 |
|---|---|---|---|
| C1 | c1 | C | x |
| D1 | d1 | D | x |

### 1.4 类列缺省（无标题类，无法判定 → 跳过）

| # | 接口签名 | 说明 |
|---|---|---|
| B3 | e3 | x |
| C2 | c2 | x |

### 1.4b B 类（类列缺省）

| # | 接口签名 | 说明 |
|---|---|---|
| B4 | e4 | x |

### 1.5 A/B/C/D 列

| # | 接口 | A/B/C/D |
|---|---|---|
| A3 | f3 | A |
| D2 | d2 | D |

### 1.6 编号表头

| 编号 | 接口 | 类 |
|---|---|---|
| A6 | f | A |

### 1.7 无表头且无前表（应被跳过）

| A5 | f5 | x |

### 1.8 单列表格（不构成 # 契约表）

| # |
|---|
| A9 |

## 2. 其它

| # | 说明 |
|---|---|
| 1 | x |
"""


def test_parse_contract_rich(tmp_path):
    path = str(tmp_path / "rich.md")
    write_file(path, RICH_CONTRACT)
    info = ccr.parse_contract(path)
    assert info["error"] == ""
    rows = info["rows"]
    assert set(rows) == {"A1", "A2", "A10", "B1", "B2", "C1", "D1",
                         "B3", "C2", "B4", "A3", "D2", "A6"}
    # heading class fallback for the class-column-less A 类 table
    assert rows["A1"]["class"] == "A"
    assert rows["A1"]["required"] is True
    # boundary table: not required but documented
    assert rows["B1"]["boundary"] is True
    assert rows["B1"]["required"] is False
    # duplicate identifier merged with the stricter口径
    assert rows["A10"]["required"] is True
    assert rows["A10"]["boundary"] is False
    # C/D rows parse but are not required
    assert rows["C1"]["required"] is False
    assert rows["D1"]["required"] is False
    # rows without class column/heading class fall back to the row-id prefix
    assert rows["B3"]["class"] == "B" and rows["B3"]["required"] is True
    assert rows["C2"]["class"] == "C" and rows["C2"]["required"] is False
    # heading class fallback for a class-column-less table
    assert rows["B4"]["class"] == "B"
    assert rows["B4"]["required"] is True
    # A/B/C/D column
    assert rows["A3"]["class"] == "A"
    assert rows["D2"]["class"] == "D"
    # 编号 header is accepted
    assert rows["A6"]["class"] == "A"
    # table without # header under a fresh heading is skipped
    assert "A5" not in rows
    # single-column table starts with "#" but fails the >=2-column check
    assert "A9" not in rows


def test_parse_contract_missing_section(tmp_path):
    path = str(tmp_path / "none.md")
    write_file(path, "# title\n\n## 0. 概览\n\n| 项 | 内容 |\n|---|---|\n")
    info = ccr.parse_contract(path)
    assert info["rows"] == {}
    assert "找不到" in info["error"]


def test_parse_contract_section_without_tables(tmp_path):
    path = str(tmp_path / "empty.md")
    write_file(path, "# t\n\n## 1. 接口契约表\n\n只有文字，没有表格。\n")
    info = ccr.parse_contract(path)
    assert info == {"rows": {}, "error": ""}


# ---------------------------------------------------------------------------
# contract collection / selection
# ---------------------------------------------------------------------------
def test_collect_contracts_missing_dir(tmp_path):
    assert ccr.collect_contracts(str(tmp_path / "nowhere")) is None


def test_collect_contracts_filters_and_sorts(tmp_path):
    root = str(tmp_path / "repo")
    docs = os.path.join(root, "docs", "test-contract")
    write_file(os.path.join(docs, "demo.md"), CLEAN_CONTRACT)
    write_file(os.path.join(docs, "demo-extra.md"), CLEAN_CONTRACT)
    write_file(os.path.join(docs, "README.md"), "readme\n")
    write_file(os.path.join(docs, "_TEMPLATE.md"), "template\n")
    write_file(os.path.join(docs, "notes.txt"), "txt\n")
    contracts = ccr.collect_contracts(root)
    # plain sorted() order: "demo-extra.md" < "demo.md"
    assert [c["stem"] for c in contracts] == ["demo-extra", "demo"]
    by_stem = dict((c["stem"], c) for c in contracts)
    assert by_stem["demo"]["path"] == os.path.join(docs, "demo.md")
    assert by_stem["demo"]["rel"] == "docs/test-contract/demo.md"


def test_select_contracts_variants():
    contracts = [{"stem": "demo", "path": "d", "rel": "d"},
                 {"stem": "demo-extra", "path": "e", "rel": "e"},
                 {"stem": "container-assoc", "path": "c", "rel": "c"}]
    picked, err = ccr.select_contracts(contracts, None)
    assert [c["stem"] for c in picked] == ["demo", "demo-extra",
                                           "container-assoc"]
    assert err == ""
    # exact stem wins over prefix match
    picked, err = ccr.select_contracts(contracts, "demo")
    assert [c["stem"] for c in picked] == ["demo"] and err == ""
    # prefix pack match
    picked, err = ccr.select_contracts(contracts, "container")
    assert [c["stem"] for c in picked] == ["container-assoc"] and err == ""
    # unknown module
    picked, err = ccr.select_contracts(contracts, "nosuch")
    assert picked == []
    assert "未知模块" in err and "demo, demo-extra, container-assoc" in err


# ---------------------------------------------------------------------------
# marker scanning
# ---------------------------------------------------------------------------
def test_scan_marker_file_markers_malformed_and_test_detection(tmp_path):
    root = str(tmp_path / "repo")
    path = os.path.join(root, "tests", "unit", "demo", "demo_test.cpp")
    write_file(path,
               "// CONTRACT: demo:A1\n"
               "//CONTRACT:container-assoc:B2 -- note\n"
               "// CONTRACT: demo\n"
               "// 上方用 CONTRACT: 说明\n"
               "TEST(Demo, F) {}\n")
    markers, malformed, has_test = ccr._scan_marker_file(path, root)
    assert [(m["stem"], m["row"]) for m in markers] == [
        ("demo", "A1"), ("container-assoc", "B2")]
    assert markers[0]["rel"] == "tests/unit/demo/demo_test.cpp"
    assert markers[0]["line"] == 1
    assert len(malformed) == 1 and "CONTRACT: demo" in malformed[0]
    assert has_test is True


def test_scan_marker_file_without_test(tmp_path):
    root = str(tmp_path / "repo")
    path = os.path.join(root, "tests", "unit", "demo", "aux.hpp")
    write_file(path, "// CONTRACT: demo:A1\nint aux = 0;\n")
    markers, malformed, has_test = ccr._scan_marker_file(path, root)
    assert len(markers) == 1 and malformed == [] and has_test is False


def test_scan_markers_filters_by_stem(tmp_path):
    root = build_repo(
        tmp_path,
        extra_files={
            "tests/integration/extra_test.cpp":
                "// CONTRACT: other:A1\nTEST(Other, X) {}\n",
        })
    markers, malformed, marker_files = ccr.scan_markers(
        root, ccr.resolve_repo(root, ccr.PROF.package), {"demo"})
    assert all(m["stem"] == "demo" for m in markers)
    assert len(markers) == 3
    assert "tests/unit/demo/demo_test.cpp" in marker_files
    assert marker_files["tests/unit/demo/demo_test.cpp"] == {
        "count": 3, "has_test": True}
    assert malformed == []


def test_scan_markers_no_test_dirs(tmp_path):
    root = build_repo(tmp_path, unit_test=None)
    layout = ccr.resolve_repo(root, ccr.PROF.package)
    markers, malformed, marker_files = ccr.scan_markers(root, layout, None)
    assert markers == [] and malformed == [] and marker_files == {}


# ---------------------------------------------------------------------------
# verdict helpers
# ---------------------------------------------------------------------------
def test_m_cover():
    markers = [{"stem": "demo", "row": "A1"}]
    assert ccr.m_cover("demo", "A1", markers) is True
    assert ccr.m_cover("demo", "A2", markers) is False


def test_ghost_markers_variants():
    parsed = {"demo": {"A1": {"class": "A"}, "B1": {"class": "B"},
                       "C1": {"class": "C"}}}
    markers = [
        {"rel": "f", "line": 1, "stem": "nosuch", "row": "A1"},
        {"rel": "f", "line": 2, "stem": "demo", "row": "A99"},
        {"rel": "f", "line": 3, "stem": "demo", "row": "C1"},
    ]
    ghosts = ccr._ghost_markers(parsed, markers)
    assert len(ghosts) == 3
    assert "契约文件 'nosuch' 不存在" in ghosts[0]
    assert "行号不存在" in ghosts[1]
    assert "标记只能指向 A/B 行" in ghosts[2]


def test_testless_files():
    files = {
        "a.cpp": {"count": 1, "has_test": False},
        "b.cpp": {"count": 0, "has_test": False},
        "c.cpp": {"count": 2, "has_test": True},
    }
    bad = ccr._testless_files(files)
    assert len(bad) == 1 and "a.cpp" in bad[0]


def test_coverage_rows():
    selected = [{"stem": "demo", "rel": "docs/test-contract/demo.md"}]
    parsed = {"demo": {
        "A1": {"class": "A", "required": True, "boundary": False},
        "A10": {"class": "A", "required": True, "boundary": False},
        "B1": {"class": "B", "required": False, "boundary": True},
        "B3": {"class": "B", "required": True, "boundary": False},
        "C1": {"class": "C", "required": False, "boundary": False},
    }}
    markers = [{"stem": "demo", "row": "A1"},
               {"stem": "demo", "row": "B1"}]
    coverage = ccr._coverage_rows(selected, parsed, markers)
    assert coverage[0]["stem"] == "demo"
    assert coverage[0]["ab_rows"] == 5
    assert coverage[0]["required"] == ["A1", "A10", "B3"]
    assert coverage[0]["covered"] == ["A1"]
    assert coverage[0]["uncovered"] == ["A10", "B3"]
    assert coverage[0]["boundary_rows"] == ["B1"]


# ---------------------------------------------------------------------------
# evaluate()
# ---------------------------------------------------------------------------
def test_evaluate_clean_passes(tmp_path):
    root = build_repo(tmp_path)
    payload = ccr.evaluate(root)
    assert payload["ok"] is True
    assert payload["exit"] == ccr.EXIT_OK
    assert payload["repo"] == root
    assert payload["module"] == ""
    assert payload["markers"] == 3
    assert payload["marker_files"] == 1
    assert payload["ghosts"] == [] and payload["malformed"] == []
    assert payload["testless"] == []
    assert payload["parse_errors"] == []
    cov = payload["contracts"][0]
    assert cov["required"] == ["A1", "A2"]
    assert cov["covered"] == ["A1", "A2"]
    assert cov["uncovered"] == []
    assert cov["boundary_rows"] == ["B1", "B2"]


def test_evaluate_module_filter(tmp_path):
    root = build_repo(tmp_path)
    payload = ccr.evaluate(root, "demo")
    assert payload["ok"] is True
    assert payload["module"] == "demo"
    assert len(payload["contracts"]) == 1


def test_evaluate_unknown_module(tmp_path):
    root = build_repo(tmp_path)
    payload = ccr.evaluate(root, "nosuch")
    assert "env_error" in payload and "未知模块" in payload["env_error"]


def test_evaluate_missing_contract_dir(tmp_path):
    root = build_repo(tmp_path, contract=None)
    payload = ccr.evaluate(root)
    assert "env_error" in payload
    assert "找不到契约目录" in payload["env_error"]


def test_evaluate_parse_error(tmp_path):
    root = build_repo(tmp_path, extra_docs={"broken.md": "# broken\n\nno §1\n"})
    payload = ccr.evaluate(root)
    assert payload["ok"] is False
    assert payload["exit"] == ccr.EXIT_FAIL
    assert len(payload["parse_errors"]) == 1
    assert "broken.md" in payload["parse_errors"][0]


def test_evaluate_uncovered_row_fails(tmp_path):
    root = build_repo(
        tmp_path,
        unit_test=CLEAN_TEST.replace("// CONTRACT: demo:A2\n", ""))
    payload = ccr.evaluate(root)
    assert payload["ok"] is False
    assert payload["contracts"][0]["uncovered"] == ["A2"]


@pytest.mark.parametrize("marker,expected", [
    ("// CONTRACT: demo:A99\n", "行号不存在"),
    ("// CONTRACT: demo:C1\n", "标记只能指向 A/B 行"),
    ("// CONTRACT: nosuch:A1\n", "不存在（幽灵标记）"),
])
def test_evaluate_ghost_markers_fail(tmp_path, marker, expected):
    root = build_repo(
        tmp_path,
        extra_files={"tests/unit/demo/ghost_test.cpp":
                     marker + "TEST(Demo, X) {}\n"})
    payload = ccr.evaluate(root)
    assert payload["ok"] is False
    assert any(expected in g for g in payload["ghosts"])


def test_evaluate_ghost_unknown_stem_under_module_filter(tmp_path):
    root = build_repo(
        tmp_path,
        extra_files={"tests/unit/demo/ghost_test.cpp":
                     "// CONTRACT: nosuch:A1\nTEST(Demo, X) {}\n"})
    payload = ccr.evaluate(root, "demo")
    assert payload["ok"] is False
    assert any("nosuch" in g for g in payload["ghosts"])


def test_evaluate_testless_marker_fails(tmp_path):
    root = build_repo(
        tmp_path,
        extra_files={"tests/unit/demo/aux_tu.cpp":
                     "// CONTRACT: demo:A1\nint aux = 0;\n"})
    payload = ccr.evaluate(root)
    assert payload["ok"] is False
    assert len(payload["testless"]) == 1


def test_evaluate_malformed_marker_fails(tmp_path):
    root = build_repo(
        tmp_path,
        extra_files={"tests/unit/demo/bad_test.cpp":
                     "// CONTRACT: demo\nTEST(Demo, M) {}\n"})
    payload = ccr.evaluate(root)
    assert payload["ok"] is False
    assert len(payload["malformed"]) == 1


# ---------------------------------------------------------------------------
# report()
# ---------------------------------------------------------------------------
def _pass_payload(root):
    payload = ccr.evaluate(root)
    assert payload["ok"] is True
    return payload


def _fail_payload():
    return {
        "repo": "/repo",
        "contract_dir": "docs/test-contract",
        "module": "",
        "contracts": [{
            "stem": "demo", "rel": "docs/test-contract/demo.md",
            "ab_rows": 3, "required": ["A1", "A2"],
            "covered": [], "uncovered": ["A1", "A2"],
            "boundary_rows": [],
        }],
        "parse_errors": ["broken.md：找不到 §1"],
        "markers": 0, "marker_files": 0,
        "ghosts": ["g:1: ghost"],
        "testless": ["t.cpp：no TEST"],
        "malformed": ["m.cpp:1: bad"],
        "ok": False, "exit": ccr.EXIT_FAIL,
    }


def test_report_pass(tmp_path, capsys):
    payload = _pass_payload(build_repo(tmp_path))
    assert ccr.report(payload) == ccr.EXIT_OK
    out = capsys.readouterr().out
    assert "契约覆盖对账" in out and "PASS" in out


def test_report_fail_prints_details(capsys):
    assert ccr.report(_fail_payload()) == ccr.EXIT_FAIL
    out = capsys.readouterr().out
    assert "未覆盖契约行" in out
    assert "契约文件解析失败" in out
    assert "幽灵标记" in out
    assert "标记落在无 TEST() 的文件上" in out
    assert "非法标记格式" in out


def test_report_env_error(capsys):
    assert ccr.report({"env_error": "找不到契约目录"}) == ccr.EXIT_USAGE
    assert "ERROR: 找不到契约目录" in capsys.readouterr().out


# ---------------------------------------------------------------------------
# selftest()
# ---------------------------------------------------------------------------
def test_selftest_passes(capsys):
    assert ccr.selftest() == ccr.EXIT_OK
    out = capsys.readouterr().out
    assert "SELFTEST PASS" in out


# ---------------------------------------------------------------------------
# main() (in-process, so coverage tracks the CLI branches)
# ---------------------------------------------------------------------------
def _main(monkeypatch, argv):
    monkeypatch.setattr(sys, "argv", ["check_contract_refs.py"] + argv)
    return ccr.main()


def test_main_json_pass(tmp_path, monkeypatch, capsys):
    root = build_repo(tmp_path)
    rc = _main(monkeypatch, ["--repo", root, "--json"])
    assert rc == ccr.EXIT_OK
    payload = json.loads(capsys.readouterr().out)
    assert payload["ok"] is True
    assert payload["module"] == ""


def test_main_json_fail_exit_code(tmp_path, monkeypatch, capsys):
    root = build_repo(
        tmp_path,
        unit_test=CLEAN_TEST.replace("// CONTRACT: demo:A2\n", ""))
    rc = _main(monkeypatch, ["--repo", root, "--json"])
    assert rc == ccr.EXIT_FAIL
    assert json.loads(capsys.readouterr().out)["ok"] is False


def test_main_json_env_error_defaults_to_fail(tmp_path, monkeypatch, capsys):
    root = build_repo(tmp_path)
    rc = _main(monkeypatch, ["--repo", root, "--module", "nosuch", "--json"])
    assert rc == ccr.EXIT_FAIL
    payload = json.loads(capsys.readouterr().out)
    assert "env_error" in payload


def test_main_text_pass(tmp_path, monkeypatch, capsys):
    root = build_repo(tmp_path)
    rc = _main(monkeypatch, ["--repo", root, "--module", "demo"])
    assert rc == ccr.EXIT_OK
    assert "PASS" in capsys.readouterr().out


def test_main_text_fail(tmp_path, monkeypatch, capsys):
    root = build_repo(
        tmp_path,
        unit_test=CLEAN_TEST.replace("// CONTRACT: demo:A2\n", ""))
    rc = _main(monkeypatch, ["--repo", root])
    assert rc == ccr.EXIT_FAIL
    assert "FAIL" in capsys.readouterr().out


def test_main_selftest(monkeypatch, capsys):
    assert _main(monkeypatch, ["--selftest"]) == ccr.EXIT_OK
    assert "SELFTEST PASS" in capsys.readouterr().out


def test_module_entrypoint_runs_as_main(repo_root, monkeypatch, capsys):
    """Cover ``if __name__ == "__main__"`` and the sys.path bootstrap."""
    script = os.path.join(repo_root, "tools", "check_contract_refs.py")
    tools_dir = os.path.dirname(script)
    monkeypatch.setattr(sys, "argv", [script, "--selftest"])
    saved = list(sys.path)
    sys.path[:] = [p for p in saved
                   if os.path.abspath(p or os.getcwd()) != tools_dir]
    try:
        with pytest.raises(SystemExit) as exc:
            runpy.run_path(script, run_name="__main__")
    finally:
        sys.path[:] = saved
    assert exc.value.code == ccr.EXIT_OK
    assert "SELFTEST PASS" in capsys.readouterr().out


# ---------------------------------------------------------------------------
# CLI integration (subprocess)
# ---------------------------------------------------------------------------
def _run_cli(repo_root, *args):
    return subprocess.run(
        [sys.executable, os.path.join(repo_root, "tools",
                                      "check_contract_refs.py")] + list(args),
        cwd=repo_root, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
        text=True, timeout=300)


def test_cli_json_integration(tmp_path, repo_root):
    root = build_repo(tmp_path)
    proc = _run_cli(repo_root, "--repo", root, "--json")
    assert proc.returncode == 0
    payload = json.loads(proc.stdout)
    assert payload["ok"] is True and payload["module"] == ""


def test_cli_module_integration(tmp_path, repo_root):
    root = build_repo(tmp_path)
    proc = _run_cli(repo_root, "--repo", root, "--module", "demo")
    assert proc.returncode == 0
    assert "PASS" in proc.stdout


def test_cli_fail_integration(tmp_path, repo_root):
    root = build_repo(
        tmp_path,
        unit_test=CLEAN_TEST.replace("// CONTRACT: demo:A2\n", ""))
    proc = _run_cli(repo_root, "--repo", root)
    assert proc.returncode == 1
    assert "未覆盖契约行" in proc.stdout
