#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""API 公开面差量引擎（reference GCC 6.4 vs target cxx14）。

背景
    `tools/api_surface.py` 已产出两份公开面 CSV：
      * `docs/API分析/api-surface/reference.csv`：GCC 6.4 C++14 参考面；
      * `docs/API分析/api-surface/target.csv`：本库 cxx14 公开面。

    本工具**只用标准库**、不依赖 clang/libclang，对两份表做可复现对账：

      * matched：规范化后完全一致的公开符号（按重载多重集逐一配对）；
      * reference_only：参考面有、目标面没有（可能漏模拟）；
      * target_only：目标面有、参考面无（待审计/剔除的多余公开面）；
      * signature_mismatch：模块/限定名/kind 相同，但签名、模板参数、
        constraints、qualifiers、返回类型、宏值或类特化头不同；
      * kind_mismatch：同限定名但 kind 不同（同名不同 kind 不算 matched）；
      * module_mismatch：其余比较字段一致、但模块归属不同（modules 映射差异）。

规范化口径
    * `std::` / `cxx14::`（含 `::std::` / `::cxx14::`）前缀、空白、模板实参
      尖括号与 `type-parameter-N-M` 占位符归一；
    * `noexcept` / `noexcept(...)` / `throw()` 视为等价并剔除（C++14 接口语义；
      `qualifiers` 里的 `noexcept` 与 `inline` 也随之忽略）；
    * `qualifiers` 去重排序后比较；类/结构/联合/类模板/偏特化额外比较
      声明头（类名 + 模板实参），避免 `atomic<bool>` 与 `atomic<long long>`
      被误判 matched；
    * 重载按“完整比较元组”的多重集配对，剩余项按稳定排序顺序配对为
      mismatch，保证同一输入重复运行输出逐字节一致。

输出
    docs/API分析/api-surface/diff/summary.md      总数/按模块/按 kind/按类型/宏
    docs/API分析/api-surface/diff/differences.csv 每行一个分类结果（含 matched）
    docs/API分析/api-surface/diff/diff.json       --json 时的机器可读摘要

用法
    python3 tools/api_surface_diff.py --repo .
    python3 tools/api_surface_diff.py --repo . --json
    python3 tools/api_surface_diff.py --repo . --check   # 校验输出不陈旧
    python3 tools/api_surface_diff.py --selftest
退出码：0 = 成功/校验通过；1 = --check 输出缺失或过期、selftest 失败；
        2 = 用法或输入 CSV 错误。
"""
from __future__ import print_function

import argparse
import csv
import io
import json
import os
import re
import sys

DEFAULT_REFERENCE = os.path.join("docs", "API分析", "api-surface",
                                 "reference.csv")
DEFAULT_TARGET = os.path.join("docs", "API分析", "api-surface", "target.csv")
DEFAULT_OUT_DIR = os.path.join("docs", "API分析", "api-surface", "diff")

SUMMARY_NAME = "summary.md"
CSV_NAME = "differences.csv"
JSON_NAME = "diff.json"
SCHEMA = "cxx14-api-surface-diff/1"

DIFF_TYPES = ("matched", "reference_only", "target_only",
              "signature_mismatch", "kind_mismatch", "module_mismatch")
DIFF_RANK = {name: index for index, name in enumerate(DIFF_TYPES)}
CLASS_KINDS = frozenset(("class", "struct", "union",
                         "class_template", "class_partial_specialization"))
COMPARE_FIELDS = ("signature", "template_params", "constraints",
                  "qualifiers", "return_type", "macro_params", "macro_value")
SIDE_FIELDS = ("module", "modules", "kind", "qualname", "signature",
               "template_params", "constraints", "qualifiers", "declaration",
               "source_file", "line", "usr")
REQUIRED_COLUMNS = SIDE_FIELDS + ("name", "surface")
CSV_COLUMNS = (("diff_type", "module", "kind", "qualname", "is_macro",
                "mismatch_fields")
               + tuple("ref_" + field for field in SIDE_FIELDS)
               + tuple("tgt_" + field for field in SIDE_FIELDS))

_SPACE_RE = re.compile(r"\s+")
_PUNCT_RE = re.compile(r"\s*([(),<>\[\]{}&*:=;])\s*")
_PLACEHOLDER_RE = re.compile(r"type-parameter-\d+-\d+")
_NOEXCEPT_RE = re.compile(r"\bnoexcept\b")
_CLASS_RE = re.compile(r"\b(class|struct|union)\s+([A-Za-z_][A-Za-z0-9_]*)")

_ROW_DEFAULTS = {
    "surface": "reference", "module": "m", "modules": "m", "kind": "function",
    "name": "f", "qualname": "std::f", "signature": "void(int)",
    "return_type": "void", "params": "", "template_params": "",
    "template_kind": "", "constraints": "", "default_args": "", "qualifiers": "",
    "access": "public", "virtual": "0", "pure": "0", "override": "0",
    "final": "0", "abstract": "0", "bases": "", "enum_values": "",
    "underlying_type": "", "macro_params": "", "macro_value": "",
    "include_headers": "", "source_file": "a.hpp", "line": "1",
    "column": "1", "usr": "", "visibility": "public", "overload_group": "",
    "overload_ordinal": "0", "redeclarations": "0", "declaration": "",
}


class _DataError(Exception):
    """输入 CSV 缺失/列不全：按数据错误退出码 2 处理。"""


# ---------------------------------------------------------------------------
# 文本规范化
# ---------------------------------------------------------------------------
def _balanced_end(text, start, opener="<", closer=">"):
    """返回从 start 开始的成对括号闭合下标；不闭合返回 -1。"""
    depth = 0
    for pos in range(start, len(text)):
        char = text[pos]
        if char == opener:
            depth += 1
        elif char == closer:
            depth -= 1
            if depth == 0:
                return pos
    return -1


def _norm_text(text):
    """命名空间前缀/空白/模板尖括号/模板占位符归一。"""
    text = text or ""
    for old, new in (("::std::", ""), ("::cxx14::", ""),
                     ("std::", ""), ("cxx14::", "")):
        text = text.replace(old, new)
    text = _PLACEHOLDER_RE.sub("type-parameter", text)
    text = _SPACE_RE.sub(" ", text)
    text = _PUNCT_RE.sub(r"\1", text)
    return text.strip()


def _strip_noexcept(text):
    """剔除 noexcept / noexcept(...)，并把 throw() 归一为空。"""
    while True:
        match = _NOEXCEPT_RE.search(text)
        if not match:
            break
        end = match.end()
        if end < len(text) and text[end] == "(":
            close = _balanced_end(text, end, "(", ")")
            end = match.end() if close < 0 else close + 1
        text = text[:match.start()] + text[end:]
    return text.replace("throw()", "")


def _norm_signature(signature):
    return _strip_noexcept(_norm_text(signature))


def _norm_qualifiers(qualifiers):
    """qualifiers 去重排序；inline 是存储提示、noexcept 已并入签名口径。"""
    tokens = set()
    for token in (qualifiers or "").split(";"):
        token = token.strip()
        if token and token not in ("inline", "noexcept"):
            tokens.add(token)
    return tuple(sorted(tokens))


def _strip_template_prefix(text):
    start = text.find("<")
    if start < 0:
        return text
    end = _balanced_end(text, start)
    if end < 0:
        return text
    return text[end + 1:]


def _class_head(declaration):
    """类声明的头部标识：类名 + 模板实参（去掉 template<> 前缀）。"""
    text = _norm_text(declaration)
    if text.startswith("template"):
        text = _strip_template_prefix(text)
    match = _CLASS_RE.search(text)
    if not match:
        return text[:80]
    rest = text[match.end():]
    name = match.group(2)
    if not rest.startswith("<"):
        return name
    end = _balanced_end(rest, 0)
    if end < 0:
        return name
    return name + rest[:end + 1]


def _declaration_key(row):
    if row.get("kind") in CLASS_KINDS:
        return _class_head(row.get("declaration", ""))
    return ""


def _comparison_value(row, field):
    if field == "signature":
        return _norm_signature(row.get(field, ""))
    if field == "qualifiers":
        return _norm_qualifiers(row.get(field, ""))
    return _norm_text(row.get(field, ""))


def _comparison(row):
    values = tuple(_comparison_value(row, field) for field in COMPARE_FIELDS)
    return values + (_declaration_key(row),)


def _int_cell(value):
    try:
        return int(value)
    except (TypeError, ValueError):
        return 0


def _comparison_fields(ref_row, tgt_row):
    fields = [field for field in COMPARE_FIELDS
              if _comparison_value(ref_row, field)
              != _comparison_value(tgt_row, field)]
    if _declaration_key(ref_row) != _declaration_key(tgt_row):
        fields.append("declaration")
    if ref_row.get("kind") != tgt_row.get("kind"):
        fields.append("kind")
    if ref_row.get("module") != tgt_row.get("module"):
        fields.append("module")
    return fields


# ---------------------------------------------------------------------------
# 行/记录基础
# ---------------------------------------------------------------------------
def _group_key(row):
    return (_norm_text(row.get("module", "")),
            _norm_text(row.get("qualname", "")),
            _norm_text(row.get("kind", "")))


def _name_key(row):
    return (_norm_text(row.get("module", "")),
            _norm_text(row.get("qualname", "")))


def _module_key(row):
    return (_norm_text(row.get("qualname", "")),
            _norm_text(row.get("kind", "")),
            _comparison(row))


def _exact_key(row):
    return _group_key(row) + (_comparison(row),)


def _row_sort(row):
    return (_norm_text(row.get("qualname", "")),
            _norm_text(row.get("kind", "")),
            _norm_text(row.get("signature", "")),
            _norm_text(row.get("declaration", "")),
            _norm_text(row.get("usr", "")),
            str(row.get("source_file", "")),
            _int_cell(row.get("line", "")))


def _record_sort(record):
    return (DIFF_RANK.get(record.get("diff_type", ""), len(DIFF_TYPES)),
            _norm_text(record.get("module", "")),
            _norm_text(record.get("kind", "")),
            _norm_text(record.get("qualname", "")),
            _norm_text(record.get("ref_declaration", "")),
            _norm_text(record.get("tgt_declaration", "")),
            str(record.get("ref_source_file", "")),
            _int_cell(record.get("ref_line", "")),
            str(record.get("tgt_source_file", "")),
            _int_cell(record.get("tgt_line", "")))


def _macro_row(row):
    return bool(row) and row.get("kind") == "macro"


def _side(row, prefix):
    row = row or {}
    return {prefix + "_" + field: row.get(field, "") for field in SIDE_FIELDS}


def _record(diff_type, ref_row, tgt_row, fields=()):
    source = ref_row or tgt_row or {}
    record = {"diff_type": diff_type,
              "module": source.get("module", ""),
              "kind": source.get("kind", ""),
              "qualname": source.get("qualname", ""),
              "is_macro": 1 if _macro_row(ref_row) or _macro_row(tgt_row) else 0,
              "mismatch_fields": "; ".join(fields)}
    record.update(_side(ref_row, "ref"))
    record.update(_side(tgt_row, "tgt"))
    return record


# ---------------------------------------------------------------------------
# 匹配与分类
# ---------------------------------------------------------------------------
def _group(rows, keyfunc):
    groups = {}
    for row in rows:
        groups.setdefault(keyfunc(row), []).append(row)
    return groups


def _pair_stage(ref_rows, tgt_rows, keyfunc):
    """同一 key 内按稳定排序 1:1 配对，返回配对与两侧剩余行。"""
    ref_groups = _group(ref_rows, keyfunc)
    tgt_groups = _group(tgt_rows, keyfunc)
    pairs = []
    for key in sorted(set(ref_groups) & set(tgt_groups)):
        left = sorted(ref_groups[key], key=_row_sort)
        right = sorted(tgt_groups[key], key=_row_sort)
        count = min(len(left), len(right))
        pairs.extend(zip(left[:count], right[:count]))
        ref_groups[key] = left[count:]
        tgt_groups[key] = right[count:]
    ref_left = sorted((row for group in ref_groups.values() for row in group),
                      key=_row_sort)
    tgt_left = sorted((row for group in tgt_groups.values() for row in group),
                      key=_row_sort)
    return pairs, ref_left, tgt_left


def _first_other_module(row, candidates, used):
    for index, candidate in enumerate(candidates):
        if index not in used and candidate.get("module") != row.get("module"):
            return index
    return None


def _pair_module_stage(ref_rows, tgt_rows):
    """只配对“其余比较字段相同、模块不同”的剩余行，避免误标同模块差异。"""
    ref_groups = _group(ref_rows, _module_key)
    tgt_groups = _group(tgt_rows, _module_key)
    pairs = []
    ref_left = []
    tgt_left = []
    for key in sorted(set(ref_groups) | set(tgt_groups)):
        left = sorted(ref_groups.get(key, []), key=_row_sort)
        right = sorted(tgt_groups.get(key, []), key=_row_sort)
        used = set()
        for row in left:
            match = _first_other_module(row, right, used)
            if match is None:
                ref_left.append(row)
            else:
                used.add(match)
                pairs.append((row, right[match]))
        tgt_left.extend(row for index, row in enumerate(right)
                        if index not in used)
    ref_left.sort(key=_row_sort)
    tgt_left.sort(key=_row_sort)
    return pairs, ref_left, tgt_left


def build_diff(ref_rows, tgt_rows):
    """执行五阶段分类，返回稳定排序的差异记录列表。"""
    records = []
    pairs, ref_rows, tgt_rows = _pair_stage(ref_rows, tgt_rows, _exact_key)
    records.extend(_record("matched", ref, tgt) for ref, tgt in pairs)
    pairs, ref_rows, tgt_rows = _pair_stage(ref_rows, tgt_rows, _group_key)
    records.extend(_record("signature_mismatch", ref, tgt,
                           _comparison_fields(ref, tgt))
                   for ref, tgt in pairs)
    pairs, ref_rows, tgt_rows = _pair_stage(ref_rows, tgt_rows, _name_key)
    records.extend(_record("kind_mismatch", ref, tgt,
                           _comparison_fields(ref, tgt))
                   for ref, tgt in pairs)
    pairs, ref_rows, tgt_rows = _pair_module_stage(ref_rows, tgt_rows)
    records.extend(_record("module_mismatch", ref, tgt,
                           _comparison_fields(ref, tgt))
                   for ref, tgt in pairs)
    records.extend(_record("reference_only", row, None) for row in ref_rows)
    records.extend(_record("target_only", None, row) for row in tgt_rows)
    records.sort(key=_record_sort)
    return records


# ---------------------------------------------------------------------------
# 汇总
# ---------------------------------------------------------------------------
def _has_value(row):
    return any(value not in (None, "") for value in row.values())


def _count_rows(rows, field):
    counts = {}
    for row in rows:
        key = row.get(field, "")
        counts[key] = counts.get(key, 0) + 1
    return counts


def _count_records(records, field):
    table = {}
    for record in records:
        key = record.get(field, "")
        if key not in table:
            table[key] = dict.fromkeys(DIFF_TYPES, 0)
        table[key][record["diff_type"]] += 1
    return table


def build_summary(ref_rows, tgt_rows, records, reference_label, target_label):
    type_counts = dict.fromkeys(DIFF_TYPES, 0)
    macro_types = dict.fromkeys(DIFF_TYPES, 0)
    for record in records:
        type_counts[record["diff_type"]] += 1
        if record["is_macro"]:
            macro_types[record["diff_type"]] += 1
    matched = type_counts["matched"]
    paired = (type_counts["signature_mismatch"] + type_counts["kind_mismatch"]
              + type_counts["module_mismatch"])
    return {
        "schema": SCHEMA,
        "reference_label": reference_label,
        "target_label": target_label,
        "reference_rows": len(ref_rows),
        "target_rows": len(tgt_rows),
        "classified_rows": 2 * matched + 2 * paired
        + type_counts["reference_only"] + type_counts["target_only"],
        "type_counts": type_counts,
        "macro_types": macro_types,
        "macro_rows": {"reference": _count_rows(ref_rows, "kind").get(
            "macro", 0),
            "target": _count_rows(tgt_rows, "kind").get("macro", 0)},
        "modules": {"reference": _count_rows(ref_rows, "module"),
                    "target": _count_rows(tgt_rows, "module"),
                    "records": _count_records(records, "module")},
        "kinds": {"reference": _count_rows(ref_rows, "kind"),
                  "target": _count_rows(tgt_rows, "kind"),
                  "records": _count_records(records, "kind")},
    }


# ---------------------------------------------------------------------------
# 渲染
# ---------------------------------------------------------------------------
def _markdown_header(summary):
    return [
        "# API 公开面差量摘要（reference vs target）", "",
        "> 由 `tools/api_surface_diff.py` 生成；勿手工编辑。", "",
        "- reference：`%s`" % summary["reference_label"],
        "- target：`%s`" % summary["target_label"],
        "- 输入行数：reference %d / target %d；已分类 %d（matched 每对计 1，"
        "mismatch 每对计 2）" % (summary["reference_rows"],
                                 summary["target_rows"],
                                 summary["classified_rows"]),
        "- diff 类型：matched（一致）/ reference_only（参考面独有）/"
        "target_only（目标面独有，待审计）/ signature_mismatch（同组不同签名等）/"
        "kind_mismatch（同限定名不同 kind）/ module_mismatch（模块归属不同）",
        "",
    ]


def _markdown_types(summary):
    lines = ["## 按差异类型", "", "| diff_type | 行数 | 其中宏 |",
             "|---|---:|---:|"]
    for name in DIFF_TYPES:
        lines.append("| %s | %d | %d |" % (name, summary["type_counts"][name],
                                           summary["macro_types"][name]))
    lines.append("")
    return lines


def _markdown_table(title, key_label, ref_counts, tgt_counts, table):
    lines = ["## " + title, "",
             "| %s | reference | target | %s |" % (
                 key_label, " | ".join(DIFF_TYPES)),
             "|---:|---:|---:|" + "---:|" * len(DIFF_TYPES)]
    keys = sorted(set(ref_counts) | set(tgt_counts) | set(table))
    for key in keys:
        counts = table.get(key, dict.fromkeys(DIFF_TYPES, 0))
        cells = [str(counts[name]) for name in DIFF_TYPES]
        lines.append("| %s | %d | %d | %s |" % (
            key, ref_counts.get(key, 0), tgt_counts.get(key, 0),
            " | ".join(cells)))
    lines.append("")
    return lines


def _markdown_macro(summary):
    lines = ["## 宏差异", "",
             "- reference 宏行：%d；target 宏行：%d" % (
                 summary["macro_rows"]["reference"],
                 summary["macro_rows"]["target"]),
             "", "| diff_type | 涉及宏的行数 |", "|---|---:|"]
    for name in DIFF_TYPES:
        lines.append("| %s | %d |" % (name, summary["macro_types"][name]))
    lines.append("")
    return lines


def _markdown_notes():
    return [
        "## 口径与复现", "",
        "- 规范化：`std::`/`cxx14::` 前缀、空白与模板尖括号、"
        "`type-parameter-N-M` 占位符归一；`noexcept`/`noexcept(...)`/`throw()` "
        "等价；`qualifiers` 去重排序并忽略 `inline`/`noexcept`。",
        "- 类/结构/联合/类模板/偏特化额外比较声明头（类名+模板实参）；"
        "重载按完整比较元组的多重集配对，剩余项按稳定排序顺序配对。",
        "- 复现：`python3 tools/api_surface_diff.py --repo .`；"
        "校验已提交产物：`python3 tools/api_surface_diff.py --repo . --check`。",
        "- 明细：`differences.csv`（不含 matched；每行含 diff_type、模块、kind、限定名、"
        "参考/目标声明与 source_file:line）；机器可读摘要加 `--json`。",
        "",
    ]


def _render_markdown(summary):
    lines = _markdown_header(summary)
    lines += _markdown_types(summary)
    lines += _markdown_table("按模块", "module",
                             summary["modules"]["reference"],
                             summary["modules"]["target"],
                             summary["modules"]["records"])
    lines += _markdown_table("按 kind", "kind",
                             summary["kinds"]["reference"],
                             summary["kinds"]["target"],
                             summary["kinds"]["records"])
    lines += _markdown_macro(summary)
    lines += _markdown_notes()
    return "\n".join(lines)


def _render_csv(records):
    buffer = io.StringIO()
    writer = csv.DictWriter(buffer, fieldnames=CSV_COLUMNS,
                            extrasaction="ignore", lineterminator="\n")
    writer.writeheader()
    for record in records:
        writer.writerow(record)
    return buffer.getvalue()


def _render_json(summary):
    payload = {
        "schema": summary["schema"],
        "inputs": {"reference": summary["reference_label"],
                   "target": summary["target_label"]},
        "rows": {"reference": summary["reference_rows"],
                 "target": summary["target_rows"],
                 "classified": summary["classified_rows"]},
        "diff_types": summary["type_counts"],
        "macro": {"rows": summary["macro_rows"],
                  "diff_types": summary["macro_types"]},
        "by_module": summary["modules"]["records"],
        "by_kind": summary["kinds"]["records"],
    }
    return json.dumps(payload, ensure_ascii=False, indent=2,
                      sort_keys=True) + "\n"


def _diff_records(records):
    """differences.csv 只列非 matched 行；matched 汇总在 summary/json。"""
    return [record for record in records if record["diff_type"] != "matched"]


def _artifacts(summary, records, include_json):
    artifacts = {
        SUMMARY_NAME: _render_markdown(summary).encode("utf-8"),
        CSV_NAME: _render_csv(_diff_records(records)).encode("utf-8"),
    }
    if include_json:
        artifacts[JSON_NAME] = _render_json(summary).encode("utf-8")
    return artifacts


# ---------------------------------------------------------------------------
# 输入输出
# ---------------------------------------------------------------------------
def _resolve(repo, path):
    if os.path.isabs(path):
        return path
    return os.path.join(repo, path)


def _display_path(repo, path):
    prefix = os.path.abspath(repo).replace(os.sep, "/") + "/"
    norm = os.path.abspath(path).replace(os.sep, "/")
    if norm.startswith(prefix):
        return norm[len(prefix):]
    return norm


def _load_rows(path):
    try:
        handle = open(path, "r", encoding="utf-8", newline="")
    except OSError as exc:
        raise _DataError("无法读取 CSV %s：%s" % (path, exc))
    with handle:
        reader = csv.DictReader(handle)
        columns = reader.fieldnames or []
        missing = [name for name in REQUIRED_COLUMNS if name not in columns]
        if missing:
            raise _DataError("CSV %s 缺少列：%s" % (path, ", ".join(missing)))
        return [dict(row) for row in reader if _has_value(row)]


def _write_artifacts(out_dir, artifacts):
    os.makedirs(out_dir, exist_ok=True)
    for name in sorted(artifacts):
        path = os.path.join(out_dir, name)
        with open(path, "wb") as handle:
            handle.write(artifacts[name])


def _check_artifacts(out_dir, artifacts):
    problems = []
    for name in sorted(artifacts):
        path = os.path.join(out_dir, name)
        try:
            with open(path, "rb") as handle:
                existing = handle.read()
        except OSError:
            problems.append(name + ": 缺失")
            continue
        if existing != artifacts[name]:
            problems.append(name + ": 内容过期")
    if problems:
        print("DIFF CHECK FAIL: " + "; ".join(problems), file=sys.stderr)
        return 1
    print("DIFF CHECK PASS: %d 个产物与当前输入一致" % len(artifacts))
    return 0


def _print_result(summary):
    counts = summary["type_counts"]
    print("API surface diff: matched=%d reference_only=%d target_only=%d "
          "signature_mismatch=%d kind_mismatch=%d module_mismatch=%d" % tuple(
              counts[name] for name in DIFF_TYPES))


# ---------------------------------------------------------------------------
# selftest
# ---------------------------------------------------------------------------
def _row(**overrides):
    row = dict(_ROW_DEFAULTS)
    row.update(overrides)
    return row


def _selftest_rows():
    reference = [
        _row(qualname="std::kept", line="1"),
        _row(qualname="std::sig", signature="void(int)", line="2"),
        _row(qualname="std::kindy", kind="function", line="3"),
        _row(qualname="std::ref_only", line="4"),
        _row(qualname="std::mod", module="alpha", line="5"),
        _row(qualname="OLD_MACRO", kind="macro", signature="OLD_MACRO",
             macro_value="1", line="6"),
        _row(qualname="std::spec", kind="struct",
             declaration="template<> struct spec<int>", line="7"),
    ]
    target = [
        _row(qualname="cxx14::kept", signature="void(int) noexcept", line="1"),
        _row(qualname="cxx14::sig", signature="void(long)", line="2"),
        _row(qualname="cxx14::kindy", kind="class", line="3"),
        _row(qualname="cxx14::tgt_only", line="4"),
        _row(qualname="cxx14::mod", module="beta", line="5"),
        _row(qualname="NEW_MACRO", kind="macro", signature="NEW_MACRO",
             macro_value="2", line="6"),
        _row(qualname="cxx14::spec", kind="struct",
             declaration="template<> struct spec<int>", line="7"),
    ]
    return reference, target


def _count_types(records):
    counts = dict.fromkeys(DIFF_TYPES, 0)
    for record in records:
        counts[record["diff_type"]] += 1
    return counts


def _selftest_checks(reference, target):
    records = build_diff(reference, target)
    counts = _count_types(records)
    checks = [
        ("matched", counts["matched"] == 2),
        ("reference_only", counts["reference_only"] == 2),
        ("target_only", counts["target_only"] == 2),
        ("signature_mismatch", counts["signature_mismatch"] == 1),
        ("kind_mismatch", counts["kind_mismatch"] == 1),
        ("module_mismatch", counts["module_mismatch"] == 1),
        ("macro", any(record["is_macro"] for record in records)),
        ("stable", _render_csv(records) == _render_csv(
            build_diff(reference, target))),
        ("prefix", _norm_text("std::vector<std::pair<int, int> >")
         == _norm_text("cxx14::vector<cxx14::pair<int,int>>")),
        ("noexcept", _norm_signature("void f() noexcept")
         == _norm_signature("void f() throw()")),
        ("placeholder", _norm_text("std::x<type-parameter-0-0>")
         == "x<type-parameter>"),
    ]
    return checks


def _selftest():
    reference, target = _selftest_rows()
    checks = _selftest_checks(reference, target)
    for name, ok in checks:
        print("  %-24s %s" % (name, "PASS" if ok else "FAIL"))
    failed = [name for name, ok in checks if not ok]
    print("api_surface_diff selftest: %d/%d" % (len(checks) - len(failed),
                                                len(checks)))
    return 0 if not failed else 1


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def _parse_args(argv):
    parser = argparse.ArgumentParser(
        description="API 公开面差量引擎（reference vs target）")
    parser.add_argument("--repo", default=".", help="仓库根目录")
    parser.add_argument("--reference", default=DEFAULT_REFERENCE,
                        help="reference CSV（相对 repo 或绝对路径）")
    parser.add_argument("--target", default=DEFAULT_TARGET,
                        help="target CSV（相对 repo 或绝对路径）")
    parser.add_argument("--out-dir", default=DEFAULT_OUT_DIR,
                        help="输出目录（相对 repo 或绝对路径）")
    parser.add_argument("--json", action="store_true", help="额外输出 diff.json")
    parser.add_argument("--check", action="store_true",
                        help="只校验输出是否与当前输入一致，不写文件")
    parser.add_argument("--selftest", action="store_true")
    return parser.parse_args(argv)


def main(argv=None):
    args = _parse_args(sys.argv[1:] if argv is None else argv)
    if args.selftest:
        return _selftest()
    repo = os.path.abspath(args.repo)
    reference_path = _resolve(repo, args.reference)
    target_path = _resolve(repo, args.target)
    out_dir = _resolve(repo, args.out_dir)
    try:
        reference_rows = _load_rows(reference_path)
        target_rows = _load_rows(target_path)
    except _DataError as exc:
        print("ERROR: %s" % exc, file=sys.stderr)
        return 2
    records = build_diff(reference_rows, target_rows)
    summary = build_summary(reference_rows, target_rows, records,
                            _display_path(repo, reference_path),
                            _display_path(repo, target_path))
    artifacts = _artifacts(summary, records, args.json)
    if args.check:
        return _check_artifacts(out_dir, artifacts)
    _write_artifacts(out_dir, artifacts)
    _print_result(summary)
    print("输出目录：%s" % _display_path(repo, out_dir))
    return 0


if __name__ == "__main__":
    sys.exit(main())
