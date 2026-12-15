# -*- coding: utf-8 -*-
"""tools/api_surface_diff.py 单元测试。

覆盖规范化（命名空间/模板/占位符/noexcept/qualifiers/类声明头）、
多重集重载配对、五类差异分类、汇总渲染、CSV 读写、--check 与 CLI 主流程。
"""

from __future__ import print_function

import csv
import io
import json

import pytest

import api_surface_diff as mod
from support import run_script_as_main, write_text


def _rows_csv(rows):
    buffer = io.StringIO()
    writer = csv.DictWriter(buffer, fieldnames=list(mod._ROW_DEFAULTS),
                            extrasaction="ignore", lineterminator="\n")
    writer.writeheader()
    for row in rows:
        writer.writerow(row)
    return buffer.getvalue()


def _write_rows(path, rows):
    return write_text(path, _rows_csv(rows))


def _scenario():
    reference = [
        mod._row(qualname="std::kept", signature="void(int)", line="1"),
        mod._row(qualname="std::sig", signature="void(int)", line="2"),
        mod._row(qualname="std::kindy", kind="function", line="3"),
        mod._row(qualname="std::ref_only", line="4"),
        mod._row(qualname="std::mod", module="alpha", line="5"),
        mod._row(qualname="OLD_MACRO", kind="macro", signature="OLD_MACRO",
                 macro_value="1", line="6"),
        mod._row(qualname="std::spec", kind="struct",
                 declaration="template<> struct spec<int>", line="7"),
    ]
    target = [
        mod._row(qualname="cxx14::kept", signature="void(int) noexcept",
                 line="1"),
        mod._row(qualname="cxx14::sig", signature="void(long)", line="2"),
        mod._row(qualname="cxx14::kindy", kind="class", line="3"),
        mod._row(qualname="cxx14::tgt_only", line="4"),
        mod._row(qualname="cxx14::mod", module="beta", line="5"),
        mod._row(qualname="NEW_MACRO", kind="macro", signature="NEW_MACRO",
                 macro_value="2", line="6"),
        mod._row(qualname="cxx14::spec", kind="struct",
                 declaration="template<> struct spec<long>", line="7"),
    ]
    return reference, target


def _count_types(records):
    counts = dict.fromkeys(mod.DIFF_TYPES, 0)
    for record in records:
        counts[record["diff_type"]] += 1
    return counts


# ---------------------------------------------------------------------------
# 规范化
# ---------------------------------------------------------------------------
def test_norm_text_strips_namespaces_space_and_placeholders():
    assert mod._norm_text("  std::vector< ::std::pair< int , int > > ") == \
        "vector<pair<int,int>>"
    assert mod._norm_text("cxx14::x<type-parameter-0-1>") == \
        "x<type-parameter>"
    assert mod._norm_text("") == ""
    assert mod._norm_text(None) == ""


def test_balanced_end_nested_and_unbalanced():
    assert mod._balanced_end("a<b<c>>", 1) == 6
    assert mod._balanced_end("<a>", 0) == 2
    assert mod._balanced_end("a<b", 1) == -1
    assert mod._balanced_end("f(x)", 1, "(", ")") == 3


def test_strip_noexcept_forms():
    assert mod._norm_signature("void f() noexcept") == "void f()"
    assert mod._norm_signature("void f() noexcept(noexcept(g()))") == \
        "void f()"
    assert mod._norm_signature("void f() noexcept(") == "void f()("
    assert mod._norm_signature("void f() throw()") == "void f()"
    assert mod._norm_signature("bool is_noexcept() const") == \
        "bool is_noexcept()const"


def test_norm_qualifiers_dedup_and_drops_inline_noexcept():
    assert mod._norm_qualifiers("inline; noexcept; const; const") == ("const",)
    assert mod._norm_qualifiers("") == ()
    assert mod._norm_qualifiers(None) == ()
    assert mod._norm_qualifiers("virtual; const") == ("const", "virtual")


def test_strip_template_prefix_variants():
    assert mod._strip_template_prefix("template<typename _Tp> struct a") == \
        " struct a"
    assert mod._strip_template_prefix("plain text") == "plain text"
    assert mod._strip_template_prefix("template<typename _Tp struct a") == \
        "template<typename _Tp struct a"


def test_class_head_variants():
    assert mod._class_head("template<> struct spec<int> {") == "spec<int>"
    assert mod._class_head("template<typename _Tp> struct atomic") == "atomic"
    assert mod._class_head("class bitset::reference {") == "bitset"
    assert mod._class_head("class broken<") == "broken"
    assert mod._class_head("int x") == "int x"


def test_declaration_key_only_for_class_kinds():
    assert mod._declaration_key(
        {"kind": "class_template", "declaration": "struct a"}) == "a"
    assert mod._declaration_key(
        {"kind": "function", "declaration": "void f()"}) == ""


def test_comparison_value_branches():
    assert mod._comparison_value({"signature": "void f() noexcept"},
                                 "signature") == "void f()"
    assert mod._comparison_value({"qualifiers": "inline; const"},
                                 "qualifiers") == ("const",)
    assert mod._comparison_value({"template_params": "std::size_t _N"},
                                 "template_params") == "size_t _N"


def test_comparison_includes_class_head_but_not_other_declarations():
    a = {"kind": "struct", "declaration": "struct spec<int>"}
    b = {"kind": "struct", "declaration": "struct spec<long>"}
    assert mod._comparison(a) != mod._comparison(b)
    c = {"kind": "function", "declaration": "void f()"}
    d = {"kind": "function", "declaration": "void g()"}
    assert mod._comparison(c) == mod._comparison(d)


def test_int_cell_variants():
    assert mod._int_cell("12") == 12
    assert mod._int_cell("") == 0
    assert mod._int_cell(None) == 0
    assert mod._int_cell("x") == 0


def test_comparison_fields_reports_all_dimensions():
    ref = mod._row(signature="void(int)", template_params="typename T",
                   constraints="c", qualifiers="const", return_type="void",
                   macro_params="p", macro_value="1", kind="struct",
                   declaration="struct a<int>", module="alpha")
    tgt = mod._row(signature="void(long)", template_params="typename U",
                   constraints="d", qualifiers="volatile", return_type="int",
                   macro_params="q", macro_value="2", kind="class",
                   declaration="struct a<long>", module="beta")
    fields = mod._comparison_fields(ref, tgt)
    assert fields == ["signature", "template_params", "constraints",
                      "qualifiers", "return_type", "macro_params",
                      "macro_value", "declaration", "kind", "module"]


# ---------------------------------------------------------------------------
# 分组/配对/分类
# ---------------------------------------------------------------------------
def test_group_and_keys_normalize_namespaces():
    rows = [mod._row(qualname="std::f", module="m"),
            mod._row(qualname="cxx14::f", module="m"),
            mod._row(qualname="std::g", module="m", kind="class")]
    groups = mod._group(rows, mod._group_key)
    assert len(groups) == 2
    assert len(groups[("m", "f", "function")]) == 2
    assert mod._name_key(rows[0]) == ("m", "f")
    assert mod._module_key(rows[0])[0] == "f"
    assert mod._exact_key(rows[0])[:3] == ("m", "f", "function")


def test_pair_stage_pairs_min_count_and_keeps_leftovers():
    ref = [mod._row(qualname="std::f", line="1"),
           mod._row(qualname="std::f", line="2"),
           mod._row(qualname="std::f", line="3")]
    tgt = [mod._row(qualname="cxx14::f", line="1")]
    pairs, ref_left, tgt_left = mod._pair_stage(ref, tgt, mod._exact_key)
    assert len(pairs) == 1
    assert [row["line"] for row in ref_left] == ["2", "3"]
    assert tgt_left == []
    empty_pairs, left, right = mod._pair_stage(ref, [], mod._exact_key)
    assert empty_pairs == [] and len(left) == 3 and right == []


def test_first_other_module_skips_used_and_same_module():
    row = mod._row(module="alpha")
    candidates = [mod._row(module="beta"), mod._row(module="alpha")]
    assert mod._first_other_module(row, candidates, set()) == 0
    assert mod._first_other_module(row, candidates, {0}) is None
    candidates = [mod._row(module="alpha")]
    assert mod._first_other_module(row, candidates, set()) is None


def test_pair_module_stage_pairs_only_cross_module():
    ref = [mod._row(qualname="std::f", module="alpha"),
           mod._row(qualname="std::g", module="alpha")]
    tgt = [mod._row(qualname="cxx14::f", module="beta"),
           mod._row(qualname="cxx14::g", module="alpha")]
    pairs, ref_left, tgt_left = mod._pair_module_stage(ref, tgt)
    assert len(pairs) == 1
    assert pairs[0][0]["qualname"] == "std::f"
    assert [row["qualname"] for row in ref_left] == ["std::g"]
    assert [row["qualname"] for row in tgt_left] == ["cxx14::g"]


def test_build_diff_classifies_all_types():
    reference, target = _scenario()
    records = mod.build_diff(reference, target)
    counts = _count_types(records)
    assert counts == {"matched": 1, "reference_only": 2, "target_only": 2,
                      "signature_mismatch": 2, "kind_mismatch": 1,
                      "module_mismatch": 1}
    ordered = [record["diff_type"] for record in records]
    assert ordered == sorted(ordered, key=lambda name: mod.DIFF_RANK[name])
    spec = [record for record in records
            if record["ref_qualname"] == "std::spec"][0]
    assert spec["diff_type"] == "signature_mismatch"
    assert "declaration" in spec["mismatch_fields"]


def test_build_diff_kind_mismatch_and_macro_flags():
    ref = [mod._row(qualname="std::h", kind="function"),
           mod._row(qualname="M", kind="macro", signature="M",
                    macro_value="1")]
    tgt = [mod._row(qualname="cxx14::h", kind="class"),
           mod._row(qualname="M", kind="macro", signature="M",
                    macro_value="2")]
    records = mod.build_diff(ref, tgt)
    kinds = {record["diff_type"]: record for record in records}
    assert "kind" in kinds["kind_mismatch"]["mismatch_fields"]
    assert kinds["signature_mismatch"]["is_macro"] == 1
    assert "macro_value" in kinds["signature_mismatch"]["mismatch_fields"]


def test_build_diff_pairs_duplicate_overloads_stably():
    ref = [mod._row(qualname="std::f", line=str(index)) for index in (1, 2, 3)]
    tgt = [mod._row(qualname="cxx14::f", line=str(index)) for index in (1, 2)]
    records = mod.build_diff(ref, tgt)
    counts = _count_types(records)
    assert counts["matched"] == 2
    assert counts["reference_only"] == 1
    leftover = [record for record in records
                if record["diff_type"] == "reference_only"][0]
    assert leftover["ref_line"] == "3"


def test_build_diff_handles_blank_fields_and_empty_input():
    ref = [mod._row(qualname="std::f", signature=None, qualifiers=None)]
    tgt = [mod._row(qualname="cxx14::f", signature=None, qualifiers=None)]
    assert _count_types(mod.build_diff(ref, tgt))["matched"] == 1
    assert mod.build_diff([], []) == []


def test_macro_module_stage_marks_module_difference():
    ref = [mod._row(qualname="M", kind="macro", signature="M", module="a")]
    tgt = [mod._row(qualname="M", kind="macro", signature="M", module="b")]
    records = mod.build_diff(ref, tgt)
    assert [record["diff_type"] for record in records] == ["module_mismatch"]


# ---------------------------------------------------------------------------
# 汇总与渲染
# ---------------------------------------------------------------------------
def test_count_helpers():
    rows = [mod._row(module="a"), mod._row(module="a"), mod._row(module="b")]
    assert mod._count_rows(rows, "module") == {"a": 2, "b": 1}
    records = mod.build_diff(*_scenario())
    table = mod._count_records(records, "diff_type")
    assert table["matched"]["matched"] == 1
    assert mod._has_value({"a": ""}) is False
    assert mod._has_value({"a": None, "b": "x"}) is True


def test_build_summary_counts_inputs_and_macros():
    reference, target = _scenario()
    records = mod.build_diff(reference, target)
    summary = mod.build_summary(reference, target, records, "ref.csv",
                                "tgt.csv")
    assert summary["schema"] == mod.SCHEMA
    assert summary["reference_rows"] == 7 and summary["target_rows"] == 7
    assert summary["classified_rows"] == 14
    assert summary["macro_rows"] == {"reference": 1, "target": 1}
    assert summary["macro_types"]["reference_only"] == 1
    assert summary["macro_types"]["target_only"] == 1
    assert summary["type_counts"]["matched"] == 1


def test_render_markdown_has_all_sections():
    reference, target = _scenario()
    summary = mod.build_summary(reference, target,
                                mod.build_diff(reference, target),
                                "r.csv", "t.csv")
    text = mod._render_markdown(summary)
    for heading in ("# API 公开面差量摘要", "## 按差异类型", "## 按模块",
                    "## 按 kind", "## 宏差异", "## 口径与复现"):
        assert heading in text
    assert "| matched | 1 | 0 |" in text


def test_render_csv_diff_records_only_and_header():
    reference, target = _scenario()
    records = mod.build_diff(reference, target)
    diff_records = mod._diff_records(records)
    assert all(record["diff_type"] != "matched" for record in diff_records)
    text = mod._render_csv(diff_records)
    lines = text.splitlines()
    assert lines[0].startswith("diff_type,module,kind,qualname,is_macro")
    assert "matched" not in text.splitlines()[1]
    assert len(lines) == 1 + len(diff_records)


def test_render_json_schema_and_sorted_keys():
    reference, target = _scenario()
    summary = mod.build_summary(reference, target,
                                mod.build_diff(reference, target),
                                "r.csv", "t.csv")
    payload = json.loads(mod._render_json(summary))
    assert payload["schema"] == mod.SCHEMA
    assert payload["inputs"] == {"reference": "r.csv", "target": "t.csv"}
    assert payload["rows"]["classified"] == 14
    assert mod._render_json(summary).splitlines()[1].startswith('  "by_kind"')


def test_artifacts_include_json_only_when_requested():
    reference, target = _scenario()
    summary = mod.build_summary(reference, target,
                                mod.build_diff(reference, target),
                                "r.csv", "t.csv")
    plain = mod._artifacts(summary, [], False)
    verbose = mod._artifacts(summary, [], True)
    assert set(plain) == {mod.SUMMARY_NAME, mod.CSV_NAME}
    assert set(verbose) == {mod.SUMMARY_NAME, mod.CSV_NAME, mod.JSON_NAME}


# ---------------------------------------------------------------------------
# 路径/输入输出
# ---------------------------------------------------------------------------
def test_resolve_and_display_path(tmp_path):
    outside = str(tmp_path / "other" / "x.csv")
    assert mod._resolve("/repo", "a/b.csv") == "/repo/a/b.csv"
    assert mod._resolve("/repo", outside) == outside
    assert mod._display_path("/repo", "/repo/docs/x.csv") == "docs/x.csv"
    assert mod._display_path("/repo", outside) == outside


def test_load_rows_skips_blank_lines(tmp_path):
    path = tmp_path / "rows.csv"
    path.write_text(_rows_csv([mod._row(qualname="std::f")]) + "\n",
                    encoding="utf-8")
    rows = mod._load_rows(str(path))
    assert len(rows) == 1
    assert rows[0]["qualname"] == "std::f"


def test_load_rows_missing_file_and_columns(tmp_path):
    with pytest.raises(mod._DataError) as excinfo:
        mod._load_rows(str(tmp_path / "missing.csv"))
    assert "无法读取" in str(excinfo.value)
    path = tmp_path / "bad.csv"
    path.write_text("surface,module\nreference,m\n", encoding="utf-8")
    with pytest.raises(mod._DataError) as excinfo:
        mod._load_rows(str(path))
    assert "缺少列" in str(excinfo.value)


def test_write_and_check_artifacts(tmp_path, capsys):
    artifacts = {"a.txt": b"one", "b.txt": b"two"}
    out_dir = str(tmp_path / "out")
    mod._write_artifacts(out_dir, artifacts)
    assert mod._check_artifacts(out_dir, artifacts) == 0
    assert "DIFF CHECK PASS" in capsys.readouterr().out
    (tmp_path / "out" / "a.txt").write_bytes(b"stale")
    assert mod._check_artifacts(out_dir, artifacts) == 1
    assert "内容过期" in capsys.readouterr().err
    (tmp_path / "out" / "b.txt").unlink()
    assert mod._check_artifacts(out_dir, artifacts) == 1
    assert "缺失" in capsys.readouterr().err


# ---------------------------------------------------------------------------
# selftest / main / CLI
# ---------------------------------------------------------------------------
def test_selftest_passes(capsys):
    assert mod._selftest() == 0
    assert "selftest: 11/11" in capsys.readouterr().out


def test_selftest_reports_failure(monkeypatch, capsys):
    monkeypatch.setattr(mod, "_count_types",
                        lambda records: dict.fromkeys(mod.DIFF_TYPES, 0))
    assert mod._selftest() == 1
    assert "FAIL" in capsys.readouterr().out


def test_selftest_and_main_selftest(capsys):
    assert mod.main(["--selftest"]) == 0
    assert "selftest" in capsys.readouterr().out


def test_main_writes_outputs_and_check(tmp_path, capsys):
    repo = tmp_path / "repo"
    reference, target = _scenario()
    _write_rows(repo / "docs" / "API分析" / "api-surface" / "reference.csv",
                reference)
    _write_rows(repo / "docs" / "API分析" / "api-surface" / "target.csv",
                target)
    assert mod.main(["--repo", str(repo), "--json"]) == 0
    out_dir = repo / "docs" / "API分析" / "api-surface" / "diff"
    assert (out_dir / mod.SUMMARY_NAME).is_file()
    assert (out_dir / mod.CSV_NAME).is_file()
    assert (out_dir / mod.JSON_NAME).is_file()
    assert "matched=1" in capsys.readouterr().out
    assert mod.main(["--repo", str(repo), "--json", "--check"]) == 0
    (out_dir / mod.SUMMARY_NAME).write_text("stale", encoding="utf-8")
    assert mod.main(["--repo", str(repo), "--json", "--check"]) == 1


def test_main_data_error_and_entrypoint(tmp_path, capsys):
    repo = tmp_path / "empty"
    repo.mkdir()
    assert mod.main(["--repo", str(repo)]) == 2
    assert "ERROR" in capsys.readouterr().err
    assert run_script_as_main(mod.__file__, ["--selftest"]) == 0
