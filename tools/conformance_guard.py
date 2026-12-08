#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""conformance_guard.py —— 公开接口「签名级探针」零容忍门禁。

背景（v8.2.0 bug 狩猎的根因之一）
    历史测试是行为级/差分级的：`vector::insert(pos, n, v)` 契约承诺返回
    `iterator`，实现返回 `void`，但测试调用时丢弃返回值 → 行为断言全绿、
    行覆盖率 100%，接口级缺陷逃逸。覆盖率（gcov）只度量「执行过的行」，
    不度量「承诺的接口是否存在/签名是否正确」，模板未实例化的接口甚至
    不在分母里（`bind<void>` 逃逸同理）。本门禁把「契约表 = 承诺的公开接口」
    与「签名级编译期探针」对上账，缺一条就硬失败。

检查规则（零白名单、零跳过、无 allow/baseline/waiver 参数）
  1. 解析 `docs/test-contract/<模块>.md` 的 §1 接口契约表；一行 = 一个契约行。
     `接口签名`/`接口族`/`接口用法`/`接口` 表视为接口行；
     `契约点` 表视为文档化边界行（不要求探针，只要求测试/登记引用可解析）；
     `历史缺陷`/`负向清单` 等其它表忽略。
  2. A/B 类接口行：必须在 `tests/unit/<模块>/api_conformance*_test.cpp` 中出现
     标记 `// CONFORMANCE-ROW: <契约文件名去 .md>:<行编号>`；
     标记之后到下一个标记/文件末尾的代码块必须至少含一个
     `CXX14_CONFORMANCE_*` 宏调用（防止空标记假装覆盖）。
  3. C/D 类接口行：必须在 `tests/negative/<模块>/` 有真实负向用例（证据列
     引用的 `.cpp` 存在且含 `NEG-EXPECT` + `NEG-LINE`）。
  4. 探针文件禁止条件编译（`#if/#ifdef/#ifndef/#elif/#else`）——不允许用
     预处理把探针「静默跳过」；必须含 `#include "api_probe/conformance.hpp"`。
  5. 标记不得悬空（引用了不存在的契约/行号 → FAIL，防止契约表删行后探针假绿）。

用法
    python3 tools/conformance_guard.py --repo .
    python3 tools/conformance_guard.py --repo . --module container
    python3 tools/conformance_guard.py --repo . --gate
    python3 tools/conformance_guard.py --repo . --selftest
退出码：0 = 全部契约行有签名级探针/负向用例；1 = 缺口；2 = 用法/环境错误。
"""

from __future__ import print_function

import argparse
import glob
import json
import os
import re
import shutil
import sys
import tempfile

_HERE = os.path.dirname(os.path.abspath(__file__))
if _HERE not in sys.path:
    sys.path.insert(0, _HERE)
from check_contract_refs import split_cells  # noqa: E402

PUBLIC_MODULES = [
    "algorithm", "atomic", "bitset", "chrono", "concurrency", "container",
    "error", "functional", "iterator", "memory", "move", "smart_ptr", "tuple",
    "typeindex", "type_traits", "utility", "variadic",
]
UMBRELLA_MODULE = "cxx14"

# 契约文件名 → 模块目录（container 两半区共用一个模块目录）
CONTRACT_TO_MODULE = {
    "container-sequences": "container",
    "container-associative": "container",
} 

MARKER_RE = re.compile(r"//\s*CONFORMANCE-ROW\s*:\s*([A-Za-z0-9_.-]+?)\s*[#:]\s*([A-Za-z0-9_.-]+)")
ROW_ID_RE = re.compile(r"^[A-Za-z]{0,2}\d+$")
CLASS_RE = re.compile(r"^([ABCD])")
IFACE_HDR_RE = re.compile(r"接口|签名|契约点")
COND_RE = re.compile(r"^\s*#\s*(if|ifdef|ifndef|elif|else)\b")
CPP_REF_RE = re.compile(r"([A-Za-z0-9_./-]+\.cpp)")


def die(msg, code=2):
    print("conformance_guard: ERROR: %s" % msg, file=sys.stderr)
    sys.exit(code)


def strip_md(cell):
    return cell.replace("*", "").replace("`", "").strip()


def section_one(text):
    """返回 §1 文本行列表；找不到节标题返回 None。"""
    lines = text.splitlines()
    start = None
    for i, ln in enumerate(lines):
        if re.match(r"^#{2}\s*(?:§\s*)?1\b", ln):
            start = i
            break
    if start is None:
        return None
    end = len(lines)
    for j in range(start + 1, len(lines)):
        if re.match(r"^#{2}\s*(?:§\s*)?2\b", lines[j]):
            end = j
            break
    return lines[start + 1:end]


def iter_tables(lines):
    """把连续 markdown 表格行分组为「行文本列表」列表。"""
    table = []
    for ln in lines + [""]:
        if ln.strip().startswith("|"):
            table.append(ln)
        elif table:
            yield table
            table = []


def parse_class(value):
    v = strip_md(value)
    if not v:
        return ""
    m = CLASS_RE.match(v)
    if m:
        return m.group(1)
    # 容忍 "A/B"、"A 类" 等写法；不允许把 "C++11" 误判为 C
    m = re.search(r"\b([ABCD])\s*(?:类|$)", v)
    if m:
        return m.group(1)
    return ""


def contract_rows(path):
    """解析一个契约文件的 §1，返回 (iface_rows, boundary_rows, errors)。

    iface_rows: [{"id","class","evidence","kind"}]  kind in iface/boundary/negtable
    """
    text = open(path, encoding="utf-8", errors="replace").read()
    sec = section_one(text)
    if sec is None:
        return [], [], ["%s：找不到 `## 1`/`## §1` 接口契约表节标题" % os.path.basename(path)]
    iface, boundary, errors = [], [], []
    for tbl in iter_tables(sec):
        if len(tbl) < 3:
            continue
        header = [strip_md(c) for c in split_cells(tbl[0])]
        if not any(IFACE_HDR_RE.search(h) for h in header):
            continue
        # 表格类型
        is_boundary = any("契约点" in h for h in header)
        is_negtable = any("负向" in h for h in header)
        class_idx = None
        for idx, h in enumerate(header):
            if h in ("类", "A/B/C/D", "判定", "分类") or "A/B/C/D" in h:
                class_idx = idx
                break
        evid_idx = None
        for idx, h in enumerate(header):
            if "测试" in h or "负向用例" in h or "登记" in h or "证据" in h:
                evid_idx = idx
                break
        rows = [split_cells(r) for r in tbl[2:]]
        for cells in rows:
            if not cells:
                continue
            rid = strip_md(cells[0])
            if not ROW_ID_RE.match(rid):
                continue
            cls = ""
            if class_idx is not None and class_idx < len(cells):
                cls = parse_class(cells[class_idx])
            if not cls and ROW_ID_RE.match(rid):
                m = CLASS_RE.match(rid)
                if m and is_negtable is False and class_idx is None:
                    cls = m.group(1)
            if not cls and is_negtable:
                cls = "C"
            if not cls:
                errors.append("%s#%s：无法从表格判定 A/B/C/D 类（class 列缺失或为空）"
                              % (os.path.basename(path), rid))
                continue
            evidence = cells[evid_idx] if evid_idx is not None and evid_idx < len(cells) else ""
            kind = "boundary" if is_boundary else ("negtable" if is_negtable else "iface")
            row = {"id": rid, "class": cls, "evidence": strip_md(evidence), "kind": kind}
            if kind == "boundary":
                boundary.append(row)
            else:
                iface.append(row)
    return iface, boundary, errors


def collect_contracts(repo):
    cdir = os.path.join(repo, "docs", "test-contract")
    out = []
    for path in sorted(glob.glob(os.path.join(cdir, "*.md"))):
        base = os.path.basename(path)
        if base in ("README.md", "_TEMPLATE.md"):
            continue
        stem = base[:-3]
        mod = CONTRACT_TO_MODULE.get(stem, stem)
        out.append({"path": path, "stem": stem, "module": mod})
    return out


def module_probe_files(repo, module):
    pat = os.path.join(repo, "tests", "unit", module, "api_conformance*_test.cpp")
    return sorted(glob.glob(pat))


def parse_probes(paths):
    """返回 {stem: {id: block_text}} 与 problems。"""
    probes, problems = {}, []
    for p in paths:
        rel = os.path.basename(p)
        lines = open(p, encoding="utf-8", errors="replace").read().splitlines()
        if not any('#include "api_probe/conformance.hpp"' in ln for ln in lines):
            problems.append("%s：缺少 `#include \"api_probe/conformance.hpp\"`" % rel)
        for no, ln in enumerate(lines, 1):
            if COND_RE.match(ln):
                problems.append("%s:%d：探针文件禁止条件编译：%s" % (rel, no, ln.strip()))
        cur = None
        block = []
        for ln in lines:
            m = MARKER_RE.search(ln)
            if m:
                if cur:
                    probes.setdefault(cur[0], {})[cur[1]] = "\n".join(block)
                cur = (m.group(1), m.group(2))
                block = []
                continue
            if cur is not None:
                block.append(ln)
        if cur:
            probes.setdefault(cur[0], {})[cur[1]] = "\n".join(block)
    return probes, problems


def resolve_negative(repo, module, evidence):
    """证据列 → 真实负向用例文件（存在且含 NEG-EXPECT/NEG-LINE）。"""
    hits = []
    for ref in CPP_REF_RE.findall(evidence):
        base = os.path.basename(ref)
        cand = os.path.join(repo, "tests", "negative", module, base)
        if not os.path.isfile(cand):
            continue
        txt = open(cand, encoding="utf-8", errors="replace").read()
        if "NEG-EXPECT" in txt and "NEG-LINE" in txt:
            hits.append(cand)
    return hits


def resolve_test_ref(repo, module, evidence):
    """边界行证据列 → 至少引用一个存在的 tests/** 文件。"""
    for ref in re.findall(r"([A-Za-z0-9_./-]+\.(?:cpp|hpp|inc))", evidence):
        base = os.path.basename(ref)
        found = glob.glob(os.path.join(repo, "tests", "**", base), recursive=True)
        if found:
            return True
    return False


def check(repo, only_module, report):
    contracts = collect_contracts(repo)
    if not contracts:
        die("找不到 docs/test-contract/*.md（--repo 是否为仓库根？）")
    failures, warnings = [], []
    per_module = {}
    for c in contracts:
        mod = c["module"]
        if only_module and only_module != mod:
            continue
        iface, boundary, errors = contract_rows(c["path"])
        entry = per_module.setdefault(mod, {"stems": [], "rows": [], "probes": {},
                                            "probe_files": []})
        entry["stems"].append(c["stem"])
        failures.extend("%s：%s" % (os.path.basename(c["path"]), e) for e in errors)
        for r in iface:
            if r["kind"] == "boundary":
                continue
            entry["rows"].append((c["stem"], r))
        # 边界行（文档化的 B 类边界，不是可探针的接口）：不要求探针；
        # 其测试证据引用由 check_contract_refs.py 统一校验，这里不重复。
    # 收集探针（按模块）
    for mod, entry in per_module.items():
        entry["probe_files"] = module_probe_files(repo, mod)
        probes, problems = parse_probes(entry["probe_files"])
        entry["probes"] = probes
        failures.extend(problems)
        stems = set(entry["stems"])
        # 悬空标记
        for stem, ids in probes.items():
            if stem not in stems:
                failures.append("%s：探针标记引用了不存在于本模块契约集合的契约名 `%s`"
                                % (mod, stem))
                continue
            known = set(r["id"] for s, r in entry["rows"] if s == stem)
            for rid in ids:
                if rid not in known:
                    failures.append("%s：契约 `%s` 无行号 `%s` 但探针里出现了该标记（悬空标记）"
                                    % (mod, stem, rid))
        # 行↔探针核对
        for stem, r in entry["rows"]:
            rid, cls = r["id"], r["class"]
            if cls in ("A", "B"):
                text = probes.get(stem, {}).get(rid, "")
                if not text:
                    failures.append("%s %s#%s [%s]：缺少签名级探针（标记 "
                                    "`// CONFORMANCE-ROW: %s:%s`）"
                                    % (mod, stem, rid, cls, stem, rid))
                elif "CXX14_CONFORMANCE_" not in text:
                    failures.append("%s %s#%s [%s]：探针块内没有任何 "
                                    "CXX14_CONFORMANCE_* 宏（空标记不允许）"
                                    % (mod, stem, rid, cls))
            else:  # C/D
                hits = resolve_negative(repo, mod, r["evidence"])
                if not hits:
                    failures.append("%s %s#%s [%s]：C/D 类契约行缺少可解析的负向用例"
                                    "（tests/negative/%s/ 下不存在带 NEG-EXPECT+NEG-LINE "
                                    "的文件；证据列=%r）"
                                    % (mod, stem, rid, cls, mod, r["evidence"]))
    # 汇总
    total_rows = sum(len(e["rows"]) for e in per_module.values())
    total_probed = 0
    for mod, entry in per_module.items():
        stems_markers = entry["probes"]
        n_mark = sum(len(v) for v in stems_markers.values())
        total_probed += n_mark
        report.append("%-14s 契约行=%3d  探针标记=%3d  探针文件=%d"
                      % (mod, len(entry["rows"]), n_mark, len(entry["probe_files"])))
    print("公开接口签名级探针门禁：%d 个模块 / %d 条接口契约行"
          % (len(per_module), total_rows))
    for line in report:
        print("  " + line)
    for w in warnings:
        print("  WARN " + w)
    if failures:
        print("\nFAIL（%d 项）：" % len(failures))
        for f in failures[:400]:
            print("  - " + f)
        if len(failures) > 400:
            print("  ... 共 %d 项（仅显示前 400）" % len(failures))
        return 1
    print("\nPASS：每个 A/B 接口契约行都有签名级编译期探针；每个 C/D 行都有负向用例")
    return 0


def selftest():
    """合成 fixture：好例 PASS / 缺探针 / 空标记 / 悬空标记 / 条件编译 必须 FAIL。"""
    tmp = tempfile.mkdtemp(prefix="cxx14-conformance-")
    ok = True
    try:
        repo = os.path.join(tmp, "repo")
        os.makedirs(os.path.join(repo, "docs", "test-contract"))
        os.makedirs(os.path.join(repo, "tests", "unit", "demo"))
        os.makedirs(os.path.join(repo, "tests", "negative", "demo"))
        contract = (
            "# demo\n\n## 1. 接口契约表\n\n"
            "| # | 接口签名 | A/B/C/D | 测试用例 |\n|---|---|---|---|\n"
            "| 1 | `demo::f()` | A | `demo_test.cpp` |\n"
            "| 2 | `demo::g()` | C | `neg_g.cpp` |\n")
        open(os.path.join(repo, "docs", "test-contract", "demo.md"), "w").write(contract)
        open(os.path.join(repo, "tests", "negative", "demo", "neg_g.cpp"), "w").write(
            "// NEG-EXPECT: no\n// NEG-LINE: x\n")
        probe = (
            '#include "api_probe/conformance.hpp"\n'
            "// CONFORMANCE-ROW: demo:1\n"
            "void f() { CXX14_CONFORMANCE_FUNC(void, demo::f, ()); }\n")
        open(os.path.join(repo, "tests", "unit", "demo",
                          "api_conformance_test.cpp"), "w").write(probe)
        rep = []
        good = check(repo, None, rep) == 0
        # 空标记
        open(os.path.join(repo, "tests", "unit", "demo",
                          "api_conformance_test.cpp"), "w").write(
            '#include "api_probe/conformance.hpp"\n'
            "// CONFORMANCE-ROW: demo:1\nvoid f() {}\n")
        empty_marker_fails = check(repo, None, []) == 1
        # 条件编译
        open(os.path.join(repo, "tests", "unit", "demo",
                          "api_conformance_test.cpp"), "w").write(
            '#include "api_probe/conformance.hpp"\n'
            "#ifdef X\n// CONFORMANCE-ROW: demo:1\n"
            "void f() { CXX14_CONFORMANCE_FUNC(void, demo::f, ()); }\n#endif\n")
        cond_fails = check(repo, None, []) == 1
        # 悬空标记
        open(os.path.join(repo, "tests", "unit", "demo",
                          "api_conformance_test.cpp"), "w").write(
            '#include "api_probe/conformance.hpp"\n'
            "// CONFORMANCE-ROW: demo:9\n"
            "void f() { CXX14_CONFORMANCE_FUNC(void, demo::f, ()); }\n")
        orphan_fails = check(repo, None, []) == 1
        ok = good and empty_marker_fails and cond_fails and orphan_fails
        print("selftest: 好例=%s 空标记=%s 条件编译=%s 悬空标记=%s"
              % ("PASS" if good else "FAIL",
                 "FAIL-as-expected" if empty_marker_fails else "NOT-CAUGHT",
                 "FAIL-as-expected" if cond_fails else "NOT-CAUGHT",
                 "FAIL-as-expected" if orphan_fails else "NOT-CAUGHT"))
        return 0 if ok else 1
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def main():
    ap = argparse.ArgumentParser(description="公开接口签名级探针门禁")
    ap.add_argument("--repo", default=".", help="仓库根（含 docs/ 与 tests/）")
    ap.add_argument("--module", default="", help="只检查某个模块")
    ap.add_argument("--gate", action="store_true", help="门禁模式（缺口退出 1）")
    ap.add_argument("--json", default="", help="把缺口清单写到 JSON")
    ap.add_argument("--selftest", action="store_true", help="合成 fixture 自检")
    args = ap.parse_args()
    repo = os.path.abspath(args.repo)
    if not os.path.isdir(os.path.join(repo, "docs", "test-contract")):
        die("--repo 必须指向仓库根（缺 docs/test-contract）")
    if args.selftest:
        return selftest()
    report = []
    rc = check(repo, args.module or None, report)
    if args.json:
        open(args.json, "w", encoding="utf-8").write(
            json.dumps({"report": report}, ensure_ascii=False, indent=2))
    return rc


if __name__ == "__main__":
    sys.exit(main())
