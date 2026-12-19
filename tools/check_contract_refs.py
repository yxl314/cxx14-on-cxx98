#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""契约覆盖对账门禁（contract refs）：A/B 契约行 ↔ 测试标记。

背景
    新测试架构（tests/README.md）以 `docs/test-contract/<模块>.md` 的 A/B 契约行
    为唯一测试来源；每个覆盖契约行的 `TEST()` 上方写机器可读标记：

        // CONTRACT: <契约文件stem>:<行号>        // 例：// CONTRACT: typeindex:A1

    本门禁把「契约表 = 承诺」与「测试标记 = 证据」对上账。它是已删除的旧
    编译期探针门禁（`// CONFORMANCE-ROW` 体系）在新架构下的替代：不再要求
    `tests/api_probe/conformance.hpp` 探针 TU，只要求契约行被测试标记覆盖。

检查规则
  1. 解析 `docs/test-contract/*.md` §1「接口契约表」的 A/B 契约行：
     * 只取 `## 1`/`## §1` 到下一个二级标题之间的表格；
     * 行标识 = 表格第一列（`#` 列）的值（如 `1`、`A1`、`U1`）；
     * 跳过模块概览表、负向清单表、C/D 表（模块概览不在 §1；负向清单在 §3）；
     * 兼容同一小节里「无表头续接表」的写法（第一行直接是数据行）；
     * 类列（`类`/`分类`/`判定`/`A/B/C/D`）缺失时按行标识前缀
       （`A1`/`B3`/`C1`/`D2`）或小节标题（`A 类`/`B 类边界`/`C/D`）判定。
  2. 扫描 `tests/unit/**`、`tests/integration/**`、`tests/cxx14/**` 中的
     `// CONTRACT:` 标记（一行一个，可多行；`.cpp`/`.hpp` 都扫）。
     `tests/cxx14/**` 是 C++14 标准模式对拍目录：其中带 `TEST()` 的标记文件
     可覆盖真实 A/B 行（如 chrono 契约行的 C++14 模式证据），但标记仍须贴在
     含 `TEST()`/`TEST_F()` 的文件上；负向/回归/辅助 TU 不纳入本门禁。
  3. 判定：
     * 每条 A/B「接口契约行」必须至少被一个标记覆盖，否则 FAIL（列出未覆盖行）；
     * 每个标记必须指向真实存在的 A/B 契约行（未知契约文件/未知行号/指向 C/D
       行 = 「幽灵标记」→ FAIL）；
     * 标记所在文件必须真实存在且含 `TEST(`/`TEST_F(`（辅助 TU/头文件上的标记
       = 无法证明有测试 → FAIL）；标记格式非法 → FAIL。
  4. B 类「边界」行（§1 中表头含「契约点」的表格，如 typeindex B1–B3）是
     文档化边界而非可标记的接口行：允许被标记引用（计入覆盖、且必须指向真实
     边界行），但不强制要求标记覆盖（与旧探针门禁的边界行口径一致）。
     其测试证据引用由契约文档自身维护，本门禁不越界判定。

过渡期说明
    当前仓库只有 typeindex 模块完成了重写，其余模块的 A/B 行必然未覆盖：默认
    全量运行 FAIL 是如实结果（报告未覆盖清单），不是工具缺陷；`--module
    typeindex` 必须 PASS。

用法
    python3 tools/check_contract_refs.py --repo .
    python3 tools/check_contract_refs.py --repo . --module typeindex
    python3 tools/check_contract_refs.py --repo . --json
    python3 tools/check_contract_refs.py --selftest
退出码：0 = 对账通过；1 = 存在未覆盖行/幽灵标记/非法标记；2 = 用法或环境错误。
"""
from __future__ import print_function

import argparse
import json
import os
import re
import shutil
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)

from gate import profile                                    # noqa: E402
from gate.console import configure_stdio  # noqa: E402
from gate.layout import (EXIT_FAIL, EXIT_OK, EXIT_USAGE,    # noqa: E402
                         resolve_repo)
from gate.markdown import (find_column, is_divider_row,     # noqa: E402
                           split_cells, strip_md)
from gate.results import Results                            # noqa: E402
from gate.selftest import SelfChecks                        # noqa: E402
from gate.source import (iter_files, read_text, rel_posix,  # noqa: E402
                         write_text)

PROF = profile.load()

CONTRACT_DIR = PROF.contract_dir
UNIT_DIR = PROF.test("unit_dir", "tests/unit")
INTEGRATION_DIR = PROF.test("integration_dir", "tests/integration")
STD14_DIR = PROF.test("std14_dir", "tests/cxx14")
# 注意：tests/regression（回归测试）刻意不纳入本门禁。回归用例用
# `// REGRESSION: HUNT-...` 标记固化已修复缺陷的行为，不承接 §1 契约行的覆盖
# 证据（契约覆盖由 unit/integration/cxx14 的 `// CONTRACT:` 标记承担）。
# 详见 tests/regression/README.md 与 tests/README.md「回归测试」小节。

# ---------------------------------------------------------------- 契约行解析 --
SECTION1_RE = re.compile(r"^##(?!#)\s+(?:§\s*)?1(?:[.\s]|$)")
SECTION2_RE = re.compile(r"^##(?!#)\s+(?:§\s*)?2(?:[.\s]|$)")
HEADING_RE = re.compile(r"^#{1,6}\s")
ROW_ID_RE = re.compile(r"^[A-Za-z]{0,3}\d+$")
CLASS_VALUE_RE = re.compile(r"^([ABCD])(?![A-Za-z0-9_])")
ROW_CLASS_RE = re.compile(r"^([ABCD])(?:[0-9]+|[-_.].*)$")
BOUNDARY_HDR_RE = re.compile(r"契约点")
NONSTANDARD_HEADING_RE = re.compile(r"非标准|兼容设施|detail\s*命名空间")
# 标记：// CONTRACT: <stem>:<row>（行尾允许附加说明文字）。
MARKER_RE = re.compile(
    r"^[ \t]*//[ \t]*CONTRACT[ \t]*:[ \t]*"
    r"([A-Za-z0-9][A-Za-z0-9_.-]*)[ \t]*:[ \t]*"
    r"([A-Za-z0-9][A-Za-z0-9_.-]*)")
MARKER_PREFIX_RE = re.compile(r"^[ \t]*//[ \t]*CONTRACT[ \t]*:")
TEST_RE = re.compile(r"\bTEST(?:_F)?\s*\(")

CONTRACT_EXCLUDE = ("README.md", "_TEMPLATE.md")
MARKER_EXTS = (".cpp", ".hpp")


def _natural_key(rid):
    """A1/A2/A10、1/2/10 的自然序。"""
    m = re.match(r"^([A-Za-z]*)(\d+)$", rid)
    if m:
        return (0, m.group(1), int(m.group(2)), rid)
    return (1, rid, 0, rid)


def _section_one(lines):
    """返回 §1 的文本行；找不到 §1 返回 None。"""
    start = None
    for i, ln in enumerate(lines):
        if SECTION1_RE.match(ln):
            start = i
            break
    if start is None:
        return None
    end = len(lines)
    for j in range(start + 1, len(lines)):
        if SECTION2_RE.match(lines[j]) or re.match(r"^##(?!#)\s", lines[j]):
            end = j
            break
    return lines[start + 1:end]


def _tables_with_heading(section_lines):
    """把 §1 内的 markdown 表格分组，并带上所在标题（类列缺失时判定用）。"""
    out, ctx, i = [], "", 0
    while i < len(section_lines):
        line = section_lines[i]
        if HEADING_RE.match(line):
            ctx = line.strip()
        if not line.strip().startswith("|"):
            i += 1
            continue
        j = i
        while j < len(section_lines) and section_lines[j].strip().startswith("|"):
            j += 1
        out.append((ctx, section_lines[i:j]))
        i = j
    return out


def _parse_class(value):
    """类列取值 → A/B/C/D（容忍 `**B**`、`A（B 边界）`、`B/C`、`C（拒绝）`）。"""
    m = CLASS_VALUE_RE.match(strip_md(value))
    return m.group(1) if m else ""


def _heading_nonstandard(ctx):
    """非标准/兼容设施小节：行可登记但不在 A/B 行覆盖分母。"""
    return bool(NONSTANDARD_HEADING_RE.search(ctx or ""))


def _heading_class(ctx):
    """从小节标题推断表格的类（类列缺失时使用）。"""
    if re.search(r"C\s*/\s*D|C/D", ctx):
        return "C"
    if re.search(r"\bB\s*类", ctx):
        return "B"
    if re.search(r"\bA\s*类", ctx):
        return "A"
    return ""


def _class_column(header):
    idx = find_column(header, r"^(?:类|分类|判定|类别)$")
    if idx is None:
        idx = find_column(header, r"A\s*/\s*B\s*/\s*C\s*/\s*D")
    return idx


def _table_meta(ctx, table_lines):
    """表头 → (class_idx, is_boundary, heading_class)；不是 `#` 表返回 None。"""
    if not table_lines:
        return None
    header = [strip_md(c) for c in split_cells(table_lines[0])]
    if len(header) < 2 or header[0] not in ("#", "编号"):
        return None
    is_boundary = bool(any(BOUNDARY_HDR_RE.search(h) for h in header))
    is_boundary = is_boundary or _heading_nonstandard(ctx)
    return (_class_column(header), is_boundary, _heading_class(ctx))


def _row_class(cells, meta):
    """数据行的 A/B/C/D 类：类列 → 小节标题 → 行标识前缀，逐级回退。"""
    class_idx, _is_boundary, heading_cls = meta
    if class_idx is not None and class_idx < len(cells):
        cls = _parse_class(cells[class_idx])
        if cls:
            return cls
    if heading_cls:
        return heading_cls
    m = ROW_CLASS_RE.match(strip_md(cells[0]))
    return m.group(1) if m else ""


def _row_entry(cells, meta):
    """表格数据行 → (rid, entry)；非数据行/类无法判定返回 None。"""
    _class_idx, is_boundary, _heading_cls = meta
    if not cells or is_divider_row(cells):
        return None
    rid = strip_md(cells[0])
    if not rid or not ROW_ID_RE.match(rid):
        return None
    cls = _row_class(cells, meta)
    if not cls:
        return None
    entry = {"class": cls,
             "required": (not is_boundary) and cls in ("A", "B"),
             "boundary": is_boundary}
    return rid, entry


def _merge_entry(rows, rid, entry):
    """同一标识重复出现（续接表/重复表）时取更严格口径后合并。"""
    old = rows.get(rid)
    if old:
        entry["required"] = old["required"] or entry["required"]
        entry["boundary"] = old["boundary"] and entry["boundary"]
    rows[rid] = entry


def _parse_table(ctx, table_lines, meta):
    """解析一个表格；返回 (rows, meta)。"""
    rows = {}
    if meta is None:
        meta = _table_meta(ctx, table_lines)
        if meta is None:
            return rows, None
        data_lines = table_lines[1:]
    else:
        data_lines = table_lines       # 同一小节的无表头续接表
    for line in data_lines:
        item = _row_entry(split_cells(line), meta)
        if item:
            _merge_entry(rows, item[0], item[1])
    return rows, meta


def _is_table_start(ctx, table_lines, meta):
    """判断表格是否应被解析（`#` 表头，或同小节续接数据表）。"""
    first = split_cells(table_lines[0]) if table_lines else []
    first_cell = strip_md(first[0]) if first else ""
    if first_cell in ("#", "编号"):
        return True
    return bool(meta is not None and ROW_ID_RE.match(first_cell))


def parse_contract(path):
    """解析一个契约文件 §1 的 A/B/C/D 契约行。

    返回 {"rows": {rid: {...}}}；找不到 §1 时返回错误的 rows 为空 + error。
    """
    section = _section_one(read_text(path).splitlines())
    if section is None:
        return {"rows": {}, "error": "找不到 `## 1`/`## §1` 接口契约表节标题"}
    rows = {}
    last_ctx, meta = None, None
    for ctx, table_lines in _tables_with_heading(section):
        if ctx != last_ctx:
            meta = None
            last_ctx = ctx
        if not _is_table_start(ctx, table_lines, meta):
            continue
        table_rows, new_meta = _parse_table(ctx, table_lines, meta)
        if new_meta is not None:
            meta = new_meta
        for rid, entry in table_rows.items():
            _merge_entry(rows, rid, entry)
    return {"rows": rows, "error": ""}


# ---------------------------------------------------------------- 契约文件表 --
def collect_contracts(root):
    """返回 [{"stem", "path", "rel"}]（仓库 docs/test-contract/*.md）。"""
    docs = os.path.join(root, CONTRACT_DIR)
    if not os.path.isdir(docs):
        return None
    out = []
    for name in sorted(os.listdir(docs)):
        if not name.endswith(".md") or name in CONTRACT_EXCLUDE:
            continue
        path = os.path.join(docs, name)
        out.append({"stem": name[:-3], "path": path,
                    "rel": rel_posix(path, root)})
    return out


def select_contracts(contracts, module):
    """--module 过滤：模块名精确匹配 stem，或匹配 `container-*` 这类分包 stem。"""
    if not module:
        return list(contracts), ""
    stems = [c["stem"] for c in contracts]
    if module in stems:
        return [c for c in contracts if c["stem"] == module], ""
    picked = [c for c in contracts if c["stem"].startswith(module + "-")]
    if picked:
        return picked, ""
    return [], ("未知模块 %r：契约目录里没有 stem 为 %r 或 %r-* 的契约文件"
                "（现有：%s）" % (module, module, module, ", ".join(stems)))


# ------------------------------------------------------------------- 标记扫描 --
def _scan_marker_file(path, root):
    """扫描单个文件；返回 (markers, malformed, has_test)。"""
    rel = rel_posix(path, root)
    text = read_text(path)
    markers, malformed = [], []
    for lineno, line in enumerate(text.splitlines(), 1):
        if "CONTRACT:" not in line:
            continue
        m = MARKER_RE.search(line)
        if m:
            markers.append({"rel": rel, "line": lineno,
                            "stem": m.group(1), "row": m.group(2)})
        elif MARKER_PREFIX_RE.match(line):
            # 只把「看起来就是标记」的行判非法；正文提到 CONTRACT: 的说明性
            # 注释（如 `// 上方用 X 标明`）不计非法。
            malformed.append("%s:%d: %s" % (rel, lineno, line.strip()))
    return markers, malformed, bool(TEST_RE.search(text))


def scan_markers(root, layout, stems=None):
    """扫描 tests/unit/**、tests/integration/**、tests/cxx14/** 的契约标记。

    始终扫描整棵测试树（契约 stem 与测试目录不保证同名：如 stem
    `container-associative` 的测试在 `tests/unit/container/`），再按 stems
    过滤（None = 不过滤）。返回 (markers, malformed, marker_files)。
    """
    scan_roots = []
    for sub in (UNIT_DIR, INTEGRATION_DIR, STD14_DIR):
        base = os.path.join(layout.src, sub)
        if os.path.isdir(base):
            scan_roots.append(base)
    markers, malformed, marker_files = [], [], {}
    for base in scan_roots:
        for path in iter_files(base, MARKER_EXTS):
            found, bad, has_test = _scan_marker_file(path, root)
            if stems is not None:
                found = [m for m in found if m["stem"] in stems]
            markers.extend(found)
            malformed.extend(bad)
            if found:
                marker_files[found[0]["rel"]] = {
                    "count": len(found), "has_test": has_test}
    return markers, malformed, marker_files


# --------------------------------------------------------------------- 判定 --
def m_cover(stem, rid, markers):
    return any(m["stem"] == stem and m["row"] == rid for m in markers)


def _parse_selected(selected):
    """解析选中的契约文件；返回 (parsed, parse_errors)。"""
    parsed, errors = {}, []
    for c in selected:
        info = parse_contract(c["path"])
        parsed[c["stem"]] = info["rows"]
        if info["error"]:
            errors.append("%s：%s" % (c["rel"], info["error"]))
    return parsed, errors


def _ghost_markers(parsed, markers):
    """幽灵标记：未知契约文件 / 未知行号 / 指向 C/D 行。"""
    ghosts = []
    for m in markers:
        rows = parsed.get(m["stem"])
        if rows is None:
            ghosts.append("%s:%d: 契约文件 %r 不存在（幽灵标记）"
                          % (m["rel"], m["line"], m["stem"]))
            continue
        entry = rows.get(m["row"])
        if entry is None:
            ghosts.append("%s:%d: %s:%s 行号不存在（幽灵标记）"
                          % (m["rel"], m["line"], m["stem"], m["row"]))
        elif entry["class"] not in ("A", "B"):
            ghosts.append("%s:%d: %s:%s 是 %s 类行，标记只能指向 A/B 行"
                          % (m["rel"], m["line"], m["stem"], m["row"],
                             entry["class"]))
    return ghosts


def _testless_files(marker_files):
    """标记落在不含 TEST()/TEST_F() 的文件上（无法证明有测试）。"""
    bad = []
    for rel, info in sorted(marker_files.items()):
        if info["count"] and not info["has_test"]:
            bad.append("%s：含 %d 个契约标记但不含 TEST()/TEST_F()"
                       "（标记必须贴在测试用例文件中）"
                       % (rel, info["count"]))
    return bad


def _coverage_rows(selected, parsed, markers):
    """按契约文件统计 A/B 接口行覆盖。"""
    coverage = []
    for c in selected:
        rows = parsed[c["stem"]]
        required = set(rid for rid, e in rows.items() if e["required"])
        covered = set(rid for rid in required
                      if m_cover(c["stem"], rid, markers))
        coverage.append({
            "stem": c["stem"],
            "rel": c["rel"],
            "ab_rows": len(rows),
            "required": sorted(required, key=_natural_key),
            "covered": sorted(covered, key=_natural_key),
            "uncovered": sorted(required - covered, key=_natural_key),
            "boundary_rows": sorted(
                rid for rid, e in rows.items()
                if e["boundary"] and e["class"] in ("A", "B")),
        })
    return coverage


def evaluate(repo_arg, module=None):
    """执行对账；返回结果字典（含 ok/exit）。"""
    layout = resolve_repo(repo_arg, PROF.package, tool="check_contract_refs")
    root = layout.root
    contracts = collect_contracts(root)
    if contracts is None:
        return {"env_error": "找不到契约目录：%s（--repo 是否为仓库根？）"
                             % os.path.join(root, CONTRACT_DIR)}
    selected, err = select_contracts(contracts, module)
    if err:
        return {"env_error": err}
    selected_stems = set(c["stem"] for c in selected)
    parsed, parse_errors = _parse_selected(selected)
    markers, malformed, marker_files = scan_markers(root, layout, selected_stems)
    filtered = [m for m in markers
                if (m["stem"] in selected_stems if module else True)]
    # 幽灵标记必须在「按 stem 过滤之前」的全量标记里查：未知契约文件（stem 不
    # 在任何契约文件中）会被 selected_stems 过滤掉，导致 `--selftest` 的
    # ghost_file 反例漏判（未知契约文件应 FAIL）。--module 下只忽略「已知但
    # 未选中」的 stem，未知 stem 仍判幽灵。
    all_stems = set(c["stem"] for c in contracts)
    all_markers, _all_bad, _all_files = scan_markers(root, layout, None)
    ghost_scope = [m for m in all_markers
                   if m["stem"] in selected_stems or m["stem"] not in all_stems]
    ghosts = _ghost_markers(parsed, ghost_scope)
    testless = _testless_files(marker_files)
    coverage = _coverage_rows(selected, parsed, filtered)
    ok = not (parse_errors or ghosts or testless or malformed
              or any(c["uncovered"] for c in coverage))
    return {
        "repo": root,
        "contract_dir": CONTRACT_DIR,
        "module": module or "",
        "contracts": coverage,
        "parse_errors": parse_errors,
        "markers": len(filtered),
        "marker_files": len(marker_files),
        "ghosts": ghosts,
        "testless": testless,
        "malformed": malformed,
        "ok": ok,
        "exit": EXIT_OK if ok else EXIT_FAIL,
    }


# --------------------------------------------------------------------- 报告 --
def _add_result_rows(results, payload):
    """把对账结果登记为 Results 的逐项 PASS/FAIL 行。"""
    for c in payload["contracts"]:
        bad = c["uncovered"]
        results.add(
            "%s A/B 接口契约行覆盖" % c["stem"],
            "覆盖 %d/%d" % (len(c["required"]) - len(bad), len(c["required"])),
            not bad,
            "未覆盖 %d 行：%s" % (len(bad), ", ".join(bad[:12])),
            klass=("A" if bad else None))
    results.add("契约文档可解析（§1 接口契约表）",
                "%d 个文件" % len(payload["contracts"]),
                not payload["parse_errors"],
                "；".join(payload["parse_errors"][:3]),
                klass=("A" if payload["parse_errors"] else None))
    results.add("契约标记指向真实 A/B 行（无幽灵标记）",
                "%d 个标记" % payload["markers"], not payload["ghosts"],
                "；".join(payload["ghosts"][:3]),
                klass=("A" if payload["ghosts"] else None))
    results.add("契约标记所在文件含 TEST()/TEST_F()",
                "%d 个标记文件" % payload["marker_files"],
                not payload["testless"], "；".join(payload["testless"][:3]),
                klass=("A" if payload["testless"] else None))
    results.add("契约标记格式合法", "", not payload["malformed"],
                "；".join(payload["malformed"][:3]),
                klass=("A" if payload["malformed"] else None))


def _print_details(payload):
    """打印未覆盖/幽灵/无 TEST/非法标记明细（人工可复核）。"""
    uncovered_any = [c for c in payload["contracts"] if c["uncovered"]]
    if uncovered_any:
        print("\n未覆盖契约行（按文件；B 边界行不强制要求标记）：")
        for c in uncovered_any:
            print("  %s: %s" % (c["stem"], ", ".join(c["uncovered"])))
    for title, key in (("契约文件解析失败", "parse_errors"),
                       ("幽灵标记（必须指回真实 A/B 行）", "ghosts"),
                       ("标记落在无 TEST() 的文件上", "testless"),
                       ("非法标记格式", "malformed")):
        if payload[key]:
            print("\n%s：" % title)
            for item in payload[key]:
                print("  - %s" % item)


def report(payload):
    """人工报告：Results 逐项 PASS/FAIL + 明细 + 统一小结。"""
    if payload.get("env_error"):
        print("check_contract_refs: ERROR: %s" % payload["env_error"])
        return EXIT_USAGE
    print("== 契约覆盖对账（contract refs；profile=%s）" % PROF.name)
    print("   仓库根：%s" % payload["repo"])
    total_ab = sum(len(c["required"]) for c in payload["contracts"])
    total_boundary = sum(len(c["boundary_rows"]) for c in payload["contracts"])
    print("   契约目录：%s；模块：%s"
          % (payload["contract_dir"], payload["module"] or "（全量）"))
    print("   契约文件：%d 个；A/B 接口契约行：%d 条；B 边界行：%d 条；"
          "契约标记：%d 个（%d 个文件）"
          % (len(payload["contracts"]), total_ab, total_boundary,
             payload["markers"], payload["marker_files"]))
    results = Results()
    _add_result_rows(results, payload)
    _print_details(payload)
    print("")
    return results.summary()


# ------------------------------------------------------------------- 自检 --
_FIXTURE_CONTRACT = """\
# demo 模块测试契约

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | demo |
| 测试目录 | `tests/unit/demo/` |

## 1. 接口契约表

### 1.1 主接口（A 类）

| # | 接口签名 | 类 | 标准条款 | 测试用例 |
|---|---|---|---|---|
| A1 | `demo::f()` | A | [demo] | `demo_test.cpp:TEST(Demo, F)` |
| A2 | `demo::g()` | A | [demo] | `demo_test.cpp:TEST(Demo, G)` |
| A3 | `demo::h()` | B | [demo] | `demo_test.cpp:TEST(Demo, H)` |

### 1.2 B 类边界（已文档化）

| # | 契约点 | 类 | 边界说明 | 测试/登记 |
|---|---|---|---|---|
| B1 | 边界一 | B | 宿主 ABI 决定 | `demo_test.cpp:TEST(Demo, Boundary)` |
| B2 | 边界二 | B | 实现定义 | `demo_test.cpp:TEST(Demo, Boundary2)` |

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

_FIXTURE_TEST = """\
#include <cxx14/demo/demo.hpp>
#include <gtest/gtest.h>

// CONTRACT: demo:A1
TEST(Demo, F) { EXPECT_EQ(2, 1 + 1); }

// CONTRACT: demo:A2
TEST(Demo, G) { EXPECT_EQ(3, 1 + 2); }

// CONTRACT: demo:B1 —— 边界一（B 边界行允许被标记，不强制）
TEST(Demo, Boundary) { EXPECT_EQ(4, 2 + 2); }
"""

_FIXTURE_CLEAN_FILES = {
    "include/cxx14/cxx14.hpp": "// umbrella\n",
    "include/cxx14/demo/demo.hpp": "// aggregate\n",
    "cmake/.keep": "",
    "docs/test-contract/demo.md": _FIXTURE_CONTRACT,
    "tests/unit/demo/demo_test.cpp": _FIXTURE_TEST,
    "tests/unit/demo/demo_test_tu1.cpp": "int demo_aux = 0;\n",
    "tests/integration/demo_flow_test.cpp":
        "// CONTRACT: demo:B1\nTEST(DemoFlow, Flow) { EXPECT_EQ(1, 1); }\n",
    # C++14 标准模式对拍目录：A3 仅由 cxx14 标记覆盖（证明纳入扫描）。
    "tests/cxx14/demo/demo_cxx14_test.cpp":
        "// CONTRACT: demo:A3\n"
        "TEST(DemoCxx14, H) { EXPECT_TRUE(true == true); }\n",
}


def _build_fixture(base):
    for rel, text in _FIXTURE_CLEAN_FILES.items():
        write_text(os.path.join(base, rel), text)
    return base


def _selftest_clean(checks):
    """合规合成树：对账 PASS；B 边界行不被强制要求覆盖。"""
    tmp = tempfile.mkdtemp(prefix="contract-refs-clean-")
    try:
        good = _build_fixture(os.path.join(tmp, "good"))
        payload = evaluate(good)
        checks.expect("合规合成树对账通过", payload.get("ok") is True,
                      "uncovered=%s ghosts=%s testless=%s malformed=%s"
                      % ([c["uncovered"] for c in payload.get("contracts", [])],
                         payload.get("ghosts"), payload.get("testless"),
                         payload.get("malformed")))
        checks.expect("合规合成树 --module demo 通过",
                      evaluate(good, "demo").get("ok") is True)
        checks.expect(
            "B 边界行不强制覆盖（B2 未标记仍 PASS）",
            any(not c["uncovered"] for c in payload.get("contracts", [])))
        checks.expect("tests/cxx14 的契约标记纳入扫描并覆盖 A3（A/B 3/3）",
                      bool(payload.get("contracts"))
                      and len(payload["contracts"][0]["covered"]) == 3)
        checks.expect("未知 --module 报用法错误",
                      bool(evaluate(good, "nosuch").get("env_error")))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def _selftest_failures(checks):
    """四类反例：未覆盖行 / 幽灵标记 / 无 TEST 文件 / 非法标记格式。"""
    tmp = tempfile.mkdtemp(prefix="contract-refs-bad-")
    try:
        def mutate(name, rel, text):
            root = _build_fixture(os.path.join(tmp, name))
            write_text(os.path.join(root, rel), text)
            return root

        uncovered = mutate("uncovered", "tests/unit/demo/demo_test.cpp",
                           _FIXTURE_TEST.replace("// CONTRACT: demo:A2\n", ""))
        got = evaluate(uncovered)
        checks.expect("未覆盖 A/B 行被判 FAIL", got.get("ok") is False,
                      str(got.get("contracts")))
        checks.expect("未覆盖清单含 A2",
                      bool(got.get("contracts"))
                      and "A2" in got["contracts"][0]["uncovered"])

        for name, marker, label in (
                ("ghost_row", "// CONTRACT: demo:A99\n", "幽灵行号"),
                ("ghost_c", "// CONTRACT: demo:C1\n", "标记指向 C/D 行"),
                ("ghost_file", "// CONTRACT: nosuch:A1\n", "未知契约文件")):
            root = mutate(name, "tests/unit/demo/%s_test.cpp" % name,
                          marker + "TEST(Demo, X) { EXPECT_EQ(1, 1); }\n")
            got = evaluate(root)
            checks.expect("%s 被判 FAIL" % label,
                          got.get("ok") is False and bool(got.get("ghosts")),
                          str(got.get("ghosts")))

        no_test = mutate("no_test", "tests/unit/demo/demo_aux_tu.cpp",
                         "// CONTRACT: demo:A1\nint demo_aux_tu = 0;\n")
        got = evaluate(no_test)
        checks.expect("标记落在无 TEST() 文件上被判 FAIL",
                      got.get("ok") is False and bool(got.get("testless")),
                      str(got.get("testless")))

        bad_marker = mutate("bad_marker", "tests/unit/demo/bad_marker_test.cpp",
                            "// CONTRACT: demo\n"
                            "TEST(Demo, M) { EXPECT_EQ(1, 1); }\n")
        got = evaluate(bad_marker)
        checks.expect("非法标记格式被判 FAIL",
                      got.get("ok") is False and bool(got.get("malformed")),
                      str(got.get("malformed")))

        # C++14 目录同样要求标记贴在含 TEST() 的文件上（无 TEST 仍报错）。
        cxx14_notest = mutate("cxx14_notest",
                              "tests/cxx14/demo/demo_cxx14_aux.cpp",
                              "// CONTRACT: demo:A3\nint demo_aux = 0;\n")
        got = evaluate(cxx14_notest)
        checks.expect("tests/cxx14 标记落在无 TEST() 文件上被判 FAIL",
                      got.get("ok") is False and bool(got.get("testless")),
                      str(got.get("testless")))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def selftest():
    """合成树自检：合规树 PASS；未覆盖/幽灵/无 TEST/非法格式 均真实 FAIL。"""
    checks = SelfChecks()
    _selftest_clean(checks)
    _selftest_failures(checks)
    return checks.report("合规树 PASS；未覆盖/幽灵/无 TEST/非法格式均真实 FAIL")


# --------------------------------------------------------------------- CLI --
def main():
    configure_stdio()
    ap = argparse.ArgumentParser(
        description="契约覆盖对账：docs/test-contract §1 A/B 契约行 ↔ "
                    "tests/** 的 // CONTRACT: 标记")
    ap.add_argument("--repo", default=None,
                    help="仓库根或 src 目录（默认：本工具上一级）")
    ap.add_argument("--module", default="",
                    help="只对账某个模块（契约文件 stem 精确匹配，或 "
                         "container-* 这类分包前缀；缺省=全量）")
    ap.add_argument("--json", action="store_true",
                    help="输出机器可读 JSON（不打印人工报告）")
    ap.add_argument("--selftest", action="store_true",
                    help="合成树自检（不扫描真实仓库）")
    args = ap.parse_args()

    if args.selftest:
        return selftest()

    payload = evaluate(args.repo or ".", args.module or None)
    if args.json:
        print(json.dumps(payload, ensure_ascii=False, indent=2))
        return payload.get("exit", EXIT_FAIL)
    return report(payload)


if __name__ == "__main__":
    sys.exit(main())
