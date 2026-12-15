# -*- coding: utf-8 -*-
"""tools/api_surface_lib/cxx98.py 单元测试：inherited/delta 判定与报告生成。

全部使用合成表格行，不依赖真实 GCC 头/差异产物；覆盖每条判定依据、
重载/模板/表示差异归一化、classification 对齐与 CLI 生成入口。
"""

from __future__ import print_function

import collections
import csv
import io
import os

import pytest

from api_surface_lib import common, cxx98


# ---------------------------------------------------------------------------
# 行构造 helper
# ---------------------------------------------------------------------------
def _diff(**over):
    row = {
        "diff_type": "reference_only", "module": "algorithm",
        "kind": "function", "qualname": "std::f",
        "ref_kind": "function", "ref_qualname": "std::f",
        "ref_signature": "void (int)", "ref_template_params": "",
        "ref_constraints": "", "ref_declaration": "void f(int)",
        "ref_source_file": "ref.hpp", "ref_line": "10",
        "tgt_declaration": "",
    }
    row.update(over)
    return row


def _class(**over):
    row = {
        "module": "algorithm", "diff_type": "reference_only",
        "kind": "function", "qualname": "std::f",
        "reference_declaration": "", "target_declaration": "",
        "class": "A", "action": "",
    }
    row.update(over)
    return row


def _cxx98(**over):
    row = {
        "kind": "function", "qualname": "std::f", "signature": "void (int)",
        "template_params": "", "constraints": "", "declaration": "void f(int)",
        "underlying_type": "", "source_file": "cxx98.hpp", "line": 3,
    }
    row.update(over)
    return row


def _annotate_one(diff_row, class_rows, cxx98_rows):
    return cxx98.annotate([diff_row], class_rows or [_class()], cxx98_rows)[0]


# ---------------------------------------------------------------------------
# 规范化和括号剥离
# ---------------------------------------------------------------------------
def test_norm_strips_representation():
    text = ("virtual _GLIBCXX14_CONSTEXPR bool f() const "
            "noexcept(noexcept(g())) throw() = default")
    assert cxx98._norm(text) == "bool f() const"


def test_strip_parens_nested_and_unbalanced():
    assert cxx98._strip_parens("a noexcept(f(g())) b", "noexcept") == "a   b"
    assert cxx98._strip_parens("keep noexcept(", "noexcept") == "keep noexcept("


def test_param_text_variants():
    assert cxx98._param_text("void f(int)") == "int"
    assert cxx98._param_text("void f(int, g(a))") == "int, g(a)"
    assert cxx98._param_text("no params") == ""
    assert cxx98._param_text("void f(int") == ""


# ---------------------------------------------------------------------------
# 判定依据：函数/构造/命名实体/macro
# ---------------------------------------------------------------------------
def test_signature_inherited():
    row = _annotate_one(_diff(), [_class()], [_cxx98()])
    assert row["inherited_or_delta"] == cxx98.INHERITED
    assert row["cxx98_basis"] == "signature"
    assert row["cxx98_qualname"] == "std::f"
    assert row["cxx98_source"] == "cxx98.hpp:3"


def test_declaration_inherited():
    diff_row = _diff(ref_signature="", ref_declaration="void f(int)")
    row = _annotate_one(diff_row, [_class()], [_cxx98(signature="other")])
    assert row["cxx98_basis"] == "declaration"
    assert row["inherited_or_delta"] == cxx98.INHERITED


def test_constructor_implicit_conversion():
    diff_row = _diff(kind="constructor", ref_kind="constructor",
                     ref_qualname="std::T::T",
                     ref_declaration="explicit T(const char*)",
                     ref_signature="T(const char*)")
    candidate = _cxx98(kind="constructor", qualname="std::T::T",
                       declaration="explicit T(const string&)")
    row = _annotate_one(diff_row, [_class()], [candidate])
    assert row["cxx98_basis"] == "implicit_conversion"


def test_constructor_implicit_special_member():
    diff_row = _diff(kind="constructor", ref_kind="constructor",
                     ref_qualname="std::T::T",
                     ref_declaration="explicit T() = default",
                     ref_signature="T()")
    candidate = _cxx98(kind="struct", qualname="std::T",
                       declaration="struct T { }", signature="")
    row = _annotate_one(diff_row, [_class()], [candidate])
    assert row["cxx98_basis"] == "implicit_special_member"
    assert row["cxx98_kind"] == "struct"


def test_same_name_kind_inherited():
    diff_row = _diff(kind="class", ref_kind="class", ref_qualname="std::T",
                     ref_declaration="class T { }")
    candidate = _cxx98(kind="class", qualname="std::T", declaration="class T")
    row = _annotate_one(diff_row, [_class()], [candidate])
    assert row["cxx98_basis"] == "same_name_kind"


def test_macro_same_value_and_changed():
    diff_row = _diff(kind="macro", ref_kind="macro", ref_qualname="X",
                     ref_declaration="#define X 1", ref_signature="")
    same = _cxx98(kind="macro", qualname="X", declaration="#define X  1")
    assert _annotate_one(diff_row, [_class()], [same])["inherited_or_delta"] \
        == cxx98.INHERITED
    changed = _cxx98(kind="macro", qualname="X", declaration="#define X 2")
    row = _annotate_one(diff_row, [_class()], [changed])
    assert row["cxx98_basis"] == "macro_value_changed"
    assert row["inherited_or_delta"] == cxx98.DELTA


def test_alias_branches():
    diff_row = _diff(kind="type_alias", ref_kind="type_alias",
                     ref_qualname="std::alias", ref_declaration="int",
                     ref_signature="")
    same = _cxx98(kind="type_alias", qualname="std::alias",
                  underlying_type="int")
    assert _annotate_one(diff_row, [_class()], [same])["cxx98_basis"] \
        == "alias_same_target"
    fallback = _cxx98(kind="type_alias", qualname="std::alias",
                      underlying_type="long", declaration="int")
    assert _annotate_one(diff_row, [_class()], [fallback])["cxx98_basis"] \
        == "declaration"
    changed = _cxx98(kind="type_alias", qualname="std::alias",
                     underlying_type="long", declaration="typedef long alias")
    row = _annotate_one(diff_row, [_class()], [changed])
    assert row["cxx98_basis"] == "alias_target_changed"
    assert row["inherited_or_delta"] == cxx98.DELTA


# ---------------------------------------------------------------------------
# delta 依据
# ---------------------------------------------------------------------------
def test_delta_branches():
    assert _annotate_one(_diff(ref_kind="", ref_qualname=""),
                         [_class()], [])["cxx98_basis"] == "target_only"
    standard = _diff(kind="class_template", ref_kind="class_template",
                     ref_qualname="std::bit_not",
                     ref_declaration="template<typename _Tp> struct bit_not;")
    assert _annotate_one(standard, [_class()], [])["cxx98_basis"] \
        == "cxx14_standard_delta"
    assert _annotate_one(_diff(), [_class()], [])["cxx98_basis"] \
        == "no_cxx98_counterpart"
    other = _cxx98(declaration="void g(long)", signature="void (long)")
    row = _annotate_one(_diff(), [_class()], [other])
    assert row["cxx98_basis"] == "signature_delta"
    assert row["inherited_or_delta"] == cxx98.DELTA
    assert row["cxx98_declaration"] == "void g(long)"


# ---------------------------------------------------------------------------
# classification 对齐
# ---------------------------------------------------------------------------
def test_attach_classes_single_and_missing():
    diff_row = _diff()
    class_row = _class(reference_declaration="void f(int)",
                       target_declaration="", action="act")
    class_row["class"] = "B"
    attached = cxx98.attach_classes([diff_row], [class_row])
    assert attached == [("B", "act")]
    assert cxx98.attach_classes([diff_row], []) == [("", "")]


def test_attach_classes_disambiguates_by_source():
    diff_row = _diff()
    base = {"module": "algorithm", "diff_type": "reference_only",
            "kind": "function", "qualname": "std::f",
            "reference_declaration": "void f(int)", "target_declaration": ""}
    first = dict(base, **{"class": "A", "action": "", "ref_source": "h:1"})
    second = dict(base, **{"class": "C", "action": "", "ref_source": "h:2"})
    attached = cxx98.attach_classes([diff_row], [first, second])
    assert attached == [("A", "")]


def test_attach_classes_multi_class_fallback():
    diff_row = _diff(ref_source_file="", ref_line="")
    base = {"module": "algorithm", "diff_type": "reference_only",
            "kind": "function", "qualname": "std::f",
            "reference_declaration": "void f(int)", "target_declaration": "",
            "action": ""}
    first = dict(base, **{"class": "A", "ref_source": "h:1"})
    second = dict(base, **{"class": "D", "ref_source": "h:2"})
    assert cxx98.attach_classes([diff_row], [first, second]) == [("A", "")]


def test_owner_name_variants():
    assert cxx98._owner_name("std::bad_alloc::what") == "std::bad_alloc"
    assert cxx98._owner_name("std::set_new_handler") == "std::set_new_handler"
    assert cxx98._owner_name("") == ""


# ---------------------------------------------------------------------------
# 汇总口径
# ---------------------------------------------------------------------------
def _impl_rows():
    rows = []
    for idx in range(65):
        rows.append(_annotated(idx + 1, "error", cxx98.INHERITED))
    counts = {"container": 23, "concurrency": 12, "functional": 2}
    for module, count in counts.items():
        for _ in range(count):
            rows.append(_annotated(len(rows) + 1, module, cxx98.DELTA))
    return rows


def _annotated(row_id, module, flag):
    return {
        "row_id": row_id, "diff_type": "reference_only", "module": module,
        "kind": "constructor", "qualname": "std::x", "class": "A",
        "action": "1.0.4 实现", "inherited_or_delta": flag,
        "cxx98_basis": "signature" if flag == cxx98.INHERITED
        else "no_cxx98_counterpart",
        "cxx98_kind": "", "cxx98_qualname": "std::x",
        "cxx98_declaration": "", "cxx98_source": "h:1",
        "ref_source": "h:2", "ref_declaration": "void x()",
        "ref_qualname": "std::x",
    }


def test_a_impl_rows_rules():
    rows = _impl_rows()
    assert len(cxx98.a_impl_rows(rows)) == 102
    keep = _annotated(1, "container", cxx98.DELTA)
    keep["action"] = "实现 allocator 扩展构造（见容器适配器 A 组）"
    skip = _annotated(2, "bitset", cxx98.DELTA)
    skip["action"] = "无实现动作（1.0.4 无需改）"
    other = _annotated(3, "bitset", cxx98.DELTA)
    other["class"] = "B"
    assert len(cxx98.a_impl_rows([keep, skip, other])) == 1


def test_summarize_and_render_pass():
    rows = _impl_rows()
    summary = cxx98.summarize(rows)
    assert summary["total"] == 102
    assert summary[cxx98.INHERITED] == 65
    assert summary["by_class"]["A"][cxx98.DELTA] == 37
    markdown = cxx98.render_markdown(rows)
    assert "| C++98 转发（inherited） | 65 | 65 | PASS |" in markdown
    assert "| C++14 delta | 37 | 37 | PASS |" in markdown
    assert "1.0.4 delta A 清单（逐项）" in markdown
    assert "判定规则" in markdown


def test_summarize_and_render_fail():
    markdown = cxx98.render_markdown([])
    assert "| C++98 转发（inherited） | 65 | 0 | FAIL |" in markdown
    assert "| C++14 delta | 37 | 0 | FAIL |" in markdown


def test_cell_truncates_and_escapes():
    assert cxx98._cell("a|b", 10) == "a\\|b"
    assert cxx98._cell("x" * 20, 5) == "xxxx…"
    assert cxx98._cell(None) == ""
    assert cxx98._cell("a\nb") == "a b"


# ---------------------------------------------------------------------------
# CLI 入口 run()
# ---------------------------------------------------------------------------
def _write(path, text):
    parent = os.path.dirname(str(path))
    os.makedirs(parent, exist_ok=True)
    with open(str(path), "w", encoding="utf-8", newline="") as handle:
        handle.write(text)


def _headers(columns):
    return ",".join(columns) + "\n"


def _prepare_repo(repo, diff_rows, class_rows, ref_rows):
    ref_columns = list(ref_rows[0].keys()) if ref_rows else ["kind"]
    _write(os.path.join(repo, cxx98.REFERENCE_CXX98),
           _headers(ref_columns) + "".join(
               _csv_line(row, ref_columns) for row in ref_rows))
    _write(os.path.join(repo, cxx98.DIFFERENCES),
           _headers(list(diff_rows[0].keys())
                    if diff_rows else ["diff_type"]) + "".join(
               _csv_line(row, list(diff_rows[0].keys()) if diff_rows
                         else ["diff_type"]) for row in diff_rows))
    for name in cxx98.CLASS_FILES:
        rows = class_rows.get(name, [])
        columns = list(rows[0].keys()) if rows else ["module", "class"]
        _write(os.path.join(repo, cxx98.CLASSIFICATION, name),
               _headers(columns) + "".join(
                   _csv_line(row, columns) for row in rows))


def _csv_line(row, columns):
    buffer = io.StringIO()
    writer = csv.DictWriter(buffer, fieldnames=columns,
                            extrasaction="ignore", lineterminator="\n")
    writer.writerow({key: row.get(key, "") for key in columns})
    return buffer.getvalue()


def test_run_missing_reference(tmp_path, capsys):
    assert cxx98.run(str(tmp_path)) == 2
    assert "reference-cxx98.csv" in capsys.readouterr().err


def test_run_success(tmp_path, capsys):
    diff_row = _diff()
    class_row = _class(reference_declaration="void f(int)",
                       target_declaration="", action="act")
    repo = str(tmp_path)
    _prepare_repo(repo, [diff_row], {"core.csv": [class_row]},
                  [_cxx98()])
    assert cxx98.run(repo) == 0
    out = capsys.readouterr().out
    assert "inherited=1 delta=0" in out
    csv_rows = common.read_csv(os.path.join(repo, cxx98.OUT_CSV))
    assert len(csv_rows) == 1
    assert csv_rows[0]["class"] == "A"
    markdown = open(os.path.join(repo, cxx98.OUT_MD),
                    encoding="utf-8").read()
    assert "C++98 继承面基线" in markdown


def test_read_csv_roundtrip(tmp_path):
    path = tmp_path / "x.csv"
    common.write_csv(str(path), [_cxx98()])
    rows = common.read_csv(str(path))
    assert rows[0]["qualname"] == "std::f"


def test_constructor_signature_delta_and_no_counterpart():
    delta_row = _diff(kind="constructor", ref_kind="constructor",
                      ref_qualname="std::T::T",
                      ref_declaration="explicit T(const allocator_type&)",
                      ref_signature="T(const allocator_type&)")
    candidate = _cxx98(kind="constructor", qualname="std::T::T",
                       declaration="explicit T(const string&)")
    row = _annotate_one(delta_row, [_class()], [candidate])
    assert row["cxx98_basis"] == "signature_delta"
    missing = _annotate_one(delta_row, [_class()], [])
    assert missing["cxx98_basis"] == "no_cxx98_counterpart"


def test_write_text_without_parent(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    cxx98._write_text("plain.md", "x")
    assert (tmp_path / "plain.md").read_text(encoding="utf-8") == "x"


def test_constructor_loop_and_default_with_candidates():
    char_row = _diff(kind="constructor", ref_kind="constructor",
                     ref_qualname="std::T::T",
                     ref_declaration="explicit T(const char*)",
                     ref_signature="T(const char*)")
    candidates = [_cxx98(kind="constructor", qualname="std::T::T",
                         declaration="explicit T(int)"),
                  _cxx98(kind="constructor", qualname="std::T::T",
                         declaration="explicit T(long)")]
    assert _annotate_one(char_row, [_class()],
                         candidates)["cxx98_basis"] == "signature_delta"
    default_row = _diff(kind="constructor", ref_kind="constructor",
                        ref_qualname="std::T::T",
                        ref_declaration="explicit T() = default",
                        ref_signature="T()")
    candidate = _cxx98(kind="constructor", qualname="std::T::T",
                       declaration="explicit T(int)")
    assert _annotate_one(default_row, [_class()],
                         [candidate])["cxx98_basis"] == "signature_delta"
