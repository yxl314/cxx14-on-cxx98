# -*- coding: utf-8 -*-
"""tools/api_surface_lib/render.py 单元测试。

用合成 rows 覆盖 Markdown 转义/签名/约束渲染、按模块分表、
摘要统计与父目录创建。
"""

from __future__ import print_function

import os

from api_surface_lib import common, render


def _row(module="algorithm", **kwargs):
    row = common.base_row("target", module) if module is not None else \
        common.base_row("target", "")
    if module is None:
        row.pop("module")
    row.update(kwargs)
    return row


# ---------------------------------------------------------------------------
# 单行渲染
# ---------------------------------------------------------------------------
def test_md_cell_escapes_and_truncates():
    assert render._md_cell("a|b") == "a\\|b"
    assert render._md_cell("a\nb") == "a b"
    assert render._md_cell("  a   b  ") == "a b"
    assert render._md_cell(None) == ""
    assert render._md_cell(["a", "b"]) == "a; b"
    long_text = "x" * 300
    rendered = render._md_cell(long_text)
    assert len(rendered) == 180
    assert rendered.endswith("…")
    assert render._md_cell("short", limit=3) == "sh…"


def test_source():
    assert render._source({"source_file": "a.hpp", "line": 3}) == "a.hpp:3"
    assert render._source({"source_file": "", "line": 3}) == ""
    assert render._source({}) == ""


def test_signature_macro_and_plain():
    assert render._signature({"kind": "macro", "macro_params": "x",
                              "macro_value": "((x)+1)"}) == "(x) ((x)+1)"
    assert render._signature({"kind": "macro", "macro_params": "",
                              "macro_value": "1"}) == " 1"
    assert render._signature({"kind": "function",
                              "signature": "void f(int)"}) == "void f(int)"


def test_constraints_variants():
    assert render._constraints({
        "template_params": "typename T",
        "constraints": ["is_integral<T>::value"],
        "default_args": {"b": "2", "a": "1"},
    }) == "template<typename T>; enable_if<is_integral<T>::value>; " \
         "defaults=a=1,b=2"
    assert render._constraints({
        "template_params": "",
        "constraints": [],
        "default_args": {},
    }) == ""
    assert render._constraints({}) == ""


# ---------------------------------------------------------------------------
# Markdown 分模块表
# ---------------------------------------------------------------------------
def test_write_markdown(tmp_path):
    rows = [
        _row("algorithm", kind="function", name="f", qualname="cxx14::f",
             signature="void f(int)", include_headers=["algorithm"],
             source_file="include/cxx14/algorithm/algorithm.hpp", line=3,
             template_params="typename T", constraints=["cond"],
             default_args={"x": "1"}, virtual=True, pure=True),
        _row("atomic", kind="class", name="A", qualname="cxx14::A"),
        _row(None, kind="macro", name="M", qualname="M", macro_params="",
             macro_value="1"),
    ]
    out_dir = tmp_path / "out"
    base = render.write_markdown("target", rows, str(out_dir))
    assert base == os.path.join(str(out_dir), "target")
    algorithm_md = (out_dir / "target" / "algorithm.md").read_text(
        encoding="utf-8")
    assert "# target 公开面：algorithm" in algorithm_md
    assert "| function | cxx14::f | void f(int) | template<typename T>; " \
           "enable_if<cond>; defaults=x=1 | virtual, pure | algorithm | " \
           "include/cxx14/algorithm/algorithm.hpp:3 |" in algorithm_md
    atomic_md = (out_dir / "target" / "atomic.md").read_text(encoding="utf-8")
    assert "cxx14::A" in atomic_md
    unmapped_md = (out_dir / "target" / "unmapped.md").read_text(
        encoding="utf-8")
    assert "| macro | M | 1 |" in unmapped_md


def test_write_markdown_empty(tmp_path):
    base = render.write_markdown("reference", [], str(tmp_path))
    assert os.path.isdir(base)
    assert os.listdir(base) == []


# ---------------------------------------------------------------------------
# 摘要
# ---------------------------------------------------------------------------
def test_surface_counts():
    rows = [
        {"module": "algorithm", "kind": "function"},
        {"module": "algorithm", "kind": "macro"},
        {"kind": "class"},
        {"module": "", "kind": ""},
    ]
    modules, kinds, macros = render._surface_counts(rows)
    assert modules == {"algorithm": 2, "unmapped": 2}
    assert kinds == {"function": 1, "macro": 1, "class": 1, "": 1}
    assert macros == 1


def test_write_summary(tmp_path):
    path = tmp_path / "docs" / "summary.md"
    surfaces = {
        "reference": [{"module": "algorithm", "kind": "function"}],
        "target": [{"module": "atomic", "kind": "macro"},
                   {"kind": "class"}],
    }
    render.write_summary(str(path), surfaces, {"target": 3})
    text = path.read_text(encoding="utf-8")
    assert "# API 公开面抽取摘要" in text
    assert "## reference" in text
    assert "## target" in text
    assert "- 行数：2" in text
    assert "- 宏：1" in text
    assert "- unmapped（已从表过滤）：3" in text
    assert "| algorithm | 1 |" in text
    assert "| macro | 1 |" in text


def test_write_summary_default_unmapped(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    render.write_summary("summary.md", {"target": [{"module": "atomic",
                                                    "kind": "function"}]})
    text = (tmp_path / "summary.md").read_text(encoding="utf-8")
    assert "- unmapped（已从表过滤）：0" in text


def test_write_summary_empty_surfaces(tmp_path):
    path = tmp_path / "nested" / "summary.md"
    render.write_summary(str(path), {})
    assert path.read_text(encoding="utf-8").strip() == \
        "# API 公开面抽取摘要\n\n> 由 `tools/api_surface.py` 生成；" \
        "完整数据见各 surface 的 CSV/JSONL。"
