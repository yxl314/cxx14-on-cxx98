# -*- coding: utf-8 -*-
"""tools/api_surface.py 的 C++98 扩展端到端 CLI 测试。

1. `--classify-cxx98`：合成仓库 → 子进程跑完整标注流程，校验产物、
   退出码、缺失输入处理与逐字节可复现；
2. `--reference-std c++98`：在真实仓库上重跑 C++98 参考面抽取，校验与
   已提交的 reference-cxx98.csv 逐字节一致（需要 libclang + vendored
   GCC 6.4 头，标记 external）。
"""

from __future__ import print_function

import csv
import io
import os
import shutil

import pytest

from support import write_text

SCRIPT = "api_surface.py"
SURFACE_DIR = os.path.join("docs", "API分析", "api-surface")
REFERENCE_NAME = "reference-cxx98.csv"

DIFF_COLUMNS = [
    "diff_type", "module", "kind", "qualname", "is_macro", "mismatch_fields",
    "ref_module", "ref_modules", "ref_kind", "ref_qualname", "ref_signature",
    "ref_template_params", "ref_constraints", "ref_qualifiers",
    "ref_declaration", "ref_source_file", "ref_line", "ref_usr",
    "tgt_module", "tgt_modules", "tgt_kind", "tgt_qualname", "tgt_signature",
    "tgt_template_params", "tgt_constraints", "tgt_qualifiers",
    "tgt_declaration", "tgt_source_file", "tgt_line", "tgt_usr",
]
CLASS_COLUMNS = [
    "module", "diff_type", "kind", "qualname", "reference_declaration",
    "target_declaration", "class", "action", "ref_source",
]
REF_COLUMNS = [
    "kind", "qualname", "signature", "template_params", "constraints",
    "declaration", "underlying_type", "source_file", "line",
]


def _csv_text(columns, rows):
    buffer = io.StringIO()
    writer = csv.DictWriter(buffer, fieldnames=columns,
                            extrasaction="ignore", lineterminator="\n")
    writer.writeheader()
    for row in rows:
        writer.writerow({key: row.get(key, "") for key in columns})
    return buffer.getvalue()


def _diff_row(**over):
    row = {"diff_type": "reference_only", "module": "error", "kind": "class",
           "qualname": "std::bad_alloc", "is_macro": "0",
           "ref_kind": "class", "ref_qualname": "std::bad_alloc",
           "ref_declaration": "class bad_alloc : public exception",
           "ref_signature": "", "ref_source_file": "new",
           "ref_line": "54", "tgt_declaration": ""}
    row.update(over)
    return row


def _prepare_repo(tmp_path):
    repo = str(tmp_path / "repo")
    diff_rows = [
        _diff_row(),
        _diff_row(module="container", kind="constructor",
                  qualname="std::vector::vector",
                  ref_kind="constructor",
                  ref_qualname="std::vector::vector",
                  ref_declaration="vector(size_type, const allocator_type&)",
                  ref_source_file="bits/stl_vector.h", ref_line="500"),
        _diff_row(module="cstdint", kind="macro", qualname="INT8_MAX",
                  is_macro="1", ref_kind="macro", ref_qualname="INT8_MAX",
                  ref_declaration="#define INT8_MAX (127)"),
        _diff_row(diff_type="target_only", module="detail", kind="function",
                  qualname="cxx14::detail::helper", ref_kind="",
                  ref_qualname="", ref_declaration=""),
        _diff_row(module="functional", kind="class_template",
                  qualname="std::bit_not", ref_kind="class_template",
                  ref_qualname="std::bit_not",
                  ref_declaration="template<typename _Tp> struct bit_not;"),
    ]
    class_rows = {
        "core.csv": [
            {"module": "container", "diff_type": "reference_only",
             "kind": "constructor", "qualname": "std::vector::vector",
             "reference_declaration":
                 "vector(size_type, const allocator_type&)",
             "target_declaration": "",
             "class": "A",
             "action": "实现（1.0.4）：补 allocator 扩展构造族"},
        ],
        "runtime.csv": [
            {"module": "error", "diff_type": "reference_only",
             "kind": "class", "qualname": "std::bad_alloc",
             "reference_declaration":
                 "class bad_alloc : public exception",
             "target_declaration": "", "class": "A",
             "action": "1.0.4 补 using 别名（与 exception 同口径）"},
        ],
        "meta-extensions.csv": [
            {"module": "functional", "diff_type": "reference_only",
             "kind": "class_template", "qualname": "std::bit_not",
             "reference_declaration":
                 "template<typename _Tp> struct bit_not;",
             "target_declaration": "", "class": "A",
             "action": "1.0.4 实现 std::bit_not（非透明形态）"},
        ],
        "bitset.csv": [],
    }
    ref_rows = [
        {"kind": "class", "qualname": "std::bad_alloc",
         "declaration": "class bad_alloc : public exception",
         "source_file": "third_party/gcc-6.4/include/c++/6/new",
         "line": "54"},
        {"kind": "macro", "qualname": "INT8_MAX",
         "declaration": "#define INT8_MAX (127)",
         "source_file": "/usr/include/stdint.h", "line": "48"},
    ]
    write_text(os.path.join(repo, SURFACE_DIR, REFERENCE_NAME),
               _csv_text(REF_COLUMNS, ref_rows))
    write_text(os.path.join(repo, SURFACE_DIR, "diff", "differences.csv"),
               _csv_text(DIFF_COLUMNS, diff_rows))
    for name, rows in class_rows.items():
        write_text(os.path.join(repo, SURFACE_DIR, "classification", name),
                   _csv_text(CLASS_COLUMNS, rows))
    return repo


def _run(run_cli, tools_dir, repo):
    script = os.path.join(tools_dir, SCRIPT)
    return run_cli([script, "--repo", repo, "--classify-cxx98"], cwd=repo)


def _read(path):
    with open(path, "rb") as handle:
        return handle.read()


def test_classify_cxx98_cli_end_to_end(tmp_path, run_cli, tools_dir):
    repo = _prepare_repo(tmp_path)
    result = _run(run_cli, tools_dir, repo)
    assert result.returncode == 0, result.stderr
    assert "inherited=" in result.stdout and "delta=" in result.stdout
    csv_path = os.path.join(repo, SURFACE_DIR, "classification",
                            "cxx98-inherited.csv")
    md_path = os.path.join(repo, SURFACE_DIR,
                           "classification-cxx98-baseline.md")
    assert os.path.isfile(csv_path) and os.path.isfile(md_path)
    with open(csv_path, encoding="utf-8") as handle:
        rows = list(csv.DictReader(handle))
    assert len(rows) == 5
    assert [row["inherited_or_delta"] for row in rows] == [
        "inherited", "delta", "inherited", "delta", "delta"]
    assert rows[0]["cxx98_basis"] == "same_name_kind"
    assert rows[0]["cxx98_declaration"] == "class bad_alloc : public exception"
    assert rows[1]["cxx98_basis"] == "no_cxx98_counterpart"
    assert rows[4]["cxx98_basis"] == "cxx14_standard_delta"
    first_csv, first_md = _read(csv_path), _read(md_path)
    rerun = _run(run_cli, tools_dir, repo)
    assert rerun.returncode == 0, rerun.stderr
    assert _read(csv_path) == first_csv
    assert _read(md_path) == first_md


def test_classify_cxx98_cli_missing_reference(tmp_path, run_cli, tools_dir):
    repo = str(tmp_path / "empty-repo")
    os.makedirs(repo)
    result = _run(run_cli, tools_dir, repo)
    assert result.returncode == 2
    assert REFERENCE_NAME in result.stderr


def test_classify_cxx98_cli_reports_forwarded_and_delta(
        tmp_path, run_cli, tools_dir):
    repo = _prepare_repo(tmp_path)
    result = _run(run_cli, tools_dir, repo)
    assert result.returncode == 0, result.stderr
    with open(os.path.join(repo, SURFACE_DIR,
                           "classification-cxx98-baseline.md"),
              encoding="utf-8") as handle:
        md = handle.read()
    assert "C++98 可直接使用/转发" in md
    assert "判定规则（重载/模板/表示差异）" in md
    assert "reference-cxx98.csv" in md


@pytest.mark.external
def test_reference_cxx98_matches_committed(tmp_path, run_cli, tools_dir,
                                           repo_root):
    pytest.importorskip("clang.cindex")
    import api_inventory  # noqa: PLC0415 - external 环境才需要

    if shutil.which(os.environ.get("CXX", "clang++").split()[0]) is None:
        pytest.skip("缺少 clang 可执行文件")
    gcc_dir = os.path.join(repo_root, api_inventory._GCC64["gcc64_include"])
    if not os.path.isdir(gcc_dir):
        pytest.skip("缺少 vendored GCC 6.4 头")
    committed = os.path.join(repo_root, SURFACE_DIR, REFERENCE_NAME)
    if not os.path.isfile(committed):
        pytest.skip("仓库未提交 reference-cxx98.csv")
    out_dir = str(tmp_path / "out")
    data_dir = str(tmp_path / "data")
    script = os.path.join(tools_dir, SCRIPT)
    result = run_cli([script, "--repo", repo_root, "--reference-std", "c++98",
                      "--surface", "reference", "--out-dir", out_dir,
                      "--data-dir", data_dir, "--formats", "csv"])
    assert result.returncode == 0, result.stderr
    generated = _read(os.path.join(out_dir, REFERENCE_NAME))
    assert generated == _read(committed)
