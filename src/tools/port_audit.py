#!/usr/bin/env python3
"""移植保真度审计：对照 GCC 6.4 原始源码与 cxx14 改造版。

两个指标：
  1. 逐字保留率 —— GCC 非注释实质行中，有多少行在改造版里逐字出现；
     被替换的 C++11 设施（constexpr/noexcept/std::tuple/decltype/变参模板…）
     必然降低该值，因此它衡量的是"改动量"，不是缺陷。
  2. 结构覆盖 —— GCC 的关键类型/成员/函数名是否仍在改造版中。
     这是硬指标：任何一项缺失都说明移植把 GCC 的结构改掉了，而不是替换语法。

用法：
  python3 src/tools/port_audit.py [--verbose]

退出码：0 = 结构覆盖全绿；1 = 有结构缺失。
"""

import io
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, ".."))
REF = os.path.join(ROOT, "third_party", "gcc-6.4", "reference", "bits")
INC = os.path.join(ROOT, "include", "cxx14")

# 判定一行是否属于"C++11 才存在、C++98 无法逐字保留"的构造。
# 注意：std::tuple / std::get / std::add_lvalue_reference / std::common_type /
# std::hash / std::enable_if / std::is_same 等都是 C++11 才进入 std 的名字，
# C++98 下不能保留 std:: 前缀，因此同样算"必须改"。
CXX11 = re.compile(
    r"constexpr|noexcept|=\s*default|=\s*delete|decltype|static_assert|"
    r"\bauto\b|\busing\b|&&|\.\.\.|_Require|"
    r"__and_|__or_|__not_|__cplusplus|_GLIBCXX_|#include|"
    r"#ifndef|#define|#endif|#if |"
    r"std::(move|forward|tuple|get|add_lvalue_reference|common_type|hash|"
    r"enable_if|is_same|remove_|conditional|declval|true_type|false_type|"
    r"less|swap|addressof)|"
    r"typename\s*=\s*typename|typename\s+_Up\s*=\s*")

# 每个文件"可保留却改掉"的上限（超出则审计失败）
SOFT_LIMIT = {
    "unique_ptr.h": 20,
    "shared_ptr_base.h": 40,
    "shared_ptr.h": 12,
    # D28（单序政策，有意偏差）：删除 2 形态 × 4 个 *_explicit(memory_order)
    # 重载（C/D 类不提供，见 docs/cxx14差分-04-并发套件.md / 模拟-04）；
    # 这些行不含 C++11 关键字但属于被整体移除的接口，计入可保留改动。
    "shared_ptr_atomic.h": 48,
}

PAIRS = [
    ("unique_ptr.h", "smart_ptr/unique_ptr.hpp"),
    ("shared_ptr_base.h", "smart_ptr/shared_ptr_base.hpp"),
    ("shared_ptr.h", "smart_ptr/shared_ptr.hpp"),
    ("shared_ptr_atomic.h", "smart_ptr/shared_ptr_atomic.hpp"),
]

REQUIRED = {
    "unique_ptr.h": [
        "default_delete", "unique_ptr", "make_unique", "_M_t", "__tuple_type",
        "_Pointer", "_MakeUniq", "__safe_conversion_up", "__safe_conversion_raw",
        "get_deleter", "release", "reset", "swap", "operator->", "operator*",
    ],
    "shared_ptr_base.h": [
        "_Sp_counted_base", "_Sp_counted_ptr", "_Sp_counted_deleter",
        "_Sp_counted_ptr_inplace", "_Sp_make_shared_tag", "__shared_count",
        "__weak_count", "__shared_ptr", "__weak_ptr", "_M_pi", "_M_use_count",
        "_M_weak_count", "enable_shared_from_this", "bad_weak_ptr",
        "_M_get_deleter", "_M_add_ref_copy",
    ],
    "shared_ptr.h": [
        "shared_ptr", "weak_ptr", "make_shared", "allocate_shared",
        "static_pointer_cast", "dynamic_pointer_cast", "const_pointer_cast",
        "get_deleter", "owner_less", "owner_before",
    ],
    "shared_ptr_atomic.h": [
        "atomic_load", "atomic_store", "atomic_exchange",
        "atomic_compare_exchange_strong", "atomic_compare_exchange_weak",
        "atomic_is_lock_free",
    ],
}


# task-51：本库把 GCC libstdc++ 专有宏统一改名（_GLIBCXX_* -> CXX14_*、
# __GTHREAD_* -> CXX14_GTHREAD_*）。审计对照前对**参考源**施加同一套词法
# 改名，否则「只是换名」的行会被误判成"可保留却改掉"；这不放宽审计语义，
# 反而使逐字保留率只反映真正的 C++11→C++98 改写。
RENAME_MAP = (
    ("_GLIBCXX_BEGIN_NAMESPACE_VERSION", "CXX14_BEGIN_NAMESPACE_VERSION"),
    ("_GLIBCXX_END_NAMESPACE_VERSION", "CXX14_END_NAMESPACE_VERSION"),
    ("_GLIBCXX_THROW_OR_ABORT", "CXX14_THROW_OR_ABORT"),
    ("_GLIBCXX_SYNCHRONIZATION_HAPPENS_BEFORE", "CXX14_SYNCHRONIZATION_HAPPENS_BEFORE"),
    ("_GLIBCXX_SYNCHRONIZATION_HAPPENS_AFTER", "CXX14_SYNCHRONIZATION_HAPPENS_AFTER"),
    ("_GLIBCXX_DEBUG_PEDASSERT", "CXX14_DEBUG_PEDASSERT"),
    ("_GLIBCXX_UNUSED", "CXX14_UNUSED"),
    ("_GLIBCXX_READ_MEM_BARRIER", "CXX14_READ_MEM_BARRIER"),
    ("_GLIBCXX_WRITE_MEM_BARRIER", "CXX14_WRITE_MEM_BARRIER"),
    ("_GLIBCXX_BITSET_BITS_PER_WORD", "CXX14_BITSET_BITS_PER_WORD"),
    ("_GLIBCXX_BITSET_WORDS", "CXX14_BITSET_WORDS"),
    ("_GLIBCXX_BITSET_BITS_PER_ULL", "CXX14_BITSET_BITS_PER_ULL"),
    ("__GTHREADS_CXX0X", "CXX14_GTHREADS_CXX0X"),
    ("__GTHREADS", "CXX14_GTHREADS"),
)


def normalise_rename(line):
    for old, new in RENAME_MAP:
        line = re.sub(r"(?<![A-Za-z0-9_])" + re.escape(old) + r"(?![A-Za-z0-9_])",
                      new, line)
    line = re.sub(r"(?<![A-Za-z0-9_])__GTHREAD_", "CXX14_GTHREAD_", line)
    return line


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    out = []
    for line in text.split("\n"):
        line = re.sub(r"//.*$", "", line).strip()
        if line:
            out.append(line)
    return out


def audit(ref_name, port_name, verbose=False):
    ref_path = os.path.join(REF, ref_name)
    port_path = os.path.join(INC, port_name)
    ref = [normalise_rename(l) for l in
           strip_comments(io.open(ref_path, encoding="utf-8").read())]
    port_lines = strip_comments(io.open(port_path, encoding="utf-8").read())
    port_text = "\n".join(port_lines)
    pset = set(port_lines)

    substantive = [l for l in ref if len(l) >= 12]
    kept = [l for l in substantive if l in pset]
    missing_lines = [l for l in substantive if l not in pset]

    # 续行传播：stat_assert(x, "msg") / decltype(...) / 多行模板约束等，
    # 其续行本身不含 C++11 关键字，但整条构造属于 C++11，不能算"可保留"。
    ref_sub = substantive
    hard_flags = []
    in_hard = False
    for line in ref_sub:
        hard = in_hard or bool(CXX11.search(line))
        hard_flags.append(hard)
        if hard:
            in_hard = not (line.endswith(";") or line.endswith("{")
                           or line.endswith("}") or line.endswith(")") or
                           line.endswith("{"))
        else:
            in_hard = False
    hard_set = set(l for l, h in zip(ref_sub, hard_flags) if h)
    ratio = 100.0 * len(kept) / max(1, len(substantive))

    missing = [tok for tok in REQUIRED[ref_name] if tok not in port_text]

    # 可保留却改掉的行：不含 C++11 专属设施、本可以逐字保留的 GCC 行
    soft = [l for l in missing_lines if l not in hard_set]
    soft_total = len(soft)

    if verbose:
        print("  未逐字保留的 GCC 行示例:")
        shown = 0
        for l in substantive:
            if l not in pset and shown < 8:
                print("    -", l[:100])
                shown += 1

    return ratio, missing, len(substantive), len(kept), soft_total, soft


def main():
    verbose = "--verbose" in sys.argv
    total_missing = 0
    print("%-24s %-24s %8s %8s %8s %8s  %s" %
          ("GCC 原始文件", "cxx14 改造版", "实质行", "逐字行", "保留率",
           "可保留", "结构覆盖"))
    total_soft = 0
    for ref_name, port_name in PAIRS:
        ratio, missing, n_ref, n_kept, soft_total, soft = audit(ref_name, port_name, verbose)
        status = "OK" if not missing else "缺失: " + ", ".join(missing)
        total_missing += len(missing)
        total_soft += soft_total
        print("%-24s %-24s %8d %8d %7.1f%% %8d  %s" %
              (ref_name, port_name, n_ref, n_kept, ratio, soft_total, status))
        if verbose and soft:
            print("    ↑ 本可逐字保留却被改掉的行示例:")
            for l in soft[:6]:
                print("      -", l[:96])
        if verbose and missing:
            for tok in missing:
                print("    ! 缺少符号:", tok)
    print()
    print()
    print("说明：逐字保留率衡量改动量（C++11 设施必须替换）；")
    print("     “可保留”一列是不含 C++11 专属设施、本可逐字保留却被改写的 GCC 行数，")
    print("      它是提升保真度的抓手；结构覆盖是硬指标。")

    # 硬门槛：结构缺失 或 可保留改动超限
    bad = []
    if total_missing:
        bad.append("结构缺失 %d 项" % total_missing)
    for ref_name, port_name in PAIRS:
        ratio, missing, n_ref, n_kept, soft_total, soft = audit(ref_name, port_name)
        if soft_total > SOFT_LIMIT[ref_name]:
            bad.append("%s 可保留改动 %d > %d" %
                       (port_name, soft_total, SOFT_LIMIT[ref_name]))
    if bad:
        print("审计未通过：" + "；".join(bad))
        return 1
    print("审计通过：结构覆盖齐全，可保留改动均在门槛内。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
