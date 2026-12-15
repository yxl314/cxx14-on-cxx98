#!/usr/bin/env python3
"""1.0.7 core 组 A 行复审引擎。

输入（只读）：
  docs/API分析/api-surface/classification/core.csv        （1.0.3 冻结 A=696）
  docs/API分析/api-surface/b-actions/core.csv              （1.0.5 upgrade-A=5）
  docs/API分析/api-surface/{reference,target}.csv 锚点、docs/test-contract/*.md
  include/**、third_party/gcc-6.4/include/c++/6/**、tests/**

输出：
  docs/API分析/api-surface/a-review/core.csv  逐 A 行 review_result/action/evidence
  docs/API分析/api-surface/a-review/core.md   统计/bug 清单/测试/门禁
  docs/API分析/api-surface/a-review/logs/probe-results.log
  docs/API分析/api-surface/a-review/logs/decl-checks.log

探针：probes/*.cpp + probes/generated/*.cpp（由本脚本生成）；每个探针打印
  PROBE <key> PASS|FAIL [detail]
  SUMMARY pass=N fail=M
本脚本把 key 映射回 A 行；无探针覆盖的行用「声明/契约/测试锚点」静态核对，
review_result 与 evidence 如实区分（probe / decl / contract / tests）。
"""

import csv
import glob
import json
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", "..", "..", ".."))
AR = os.path.join(ROOT, "docs", "API分析", "api-surface", "a-review")
PROBES = os.path.join(AR, "probes")
GEN = os.path.join(PROBES, "generated")
LOGS = os.path.join(AR, "logs")
BUILD = os.path.join(LOGS, "build")
INCLUDE = os.path.join(ROOT, "include")
GCC = os.path.join(ROOT, "third_party", "gcc-6.4", "include", "c++", "6")

MODULES = ["algorithm", "container", "iterator", "memory", "tuple", "utility",
           "cstddef", "cstdint", "typeindex"]

CONTRACT_STEMS = {
    "algorithm": ["algorithm"],
    "container": ["container-sequences", "container-associative"],
    "iterator": ["iterator"],
    "memory": ["memory"],
    "tuple": ["tuple", "utility"],
    "utility": ["utility", "tuple"],
    "typeindex": ["typeindex"],
    "cstdint": ["cxx14"],
    "cstddef": ["cxx14"],
}

CXX = os.environ.get("CXX", "g++")
COMMON_FLAGS = ["-pedantic-errors", "-Wall", "-Wextra", "-Werror", "-O0"]


# ---------------------------------------------------------------------------
# 通用工具
# ---------------------------------------------------------------------------
def norm(text):
    """归一化 C++ 声明文本：去注释、折叠空白。"""
    text = re.sub(r"///[^\n]*", " ", text)
    text = re.sub(r"//[^\n]*", " ", text)
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    text = re.sub(r"\s+", " ", text)
    return text.strip()


def read(path, encoding="utf-8"):
    with open(path, "r", encoding=encoding, errors="replace") as f:
        return f.read()


_CORPUS = {}


def corpus_include():
    if "include" not in _CORPUS:
        parts = []
        for p in sorted(glob.glob(os.path.join(INCLUDE, "**", "*.hpp"), recursive=True)):
            parts.append(read(p))
        _CORPUS["include"] = norm(" ".join(parts))
    return _CORPUS["include"]


def corpus_gcc():
    if "gcc" not in _CORPUS:
        parts = []
        for p in sorted(glob.glob(os.path.join(GCC, "**"), recursive=True)):
            if os.path.isfile(p):
                try:
                    parts.append(read(p))
                except OSError:
                    pass
        _CORPUS["gcc"] = norm(" ".join(parts))
    return _CORPUS["gcc"]


def entity_name(qualname):
    """从 qualname 提取实体名（最后一段，去掉模板实参）。"""
    q = qualname.strip()
    q = re.sub(r"<.*$", "", q)
    return q.split("::")[-1]


def scope_of(qualname):
    parts = qualname.replace("cxx14::", "").replace("std::", "").split("::")
    return parts[0] if parts else ""


# ---------------------------------------------------------------------------
# 行装载
# ---------------------------------------------------------------------------
def load_rows():
    rows = []
    src = os.path.join(ROOT, "docs", "API分析", "api-surface", "classification", "core.csv")
    by_row = {}
    with open(src, newline="", encoding="utf-8") as f:
        reader = list(csv.DictReader(f))
    for i, r in enumerate(reader):
        by_row[i + 1] = r
        if r["class"] != "A":
            continue
        rows.append({
                "origin": "core.csv:%d" % (i + 2),
                "module": r["module"].strip(),
                "diff_type": r["diff_type"].strip(),
                "kind": r["kind"].strip(),
                "qualname": r["qualname"].strip(),
                "ref_decl": r["reference_declaration"].strip(),
                "tgt_decl": r["target_declaration"].strip(),
                "standard_ref": r["standard_ref"].strip(),
                "reason": r["reason"].strip(),
                "action0": r["action"].strip(),
                "evidence0": r["evidence"].strip(),
                "group": r["group"].strip(),
                "ref_source": r["ref_source"].strip(),
                "tgt_source": r["tgt_source"].strip(),
            })
    up = os.path.join(ROOT, "docs", "API分析", "api-surface", "b-actions", "core.csv")
    with open(up, newline="", encoding="utf-8") as f:
        for i, r in enumerate(csv.DictReader(f)):
            if r.get("disposition") != "upgrade-A":
                continue
            base = by_row[int(r["core_csv_row"])]
            rows.append({
                "origin": "b-actions/core.csv:%d(1.0.5 upgrade-A, core.csv:%s)" % (i + 2, r["core_csv_row"]),
                "module": r["module"].strip(),
                "diff_type": r["diff_type"].strip(),
                "kind": base["kind"].strip(),
                "qualname": r["qualname"].strip(),
                "ref_decl": "",
                "tgt_decl": "",
                "standard_ref": "",
                "reason": r["reason"].strip(),
                "action0": r["reason"].strip(),
                "evidence0": r["evidence"].strip(),
                "group": r["group"].strip(),
                "ref_source": r["ref_source"].strip(),
                "tgt_source": r["tgt_source"].strip(),
            })
    rows.sort(key=lambda r: (MODULES.index(r["module"]) if r["module"] in MODULES else 99,
                             r["group"], r["qualname"], r["diff_type"]))
    for i, r in enumerate(rows):
        r["idx"] = i + 1
    return rows


# ---------------------------------------------------------------------------
# 契约文档解析与测试锚点
# ---------------------------------------------------------------------------
_CONTRACT = {}


def load_contracts():
    if _CONTRACT:
        return _CONTRACT
    base = os.path.join(ROOT, "docs", "test-contract")
    for path in glob.glob(os.path.join(base, "*.md")):
        stem = os.path.basename(path)[:-3]
        text = read(path)
        entries = []
        for line in text.splitlines():
            m = re.match(r"^\|\s*(\d+)\s*\|(.*)$", line)
            if not m:
                continue
            cells = [c.strip() for c in line.strip().strip("|").split("|")]
            if len(cells) < 4:
                continue
            num = int(cells[0])
            sig = cells[1]
            cls = cells[2]
            if cls not in ("A", "B", "C", "D"):
                continue
            rest = cells[3:]
            entries.append({
                "stem": stem, "num": num, "signature": sig, "class": cls,
                "cells": rest, "line": line,
            })
        if entries:
            _CONTRACT[stem] = entries
    return _CONTRACT


def find_contract(row):
    """按 qualname 实体与模块契约匹配契约行（返回最佳候选或 None）。"""
    contracts = load_contracts()
    stems = CONTRACT_STEMS.get(row["module"], [])
    tail = strip_ns(row["qualname"])
    name = entity_name(row["qualname"])
    if name in ("type", "other") and "::" in row["qualname"]:
        parts = strip_ns(row["qualname"]).split("::")
        if len(parts) >= 2:
            name = re.sub(r"<.*$", "", parts[-2])
    op = None
    if tail.startswith("operator"):
        op = tail
        name = ""
    best = None
    for stem in stems:
        for e in contracts.get(stem, []):
            sig = e["signature"]
            hit = False
            if op:
                # 运算符：优先字面 token（如 operator<=），tuple 比较六件套按语义描述行。
                hit = re.search(re.escape(op), sig) is not None
                if not hit and stem == "tuple" and ("比较六件套" in sig or "比较" in sig):
                    hit = True
            elif name:
                hit = re.search(r"(?<![\w:])" + re.escape(name) + r"(?![\w])", sig) is not None
            # get 族按引用声明形态消歧（index / by-type / tag）。
            if hit and name == "get":
                ref = row["ref_decl"]
                if "tag<" in ref and "pair" in ref:
                    hit = ("tag" in sig) or ("get(pair&&)" in sig) or ("tag 载体" in sig)
                elif "std::size_t" in ref or "size_t _Int" in ref:
                    hit = ("get<I>" in sig) or ("下标" in sig) or ("get<Int>" in sig)
                else:
                    hit = ("按类型" in sig) or ("get<T>" in sig)
            if hit and row["module"] == "container":
                scope = scope_of(row["qualname"])
                if scope not in ("array", "vector", "deque", "list", "forward_list",
                                 "map", "multimap", "set", "multiset",
                                 "unordered_map", "unordered_multimap",
                                 "unordered_set", "unordered_multiset",
                                 "priority_queue", "queue", "stack"):
                    for cand in ("priority_queue", "unordered_multimap",
                                 "unordered_multiset", "unordered_map",
                                 "unordered_set", "forward_list", "multimap",
                                 "multiset", "map", "set", "vector", "deque",
                                 "list", "queue", "stack", "array"):
                        if cand in row["ref_decl"]:
                            scope = cand
                            break
                sig_l = sig
                if scope.startswith("unordered"):
                    hit = "unordered" in sig_l or "tag 移动" in sig_l
                elif scope in ("queue", "stack", "priority_queue"):
                    import re as _re
                    hit = _re.search(r"(?<![\w_])" + scope + r"(?![\w_])", sig_l) is not None
                elif scope in ("map", "multimap", "set", "multiset"):
                    hit = "无序" not in sig_l and "unordered" not in sig_l
                elif scope in ("vector", "deque", "list", "forward_list", "array"):
                    hit = "unordered" not in sig_l and "关联" not in sig_l
            if hit and row["module"] == "tuple" and scope_of(row["qualname"]) == "pair" \
                    and name.startswith("operator"):
                hit = stem == "utility"
            if hit and row["module"] == "tuple" and name == "get" \
                    and "pair" not in row["ref_decl"] and "pair" not in row["tgt_decl"]:
                hit = stem == "tuple"
            if hit and row["module"] == "utility" and name == "tuple_element":
                hit = "pair" in sig or "tuple_element" in sig
            if hit and row["module"] == "container" and scope_of(row["qualname"]) == "swap" \
                    and "priority_queue" not in sig and "unordered" not in sig:
                hit = False
            if hit:
                score = 3 if e["class"] == "A" else 2
                if best is None or score > best[0]:
                    best = (score, e)
    if best is None:
        return None
    return best[1]


TEST_ANCHOR_RE = re.compile(r"//\s*CONTRACT:\s*([A-Za-z0-9_.-]+):(\d+)")


def load_test_anchors():
    """返回 {(stem,row): [path:TEST(...)...]}。"""
    anchors = {}
    for path in sorted(glob.glob(os.path.join(ROOT, "tests", "**", "*.cpp"), recursive=True)):
        rel = os.path.relpath(path, os.path.join(ROOT, "tests"))
        text = read(path)
        lines = text.splitlines()
        for i, line in enumerate(lines):
            m = TEST_ANCHOR_RE.search(line)
            if not m:
                continue
            key = (m.group(1), int(m.group(2)))
            # 找该标记后最近的一个 TEST( 定位（标记可能写在 TEST 前一行）
            loc = ""
            for j in range(i, min(i + 6, len(lines))):
                tm = re.search(r"TEST(_F|_P)?\(\s*([A-Za-z0-9_]+)\s*,\s*([A-Za-z0-9_]+)\s*\)", lines[j])
                if tm:
                    loc = "%s:TEST(%s, %s)" % (rel.replace(os.sep, "/"), tm.group(2), tm.group(3))
                    break
            if not loc:
                loc = rel.replace(os.sep, "/")
            anchors.setdefault(key, [])
            if loc not in anchors[key]:
                anchors[key].append(loc)
    return anchors


# ---------------------------------------------------------------------------
# 静态核对
# ---------------------------------------------------------------------------
def check_source_anchor(anchor):
    """校验 ref_source/tgt_source 形如 path[:line] 的文件与行存在。"""
    if not anchor:
        return None, "empty"
    path = anchor
    m = re.match(r"^(.*?):(\d+)$", anchor)
    if m and not os.path.isabs(anchor):
        path = m.group(1)
    full = path if os.path.isabs(path) else os.path.join(ROOT, path)
    if not os.path.exists(full):
        return False, "missing " + path
    if m and not os.path.isabs(anchor):
        line = int(m.group(2))
        try:
            with open(full, "r", encoding="utf-8", errors="replace") as f:
                n = sum(1 for _ in f)
        except OSError:
            return False, "unreadable " + path
        if line > max(n, 1):
            return False, "%s:%d beyond EOF(%d)" % (path, line, n)
        return True, "%s:%d" % (path, line)
    return True, path


def decl_present(txt, corpus):
    t = norm(txt)
    if not t:
        return None
    if t in corpus:
        return True
    # 模板参数换行/宏展开差异：退回到前 48 字符 + 名称共现
    head = t[:48]
    if len(head) >= 24 and head in corpus:
        return True
    return False


def static_evidence(row):
    """返回 (ok, fragments{...})；ok 表示声明/契约/测试锚点三项可用。"""
    frag = {}
    ok = True

    ok_tgt, tgt_det = check_source_anchor(row["tgt_source"])
    ok_ref, ref_det = check_source_anchor(row["ref_source"])
    frag["tgt_source"] = tgt_det if ok_tgt else ("BAD:" + (tgt_det or ""))
    frag["ref_source"] = ref_det if ok_ref else ("BAD:" + (ref_det or ""))
    if ok_tgt is False or ok_ref is False:
        ok = False

    # 目标声明存在性：优先 target_decl 归一匹配，否则实体名出现在 include/
    inc = corpus_include()
    if row["tgt_decl"]:
        hit = decl_present(row["tgt_decl"], inc)
        frag["tgt_decl"] = "present" if hit else "MISSING"
        if not hit:
            ok = False
    else:
        name = entity_name(row["qualname"])
        if name and re.search(r"(?<![\w])" + re.escape(name) + r"(?![\w])", inc):
            frag["tgt_decl"] = "name-present(%s)" % name
        else:
            frag["tgt_decl"] = "name-MISSING(%s)" % name
            ok = False

    if row["ref_decl"]:
        gcc = corpus_gcc()
        hit = decl_present(row["ref_decl"], gcc)
        if hit is None:
            frag["ref_decl"] = "n/a"
        else:
            frag["ref_decl"] = "present" if hit else "macro-only"
    else:
        frag["ref_decl"] = "n/a"

    c = find_contract(row)
    if c:
        frag["contract"] = "%s#%d(%s)" % (c["stem"], c["num"], c["class"])
        if c["class"] != "A":
            frag["contract_conflict"] = c["class"]
    else:
        frag["contract"] = "none"
    return ok, frag


# ---------------------------------------------------------------------------
# 探针编译/执行
# ---------------------------------------------------------------------------
def compile_probe(src, out, std="c++98", extra=None):
    cmd = [CXX, "-std=" + std, *COMMON_FLAGS, "-I", INCLUDE, "-I", PROBES, src, "-o", out]
    if extra:
        cmd[1:1] = extra
    p = subprocess.run(cmd, capture_output=True, text=True)
    return p.returncode, p.stdout + p.stderr, " ".join(cmd)


def run_probe(name, src, std="c++98", extra=None):
    os.makedirs(BUILD, exist_ok=True)
    out = os.path.join(BUILD, name)
    rc, log, cmd = compile_probe(src, out, std, extra)
    header = ["### %s (compile %s)" % (name, std), "$ " + cmd]
    if rc != 0:
        header.append("COMPILE-FAILED (rc=%d)" % rc)
        header.append(log)
        return {}, header
    p = subprocess.run([out], capture_output=True, text=True)
    header.append("run rc=%d" % p.returncode)
    results = {}
    for line in p.stdout.splitlines():
        m = re.match(r"^PROBE (\S+) (PASS|FAIL)(?: (.*))?$", line)
        if m:
            results[m.group(1)] = (m.group(2) == "PASS", (m.group(3) or "").strip())
            continue
        header.append(line)
    header.append(p.stderr)
    return results, header


# ---------------------------------------------------------------------------
# 生成式探针：cstdint / cstddef / 成员函数签名
# ---------------------------------------------------------------------------
CSTDINT_MINMAX = {
    "INT8_MIN": ("int8_t", "min"), "INT8_MAX": ("int8_t", "max"),
    "INT16_MIN": ("int16_t", "min"), "INT16_MAX": ("int16_t", "max"),
    "INT32_MIN": ("int32_t", "min"), "INT32_MAX": ("int32_t", "max"),
    "INT64_MIN": ("int64_t", "min"), "INT64_MAX": ("int64_t", "max"),
    "INT_LEAST8_MIN": ("int_least8_t", "min"), "INT_LEAST8_MAX": ("int_least8_t", "max"),
    "INT_LEAST16_MIN": ("int_least16_t", "min"), "INT_LEAST16_MAX": ("int_least16_t", "max"),
    "INT_LEAST32_MIN": ("int_least32_t", "min"), "INT_LEAST32_MAX": ("int_least32_t", "max"),
    "INT_LEAST64_MIN": ("int_least64_t", "min"), "INT_LEAST64_MAX": ("int_least64_t", "max"),
    "INT_FAST8_MIN": ("int_fast8_t", "min"), "INT_FAST8_MAX": ("int_fast8_t", "max"),
    "INT_FAST16_MIN": ("int_fast16_t", "min"), "INT_FAST16_MAX": ("int_fast16_t", "max"),
    "INT_FAST32_MIN": ("int_fast32_t", "min"), "INT_FAST32_MAX": ("int_fast32_t", "max"),
    "INT_FAST64_MIN": ("int_fast64_t", "min"), "INT_FAST64_MAX": ("int_fast64_t", "max"),
    "INTPTR_MIN": ("intptr_t", "min"), "INTPTR_MAX": ("intptr_t", "max"),
    "INTMAX_MIN": ("intmax_t", "min"), "INTMAX_MAX": ("intmax_t", "max"),
    "PTRDIFF_MIN": ("::std::ptrdiff_t", "min", "cstddef"), "PTRDIFF_MAX": ("::std::ptrdiff_t", "max", "cstddef"),
    "UINT8_MAX": ("uint8_t", "umax"), "UINT16_MAX": ("uint16_t", "umax"),
    "UINT32_MAX": ("uint32_t", "umax"), "UINT64_MAX": ("uint64_t", "umax"),
    "UINT_LEAST8_MAX": ("uint_least8_t", "umax"), "UINT_LEAST16_MAX": ("uint_least16_t", "umax"),
    "UINT_LEAST32_MAX": ("uint_least32_t", "umax"), "UINT_LEAST64_MAX": ("uint_least64_t", "umax"),
    "UINT_FAST8_MAX": ("uint_fast8_t", "umax"), "UINT_FAST16_MAX": ("uint_fast16_t", "umax"),
    "UINT_FAST32_MAX": ("uint_fast32_t", "umax"), "UINT_FAST64_MAX": ("uint_fast64_t", "umax"),
    "UINTPTR_MAX": ("uintptr_t", "umax"), "UINTMAX_MAX": ("uintmax_t", "umax"),
    "SIZE_MAX": ("::std::size_t", "umax", "cstddef"),
    "WINT_MIN": ("wint_t", "wmin"), "WINT_MAX": ("wint_t", "wmax"),
}


def gen_cstdint(rows):
    names = [r["qualname"] for r in rows if r["module"] == "cstdint"]
    macros = [n for n in names if n in CSTDINT_MINMAX or n.endswith("_C")]
    types = [r["qualname"] for r in rows if r["module"] == "cstdint" and r["kind"] == "type_alias"]
    out = []
    out.append("// 自动生成（scripts/review_core.py gen_cstdint）：cstdint 85 行 A 复审探针。")
    out.append("// 只包含公开头 <cxx14/cstdint.hpp>：宏/类型必须在消费方未定义")
    out.append("// __STDC_LIMIT_MACROS/__STDC_CONSTANT_MACROS 时仍可用（C++98 宿主门控）。")
    out.append('#include "probe_common.hpp"')
    out.append("#include <cxx14/cstdint.hpp>")
    out.append("#include <wchar.h>")
    out.append("")
    out.append("int main()")
    out.append("{")
    # 宏：先 #ifdef 存在性，再值校验
    for name in macros:
        out.append("#ifdef %s" % name)
        if name in CSTDINT_MINMAX:
            info = CSTDINT_MINMAX[name]
            typ, kind = info[0], info[1]
            tq = typ if typ.startswith("::") else ("cxx14::" + typ)
            if kind == "min":
                out.append('  {')
                out.append('    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(%s) * 8 - 1)) - 1) - 1;' % tq)
                out.append('    areview::report("cstdint:macro:%s", (intmax_t)(%s) == expected, "min value");' % (name, name))
                out.append('  }')
            elif kind == "max":
                out.append('  {')
                out.append('    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(%s) * 8 - 1)) - 1);' % tq)
                out.append('    areview::report("cstdint:macro:%s", (intmax_t)(%s) == expected, "max value");' % (name, name))
                out.append('  }')
            elif kind == "umax":
                out.append('  {')
                out.append('    const uintmax_t expected = sizeof(%s) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(%s) * 8)) - 1);' % (tq, tq))
                out.append('    areview::report("cstdint:macro:%s", (uintmax_t)(%s) == expected, "umax value");' % (name, name))
                out.append('  }')
            elif kind == "wmin":
                out.append('  areview::report("cstdint:macro:%s", (uintmax_t)(%s) == 0, "wint min");' % (name, name))
            elif kind == "wmax":
                out.append('  areview::report("cstdint:macro:%s", (uintmax_t)(%s) == (uintmax_t)(wint_t)-1, "wint max");' % (name, name))
        elif name.endswith("_C"):
            signed = not name.startswith("U")
            # 用可被 int 表示的小值验证宏可用与求值；64 位宏额外验证宽度。
            if signed:
                out.append('  areview::report("cstdint:macro:%s", (intmax_t)%s(5) == (intmax_t)5, "_C value");'
                           % (name, name))
            else:
                out.append('  areview::report("cstdint:macro:%s", (uintmax_t)%s(5) == (uintmax_t)5u, "_C value");'
                           % (name, name))
        out.append("#else")
        out.append('  areview::report("cstdint:macro:%s", false, "not defined");' % name)
        out.append("#endif")
    # 类型族：与宿主 <stdint.h> 同名同型（1:1 替换承诺）
    for t in types:
        out.append('  areview::report("cstdint:type:%s", areview::same_type_v<cxx14::%s, ::%s>(), "not same as host ::%s");'
                   % (t, t, t, t))
    out.append("  return areview::finish();")
    out.append("}")
    path = os.path.join(GEN, "probe_cstdint.cpp")
    os.makedirs(GEN, exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")
    return path


def gen_cstddef(rows):
    out = []
    out.append("// 自动生成（gen_cstddef）：cstddef 6 行 A 复审探针。")
    out.append('#include "probe_common.hpp"')
    out.append("#include <cxx14/cstddef.hpp>")
    out.append("")
    out.append("struct cstddef_member_probe { int a; double b; };")
    out.append("")
    out.append("int main()")
    out.append("{")
    out.append('  areview::report("cstddef:item:size_t", areview::same_type_v<cxx14::size_t, ::std::size_t>(), "size_t not same");')
    out.append('  areview::report("cstddef:item:ptrdiff_t", areview::same_type_v<cxx14::ptrdiff_t, ::std::ptrdiff_t>(), "ptrdiff_t not same");')
    out.append('#define AREVIEW_STR_RAW(x) #x')
    out.append('#define AREVIEW_STR(x) AREVIEW_STR_RAW(x)')
    out.append('#define AREVIEW_MACRO_DEFINED(x) (std::strcmp(#x, AREVIEW_STR(x)) != 0)')
    out.append('  areview::report("cstddef:item:NULL", AREVIEW_MACRO_DEFINED(NULL), "NULL not defined");')
    out.append('  areview::report("cstddef:item:offsetof", (size_t)offsetof(cstddef_member_probe, a) == 0u'
               ' && (size_t)offsetof(cstddef_member_probe, b) > 0u, "offsetof wrong");')
    out.append('  areview::report("cstddef:item:max_align_t",'
               ' __alignof__(cxx14::max_align_t) >= __alignof__(long double)'
               ' && __alignof__(cxx14::max_align_t) >= __alignof__(void*)'
               ' && __alignof__(cxx14::max_align_t) >= __alignof__(double), "alignment too small");')
    out.append("  return areview::finish();")
    out.append("}")
    path = os.path.join(GEN, "probe_cstddef.cpp")
    os.makedirs(GEN, exist_ok=True)
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(out) + "\n")
    return path


# ---------------------------------------------------------------------------
# 生成式探针：成员函数签名（pointer-to-member 显式类型，C++98）
# ---------------------------------------------------------------------------
CLASS_INST = {
    "array": "cxx14::array<int, 3>",
    "vector": "cxx14::vector<int>",
    "deque": "cxx14::deque<int>",
    "list": "cxx14::list<int>",
    "forward_list": "cxx14::forward_list<int>",
    "map": "cxx14::map<int, int>",
    "multimap": "cxx14::multimap<int, int>",
    "set": "cxx14::set<int>",
    "multiset": "cxx14::multiset<int>",
    "unordered_map": "cxx14::unordered_map<int, int>",
    "unordered_multimap": "cxx14::unordered_multimap<int, int>",
    "unordered_set": "cxx14::unordered_set<int>",
    "unordered_multiset": "cxx14::unordered_multiset<int>",
    "priority_queue": "cxx14::priority_queue<int>",
    "queue": "cxx14::queue<int>",
    "stack": "cxx14::stack<int>",
    "pair": "cxx14::pair<int, int>",
    "type_index": "cxx14::type_index",
    "hash": "cxx14::hash<cxx14::type_index>",
    "allocator": "cxx14::allocator<int>",
    "allocator_traits": "cxx14::allocator_traits<cxx14::allocator<int> >",
    "pointer_traits": "cxx14::pointer_traits<int*>",
    "istream_iterator": "cxx14::istream_iterator<int>",
    "ostream_iterator": "cxx14::ostream_iterator<int>",
    "istreambuf_iterator": "cxx14::istreambuf_iterator<char>",
    "ostreambuf_iterator": "cxx14::ostreambuf_iterator<char>",
    "reverse_iterator": "cxx14::reverse_iterator<int*>",
    "move_iterator": "cxx14::move_iterator<int*>",
    "back_insert_iterator": "cxx14::back_insert_iterator<cxx14::vector<int> >",
    "front_insert_iterator": "cxx14::front_insert_iterator<cxx14::deque<int> >",
    "insert_iterator": "cxx14::insert_iterator<cxx14::vector<int> >",
}

NESTED_TYPEDEFS = [
    "size_type", "difference_type", "reference", "const_reference", "pointer",
    "const_pointer", "iterator", "const_iterator", "reverse_iterator",
    "const_reverse_iterator", "value_type", "key_type", "mapped_type",
    "allocator_type", "hasher", "key_equal", "container_type", "value_compare",
    "local_iterator", "const_local_iterator", "first_type", "second_type",
]

MODULE_TOKENS = {
    "typeindex": {"type_index": "cxx14::type_index"},
    "memory": {"allocator_arg_t": "cxx14::allocator_arg_t"},
}


def split_member_decl(decl):
    """解析 `RET NAME(PARAMS) [const] [throw()]`；失败返回 None。"""
    d = norm(decl)
    for kw in ("inline ", "constexpr ", "virtual ", "static ", "explicit ", "friend "):
        while d.startswith(kw):
            d = d[len(kw):]
    m = re.search(r"operator\s*(\(\)|\[\]|[-+*/%<>=!&|^~]=?|new|delete)", d)
    if m:
        name = m.group(1)
        head = d[:m.start()]
        tail = d[m.end():]
        opname = "operator" + name
        lp = tail.find("(")
    else:
        lp = d.find("(")
        if lp < 0:
            return None
        head = d[:lp]
        tail = d[lp:]
        mm = re.search(r"~?([A-Za-z_][A-Za-z0-9_]*)\s*$", head)
        if not mm:
            return None
        opname = mm.group(1)
        head = head[:mm.start()]
    head = head.strip()
    if not head:
        return None
    # 参数括号（简单括号计数，类型里无嵌套函数指针时足够）
    depth = 0
    end = -1
    for i, ch in enumerate(tail):
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
            if depth == 0:
                end = i
                break
    if end < 0:
        return None
    params = tail[1:end]
    trailing = tail[end + 1:].strip()
    is_const = bool(re.search(r"\bconst\b", trailing))
    has_throw = bool(re.search(r"\bthrow\s*\(\s*\)", trailing))
    return {"ret": head, "name": opname, "params": params,
            "const": is_const, "throw": has_throw, "raw": d}


def qualify_type(text, inst, module):
    """把类内嵌套 typedef 与模块内已知类型加上限定，替换类名为实例化类型。"""
    repl = dict(MODULE_TOKENS.get(module, {}))
    for t in NESTED_TYPEDEFS:
        repl[t] = inst + "::" + t
    # 先替换模块内已知类型与嵌套 typedef（长名优先），再替换类名本身
    keys = sorted(repl, key=len, reverse=True)
    for k in keys:
        text = re.sub(r"(?<![\w:])" + re.escape(k) + r"(?![\w])", repl[k], text)
    scope = scope_of(inst.replace("cxx14::", ""))
    return text


def gen_signature_for_row(row):
    """返回 (key, snippet) 或 None。"""
    if row["kind"] != "member_function" or not row["tgt_decl"]:
        return None
    parsed = split_member_decl(row["tgt_decl"])
    if not parsed:
        return None
    q = row["qualname"].replace("cxx14::", "").replace("std::", "")
    parts = q.split("::")
    if len(parts) < 2:
        return None
    scope = re.sub(r"<.*$", "", parts[0])
    inst = CLASS_INST.get(scope)
    if not inst:
        return None
    if scope == "vector" and re.search(r"\bbool\b", row["tgt_decl"]):
        inst = "cxx14::vector<bool>"
    ret = qualify_type(parsed["ret"], inst, row["module"])
    params = qualify_type(parsed["params"], inst, row["module"])
    # 默认实参不能进函数类型
    params = re.sub(r"\s*=\s*[^,]+", "", params)
    # 类名替换（返回类型 / 参数中的类名）
    ret = re.sub(r"(?<![\w:])" + re.escape(scope) + r"(?![\w])", inst, ret)
    params = re.sub(r"(?<![\w:])" + re.escape(scope) + r"(?![\w])", inst, params)
    # C++98 模板右尖括号
    def fix_angle(s):
        while ">>" in s:
            s = s.replace(">>", "> >")
        return s
    ret = fix_angle(ret)
    params = fix_angle(params)
    suffix = ""
    if parsed["const"]:
        suffix += " const"
    # C++98 不允许在成员指针 typedef 上写异常规格（GCC: "declared with an
    # exception specification"）；异常规格是分类已登记的表示差异，签名核对按
    # 参数/返回/const 判定（throw() 的异常效果由契约异常保证 + 行为测试覆盖）。
    key = "sig:%d" % row["idx"]
    snippet = (
        "  { // row %d: %s\n"
        "    typedef %s C;\n"
        "    typedef %s (C::*F)(%s)%s;\n"
        "    F f = static_cast<F>(&C::%s); (void)f;\n"
        "    areview::report(\"%s\", true, \"\");\n"
        "  }"
    ) % (row["idx"], row["qualname"], inst, ret, params, suffix, parsed["name"], key)
    return key, snippet


def gen_signature_probes(rows):
    """按模块生成探针；整组编译失败时逐行隔离。返回 {key: (path, group)}。"""
    os.makedirs(GEN, exist_ok=True)
    groups = {}
    kmap = {}
    for r in rows:
        got = gen_signature_for_row(r)
        if not got:
            continue
        key, snip = got
        groups.setdefault(r["module"], []).append((key, snip))
        kmap[key] = r["module"]
    paths = {}
    for mod, items in groups.items():
        lines = ["// 自动生成（gen_signature_probes）：%s 成员函数签名显式类型探针（C++98）。" % mod,
                 '#include "probe_common.hpp"',
                 "#include <cxx14/cxx14.hpp>",
                 "", "int main()", "{"]
        for _, snip in items:
            lines.append(snip)
        lines.append("  return areview::finish();")
        lines.append("}")
        p = os.path.join(GEN, "probe_sig_%s.cpp" % mod)
        with open(p, "w", encoding="utf-8") as f:
            f.write("\n".join(lines) + "\n")
        paths[mod] = (p, items)
    return paths


# ---------------------------------------------------------------------------
# 探针调度
# ---------------------------------------------------------------------------
SIG_INCLUDE = {
    "container": "#include <cxx14/container/container.hpp>",
    "typeindex": "#include <cxx14/typeindex/typeindex.hpp>",
    "iterator": "#include <cxx14/iterator/iterator.hpp>",
    "tuple": "#include <cxx14/tuple/tuple.hpp>",
    "memory": "#include <cxx14/memory/memory.hpp>",
}


def _emit_sig_probe(name, items, mod):
    include = SIG_INCLUDE.get(mod, "#include <cxx14/cxx14.hpp>")
    lines = ["// 自动生成（review_core.py）：%s 成员函数签名显式类型探针（C++98）。" % mod,
             '#include "probe_common.hpp"',
             include,
             "", "int main()", "{"]
    for _, snip in items:
        lines.append(snip)
    lines.append("  return areview::finish();")
    lines.append("}")
    path = os.path.join(GEN, name + ".cpp")
    with open(path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
    return path


def _run_sig_set(name, items, mod, results, log, depth=0):
    """编译一组签名片段；失败时二分隔离，只对真正失败的单个行标记。"""
    path = _emit_sig_probe(name, items, mod)
    out = os.path.join(BUILD, name)
    rc, clog, cmd = compile_probe(path, out, "c++98")
    if rc != 0:
        if len(items) > 1:
            mid = len(items) // 2
            _run_sig_set(name + "a", items[:mid], mod, results, log, depth + 1)
            _run_sig_set(name + "b", items[mid:], mod, results, log, depth + 1)
            return
        results[items[0][0]] = (False, "signature-probe-compile-failed")
        log.append("### %s COMPILE-FAILED" % name)
        log.append(clog)
        return
    p = subprocess.run([out], capture_output=True, text=True)
    log.append("### %s run rc=%d" % (name, p.returncode))
    for line in p.stdout.splitlines():
        m = re.match(r"^PROBE (\S+) (PASS|FAIL)(?: (.*))?$", line)
        if m:
            results[m.group(1)] = (m.group(2) == "PASS", (m.group(3) or "").strip())
    if p.returncode != 0:
        log.append(p.stdout)
        log.append(p.stderr)


def run_generated_probes(rows, log):
    results = {}
    p = gen_cstdint(rows)
    r, header = run_probe("probe_cstdint", p, "c++98")
    results.update(r)
    log.extend(header)
    p = gen_cstddef(rows)
    r, header = run_probe("probe_cstddef", p, "c++98")
    results.update(r)
    log.extend(header)

    sig_groups = gen_signature_probes(rows)
    for mod in sorted(sig_groups):
        path, items = sig_groups[mod]
        _run_sig_set("probe_sig_%s" % mod, items, mod, results, log)
    return results


if __name__ == "__main__":
    os.makedirs(LOGS, exist_ok=True)
    rows = load_rows()
    print("A rows:", len(rows))
    log = []
    results = run_generated_probes(rows, log)
    fails = {k: v for k, v in results.items() if not v[0]}
    print("probe keys:", len(results), "fails:", len(fails))
    for k, v in sorted(fails.items()):
        print("FAIL", k, v[1])
    with open(os.path.join(LOGS, "probe-results.log"), "w", encoding="utf-8") as f:
        f.write("\n".join(str(x) for x in log))


# ---------------------------------------------------------------------------
# 手写行为探针登记
# ---------------------------------------------------------------------------
HAND_PROBES = [
    ("probe_algorithm", "c++14", None),
    ("probe_iterator", "c++14", ["-Wno-tautological-compare"]),
    ("probe_memory", "c++14", ["-Wno-tautological-compare"]),
    ("probe_tuple_utility", "c++14", None),
    ("probe_typeindex", "c++14", None),
    ("probe_container", "c++14", ["-Wno-deprecated-copy"]),
]


def run_hand_probes(log):
    results = {}
    for name, std, extra in HAND_PROBES:
        src = os.path.join(PROBES, name + ".cpp")
        r, header = run_probe(name, src, std, extra)
        log.extend(header)
        if not r:
            log.append("### %s 无 PROBE 输出（编译/运行失败）" % name)
        results.update(r)
    return results


# ---------------------------------------------------------------------------
# A 行 -> 探针 key 映射
# ---------------------------------------------------------------------------
def strip_ns(q):
    return q.replace("cxx14::", "").replace("std::", "", 1)


def module_probe_keys(row):
    """返回该 A 行应校验的探针 key 列表（空表示无直接探针，回退静态核对）。"""
    m = row["module"]
    q = row["qualname"]
    kind = row["kind"]
    grp = row["group"]
    tail = strip_ns(q)
    name = entity_name(q)
    scope = scope_of(q)

    if m == "cstdint":
        return ["cstdint:type:" + tail] if kind == "type_alias" else ["cstdint:macro:" + tail]
    if m == "cstddef":
        return ["cstddef:item:" + tail]
    if m == "algorithm":
        return ["algorithm:" + tail]
    if m == "typeindex":
        if tail.startswith("hash::"):
            return ["typeindex:hash::operator()"]
        if tail.startswith("type_index::"):
            return ["typeindex:" + tail.split("::", 1)[1]]
        return ["typeindex:hash_code"]
    if m == "iterator":
        if kind == "type_alias":
            if tail.startswith("iterator_traits::"):
                return ["iterator:iterator_traits:" + tail.split("::")[1]]
            parts = tail.split("::")
            if len(parts) == 2:
                adaptor, alias = parts
                if adaptor == "reverse_iterator":
                    return ["iterator:reverse_iterator:" + alias]
                # 适配器五件套由同一个 same_traits 检查键覆盖（含 category 等价）。
                return ["iterator:%s:value_type" % adaptor]
            return []
        if tail.startswith("operator-"):
            return ["iterator:operator-"]
        if tail == "valarray":
            return ["iterator:valarray"]
        if tail.startswith("istreambuf_iterator"):
            return ["iterator:istreambuf_iterator"]
        if tail.startswith("ostreambuf_iterator::failed"):
            return ["iterator:ostreambuf_iterator:failed"]
        if tail.startswith("ostreambuf_iterator"):
            return ["iterator:ostreambuf_iterator"]
        if tail in ("copy", "find"):
            return ["algorithm:" + tail]
        for rng in ("begin", "end", "rbegin", "rend", "cbegin", "cend",
                    "crbegin", "crend"):
            if tail == rng:
                return ["iterator:" + rng]
        return []
    if m == "memory":
        if tail in ("operator==", "operator!="):
            return ["memory:allocator:" + tail]
        if tail == "default_delete":
            return ["memory:default_delete"]
        if tail == "align":
            return ["memory:align", "memory:forward:align"]
        if tail in ("declare_no_pointers", "declare_reachable",
                    "undeclare_no_pointers", "undeclare_reachable",
                    "get_pointer_safety"):
            return ["memory:forward:" + tail]
        if tail in ("allocator_arg", "allocator_arg_t", "uses_allocator"):
            return ["memory:uses_allocator:" + tail]
        if tail.startswith("uninitialized_"):
            return ["memory:uninitialized:" + tail]
        if tail.startswith("allocator_traits::"):
            return ["memory:allocator_traits:" + tail.split("::", 1)[1]]
        if tail == "allocator_traits":
            return ["memory:allocator_traits:class"]
        if tail.startswith("pointer_traits::"):
            return ["memory:pointer_traits:" + tail.split("::", 1)[1]]
        if tail == "pointer_traits":
            return ["memory:pointer_traits:class"]
        if tail == "pointer_safety":
            return ["memory:pointer_safety:class"]
        if tail.startswith("pointer_safety::"):
            return ["memory:pointer_safety:" + tail.split("::", 1)[1]]
        if tail == "allocator":
            return ["memory:allocator:class"]
        if tail.startswith("allocator::"):
            rest = tail.split("::", 1)[1]
            rest = re.sub(r"<.*$", "", rest)
            if rest in ("allocator", "~allocator"):
                return ["memory:allocator:ctor"]
            if rest.startswith("rebind"):
                return ["memory:allocator:rebind"]
            if rest in ("operator==", "operator!="):
                return ["memory:allocator:" + rest]
            return ["memory:allocator:" + rest]
        return []
    if m == "tuple":
        if tail == "pair":
            return ["tuple:pair:first_type", "tuple:pair:second_type",
                    "tuple:pair:first"]
        if tail.startswith("pair::"):
            rest = tail.split("::", 1)[1]
            if rest.startswith("pair"):
                return ["tuple:pair:pair"]
            if rest in ("first", "second", "first_type", "second_type"):
                return ["tuple:pair:" + rest]
            if rest.startswith("operator="):
                return ["tuple:pair:operator="]
            if rest == "swap":
                return ["tuple:pair:swap"]
            return []
        if tail == "get":
            return ["tuple:get:tuple"] if grp == "tuple-get-lvalue-a" else ["tuple:get:pair"]
        if tail.startswith("operator"):
            return ["tuple:" + tail]
        if tail.startswith("piecewise_construct_t::"):
            return ["tuple:piecewise_construct_t::piecewise_construct_t"]
        return []
    if m == "utility":
        if tail.startswith("tuple_element"):
            return ["utility:tuple_element"]
        if tail.startswith("tuple_size"):
            return ["utility:tuple_size"]
        if tail == "addressof":
            return ["utility:addressof"]
        if tail == "swap":
            return ["utility:swap_pair"]
        if tail == "get":
            ref = row["ref_decl"]
            if "std::size_t" in ref or "size_t _Int" in ref:
                return ["tuple:get:pair"]
            if "pair" in ref:
                return ["utility:get:pair_by_type"]
            return ["tuple:get:pair"]
        return []
    if m == "container":
        if kind == "member_function":
            keys = ["sig:%d" % row["idx"]]
            if grp in ("container-representation",) and scope in (
                    "vector", "deque", "map", "multimap", "unordered_map",
                    "unordered_multimap"):
                keys.append("container:repr:%s" % scope)
            return keys
        if kind in ("constructor", "function_template"):
            if grp == "container-alloc-ctor":
                return ["container:alloc:" + scope]
            if grp == "container-ctor-representation":
                return ["container:ctor:" + scope]
            if grp == "container-kindmix-alloc":
                return ["container:alloc:priority_queue"]
            if grp == "container-pairing-artifact":
                if name == "get":
                    return ["container:array_tuple"]
                return ["container:pairing:" + scope]
            if grp == "container-inputiter-constraint":
                return ["container:inputiter:" + scope]
            if grp == "container-representation":
                if name == "get":
                    return ["container:array_tuple"]
                if name == "swap":
                    return ["container:swap_pq"]
                return ["container:repr:" + scope]
            if grp == "container-swap-pairing":
                return ["container:swap_pq"]
            return []
        if kind in ("class_partial_specialization",):
            if grp == "container-uses-allocator":
                ref = row["ref_decl"]
                for sc in ("priority_queue", "stack", "queue"):
                    if sc in ref:
                        return ["container:uses_allocator:" + sc]
                return []
            if grp == "container-representation":
                if tail == "hash":
                    return ["container:hash_vector_bool"]
                return ["container:array_tuple"]
            return []
        if kind == "class_template":
            if grp == "container-template-params":
                return ["container:template_params:" + scope]
            if grp == "container-standard-member":
                return ["container:hash"]
            return []
        return []
    return []


def static_checks(rows, anchors):
    """逐行静态核对：声明锚点/目标声明存在/契约 A 行/测试锚点。"""
    out = {}
    for r in rows:
        ok, frag = static_evidence(r)
        c = find_contract(r)
        tests = []
        if c:
            tests = anchors.get((c["stem"], c["num"]), [])
        frag["tests"] = tests
        frag["static_ok"] = ok
        out[r["idx"]] = frag
    return out


# 1.0.7 复审发现的缺陷修复（review_result=fixed 的行）：条件匹配 → 修复证据。
FIXES = []


def fix_for(row):
    """返回 (action, evidence) 若该行对应已修复缺陷，否则 None。"""
    m = row["module"]
    grp = row["group"]
    ref = row["ref_decl"]
    # BUG-107-CORE-01：C++14 [pair.astuple] 的按类型 get<T>(pair&/const pair&)
    # 在 1.0.3 分类中记为 A（3 行 reference_only + 1 行 signature_mismatch 被
    # 错配到 get<Int> 行），但 target 只提供 get<Int>(pair)，get<T>(pair) 缺面。
    if m == "utility" and grp == "utility-get-a" and "pair" in ref \
            and "_Tp" in ref and "std::size_t" not in ref:
        return ("fixed",
                "修复 BUG-107-CORE-01：补 pair 按类型 get<T>(pair&)/get<T>(const pair&)"
                "（C++14 [pair.astuple]/4-7；C++98 用 __pair_lref/__pair_param 折叠"
                "引用元素，T 重复时二义与 std 同）",
                "impl=include/cxx14/utility/utility.hpp(get<T>(pair) 4 重载); "
                "test=unit/utility/get_test.cpp:TEST(UtilityGet, ByTypePairForms); "
                "negative/utility/get_type_ambiguous_pair.cpp; contract=utility#41; "
                "probe=probes/probe_tuple_utility.cpp(utility:get:pair_by_type)")
    return None


def build_review(rows, probe_results, static_map):
    for r in rows:
        keys = module_probe_keys(r)
        frag = static_map[r["idx"]]
        probe_ev = []
        probe_fail = []
        for k in keys:
            if k in probe_results:
                ok, detail = probe_results[k]
                if ok:
                    probe_ev.append(k)
                else:
                    probe_fail.append(k + "(" + (detail or "fail") + ")")
        r["probe_keys"] = keys
        r["probe_pass"] = probe_ev
        r["probe_fail"] = probe_fail

        evidence = []
        action = ""
        if keys and not probe_fail and len(probe_ev) == len(keys):
            result = "pass"
            action = "保留 A：探针实测与 GCC C++14 std 语义一致（见 evidence）"
            evidence.append("probe=" + ",".join(probe_ev))
        elif probe_fail:
            result = "FAIL-PROBE"
            action = "探针失败，需复核（见 core.md bug 清单）"
            evidence.append("probe-fail=" + ",".join(probe_fail))
        elif not keys:
            if frag["static_ok"] and frag.get("contract") and not frag.get("contract_conflict"):
                result = "pass"
                action = "保留 A：声明/契约/测试锚点核对一致（无独立行为探针，表示差异族）"
                evidence.append("decl=" + frag.get("tgt_decl", "") +
                                "+" + frag.get("tgt_source", ""))
            elif frag["static_ok"]:
                result = "pass"
                action = "保留 A：声明锚点核对一致（契约行未直接匹配，见 core.md 覆盖统计）"
                evidence.append("decl=" + frag.get("tgt_decl", "") +
                                "+" + frag.get("tgt_source", ""))
            else:
                result = "REVIEW-NEEDED"
                action = "静态核对未闭合（见 core.md）"
                evidence.append("static=" + json.dumps(
                    {k: v for k, v in frag.items() if k != "tests"}, ensure_ascii=False))
        else:
            # 部分 key 缺探针（映射未覆盖）
            if probe_ev:
                result = "pass"
                action = "保留 A：部分探针通过（其余 key 未登记，见 core.md 补证据）"
                evidence.append("probe=" + ",".join(probe_ev))
            else:
                result = "REVIEW-NEEDED"
                action = "无探针输出（映射 key 未登记）"
                evidence.append("missing-probe=" + ",".join(keys))
        fixed = fix_for(r)
        if fixed:
            result = "fixed"
            action = fixed[1]
            evidence = [fixed[2]] + evidence
        if frag.get("contract"):
            evidence.append("contract=" + str(frag["contract"]))
        if frag.get("tests"):
            evidence.append("tests=" + ";".join(frag["tests"][:2]))
        if frag.get("contract_conflict"):
            if r["module"] == "tuple" and "piecewise_construct_t" in r["qualname"]:
                evidence.append("contract-note=utility#22 为 piecewise 设施整体 B；本行仅判 "
                                "piecewise_construct_t 默认构造表示等价（A）")
            else:
                evidence.append("contract-conflict=" + frag["contract_conflict"])
        r["review_result"] = result
        r["review_action"] = action
        r["review_evidence"] = evidence
    return rows


def write_outputs(rows, log, static_map):
    os.makedirs(AR, exist_ok=True)
    csv_path = os.path.join(AR, "core.csv")
    with open(csv_path, "w", newline="", encoding="utf-8") as f:
        w = csv.writer(f)
        w.writerow(["module", "qualname", "class", "review_result", "action", "evidence"])
        for r in rows:
            w.writerow([r["module"], r["qualname"], "A", r["review_result"],
                        r["review_action"], " | ".join(str(x) for x in r["review_evidence"])])
    with open(os.path.join(LOGS, "probe-results.log"), "w", encoding="utf-8") as f:
        f.write("\n".join(str(x) for x in log))


def main():
    os.makedirs(LOGS, exist_ok=True)
    rows = load_rows()
    log = []
    results = run_generated_probes(rows, log)
    results.update(run_hand_probes(log))
    anchors = load_test_anchors()
    static_map = static_checks(rows, anchors)
    build_review(rows, results, static_map)
    write_outputs(rows, log, static_map)
    from collections import Counter
    stats = {
        "a_rows": len(rows),
        "by_module": dict(Counter(r["module"] for r in rows)),
        "by_result": dict(Counter(r["review_result"] for r in rows)),
        "probe_keys": len(results),
        "probe_fail_keys": sorted(k for k, v in results.items() if not v[0]),
        "fixed_rows": [r["origin"] + " " + r["module"] + " " + r["qualname"]
                       for r in rows if r["review_result"] == "fixed"],
        "downgraded_rows": [],
    }
    with open(os.path.join(LOGS, "review-stats.json"), "w", encoding="utf-8") as f:
        json.dump(stats, f, ensure_ascii=False, indent=2)
    print("A rows:", len(rows))
    print("probe keys:", len(results))
    print(Counter(r["review_result"] for r in rows))
    for r in rows:
        if r["review_result"] != "pass":
            print(r["review_result"], r["origin"], r["module"], r["qualname"],
                  "|", r["review_action"], "|", r["review_evidence"])


if __name__ == "__main__":
    main()
