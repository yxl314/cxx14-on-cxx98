# -*- coding: utf-8 -*-
"""公开面表单渲染：CSV / JSONL / Markdown 索引与分模块表。"""

from __future__ import print_function

import os
import re

from . import common


def _md_cell(value, limit=180):
    text = common.csv_cell(value).replace("|", "\\|").replace("\n", " ")
    text = re.sub(r"\s+", " ", text).strip()
    if len(text) > limit:
        return text[:limit - 1] + "…"
    return text


def _source(row):
    path = row.get("source_file", "")
    line = row.get("line", 0)
    return "%s:%s" % (path, line) if path else ""


def _signature(row):
    if row.get("kind") == "macro":
        return "%s %s" % (row.get("macro_params") and
                          "(%s)" % row["macro_params"] or "",
                          row.get("macro_value", ""))
    return row.get("signature", "")


def _constraints(row):
    values = []
    if row.get("template_params"):
        values.append("template<%s>" % row["template_params"])
    for item in row.get("constraints") or []:
        values.append("enable_if<%s>" % item)
    defaults = row.get("default_args") or {}
    if defaults:
        values.append("defaults=" + ",".join(
            "%s=%s" % (key, defaults[key]) for key in sorted(defaults)))
    return "; ".join(v for v in values if v)


def write_markdown(surface, rows, out_dir):
    base = os.path.join(out_dir, surface)
    os.makedirs(base, exist_ok=True)
    grouped = {}
    for row in rows:
        grouped.setdefault(row.get("module") or "unmapped", []).append(row)
    for module, module_rows in sorted(grouped.items()):
        path = os.path.join(base, "%s.md" % module)
        lines = ["# %s 公开面：%s" % (surface, module), "",
                 "> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。", "",
                 "| kind | qualname | signature | template/constraints | "
                 "多态 | include | source |",
                 "|---|---|---|---|---|---|---|"]
        for row in module_rows:
            polymorphism = []
            for key in ("virtual", "pure", "override", "final", "abstract"):
                if row.get(key):
                    polymorphism.append(key)
            lines.append("| %s | %s | %s | %s | %s | %s | %s |" % (
                _md_cell(row.get("kind")),
                _md_cell(row.get("qualname")),
                _md_cell(_signature(row)),
                _md_cell(_constraints(row)),
                _md_cell(", ".join(polymorphism)),
                _md_cell(", ".join(row.get("include_headers") or [])),
                _md_cell(_source(row)),
            ))
        lines.append("")
        with open(path, "w", encoding="utf-8", newline="") as handle:
            handle.write("\n".join(lines))
    return base


def _surface_counts(rows):
    modules = {}
    kinds = {}
    macros = 0
    unmapped = 0
    for row in rows:
        module = row.get("module") or "unmapped"
        modules[module] = modules.get(module, 0) + 1
        kind = row.get("kind") or ""
        kinds[kind] = kinds.get(kind, 0) + 1
        if module == "unmapped":
            unmapped += 1
        if kind == "macro":
            macros += 1
    return modules, kinds, macros


def write_summary(path, surfaces, unmapped=None):
    lines = ["# API 公开面抽取摘要", "",
             "> 由 `tools/api_surface.py` 生成；完整数据见各 surface 的 CSV/JSONL。", ""]
    unmapped = unmapped or {}
    for surface, rows in surfaces.items():
        modules, kinds, macros = _surface_counts(rows)
        lines += ["## %s" % surface, "",
                  "- 行数：%d" % len(rows),
                  "- 宏：%d" % macros,
                  "- unmapped（已从表过滤）：%d" % unmapped.get(surface, 0), "",
                  "| module | rows |", "|---|---:|"]
        for module in sorted(modules):
            lines.append("| %s | %d |" % (module, modules[module]))
        lines += ["", "| kind | rows |", "|---|---:|"]
        for kind in sorted(kinds):
            lines.append("| %s | %d |" % (kind, kinds[kind]))
        lines.append("")
    parent = os.path.dirname(path)
    if parent:
        os.makedirs(parent, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="") as handle:
        handle.write("\n".join(lines))
