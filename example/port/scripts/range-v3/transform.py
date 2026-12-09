#!/usr/bin/env python3
# ===========================================================================
# transform.py —— range-v3 0.12.0 功能模块 → cxx14 机械替换（可重放）
#
# 目标：把 range-v3 的**库头**（include/ 树，含 vendored 的 meta/ 与 concepts/）
# 中「本库覆盖的功能模块」的 std 限定名替换为 cxx14::，消费方（test/，245 个
# TU）继续用 -std=c++14 编译。
#
# 边界（用户明确的口径，详见 reports/range-v3.md）：
#   * 替换：type_traits 全家族、declval、addressof、integral_constant/
#     true_type/false_type、functional 比较器、algorithm 少数设施、memory
#     （allocator/unique_ptr 视收敛情况）、tuple/pair（视收敛情况）。
#   * 保持宿主 std：move/forward（移动语义 tag 边界）、可变参数、
#     initializer_list、string/iostream、容器、iterator tag/iterator_traits、
#     swap/exchange、numeric_limits/bad_alloc、pair/tuple/get（类型身份）。
#
# 实现要点：
#   1) 词法遮蔽（mask）：注释 / 字符串 / 字符字面量替换成等长空白，只对
#      **代码区** 做替换（注释里的 std:: 保持原文，不产生假替换统计）；
#   2) 跳过 `namespace std { ... }` 区（range-v3 对 std::tuple_size /
#      std::tuple_element / std::hash 的偏特化必须留在宿主 std）；
#   3) 整词匹配（\b），因此 `std::is_same_v` / `std::enable_if_t` 不会被
#      `is_same` / `enable_if` 规则误伤（alias 模板单独由 --alias 开关重写）；
#   4) 每个被改动的头文件在 include guard 之后插入一行
#      `#include <cxx14/cxx14.hpp>`（幂等：已存在则不再插入）。
# ===========================================================================
import argparse
import json
import re
import shutil
import sys
from pathlib import Path

# ---------------------------------------------------------------------------
# 设施表：std 名 -> 说明（只列本库 cxx14 真实提供的名字）
# ---------------------------------------------------------------------------
TRAITS = [
    # 一元类型判定（[meta.unary]）
    "is_integral", "is_floating_point", "is_array",
    "is_enum", "is_union", "is_class", "is_function", "is_pointer",
    "is_rvalue_reference", "is_reference",
    "is_member_object_pointer", "is_member_function_pointer", "is_member_pointer",
    "is_fundamental", "is_arithmetic", "is_scalar", "is_object", "is_compound",
    "is_const", "is_volatile", "is_trivial", "is_trivially_copyable",
    "is_standard_layout", "is_empty", "is_polymorphic", "is_abstract",
    "is_signed", "is_unsigned",
    # 构造/赋值/析构能力
    "is_constructible", "is_copy_constructible",
    "is_move_constructible", "is_assignable", "is_copy_assignable",
    "is_move_assignable", "is_destructible",
    "is_trivially_constructible", "is_trivially_default_constructible",
    "is_trivially_copy_constructible", "is_trivially_move_constructible",
    "is_trivially_assignable", "is_trivially_copy_assignable",
    "is_trivially_move_assignable", "is_trivially_destructible",
    "is_nothrow_constructible", "is_nothrow_default_constructible",
    "is_nothrow_copy_constructible", "is_nothrow_move_constructible",
    "is_nothrow_assignable", "is_nothrow_copy_assignable",
    "is_nothrow_move_assignable",
    # 二元关系（[meta.rel]）
    "is_convertible", "is_base_of", "is_same",
    # 变换（[meta.trans]）
    "remove_cv", "remove_const", "remove_volatile", "remove_reference",
    "remove_pointer", "remove_extent", "remove_all_extents",
    "add_const", "add_volatile", "add_cv", "add_pointer",
    "add_lvalue_reference", "add_rvalue_reference",
    "make_signed", "make_unsigned", "decay", "conditional", "enable_if",
    "common_type", "underlying_type", "alignment_of", "rank", "extent",
]

INTEGRAL = ["integral_constant", "true_type", "false_type"]

FUNCTIONAL = [
    "less", "greater", "equal_to", "not_equal_to", "less_equal", "greater_equal",
    "plus", "minus", "multiplies", "divides", "modulus", "negate",
    "logical_and", "logical_or", "logical_not",
    "bit_and", "bit_or", "bit_xor",
]

ALGORITHM = [
    "min", "max", "sort", "stable_sort", "partial_sort", "nth_element",
    "make_heap", "push_heap", "pop_heap", "sort_heap", "is_heap", "is_heap_until",
    "equal", "lexicographical_compare", "iter_swap", "swap_ranges",
    "minmax",
]

ITERATOR = ["next", "prev", "distance", "advance"]

DECLVAL = ["addressof"]

ALLOCATOR = ["allocator", "allocator_traits"]
SMARTPTR = ["unique_ptr", "make_unique", "shared_ptr", "make_shared"]

# alias 模板重写（C++14 消费方拼写 -> C++98 等价展开）
#   std::enable_if_t<A, B> -> typename cxx14::enable_if<A, B>::type
#   std::is_same_v<A, B>   -> cxx14::is_same<A, B>::value
ALIAS_TYPE = [
    "enable_if_t", "conditional_t", "decay_t", "remove_reference_t",
    "remove_cv_t", "remove_const_t", "remove_pointer_t", "remove_extent_t",
    "remove_all_extents_t", "add_pointer_t", "add_lvalue_reference_t",
    "add_rvalue_reference_t", "add_const_t", "add_cv_t", "make_signed_t",
    "make_unsigned_t", "underlying_type_t", "common_type_t",
]
ALIAS_VALUE = [
    "is_same_v", "is_integral_v", "is_signed_v", "is_unsigned_v",
    "is_pointer_v", "is_reference_v", "is_lvalue_reference_v",
    "is_rvalue_reference_v", "is_const_v", "is_volatile_v", "is_array_v",
    "is_class_v", "is_function_v", "is_arithmetic_v", "is_scalar_v",
    "is_object_v", "is_base_of_v", "is_convertible_v", "is_constructible_v",
    "is_default_constructible_v", "is_copy_constructible_v",
    "is_move_constructible_v", "is_assignable_v", "is_copy_assignable_v",
    "is_move_assignable_v", "is_destructible_v", "is_nothrow_constructible_v",
    "is_nothrow_copy_constructible_v", "is_nothrow_move_constructible_v",
    "is_trivially_copyable_v", "is_enum_v", "is_union_v", "is_empty_v",
    "is_polymorphic_v", "is_abstract_v", "is_trivial_v",
]

# 保留宿主 std 的 trait（tag dispatch 类型身份边界，B 类）：
#   range-v3 把 trait 的**实例**当 tag 传给只接受 std::true_type/std::false_type
#   的私有重载（或把它 typedef 成 tag 使用）；cxx14 的 trait 派生自
#   cxx14::integral_constant<bool,V>，与宿主 std::true_type 不是同一类型 →
#   分派失配。这类 trait 必须整体保留宿主 std（不能只回退个别站点）。
TAG_HOST = {
    "is_void",                    # compose.hpp: do_(..., std::is_void<...>{}, ...)
    "is_lvalue_reference",        # view/all.hpp: from_range_(..., std::is_lvalue_reference<T>{}, ...)
    "is_default_constructible",   # semiregular_box.hpp: semiregular_box(tag{}, std::is_default_constructible<T>{})
    "is_nothrow_move_constructible",  # scope_exit.hpp: using nothrow_move_t = std::is_nothrow_move_constructible<Fun>
    "is_nothrow_copy_constructible",  # scope_exit.hpp: using nothrow_copy_t = std::is_nothrow_copy_constructible<Fun>
}

# 定向回退的 trait（相对「全量 TRAITS」）：替换后实测无法收敛，保留宿主 std。
# 每条原因会在报告 §4（缺口清单）逐条给出最小复现。
# 已在库侧修复、可放心替换的能力（记录供报告引用）
UPSTREAM_FIXED = {
    "declval(ref-form) noexcept": "主仓 commit e2b5b94：C++11+ 声明 noexcept / C++98 throw()；"
                                  "替换前 static_assert(noexcept(cxx14::declval<int&>())) 失败",
    "is_integral<char16_t/char32_t>": "主仓 commit 5a3d849：C++11+ 补齐 char16_t/char32_t；"
                                     "C++98 口径不变（cpp-sort 移植发现的 A 类缺口）",
    "is_nothrow_move_constructible/assignable": "主仓 commit 5a3d849：C++11+ 按 T&& 判定；"
                                               "修复前 std::unique_ptr 等 move-only 类型被误判 false",
}

# 定向回退的 trait（相对「全量 TRAITS」）：替换后实测无法收敛，保留宿主 std。
# 每条原因会在报告 §4（缺口清单）逐条给出最小复现。
ROLLED_BACK = {
    "decay": "A：cxx14::decay<T&&> 不剥右值引用（remove_reference 缺 T&& 偏特化）",
    "remove_reference": "A：cxx14::remove_reference<int&&> 返回 int&&",
    "is_reference": "A：cxx14::is_reference<int&&> = false（std = true）",
    "is_rvalue_reference": "A：cxx14::is_rvalue_reference<int&&> = false",
    "is_function": "A：cxx14::is_function<int&&> = true（std = false）",
    "add_lvalue_reference": "A：cxx14::add_lvalue_reference<int&&> 与 std 不同",
    "add_rvalue_reference": "A：cxx14::add_rvalue_reference<int> 返回 int&（std: int&&）",
    "add_pointer": "A：cxx14::add_pointer<int&&> 与 std 不同",
    "is_nothrow_destructible": "A：非平凡但 noexcept 的析构判 false（GCC 无 __is_nothrow_destructible）",
    "is_move_constructible": "B：C++98 近似对 move-only 类型判 false（std 为 true）",
    "is_move_assignable": "B：C++98 近似对 move-only 类型判 false（std 为 true）",
    "integral_constant/true_type/false_type": "B：cxx14::integral_constant 的非 constexpr 转换运算符在常量表达式"
                        "（如 meta::bool_<...> 的 (bool) 转换、CPP_template 的 requires 常量语境）中不可用；"
                        "集成器（meta/）依赖这些 conversion → 整组回退，最小复现见报告",

}

# 值语境重写：range-v3 大量使用 `std::is_X<...>()` 函数式转换（常量表达式语境），
# cxx14::integral_constant 的转换运算符非 constexpr（C++98），必须改写为 ::value。
VALUE_CAST_TRAITS = {
    "is_integral", "is_floating_point", "is_array", "is_enum",
    "is_union", "is_class", "is_function", "is_pointer",
    "is_member_object_pointer",
    "is_member_function_pointer", "is_member_pointer", "is_fundamental",
    "is_arithmetic", "is_scalar", "is_object", "is_compound", "is_const",
    "is_volatile", "is_trivial", "is_trivially_copyable", "is_standard_layout",
    "is_empty", "is_polymorphic", "is_abstract", "is_signed", "is_unsigned",
    "is_constructible", "is_copy_constructible",
    "is_move_constructible", "is_assignable", "is_copy_assignable",
    "is_move_assignable", "is_destructible", "is_trivially_constructible",
    "is_trivially_default_constructible", "is_trivially_copy_constructible",
    "is_trivially_move_constructible", "is_trivially_assignable",
    "is_trivially_copy_assignable", "is_trivially_move_assignable",
    "is_trivially_destructible", "is_nothrow_constructible",
    "is_nothrow_default_constructible", "is_nothrow_copy_constructible",
    "is_nothrow_move_constructible", "is_nothrow_assignable",
    "is_nothrow_copy_assignable", "is_nothrow_move_assignable",
    "is_convertible", "is_base_of", "is_same",
}

# 所有**保持宿主 std** 的名字（用于报告，不替换）
KEEP_HOST = [
    "move", "forward", "swap", "exchange", "initializer_list", "string",
    "basic_string", "basic_string_view", "vector", "list", "forward_list",
    "deque", "array", "map", "set", "multimap", "multiset", "unordered_map",
    "unordered_set", "stack", "queue", "priority_queue", "pair", "tuple",
    "tie", "make_tuple", "get", "tuple_size", "tuple_element",
    "integer_sequence", "index_sequence", "iterator_traits", "random_access_iterator_tag",
    "bidirectional_iterator_tag", "forward_iterator_tag", "input_iterator_tag",
    "output_iterator_tag", "numeric_limits", "bad_alloc", "ostream", "istream",
    "basic_ostream", "basic_istream", "char_traits", "type_info", "ref", "cref",
    "reference_wrapper", "function", "invoke", "mem_fn", "bind", "hash",
    "size_t", "ptrdiff_t", "uint32_t", "uint64_t", "int64_t", "uintmax_t",
    "intmax_t", "int_fast16_t", "int_fast32_t", "int_fast64_t", "max_align_t",
    "align_val_t", "nothrow", "regex_constants", "uniform_int_distribution",
    "random_device", "mt19937", "mt19937_64", "seed_seq", "float_round_style",
    "log10", "fprintf", "abort", "getline", "exception", "exception_ptr",
    "current_exception", "rethrow_exception", "out_of_range", "logic_error",
    "bad_cast", "experimental", "ranges", "span", "any", "type_info",
    "memory_order_relaxed", "memory_order_acq_rel", "mutex", "lock_guard",
    "atomic", "shared_ptr", "make_shared", "as_const", "bind_front",
    "is_bind_expression", "is_placeholder", "is_invocable",
    "is_invocable_v", "is_nothrow_invocable", "is_nothrow_invocable_v",
    "aligned_storage", "uninitialized_copy", "uninitialized_copy_n",
    "uninitialized_fill", "uninitialized_fill_n", "uninitialized_default_construct",
    "uninitialized_default_construct_n", "uninitialized_move",
    "uninitialized_move_n", "uninitialized_value_construct",
    "uninitialized_value_construct_n", "is_trivial_v",
]

# 动词表：--facility 名 -> 名字列表（None 表示“保持宿主”的说明项，不参与替换）
FACILITIES = {
    "traits": TRAITS,
    "integral": INTEGRAL,
    "functional": FUNCTIONAL,
    "algorithm": ALGORITHM,
    "iterator": ITERATOR,
    "declval": DECLVAL,
    "allocator": ALLOCATOR,
    "smartptr": SMARTPTR,
}
DEFAULT_ON = {"traits", "functional", "declval", "allocator"}
DEFAULT_OFF = {"algorithm", "iterator", "memory"}

# 定向回退（targeted rollback）：这些站点替换后无法收敛，保留宿主 std。
#   (相对 include/ 的路径, 正则, 替换, 原因)
ROLLBACKS = [
    ("range/v3/range_fwd.hpp", r"\bcxx14::is_convertible\b", "std::is_convertible",
     "ranges::detail::is_convertible 是供消费方以 `Trait<...>{}`（常量表达式）"
     "使用的兼容别名；cxx14::integral_constant 的转换运算符非 constexpr → 保留宿主"),
]

INCLUDE_LINE = "#include <cxx14/cxx14.hpp>"
INCLUDE_SENTINEL = "cxx14/cxx14.hpp"

# ---------------------------------------------------------------------------
# 词法遮蔽：把注释 / 字符串 / 字符字面量替换为等长空白（保留换行）
# ---------------------------------------------------------------------------
def mask_source(src: str) -> str:
    out = []
    i, n = 0, len(src)
    while i < n:
        c = src[i]
        if c == "/" and i + 1 < n and src[i + 1] == "/":
            j = src.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
        elif c == "/" and i + 1 < n and src[i + 1] == "*":
            j = src.find("*/", i + 2)
            j = n - 2 if j < 0 else j
            seg = src[i : j + 2]
            out.append("".join("\n" if ch == "\n" else " " for ch in seg))
            i = j + 2
        elif c in "\"'":
            q = c
            j = i + 1
            while j < n:
                if src[j] == "\\":
                    j += 2
                    continue
                if src[j] == q:
                    j += 1
                    break
                j += 1
            out.append("".join("\n" if ch == "\n" else " " for ch in src[i:j]))
            i = j
        else:
            out.append(c)
            i += 1
    return "".join(out)


# ---------------------------------------------------------------------------
# 跳过区（namespace std { ... } / RANGES_BEGIN_NAMESPACE_STD ...）
# ---------------------------------------------------------------------------
def find_skip_regions(masked: str):
    """返回 [(start, end)]：这些 span 内不做替换（保持宿主 std 语义）。"""
    regions = []

    def brace_span(open_idx):
        """open_idx 指向 '{'，返回匹配 '}' 之后的下标（含）。"""
        depth = 0
        i = open_idx
        n = len(masked)
        while i < n:
            ch = masked[i]
            if ch == "{":
                depth += 1
            elif ch == "}":
                depth -= 1
                if depth == 0:
                    return i + 1
            i += 1
        return n

    for m in re.finditer(r"\bnamespace\s+std\s*\{", masked):
        start = m.start()
        regions.append((start, brace_span(m.end() - 1)))
    # meta 的 META_BEGIN_NAMESPACE_STD ... META_END_NAMESPACE_STD 宏块
    for m in re.finditer(r"\bMETA_BEGIN_NAMESPACE_STD\b", masked):
        end = masked.find("META_END_NAMESPACE_STD", m.start())
        regions.append((m.start(), len(masked) if end < 0 else end + len("META_END_NAMESPACE_STD")))
    regions.sort()
    return regions


def in_regions(pos, regions):
    for s, e in regions:
        if s <= pos < e:
            return True
    return False


# ---------------------------------------------------------------------------
# 替换
# ---------------------------------------------------------------------------
def replace_simple(src, names, stats, regions):
    """整词替换 std::<name> -> cxx14::<name>，返回新源码。"""
    if not names:
        return src
    pattern = re.compile(r"\bstd::(" + "|".join(sorted(map(re.escape, names), key=len, reverse=True)) + r")\b")

    def repl(m):
        if in_regions(m.start(), regions):
            return m.group(0)
        name = m.group(1)
        stats[name] = stats.get(name, 0) + 1
        return "cxx14::" + name

    return pattern.sub(repl, src)


def rewrite_declval(src, stats, regions):
    """`std::declval<Arg&>()`（左值引用形式）-> `cxx14::declval<Arg&>()`。

    cxx14::declval<T &> 与 std::declval<T &> 的返回类型**完全相同**（T &），
    因此引用形式是精确等价替换。非引用形式 `declval<T>()` 在 C++98 下返回
    T &（std 返回 T &&），会改变重载决议（rvalue-qualified 成员、按值/引用
    形参选择），实测打挂 range-v3 的 view closure 分派，故保留宿主 std
    （B 类边界，见报告 §4 D3）。"""
    masked = mask_source(src)
    edits = []
    for m in re.finditer(r"\bstd::declval\s*<", masked):
        if in_regions(m.start(), regions):
            continue
        lt = m.end() - 1
        end = _match_angle(masked, lt)
        if end < 0:
            continue
        arg = src[m.end():end - 1].strip()
        if not arg.endswith("&") or arg.endswith("&&"):
            continue
        j = end
        while j < len(masked) and masked[j] in " \t\r\n":
            j += 1
        if j + 1 < len(masked) and masked[j] == "(" and masked[j + 1] == ")":
            edits.append((m.start(), j + 2, "cxx14::declval<%s>()" % arg))
            stats["declval"] = stats.get("declval", 0) + 1
    out = src
    for start, end, repl in sorted(edits, key=lambda x: x[0], reverse=True):
        out = out[:start] + repl + out[end:]
    return out


def rewrite_value_casts(src, stats, regions):
    """`std::is_X<...>()`（函数式转换，常量表达式语境）-> `cxx14::is_X<...>::value`。"""
    masked = mask_source(src)
    edits = []
    pat = re.compile(r"\bstd::(" + "|".join(sorted(VALUE_CAST_TRAITS, key=len, reverse=True)) + r")\b\s*<")
    for m in pat.finditer(masked):
        if in_regions(m.start(), regions):
            continue
        lt = m.end() - 1
        end = _match_angle(masked, lt)
        if end < 0:
            continue
        j = end
        while j < len(masked) and masked[j] in " \t\r\n":
            j += 1
        if j + 1 < len(masked) and masked[j] == "(" and masked[j + 1] == ")":
            name = m.group(1)
            args = src[m.end():end - 1].strip()
            edits.append((m.start(), j + 2, "cxx14::%s<%s>::value" % (name, args)))
            stats[name] = stats.get(name, 0) + 1
    out = src
    for start, end, repl in sorted(edits, key=lambda x: x[0], reverse=True):
        out = out[:start] + repl + out[end:]
    return out


def _match_angle(masked, lt_idx):
    """从 '<' 开始找匹配的 '>'（跳过嵌套 <>、()、[]），返回 '>' 之后下标；失败 -1。"""
    depth = 0
    i = lt_idx
    n = len(masked)
    paren = 0
    brack = 0
    while i < n:
        ch = masked[i]
        if ch == "<":
            depth += 1
        elif ch == ">":
            depth -= 1
            if depth == 0 and paren == 0 and brack == 0:
                return i + 1
        elif ch == "(":
            paren += 1
        elif ch == ")":
            paren -= 1
        elif ch == "[":
            brack += 1
        elif ch == "]":
            brack -= 1
        i += 1
    return -1


def replace_alias(src, stats, regions):
    """alias 模板重写（在 masked 上定位，在 src 上替换）。"""
    masked = mask_source(src)
    edits = []  # (start, end, replacement)

    def collect(alias, kind, cxx14_name):
        pat = re.compile(r"\bstd::" + re.escape(alias) + r"\s*<")
        for m in pat.finditer(masked):
            pos = m.start()
            if in_regions(pos, regions):
                continue
            lt = m.end() - 1
            end = _match_angle(masked, lt)
            if end < 0:
                continue
            args = src[m.end() : end - 1].strip()
            if kind == "type":
                repl = "typename cxx14::" + cxx14_name + "<" + args + ">::type"
            else:
                repl = "cxx14::" + cxx14_name + "<" + args + ">::value"
            edits.append((pos, end, repl))
            stats[alias] = stats.get(alias, 0) + 1

    for a in ALIAS_TYPE:
        base = a[: -len("_t")]
        if base in ROLLED_BACK or base in TAG_HOST:
            continue  # 基础 trait 保留宿主 std → alias 也保持宿主（类型语义一致）
        collect(a, "type", base)
    for a in ALIAS_VALUE:
        base = a[: -len("_v")]
        if base in ROLLED_BACK or base in TAG_HOST:
            continue
        collect(a, "value", base)

    # 从后往前应用，避免偏移失效
    out = src
    for start, end, repl in sorted(edits, key=lambda x: x[0], reverse=True):
        out = out[:start] + repl + out[end:]
    return out


# ---------------------------------------------------------------------------
# include 注入
# ---------------------------------------------------------------------------
GUARD_RE = re.compile(r"^#\s*ifndef\s+(\w+)\s*\n\s*#\s*define\s+\1\b", re.M)


def ensure_include(src):
    if INCLUDE_SENTINEL in src:
        return src, False
    m = GUARD_RE.search(src)
    if m:
        line_end = src.find("\n", m.end())
        if line_end < 0:
            line_end = len(src)
        nl = src.find("\n", line_end + 1)
        insert_at = line_end + 1
        prefix = src[:insert_at]
        suffix = src[insert_at:]
        return prefix + "\n" + INCLUDE_LINE + "\n" + suffix, True
    # 兜底：插到第一个 #include 前
    m = re.search(r"^[ \t]*#[ \t]*include\b", src, re.M)
    if m:
        return src[: m.start()] + INCLUDE_LINE + "\n\n" + src[m.start() :], True
    return src + "\n" + INCLUDE_LINE + "\n", True


# ---------------------------------------------------------------------------
# 主流程
# ---------------------------------------------------------------------------
def transform_tree(root: Path, facilities, alias_mode, dry_run, stats_out, only=None,
                   no_declval=False, no_value_cast=False):
    files = sorted(p for p in root.rglob("*") if p.is_file() and p.suffix in (".hpp", ".h"))
    names = []
    for f in facilities:
        names.extend(FACILITIES[f])
    names = sorted(set(names) - set(ROLLED_BACK) - TAG_HOST)
    if only is not None:
        only = set(only)
        names = [n for n in names if n in only]
        global VALUE_CAST_TRAITS
        VALUE_CAST_TRAITS = {n for n in VALUE_CAST_TRAITS if n in only or n in names}
    VALUE_CAST_TRAITS = set(VALUE_CAST_TRAITS) - TAG_HOST
    per_facility = {}
    per_file = {}
    per_rollback = {}
    changed_files = 0
    total = 0
    for p in files:
        src = p.read_text(encoding="utf-8", errors="surrogateescape")
        masked = mask_source(src)
        regions = find_skip_regions(masked)
        stats = {}
        new = src
        if not no_declval:
            new = rewrite_declval(new, stats, regions)
        if not no_value_cast:
            new = rewrite_value_casts(new, stats, regions)
        new = replace_simple(new, names, stats, regions)
        if alias_mode:
            new = replace_alias(new, stats, regions)
        for rel, pat, repl, _why in ROLLBACKS:
            if str(p.relative_to(root)) == rel:
                new, n = re.subn(pat, repl, new)
                if n:
                    per_rollback[rel] = per_rollback.get(rel, 0) + n
        if new != src:
            changed_files += 1
            new, inserted = ensure_include(new)
            n = sum(stats.values())
            total += n
            per_file[str(p.relative_to(root))] = {"count": n, "inserted_include": inserted}
            for k, v in stats.items():
                per_facility[k] = per_facility.get(k, 0) + v
            if not dry_run:
                p.write_text(new, encoding="utf-8", errors="surrogateescape")
    return {
        "root": str(root),
        "facilities": sorted(facilities),
        "alias_mode": bool(alias_mode),
        "declval_rewrite": not no_declval,
        "files_total": len(files),
        "files_changed": changed_files,
        "replacements_total": total,
        "per_facility": dict(sorted(per_facility.items(), key=lambda kv: -kv[1])),
        "per_file": dict(sorted(per_file.items())),
        "per_rollback": per_rollback,
    }


def _derive_roots(here: Path):
    """用 git 推导 (worktree 根, 主仓根)，失败时回退到相对布局。"""
    import subprocess

    def git(*args, cwd):
        try:
            return subprocess.check_output(["git", "-C", str(cwd), *args],
                                           text=True, stderr=subprocess.DEVNULL).strip()
        except Exception:
            return ""

    wt = git("rev-parse", "--show-toplevel", cwd=here.parent)
    common = git("rev-parse", "--path-format=absolute", "--git-common-dir", cwd=here.parent)
    if wt and common:
        return Path(wt).resolve(), Path(common).resolve().parent
    # example-port 位于 <main>/_wt/example-port
    return here.parents[4].resolve(), here.parents[6].resolve()


def main(argv=None):
    ap = argparse.ArgumentParser(description="range-v3 0.12.0 include/ -> cxx14 机械替换")
    here = Path(__file__).resolve()
    wt_root, main_root = _derive_roots(here)
    default_target = wt_root / "example" / "range-v3" / "include"
    default_baseline = main_root / "example" / "range-v3" / "include"
    ap.add_argument("--target", type=Path, default=default_target, help="被替换的 include/ 目录（默认 worktree 移植副本）")
    ap.add_argument("--baseline", type=Path, default=default_baseline, help="基线 include/（--clean 时用于恢复）")
    ap.add_argument("--clean", action="store_true", help="先用基线 include/ 覆盖 target（保证可重放）")
    ap.add_argument("--facility", action="append", default=None,
                    help="启用的设施组（可多次；默认 traits+integral+memory+functional）")
    ap.add_argument("--all", action="store_true", help="启用全部设施组")
    ap.add_argument("--alias", action="store_true", help="重写 *_t / *_v alias 模板")
    ap.add_argument("--dry-run", action="store_true", help="只统计不写文件")
    ap.add_argument("--stats", type=Path, default=None, help="输出统计 JSON 路径")
    ap.add_argument("--only", type=Path, default=None, help="只替换文件内列出的名字（诊断用）")
    ap.add_argument("--no-declval", action="store_true",
                    help="关闭 declval 引用形式重写（需 cxx14::declval 已声明 noexcept；默认开启）")
    ap.add_argument("--no-value-cast", action="store_true", help="诊断：不做 Trait<...>() -> ::value 重写")
    args = ap.parse_args(argv)

    if args.all:
        facilities = set(FACILITIES)
    elif args.facility:
        facilities = set()
        for f in args.facility:
            if f not in FACILITIES:
                ap.error("未知设施组: %s（可选: %s）" % (f, ", ".join(FACILITIES)))
            facilities.add(f)
    else:
        facilities = set(DEFAULT_ON)

    target = args.target.resolve()
    if not target.is_dir():
        ap.error("target 不是目录: %s" % target)

    if args.clean:
        baseline = args.baseline.resolve()
        if not baseline.is_dir():
            # 主仓只读基线可能被其他会话清理（range-v3 是 gitignore 的独立 clone）。
            # 移植副本自身含 0.12.0 的 git clone（HEAD=a81477931），用 git archive
            # 从 HEAD 恢复基线，保证 transform.py 在任意时刻可重放。
            import subprocess
            import tempfile

            top = subprocess.run(["git", "-C", str(target), "rev-parse", "--show-toplevel"],
                                 capture_output=True, text=True).stdout.strip()
            if not top:
                ap.error("baseline 不存在且 target 不在 git 仓库内，无法恢复基线: %s" % baseline)
            tmp = Path(tempfile.mkdtemp(prefix="rv3-baseline-"))
            archive = subprocess.run(["git", "-C", top, "archive", "HEAD"],
                                     capture_output=True)
            if archive.returncode != 0:
                ap.error("git archive HEAD 失败，无法恢复基线")
            subprocess.run(["tar", "-x", "-C", str(tmp)], input=archive.stdout, check=True)
            baseline = tmp / "include"
            print("[baseline] 主仓基线缺失，已从 %s/.git HEAD 恢复 0.12.0 基线" % top)
        if not args.dry_run:
            shutil.rmtree(target)
            shutil.copytree(baseline, target)
        print("[clean] %s <- %s" % (target, baseline))

    only = None
    if args.only:
        only = [ln.strip() for ln in args.only.read_text(encoding="utf-8").splitlines() if ln.strip()]
    stats = transform_tree(target, facilities, args.alias, args.dry_run, args.stats, only,
                           no_declval=args.no_declval, no_value_cast=args.no_value_cast)
    stats["rolled_back"] = dict(sorted(ROLLED_BACK.items()))
    stats["tag_host"] = sorted(TAG_HOST)
    stats["upstream_fixed"] = dict(sorted(UPSTREAM_FIXED.items()))
    print(json.dumps({k: v for k, v in stats.items() if k != "per_file"},
                     ensure_ascii=False, indent=2))
    if args.stats:
        args.stats.parent.mkdir(parents=True, exist_ok=True)
        args.stats.write_text(json.dumps(stats, ensure_ascii=False, indent=2), encoding="utf-8")
    return 0


if __name__ == "__main__":
    sys.exit(main())
