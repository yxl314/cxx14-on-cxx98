#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""容器/支撑层移植保真度审计（对照 GCC 6.4 libstdc++ 原文）。

口径（与 docs/cxx14差分-02-STL.md 一致）
------------------------------------
1. 预处理：两侧源码先剥离 C/C++ 注释（`//`、`/* */`，含跨行；不误伤字符串/字符
   字面量），再删除空行/纯空白行与预处理指令行。剩下的是"有效代码行"。
2. token 化：标识符/数字/标点；剥离命名空间前缀差异
   （`std::`、`cxx14::`、`cxx14::detail::container::`、`__gnu_cxx::`、
   `detail::container::`），并去掉行内 `//` 注释。
3. 两种命中口径（只统计 token 数 >= 4 的有效代码行）：
   * 严格命中：该行**整行 token 序列**作为连续子序列出现在某个 GCC 参考文件的
     有效代码 token 流中（允许两侧空格/换行位置不同，token 完全一致）。
   * 松命中：该行含任一 4-token 窗口出现在 GCC 参考 token 流中。
4. GCC 参考源 = 模块对应的 GCC 头文件（`bits/`、`ext/`、顶层头）+ 对应的
   libstdc++ 编译单元 `.cc`（`third_party/gcc-6.4/src/`）。

用法
----
    python3 tools/port_audit_container.py [--repo <仓库根>] [--json <输出>] \\
        [--fail-under 模块=严格率 ...]

`--fail-under` 以**严格率**作为门禁指标，可重复多次；低于阈值时退出码为 1。
退出码：0 = 无门禁失败；1 = 有门禁失败；2 = 参数/文件错误。
"""

import argparse
import io
import json
import os
import re
import sys

STRIP_PREFIXES = [
    "cxx14::detail::container::", "cxx14::detail::", "detail::container::",
    "cxx14::", "std::", "__gnu_cxx::", "::std::", "::cxx14::",
]
TOKEN_RE = re.compile(r"[A-Za-z_][A-Za-z_0-9]*|\d+[A-Za-z_]*|[^\sA-Za-z_0-9]")

def _src_root(repo):
    """源码根（含 include/cxx14）：新布局 = 仓库根；旧布局 = <repo>/src。"""
    if os.path.isdir(os.path.join(repo, "include", "cxx14")):
        return repo
    return os.path.join(repo, "src")


def _third_party_root(repo):
    if os.path.isdir(os.path.join(repo, "third_party", "gcc-6.4")):
        return os.path.join(repo, "third_party")
    return os.path.join(repo, "src", "third_party")

# 模块 -> (GCC 参考源列表, 本库目标头文件[相对 include/cxx14])
# 参考源以 `@src/xxx.cc` 表示 third_party/gcc-6.4/src/ 下的编译单元。
MODULES = [
    ("vector", ["bits/stl_vector.h", "bits/vector.tcc", "bits/stl_bvector.h"],
     "container/vector.hpp"),
    ("array", ["array"], "container/array.hpp"),
    ("deque", ["bits/stl_deque.h", "bits/deque.tcc"], "container/deque.hpp"),
    ("list", ["bits/stl_list.h", "bits/list.tcc", "@src/list.cc"],
     "container/list.hpp"),
    ("forward_list", ["bits/forward_list.h", "bits/forward_list.tcc"],
     "container/forward_list.hpp"),
    ("set", ["bits/stl_set.h"], "container/set.hpp"),
    ("multiset", ["bits/stl_multiset.h"], "container/multiset.hpp"),
    ("map", ["bits/stl_map.h"], "container/map.hpp"),
    ("multimap", ["bits/stl_multimap.h"], "container/multimap.hpp"),
    ("unordered_set", ["bits/unordered_set.h", "bits/hashtable.h",
                       "bits/hashtable_policy.h"], "container/unordered_set.hpp"),
    ("unordered_map", ["bits/unordered_map.h", "bits/hashtable.h",
                       "bits/hashtable_policy.h"], "container/unordered_map.hpp"),
    ("stack", ["bits/stl_stack.h"], "container/stack.hpp"),
    ("queue", ["bits/stl_queue.h"], "container/queue.hpp"),
    ("priority_queue", ["bits/stl_queue.h", "bits/stl_heap.h"],
     "container/priority_queue.hpp"),
    ("tree", ["bits/stl_tree.h", "@src/tree.cc"], "detail/container/tree.hpp"),
    ("hashtable", ["bits/hashtable.h", "bits/hashtable_policy.h",
                   "@src/hashtable_c++0x.cc"], "detail/container/hashtable.hpp"),
    ("hashtable_policy", ["bits/hashtable_policy.h", "@src/hashtable_c++0x.cc"],
     "detail/container/hashtable_policy.hpp"),
    ("allocator", ["bits/allocator.h", "bits/alloc_traits.h",
                   "ext/new_allocator.h"], "detail/container/allocator.hpp"),
    ("memory", ["bits/stl_construct.h", "bits/stl_uninitialized.h",
                "bits/allocated_ptr.h"], "detail/container/memory.hpp"),
    ("iterator", ["bits/stl_iterator_base_types.h",
                  "bits/stl_iterator_base_funcs.h", "bits/stl_iterator.h",
                  "bits/stream_iterator.h", "bits/streambuf_iterator.h",
                  "bits/range_access.h"],
     "iterator/iterator.hpp"),
    ("bitset", ["bitset"], "bitset/bitset.hpp"),
    ("typeindex", ["typeindex"], "typeindex/typeindex.hpp"),
    ("algorithm", ["bits/stl_algobase.h", "bits/stl_heap.h"],
     "detail/container/algorithm.hpp"),
    ("pair", ["bits/stl_pair.h"], "detail/container/pair.hpp"),
    ("functional", ["bits/stl_function.h"], "detail/container/functional.hpp"),
    ("functional_hash", ["bits/functional_hash.h"],
     "detail/container/functional_hash.hpp"),
    # ---- 并发套件原子基础（task-40）----
    ("atomic", ["atomic", "bits/atomic_base.h", "bits/atomic_lockfree_defines.h"],
     "atomic/atomic.hpp"),
    ("atomic_futex", ["bits/atomic_futex.h"],
     "detail/atomic/atomic_futex.hpp"),
    # ---- task-38 W1 并发底层 / error 模块（参考源：目标目录 gthr + 顶层头）----
    ("gthread", ["../../aarch64-linux-gnu/c++/6.4.0/bits/gthr.h",
                 "../../aarch64-linux-gnu/c++/6.4.0/bits/gthr-posix.h",
                 "../../aarch64-linux-gnu/c++/6.4.0/bits/gthr-single.h"],
     "detail/concurrency/gthread.hpp"),
    ("atomicity", ["../../aarch64-linux-gnu/c++/6.4.0/bits/atomic_word.h",
                   "ext/atomicity.h"],
     "detail/concurrency/atomicity.hpp"),
    ("system_error", ["system_error",
                      "../../aarch64-linux-gnu/c++/6.4.0/bits/error_constants.h",
                      "@src/system_error.cc"],
     "error/system_error.hpp"),
    ("exception", ["exception", "bits/exception_ptr.h",
                   "bits/nested_exception.h", "bits/functexcept.h",
                   "@src/eh_ptr.cc"],
     "error/exception.hpp"),
    # ---- task-47 W2 mutex 族（参考源：GCC 6.4 <mutex> + bits/std_mutex.h）----
    ("mutex", ["mutex", "bits/std_mutex.h"], "concurrency/mutex.hpp"),
    # ---- task-49 W2 condition_variable 族（参考源：GCC 6.4 <condition_variable>；
    #      成员函数体在 GCC 的 src/c++11/condition_variable.cc，参考树未收录，
    #      本实现按同版本 out-of-line 语义补 inline，保真度见文档）----
    ("condition_variable", ["condition_variable"],
     "concurrency/condition_variable.hpp"),
    ("error", ["system_error", "exception",
               "../../aarch64-linux-gnu/c++/6.4.0/bits/error_constants.h",
               "bits/exception_ptr.h", "bits/nested_exception.h",
               "@src/system_error.cc", "@src/eh_ptr.cc"],
     "error/error.hpp"),
    # W1：tuple / utility（GCC 6.4 <tuple>/<utility>/bits/stl_pair.h C++14 分支）
    ("tuple", ["tuple"], "tuple/tuple.hpp"),
    ("utility", ["utility", "bits/stl_pair.h"], "utility/utility.hpp"),
    ("index_sequence", ["utility"], "utility/index_sequence.hpp"),
    # W2：future / promise / async / packaged_task（GCC 6.4 <future> C++14 分支）
    ("future", ["future"], "concurrency/future.hpp"),
    # --- task-44 公共 <memory> 面（实现拆在 detail/memory/，逐文件审计） ---
    ("memory_allocator_traits", ["bits/alloc_traits.h", "bits/allocator.h"],
     "detail/memory/allocator_traits.hpp"),
    ("memory_allocator", ["bits/allocator.h", "ext/new_allocator.h"],
     "memory/allocator.hpp"),
    ("memory_pointer_traits", ["bits/ptr_traits.h"],
     "detail/memory/pointer_traits.hpp"),
    ("memory_uses_allocator", ["bits/uses_allocator.h"],
     "detail/memory/uses_allocator.hpp"),
    ("memory_align", ["memory"], "detail/memory/align.hpp"),
    ("memory_default_delete", ["bits/unique_ptr.h", "memory"],
     "detail/memory/default_delete.hpp"),
    ("memory_public", ["memory", "bits/stl_construct.h",
                       "bits/stl_uninitialized.h"],
     "memory/memory.hpp"),
    # --- task-45 公共 <algorithm>/<numeric> 面 ---
    ("algorithm", ["bits/stl_algo.h", "bits/stl_algobase.h",
                   "bits/stl_heap.h", "bits/predefined_ops.h"],
     "algorithm/algorithm.hpp"),
    ("numeric", ["bits/stl_numeric.h"], "algorithm/numeric.hpp"),
    # chrono/ratio 模块（task-39）：GCC 6.4 <chrono> / <ratio> 的 C++14 分支改造
    ("ratio", ["ratio"], "chrono/ratio.hpp"),
    ("chrono", ["chrono", "ratio"], "chrono/chrono.hpp"),
    # concurrency/thread 模块（task-48）：GCC 6.4 <thread> 的 C++14 分支改造
    ("thread", ["thread", "@src/thread.cc"], "concurrency/thread.hpp"),
]

MIN_TOKENS = 4   # 只统计 token 数不少于 4 的代码行
WINDOW = 4       # 松命中所用 token 窗口


def strip_comments(text):
    """剥离 C/C++ 注释；不误伤字符串/字符字面量中的 `//`、`/*`。"""
    out = []
    i, n = 0, len(text)
    in_literal = None          # 当前字符串/字符字面量定界符
    while i < n:
        c = text[i]
        if in_literal is not None:
            out.append(c)
            if c == "\\" and i + 1 < n:
                out.append(text[i + 1])
                i += 2
                continue
            if c == in_literal:
                in_literal = None
            i += 1
            continue
        if c in ('"', "'"):
            in_literal = c
            out.append(c)
            i += 1
            continue
        if c == "/" and i + 1 < n and text[i + 1] == "/":
            j = text.find("\n", i)
            i = n if j < 0 else j
            continue
        if c == "/" and i + 1 < n and text[i + 1] == "*":
            j = text.find("*/", i + 2)
            i = n if j < 0 else j + 2
            continue
        out.append(c)
        i += 1
    return "".join(out)


def tokens_of(line):
    """token 化并剥离命名空间前缀差异，同时去掉行内 `//` 注释。"""
    s = line
    for prefix in STRIP_PREFIXES:
        s = s.replace(prefix, "")
    s = re.sub(r"//.*", "", s)
    return TOKEN_RE.findall(s)


def code_lines(path):
    """返回有效代码行的 token 列表（已去注释/空行/预处理行）。"""
    if not os.path.exists(path):
        return []
    text = strip_comments(io.open(path, encoding="utf-8", errors="replace").read())
    rows = []
    for raw in text.splitlines():
        stripped = raw.strip()
        if not stripped or stripped.startswith("#"):
            continue
        rows.append(tokens_of(stripped))
    return rows


def load_reference(module, refs, repo, warnings):
    """构建某模块的参考 token 流（按文件展平）。"""
    streams = []
    for ref in refs:
        if ref.startswith("@src/"):
            path = os.path.join(_third_party_root(repo), "gcc-6.4", "src",
                                ref[len("@src/"):])
        else:
            path = os.path.join(_third_party_root(repo), "gcc-6.4", "include",
                                "c++", "6", ref)
        if not os.path.exists(path):
            warnings.append("缺少参考源：%s（模块 %s）" % (path, module))
            continue
        flat = []
        for row in code_lines(path):
            flat.extend(row)
        if flat:
            streams.append(flat)
    return streams


def build_index(streams):
    """返回 (4-token 窗口集合, 窗口 -> [(流号, 位置)])，供松/严命中查询。"""
    loose = set()
    position = {}
    for si, stream in enumerate(streams):
        for i in range(len(stream) - WINDOW + 1):
            gram = tuple(stream[i:i + WINDOW])
            loose.add(gram)
            position.setdefault(gram, []).append((si, i))
    return loose, position


def strict_hit(tokens, streams, position):
    """整行 token 序列是否作为连续子序列出现在某一参考文件的 token 流中。"""
    key = tuple(tokens[:WINDOW])
    hits = position.get(key)
    if not hits:
        return False
    length = len(tokens)
    for si, i in hits:
        stream = streams[si]
        if i + length <= len(stream) and stream[i:i + length] == tokens:
            return True
    return False


def audit_module(repo, module, refs, rel_header, warnings):
    streams = load_reference(module, refs, repo, warnings)
    loose_grams, position = build_index(streams)
    header = os.path.join(_src_root(repo), "include", "cxx14", rel_header)
    if not os.path.exists(header):
        raise SystemExit("错误：模块 %s 的目标头文件不存在：%s" % (module, header))
    total = strict = loose = 0
    for tokens in code_lines(header):
        if len(tokens) < MIN_TOKENS:
            continue
        total += 1
        if strict_hit(tokens, streams, position):
            strict += 1
        if any(tuple(tokens[i:i + WINDOW]) in loose_grams
               for i in range(len(tokens) - WINDOW + 1)):
            loose += 1
    return {
        "module": module,
        "code_lines": total,
        "strict_hits": strict,
        "strict_pct": round(100.0 * strict / total, 1) if total else 0.0,
        "loose_hits": loose,
        "loose_pct": round(100.0 * loose / total, 1) if total else 0.0,
    }


def parse_gate(text, module_names):
    """解析 `模块=严格率`。"""
    if "=" not in text:
        raise SystemExit("错误：--fail-under 需要 模块=严格率 形式：%r" % text)
    module, value = text.rsplit("=", 1)
    module = module.strip()
    if module not in module_names:
        raise SystemExit("错误：--fail-under 中的模块不存在：%r（可用模块：%s）"
                         % (module, ", ".join(module_names)))
    try:
        threshold = float(value)
    except ValueError:
        raise SystemExit("错误：--fail-under 的阈值不是数字：%r" % text)
    if not (0.0 <= threshold <= 100.0):
        raise SystemExit("错误：--fail-under 阈值应在 0~100 之间：%r" % text)
    return module, threshold


def print_table(results):
    print("%-18s %8s %8s %8s %8s %8s"
          % ("模块", "有效行", "严格命中", "严格率", "松命中", "松命中率"))
    print("-" * 66)
    for row in results:
        print("%-18s %8d %8d %7.1f%% %8d %7.1f%%"
              % (row["module"], row["code_lines"], row["strict_hits"],
                 row["strict_pct"], row["loose_hits"], row["loose_pct"]))
    total = sum(r["code_lines"] for r in results)
    strict = sum(r["strict_hits"] for r in results)
    loose = sum(r["loose_hits"] for r in results)
    print("-" * 66)
    print("总览：%d 个模块，有效代码行 %d；严格同源 %d（%.1f%%），松命中 %d（%.1f%%）"
          % (len(results), total, strict, 100.0 * strict / total if total else 0.0,
             loose, 100.0 * loose / total if total else 0.0))


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="容器/支撑层移植保真度审计（对照 GCC 6.4 原文）")
    parser.add_argument("--repo", default=".",
                        help="仓库根目录（默认：当前目录，需含 src/）")
    parser.add_argument("--json", default="",
                        help="把审计结果写入指定 JSON 文件")
    parser.add_argument("--fail-under", action="append", default=[],
                        metavar="模块=严格率",
                        help="门禁：模块的严格率低于给定百分比时失败（可重复）")
    parser.add_argument("--quiet-warnings", action="store_true",
                        help="不输出缺失参考源警告")
    args = parser.parse_args(argv)

    repo = os.path.abspath(args.repo)
    module_names = [m[0] for m in MODULES]
    gates = [parse_gate(text, module_names) for text in args.fail_under]

    print("容器保真度审计（GCC 6.4 -> cxx14；去注释/空行后的有效代码行，"
          "token>=%d）" % MIN_TOKENS)
    print("参考源：GCC 头文件 + libstdc++ .cc；严格=整行 token 序列同源，"
          "松=含任一 %d-token 窗口" % WINDOW)

    warnings = []
    results = []
    for module, refs, rel_header in MODULES:
        results.append(audit_module(repo, module, refs, rel_header, warnings))
    print()
    print_table(results)

    by_module = {row["module"]: row for row in results}
    gate_rows = []
    failed = False
    if gates:
        print()
        print("门禁（严格率）：")
        for module, threshold in gates:
            actual = by_module[module]["strict_pct"]
            ok = actual + 1e-9 >= threshold
            failed = failed or not ok
            gate_rows.append({"module": module, "threshold_pct": threshold,
                              "actual_pct": actual, "passed": ok})
            print("  %-18s 实际 %5.1f%%  >=  阈值 %5.1f%%  %s"
                  % (module, actual, threshold, "OK" if ok else "FAIL"))
    else:
        print("\n提示：未设置门禁；建议用 --fail-under 模块=严格率 防止回退。")

    if not args.quiet_warnings:
        for message in warnings:
            print("警告：" + message, file=sys.stderr)

    summary = {
        "modules": len(results),
        "code_lines": sum(r["code_lines"] for r in results),
        "strict_hits": sum(r["strict_hits"] for r in results),
        "loose_hits": sum(r["loose_hits"] for r in results),
    }
    summary["strict_pct"] = round(
        100.0 * summary["strict_hits"] / summary["code_lines"], 1) \
        if summary["code_lines"] else 0.0
    summary["loose_pct"] = round(
        100.0 * summary["loose_hits"] / summary["code_lines"], 1) \
        if summary["code_lines"] else 0.0

    if args.json:
        payload = {
            "metric": {
                "name": "gcc6.4-container-fidelity",
                "comment_stripped": True,
                "min_tokens": MIN_TOKENS,
                "window": WINDOW,
                "strict": "整行 token 序列作为连续子序列见于同一 GCC 参考文件",
                "loose": "行内任一 %d-token 窗口见于 GCC 参考语料" % WINDOW,
            },
            "modules": results,
            "summary": summary,
            "gates": gate_rows,
            "ok": not failed,
        }
        with io.open(args.json, "w", encoding="utf-8") as handle:
            handle.write(json.dumps(payload, ensure_ascii=False, indent=1))
            handle.write("\n")
        print("JSON：%s" % args.json)

    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
