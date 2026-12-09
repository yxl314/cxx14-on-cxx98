#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""gen_cxx14_diff.py —— 从 GCC 6.4 libstdc++ 源码抽取 C++98 vs C++14 差分报告（纯文本）。

**职责边界**：本脚本只输出「差分原始报告」（txt），不生成任何文档。
差分文档与模拟分析文档由人依据该报告书写。

**纯 C++98 口径（task-87）**：cxx14 库本体只支持 C++98 单一标准，库头不再有
任何语言标准分支；本脚本分析的是 `third_party/gcc-6.4` 这份 **只读参考源码**
（GCC 6.4 libstdc++ 头文件里用 `#if __cplusplus ...` 区分标准版本），用于产出
“C++14 相对 C++98 的差量”数据，不参与库实现、也不改变库语义。因此本文件中的
`__cplusplus` 仅出现在**参考源码解析规则/数据与生成器注释**里，属允许保留的
工具侧内容（扫描见 PURE98-SCAN.md）。

原理
----
GCC 6.4 的 libstdc++ 头文件用 `#if __cplusplus ...` 区分标准版本分支：
  C++98 分支      : `__cplusplus < 201103L`（或 == 199711L）
  C++11/14 分支   : `__cplusplus >= 201103L` / `>= 201402L` / `> 201103L`
  C++17+ 分支     : `__cplusplus >= 201703L` / `> 201402L`   ← 目标范围外，**一律排除**
> 说明：以上 `#if __cplusplus` 只是**被分析的 GCC 6.4 参考源码**的标准版本条件；
> 本库本体（include/）为纯 C++98 单一实现，不含任何标准版本分支。
本脚本对五域伞头做「条件感知」的声明抽取：
  1. 递归解析 `#include <...>` 得到每个伞头的完整文件集；
  2. 跟踪 `#if/#elif/#else/#endif` 嵌套，把条件折算成 **[min_std, max_std] 区间**
     （98/11/14/17），`#else` 取反、`#elif` 独立求值；
  3. 抽取 class/struct/union/enum/using/typedef/函数/变量/宏 声明，记录其
     所属类（花括号作用域近似）与标准区间；
  4. 同一实体若在 C++98 与 C++11+ 两侧都出现且声明文本不同 → 判为「变更」；
  5. 只输出「C++14 相对 C++98 新增/变更/废弃」的条目；C++17+ 条目**不进入清单**。

C++11 视为 C++14 的一部分（用户口径）：`min_std >= 11` 即计入差分。

产物
----
  单个纯文本报告（默认 stdout），内容为按域/头归组的差分条目：
      [域] <头> (基线标准)
        +  名称 | 类型 | 标准    —— C++14 新增
        ~  名称 | 类型            —— 变更（同名两侧声明不同）
        D  名称 | 废弃/移除       —— 废弃项
  报告不含任何叙述性/文档性内容。

用法
----
  python3 tools/gen_cxx14_diff.py \
      --gcc-root third_party/gcc-6.4/include/c++/6 > /tmp/cxx14_diff_report.txt
"""

import argparse
import json
import os
import re
import sys

STD_98, STD_11, STD_14, STD_17 = 98, 11, 14, 17
CPP_TO_STD = {199711: STD_98, 201103: STD_11, 201402: STD_14, 201703: STD_17}
STD_BELOW = {STD_98: STD_98, STD_11: STD_98, STD_14: STD_11, STD_17: STD_14}
STD_ABOVE = {STD_98: STD_11, STD_11: STD_14, STD_14: STD_17}

# ---------------------------------------------------------------------------
# 五域伞头（+ 明确标注的支撑层）
# ---------------------------------------------------------------------------
DOMAINS = [
    ("类型萃取", "type_traits", ["type_traits"]),
    ("STL-容器", "containers", [
        "array", "vector", "deque", "list", "forward_list",
        "map", "set", "multimap", "multiset",
        "unordered_map", "unordered_set", "unordered_multimap", "unordered_multiset",
        "stack", "queue", "priority_queue", "bitset"]),
    ("STL-迭代器与算法", "iterators_algorithms",
     ["iterator", "algorithm", "numeric"]),
    ("智能指针", "smart_ptr", ["memory"]),
    ("并发套件", "concurrency", [
        "atomic", "thread", "mutex", "condition_variable", "future", "shared_mutex"]),
    ("时间", "time", ["chrono", "ratio"]),
    # 支撑层：不在五域目标内，但五域实现必需；单独标注，不计入五域统计
    ("支撑层（非五域目标）", "support", ["utility", "functional", "tuple", "exception",
                                        "system_error"]),
]

# 伞头 -> 其「API 实现文件」精确映射（只解析这些文件，避免传递 include 噪声）
IMPL_FILES = {
    "type_traits": ["type_traits"],
    "array": ["array"],
    "vector": ["bits/stl_vector.h", "bits/stl_bvector.h"],
    "deque": ["bits/stl_deque.h", "bits/deque.tcc"],
    "list": ["bits/stl_list.h", "bits/list.tcc"],
    "forward_list": ["bits/forward_list.h", "bits/forward_list.tcc"],
    "map": ["bits/stl_map.h", "bits/stl_multimap.h", "bits/stl_tree.h"],
    "set": ["bits/stl_set.h", "bits/stl_multiset.h", "bits/stl_tree.h"],
    "multimap": ["bits/stl_multimap.h"],
    "multiset": ["bits/stl_multiset.h"],
    "unordered_map": ["bits/unordered_map.h", "bits/hashtable.h", "bits/hashtable_policy.h"],
    "unordered_set": ["bits/unordered_set.h", "bits/hashtable.h", "bits/hashtable_policy.h"],
    "unordered_multimap": ["bits/unordered_map.h", "bits/hashtable.h"],
    "unordered_multiset": ["bits/unordered_set.h", "bits/hashtable.h"],
    "stack": ["bits/stl_stack.h"],
    "queue": ["bits/stl_queue.h"],
    "priority_queue": ["bits/stl_queue.h"],
    "bitset": ["bitset"],
    "iterator": ["bits/stl_iterator_base_types.h", "bits/stl_iterator_base_funcs.h",
                 "bits/stl_iterator.h", "bits/stream_iterator.h",
                 "bits/streambuf_iterator.h", "bits/range_access.h"],
    "algorithm": ["bits/stl_algo.h", "bits/stl_algobase.h"],
    "numeric": ["bits/stl_numeric.h"],
    "memory": ["bits/allocator.h", "bits/stl_construct.h", "bits/stl_uninitialized.h",
               "bits/stl_tempbuf.h", "bits/stl_raw_storage_iter.h", "bits/unique_ptr.h",
               "bits/shared_ptr.h", "bits/shared_ptr_base.h", "bits/weak_ptr.h",
               "bits/ptr_traits.h", "bits/alloc_traits.h", "bits/uses_allocator.h",
               "bits/allocated_ptr.h", "ext/alloc_traits.h", "ext/new_allocator.h"],
    "atomic": ["atomic", "bits/atomic_base.h", "bits/atomic_lockfree_defines.h"],
    "thread": ["thread"],
    "mutex": ["mutex", "bits/std_mutex.h"],
    "condition_variable": ["condition_variable"],
    "future": ["future", "bits/atomic_futex.h"],
    "shared_mutex": ["shared_mutex"],
    "chrono": ["chrono", "bits/parse_numbers.h"],
    "ratio": ["ratio"],
    "utility": ["bits/stl_pair.h", "bits/stl_relops.h", "bits/move.h"],
    "functional": ["bits/stl_function.h", "bits/functional_hash.h"],
    "tuple": ["tuple"],
    "exception": ["bits/exception_ptr.h", "bits/nested_exception.h"],
    "system_error": ["system_error"],
}

# 单独看「整头就是 C++11+」的实现文件（伞头里才有 #if 守卫）
FILE_MIN_STD = {
    "bits/unique_ptr.h": 11, "bits/shared_ptr.h": 11,
    "bits/shared_ptr_base.h": 11, "bits/weak_ptr.h": 11,
    "bits/ptr_traits.h": 11, "bits/alloc_traits.h": 11,
    "bits/allocated_ptr.h": 11, "bits/hashtable.h": 11,
    "bits/unordered_map.h": 11, "bits/unordered_set.h": 11,
    "bits/forward_list.h": 11, "bits/forward_list.tcc": 11,
    "bits/atomic_base.h": 11, "bits/atomic_futex.h": 11,
    "bits/std_mutex.h": 11, "bits/exception_ptr.h": 11,
    "bits/nested_exception.h": 11, "bits/parse_numbers.h": 11,
    "bits/range_access.h": 11, "bits/functional_hash.h": 11,
    "bits/stl_tempbuf.h": 98, "bits/stl_raw_storage_iter.h": 98,
}

# C++11 起才存在的头（C++98 完全没有该头）
NEW_HEADERS = {
    "type_traits": 11, "atomic": 11, "thread": 11, "mutex": 11,
    "condition_variable": 11, "future": 11, "shared_mutex": 14,
    "chrono": 11, "ratio": 11, "array": 11, "forward_list": 11,
    "unordered_map": 11, "unordered_set": 11, "unordered_multimap": 11,
    "unordered_multiset": 11, "tuple": 11, "system_error": 11,
}

# 标准层面的废弃项（GCC 6.4 头里未必都打了 _GLIBCXX_DEPRECATED 标记，
# 这里按 C++ 标准补全；source=std 表示来自标准而非源码标记）
STD_DEPRECATED = [
    # (名称, 所属头, 废弃版本, 移除版本, 备注)
    ("auto_ptr", "memory", 11, 17, "C++11 废弃 / C++17 移除"),
    ("get_temporary_buffer", "memory", 17, None, "C++17 废弃"),
    ("return_temporary_buffer", "memory", 17, None, "C++17 废弃"),
    ("raw_storage_iterator", "memory", 17, None, "C++17 废弃"),
    ("iterator", "iterator", 17, None, "std::iterator 基类，C++17 废弃"),
    ("random_shuffle", "algorithm", 14, 17, "C++14 废弃 / C++17 移除"),
    ("bind1st", "functional", 11, 17, "C++11 废弃 / C++17 移除"),
    ("bind2nd", "functional", 11, 17, "C++11 废弃 / C++17 移除"),
    ("ptr_fun", "functional", 11, 17, "C++11 废弃 / C++17 移除"),
    ("mem_fun", "functional", 11, 17, "C++11 废弃 / C++17 移除"),
    ("mem_fun_ref", "functional", 11, 17, "C++11 废弃 / C++17 移除"),
    ("not1", "functional", 11, 17, "C++11 废弃 / C++17 移除"),
    ("not2", "functional", 11, 17, "C++11 废弃 / C++17 移除"),
    ("unary_function", "functional", 11, 17, "C++11 废弃 / C++17 移除"),
    ("binary_function", "functional", 11, 17, "C++11 废弃 / C++17 移除"),
    ("uncaught_exception", "exception", 17, 20, "C++17 废弃 / C++20 移除"),
    ("unexpected", "exception", 11, 17, "C++11 废弃 / C++17 移除"),
    ("unexpected_handler", "exception", 11, 17, "C++11 废弃 / C++17 移除"),
    ("set_unexpected", "exception", 11, 17, "C++11 废弃 / C++17 移除"),
    ("rel_ops", "utility", 20, None, "C++20 废弃"),
    ("is_literal_type", "type_traits", 17, 20, "C++17 废弃 / C++20 移除"),
    ("is_pod", "type_traits", 20, None, "C++20 废弃"),
    ("result_of", "type_traits", 17, 20, "C++17 废弃 / C++20 移除"),
    ("allocator<void>", "memory", 17, 20, "C++17 废弃 / C++20 移除"),
    ("shared_ptr::unique", "memory", 17, 20, "C++17 废弃 / C++20 移除"),
    ("memory_order_consume", "atomic", 20, None, "C++20 废弃"),
    ("atomic_init", "atomic", 20, None, "C++20 废弃"),
    ("ATOMIC_VAR_INIT", "atomic", 20, None, "C++20 废弃"),
    ("ATOMIC_FLAG_INIT", "atomic", 20, None, "C++20 废弃"),
    ("allocator::address", "memory", 17, 20, "C++17 废弃 / C++20 移除"),
    ("allocator::construct", "memory", 17, 20, "C++17 废弃 / C++20 移除"),
    ("allocator::destroy", "memory", 17, 20, "C++17 废弃 / C++20 移除"),
    ("allocator::max_size", "memory", 17, 20, "C++17 废弃 / C++20 移除"),
]

NOISE_NAMES = {"true", "false", "sentry"}

KEYWORD_NAMES = {"alignas", "alignof", "noexcept", "constexpr", "static_assert",
                 "thread_local", "decltype", "nullptr", "override", "final",
                 "char16_t", "char32_t", "consteval", "constinit"}

FUNC_BLACKLIST = {
    "if", "for", "while", "switch", "return", "sizeof", "new", "delete",
    "catch", "throw", "do", "else", "case", "typedef", "using", "template",
    "defined", "static_assert", "alignof", "decltype", "operator",
    "public", "private", "protected", "class", "struct", "union", "enum",
    "namespace", "extern", "inline", "constexpr", "noexcept", "sizeof",
}

RE_CLASS = re.compile(r"^\s*(?:template\s*<.*?>\s*)?(?:class|struct|union)\s+([A-Za-z_]\w*)\b")
RE_ENUM = re.compile(r"^\s*enum\s+(?:class\s+|struct\s+)?([A-Za-z_]\w*)\b")
RE_ALIAS = re.compile(r"^\s*using\s+([A-Za-z_]\w*)\s*=")
RE_TYPEDEF = re.compile(r"^\s*typedef\b[^;]*?([A-Za-z_]\w*)\s*;")
RE_FUNC = re.compile(r"^\s*(?:[A-Za-z_][\w:<>,*&\s]*?\s+)?([A-Za-z_]\w*)\s*\(")
RE_MACRO = re.compile(r"^\s*#\s*define\s+([A-Za-z_]\w*)")
RE_VAR = re.compile(r"^\s*(?:static\s+)?(?:const\s+|constexpr\s+)?"
                    r"(?:[A-Za-z_][\w:<>,*&\s]*\s+)([A-Za-z_]\w*)\s*(?:=|;)")
RE_CPP = re.compile(r"__cplusplus\s*(>=|>|<=|<|==|!=)\s*(\d+)L?")
RE_GXX0X_POS = re.compile(r"(?<!\!)\bdefined\s*\(\s*__GXX_EXPERIMENTAL_CXX0X__\s*\)"
                          r"|(?<!\!)\b__GXX_EXPERIMENTAL_CXX0X__")
RE_GXX0X_NEG = re.compile(r"!\s*defined\s*\(\s*__GXX_EXPERIMENTAL_CXX0X__\s*\)")


def strip_comments(lines):
    """去掉注释（保留行号），返回与 lines 等长的文本行。"""
    out, in_block = [], False
    for ln in lines:
        s, i = "", 0
        while i < len(ln):
            if in_block:
                j = ln.find("*/", i)
                if j < 0:
                    i = len(ln)
                else:
                    in_block, i = False, j + 2
            else:
                j2 = ln.find("/*", i)
                k = ln.find("//", i)
                if k >= 0 and (j2 < 0 or k < j2):
                    s += ln[i:k]
                    i = len(ln)
                elif j2 >= 0:
                    s += ln[i:j2]
                    in_block, i = True, j2 + 2
                else:
                    s += ln[i:]
                    i = len(ln)
        out.append(s)
    return out


def cond_interval(expr):
    """把条件表达式折算为 (min_std, max_std) 约束；无法识别的条件返回 (None,None)。"""
    lo, hi = None, None
    m = RE_CPP.search(expr)
    if m:
        op, val = m.group(1), CPP_TO_STD.get(int(m.group(2)))
        if val is not None:
            if op == ">=":
                lo = val
            elif op == ">":
                lo = {STD_98: STD_11, STD_11: STD_14, STD_14: STD_17}.get(val)
            elif op == "<":
                hi = STD_BELOW[val]
            elif op == "<=":
                hi = val
            elif op == "==":
                lo = hi = val
            elif op == "!=":
                pass  # 不等于某版本：近似为中性
    elif RE_GXX0X_POS.search(expr):
        lo = STD_11
    elif RE_GXX0X_NEG.search(expr):
        hi = STD_98
    return lo, hi


def negate_interval(lo, hi):
    """#else 分支：对区间取反。#if __cplusplus < 201103L 的 else ⇒ lo=11。"""
    if lo is None and hi is None:
        return None, None              # 非标准条件：中性
    if lo == STD_98 or hi == STD_17:
        return STD_17, STD_98          # 取反后为空区间
    nlo = STD_ABOVE[hi] if hi is not None else None
    nhi = STD_BELOW[lo] if lo is not None else None
    return nlo, nhi


def resolve(root, header, seen=None):
    """递归解析 #include <...>，返回本伞头涉及的本地文件列表（保序）。"""
    seen = seen if seen is not None else set()
    path = os.path.join(root, header)
    if header in seen or not os.path.isfile(path):
        return []
    seen.add(header)
    files = [header]
    try:
        txt = open(path, encoding="utf-8", errors="replace").read()
    except OSError:
        return files
    for m in re.finditer(r"^\s*#\s*include\s*<([^>]+)>", txt, re.M):
        inc = m.group(1)
        if inc.startswith("bits/c++config") or inc.startswith("bits/os_defines"):
            continue
        if os.path.isfile(os.path.join(root, inc)):
            files.extend(resolve(root, inc, seen))
    return files


def extract(root, header, domain):
    """抽取一个伞头的全部声明记录。"""
    recs = []
    files = IMPL_FILES.get(header, [header])
    for rel in files:
        if not os.path.isfile(os.path.join(root, rel)):
            continue
        path = os.path.join(root, rel)
        lines = strip_comments(open(path, encoding="utf-8", errors="replace").read().splitlines())
        stack = []          # [(kind, expr, lo, hi, is_else)]
        depth = 0
        classes = []        # [(name, 类体开始前的花括号深度)]
        pending_class = None
        for lineno, line in enumerate(lines, 1):
            st = line.strip()
            if not st:
                continue
            # ---- 预处理指令 ----
            if st.startswith("#"):
                m = re.match(r"#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)", st)
                if m:
                    kw, rest = m.group(1), m.group(2).strip()
                    if kw in ("if", "ifdef", "ifndef"):
                        if kw == "ifdef":
                            lo = STD_98 if "DEPRECATED" in rest else None
                            hi = None
                            dep = "DEPRECATED" in rest
                        elif kw == "ifndef":
                            lo = hi = None
                            dep = False
                        else:
                            if rest.replace(" ", "") == "0":
                                lo, hi, dep = STD_17, STD_98, False
                            else:
                                lo, hi = cond_interval(rest)
                                dep = "_GLIBCXX_USE_DEPRECATED" in rest
                        stack.append([kw, rest, lo, hi, False, dep])
                    elif kw == "elif":
                        if stack:
                            lo, hi = cond_interval(rest)
                            stack[-1] = ["elif", rest, lo, hi, False,
                                         "_GLIBCXX_USE_DEPRECATED" in rest]
                    elif kw == "else":
                        if stack:
                            lo, hi = negate_interval(stack[-1][2], stack[-1][3])
                            stack[-1] = ["else", stack[-1][1], lo, hi, True,
                                         stack[-1][5]]
                    elif kw == "endif":
                        if stack:
                            stack.pop()
                mac = RE_MACRO.match(st)
                if mac and not mac.group(1).startswith("_"):
                    base = FILE_MIN_STD.get(rel) or NEW_HEADERS.get(header, STD_98)
                    _lo, _hi = cur_lo(stack), cur_hi(stack)
                    if _lo is not None:
                        _lo2 = _lo
                    elif _hi is not None:
                        _lo2 = STD_98
                    else:
                        _lo2 = base
                    _lo = _lo2
                    recs.append(dict(header=header, domain=domain, name=mac.group(1),
                                     kind="macro", owner=None, file=rel, line=lineno,
                                     lo=_lo, hi=_hi if _hi is not None else STD_17,
                                     dep=cur_dep(stack), text=st[:120]))
                continue
            # ---- 计算当前条件区间 ----
            lo, hi = cur_lo(stack), cur_hi(stack)
            dep = cur_dep(stack)
            owner = classes[-1][0] if classes else None
            if "_GLIBCXX_DEPRECATED" in st or "__attribute__((__deprecated__))" in st:
                dep = True
            kind = name = None
            m = RE_CLASS.match(st)
            if m and "operator" not in st:
                kind, name = "class", m.group(1)
            elif RE_ENUM.match(st):
                kind, name = "enum", RE_ENUM.match(st).group(1)
            elif RE_ALIAS.match(st):
                kind, name = "alias", RE_ALIAS.match(st).group(1)
            elif RE_TYPEDEF.match(st):
                kind, name = "typedef", RE_TYPEDEF.match(st).group(1)
            else:
                m = RE_FUNC.match(st)
                if m and m.group(1) not in FUNC_BLACKLIST:
                    kind, name = "function", m.group(1)
                else:
                    m = RE_VAR.match(st)
                    if m and m.group(1) not in FUNC_BLACKLIST:
                        kind, name = "variable", m.group(1)
            if kind and (name in KEYWORD_NAMES or name in NOISE_NAMES):
                kind = name = None
            if kind and not name.startswith("_"):
                base = FILE_MIN_STD.get(rel) or NEW_HEADERS.get(header, STD_98)
                if lo is not None:
                    lo2 = lo
                elif hi is not None:
                    lo2 = STD_98
                else:
                    lo2 = base
                hi2 = hi if hi is not None else STD_17
                recs.append(dict(header=header, domain=domain, name=name, kind=kind,
                                 owner=owner, file=rel, line=lineno,
                                 lo=lo2, hi=hi2, dep=dep, text=st[:120]))
            # ---- 花括号作用域维护（类体可能在本行或下一行开括号）----
            if kind == "class":
                pending_class = name
            opens, closes = st.count("{"), st.count("}")
            if pending_class is not None and opens:
                classes.append((pending_class, depth))   # 记录类体开始前的深度
                pending_class = None
            depth += opens - closes
            while classes and depth <= classes[-1][1]:
                classes.pop()
    return recs


def cur_lo(stack):
    vals = [f[2] for f in stack if f[2] is not None]
    return max(vals) if vals else None


def cur_hi(stack):
    vals = [f[3] for f in stack if f[3] is not None]
    return min(vals) if vals else None


def cur_dep(stack):
    return any(f[5] for f in stack)


def merge(records):
    """去重：同一 (owner,name,kind,标准区间) 只保留一条（跨文件重复）。

    注意：**不能**把不同标准区间的同名声明合并——它们分别代表
    「C++98 分支」与「C++11+ 分支」，合并会丢失「变更」判定。
    """
    out = {}
    for r in records:
        key = (r["owner"], r["name"], r["kind"], r["lo"], r["hi"])
        if key in out:
            o = out[key]
            if r["dep"]:
                o["dep"] = True
            if r["text"] not in o["texts"]:
                o["texts"].append(r["text"])
        else:
            it = dict(r)
            it["texts"] = [r["text"]]
            out[key] = it
    return list(out.values())


def clean(items):
    """过滤解析伪影：函数名恰为同文件类型名、friend 声明误判为变量等。"""
    type_names = {it["name"] for it in items
                  if it["kind"] in ("class", "typedef", "alias", "enum")}
    out = []
    for it in items:
        if it["owner"] and it["owner"].startswith("_"):
            continue          # 内部类成员
        if it["kind"] == "function" and it["name"] in type_names:
            continue          # 解析伪影：类型名被当成函数
        if it["kind"] == "variable" and ("friend" in it["text"] or
                                         it["text"].lstrip().startswith("template")):
            continue
        if it["owner"] and it["kind"] in ("variable", "typedef", "alias", "enum"):
            continue          # 类内部成员别名/静态变量：不作为差分条目
        if it["name"] in ("reference_wrapper", "uint_least16_t", "uint_least32_t"):
            continue          # 由其它头提供的名字（非本头差分）
        out.append(it)
    return out


def classify(items):
    """返回 (delta_cxx11_14, changed, cxx98_base, excluded_17)。"""
    delta, changed, base, excl = [], [], [], []
    by_key = {}
    for it in items:
        by_key.setdefault((it["owner"], it["name"], it["kind"]), []).append(it)
    for key, group in by_key.items():
        has98 = any(g["lo"] <= STD_98 <= g["hi"] for g in group)
        in14 = any(g["lo"] >= STD_11 and g["hi"] >= STD_14 for g in group)
        only17 = all(g["lo"] >= STD_17 for g in group)
        if only17:
            excl.append(group[0])
        elif has98 and in14:
            ch = dict(group[0])
            ch["texts"] = sorted({x for g in group for x in g.get("texts", [])})
            changed.append(ch)            # 两侧都有 → 变更
        elif has98:
            base.append(group[0])
        elif in14:
            delta.append(group[0])
    return delta, changed, base, excl


DEPRECATED_NAMES = {d[0] for d in STD_DEPRECATED}


def fmt_item(it):
    owner = it["owner"]
    kind = it["kind"]
    if kind == "class":
        return "`%s`（类/结构体）" % it["name"]
    if kind == "enum":
        return "`%s`（枚举）" % it["name"]
    if kind == "macro":
        return "`%s`（宏）" % it["name"]
    if owner:
        return "`%s::%s`" % (owner, it["name"])
    return "`%s`" % it["name"]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--gcc-root", default="third_party/gcc-6.4/include/c++/6")
    ap.add_argument("--out-txt", default=None,
                    help="差分报告输出路径（缺省 stdout）")
    args = ap.parse_args()

    if not os.path.isdir(args.gcc_root):
        sys.exit("找不到 GCC 源码根：%s" % args.gcc_root)

    data = {"domains": [], "std_deprecated": [
        dict(name=n, header=h, deprecated=v, removed=r, note=note)
        for (n, h, v, r, note) in STD_DEPRECATED]}
    for dname, dkey, headers in DOMAINS:
        drec = {"name": dname, "key": dkey, "headers": []}
        for h in headers:
            if not os.path.isfile(os.path.join(args.gcc_root, h)):
                continue
            recs = clean(merge(extract(args.gcc_root, h, dname)))
            delta, changed, base, excl = classify(recs)
            drec["headers"].append(dict(
                header=h, new_in=NEW_HEADERS.get(h),
                base_count=len(base), excluded_17=len(excl),
                delta=sorted(delta, key=lambda x: (x["owner"] or "", x["name"])),
                changed=sorted(changed, key=lambda x: (x["owner"] or "", x["name"]))))
        data["domains"].append(drec)

    # ---- 自检：关键事实断言（防解析回归）----
    def names(domkey):
        s = set()
        for d in data["domains"]:
            if d["key"] != domkey:
                continue
            for h in d["headers"]:
                s |= {x["name"] for x in h["delta"]}
        return s
    tr, at, ch = names("type_traits"), names("concurrency"), names("time")
    assert "is_final" in tr and "remove_cv_t" in tr, "type_traits C++14 项缺失"
    assert "bool_constant" not in tr, "C++17 项泄漏（bool_constant）"
    assert "atomic_flag" in at and "memory_order" in at, "并发域解析异常"
    assert "steady_clock" in ch and "duration" in ch, "时间域解析异常"

    # ---- 纯文本差分报告 ----
    L = []
    L.append("# C++14 相对 C++98 差分报告（GCC 6.4 源码生成，原始数据）")
    L.append("# 口径：C++11 计入 C++14；C++17 及以后一律排除")
    L.append("# 标记：+ 新增 / ~ 变更（同名两侧声明不同）/ D 废弃或移除")
    tot_d = tot_c = 0
    for d in data["domains"]:
        L.append("")
        L.append("[域] %s" % d["name"])
        for h in d["headers"]:
            base = ("  基线：C++%d 起新增的头" % h["new_in"]) if h["new_in"] else ""
            L.append("  <头> %s%s  (C++98 基线 %d 项, C++17+ 排除 %d 项)"
                     % (h["header"], base, h["base_count"], h["excluded_17"]))
            for it in h["delta"]:
                std = "14" if it["lo"] >= 14 else "11"
                owner = ("%s::" % it["owner"]) if it["owner"] else ""
                L.append("    +  %s%s | %s | %s" % (owner, it["name"], it["kind"], std))
                tot_d += 1
            for it in h["changed"]:
                owner = ("%s::" % it["owner"]) if it["owner"] else ""
                L.append("    ~  %s%s | %s" % (owner, it["name"], it["kind"]))
                tot_c += 1
    L.append("")
    L.append("[废弃/移除] 一律不模拟、不转发、不提供")
    for d in data["std_deprecated"]:
        L.append("    D  %-28s | %-12s | 废弃 C++%d%s | %s"
                 % (d["name"], d["header"], d["deprecated"],
                    (" / 移除 C++%d" % d["removed"]) if d["removed"] else "",
                    d["note"]))
    L.append("")
    L.append("[统计] 新增 %d 条 / 变更 %d 条 / 废弃 %d 条"
             % (tot_d, tot_c, len(data["std_deprecated"])))
    L.append("[自检] SANITY OK")

    txt = "\n".join(L) + "\n"
    if args.out_txt:
        open(args.out_txt, "w", encoding="utf-8").write(txt)
        print("报告 -> %s（新增 %d / 变更 %d / 废弃 %d）"
              % (args.out_txt, tot_d, tot_c, len(data["std_deprecated"])))
    else:
        sys.stdout.write(txt)


if __name__ == "__main__":
    main()
