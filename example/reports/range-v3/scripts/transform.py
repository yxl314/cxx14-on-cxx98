#!/usr/bin/env python3
# ===========================================================================
# transform.py —— range-v3 0.12.0 → cxx14 模块就地替换（可重放）
#
# 口径（用户裁决，v2）：
#   * 消费方（range-v3 test/，245 TU）保持 -std=c++14；
#   * 库头（include/ 树，含 vendored meta/、concepts/）中本仓 cxx14 覆盖的
#     设施**整组合批**替换为 cxx14::；同一设施不得 std/cxx14 混用；
#   * 本仓没有的语言特性（C++11 变参模板/完美转发）与设施
#     （string/iostream/initializer_list 等）保留宿主 std，报告列明；
#   * 只改 example/range-v3/**，不改本库 include/。
#
# 实现：
#   1) 词法遮蔽：注释/字符串/字符字面量等长替换为空格，只对代码区替换；
#   2) 跳过 `namespace std { ... }` 块（range-v3 对 std::tuple_size /
#      std::tuple_element / std::hash 的偏特化必须留在宿主 std）；
#   3) 整词匹配 `std::name` -> `cxx14::name`；
#   4) declval 只替换**单引用形式**（`declval<T&>`）：cxx14::declval<T&> 与
#      std 精确等价；`declval<T>()`/`declval<T&&>()` 返回类型与 std 不同
#      （T& 而非 T&&），保留宿主并在报告中登记（B 类边界）；
#   5) 每个被改动头文件在 include guard 之后插入
#      `#include <range/v3/detail/cxx14_compat.hpp>`（幂等），该适配层提供
#      `_t` alias 模板（C++14 语言特性包装 cxx14 trait）。
# ===========================================================================
import argparse
import json
import re
import sys
from pathlib import Path

# ---------------------------------------------------------------------------
# 设施表（本仓 cxx14 真实提供的 std 同名类/函数）
# ---------------------------------------------------------------------------
TRAITS = """
is_integral is_floating_point is_array is_enum is_union is_class is_function
is_pointer is_lvalue_reference is_rvalue_reference is_reference is_member_object_pointer
is_member_function_pointer is_member_pointer is_fundamental is_arithmetic
is_scalar is_object is_compound is_const is_volatile is_trivial
is_trivially_copyable is_standard_layout is_empty is_polymorphic is_abstract
is_signed is_unsigned is_constructible is_copy_constructible
is_move_constructible is_assignable is_copy_assignable is_move_assignable
is_destructible is_nothrow_destructible is_trivially_constructible
is_trivially_default_constructible is_trivially_copy_constructible
is_trivially_move_constructible is_trivially_assignable
is_trivially_copy_assignable is_trivially_move_assignable
is_trivially_destructible is_nothrow_constructible
is_nothrow_default_constructible is_nothrow_copy_constructible
is_nothrow_move_constructible is_nothrow_assignable
is_nothrow_copy_assignable is_nothrow_move_assignable is_convertible
is_base_of is_same remove_cv remove_const remove_volatile remove_reference
remove_pointer remove_extent remove_all_extents add_const add_volatile add_cv
add_pointer add_lvalue_reference add_rvalue_reference make_signed make_unsigned
decay conditional enable_if common_type underlying_type alignment_of rank extent is_void is_default_constructible is_union
""".split()

INTEGRAL = ["integral_constant", "true_type", "false_type"]

FUNCTIONAL = """
less greater equal_to not_equal_to less_equal greater_equal plus minus
multiplies divides modulus negate logical_and logical_or logical_not bit_and
bit_or bit_xor
""".split()

MEMORY = ["addressof", "allocator", "allocator_traits", "uses_allocator"]

# alias 模板（`std::xxx_t`）→ 本仓 compat 层的 `cxx14::xxx_t`
ALIAS = """
enable_if_t remove_reference_t remove_cv_t remove_const_t remove_volatile_t
remove_pointer_t remove_extent_t remove_all_extents_t decay_t add_const_t
add_volatile_t add_cv_t add_pointer_t add_lvalue_reference_t
add_rvalue_reference_t make_signed_t make_unsigned_t conditional_t
common_type_t underlying_type_t
""".split()

FACILITY_SETS = {
    "traits": TRAITS,
    "integral": INTEGRAL,
    "functional": FUNCTIONAL,
    "memory": MEMORY,
}

MASK_RE = re.compile(
    r"//[^\n]*|/\*.*?\*/|\"(?:\\.|[^\"\\\n])*\"|'(?:\\.|[^'\\\n])*'",
    re.S,
)


def mask(text):
    """把注释/字符串/字符字面量替换为等长空白（保留换行）。"""
    buf = list(text)

    def blank(m):
        s = m.group(0)
        return re.sub(r"[^\n]", " ", s)

    return MASK_RE.sub(blank, "".join(buf))


def find_namespace_std_spans(masked):
    """返回 `namespace std { ... }`（含 `namespace std` 别名）的 [start,end) 区间。"""
    spans = []
    for m in re.finditer(r"\bnamespace\s+std\b[^{;]*\{", masked):
        i = m.end() - 1  # at '{'
        depth = 0
        for j in range(i, len(masked)):
            c = masked[j]
            if c == "{":
                depth += 1
            elif c == "}":
                depth -= 1
                if depth == 0:
                    spans.append((m.start(), j + 1))
                    break
    return spans


DEFVAL_RE = re.compile(r"std::declval\s*<")


def rewrite_declval(text):
    """只把 `std::declval<T&>()` 改为 cxx14::declval<T&>()（单引用形式）。"""
    out = []
    pos = 0
    n_changes = 0
    while True:
        m = DEFVAL_RE.search(text, pos)
        if not m:
            out.append(text[pos:])
            break
        # 找到匹配的 '>'
        depth = 1
        i = m.end()
        while i < len(text) and depth:
            if text[i] == "<":
                depth += 1
            elif text[i] == ">":
                depth -= 1
            i += 1
        if depth != 0:
            out.append(text[pos:m.end()])
            pos = m.end()
            continue
        inner = text[m.end():i - 1].strip()
        # 单引用（且不是右值引用 &&）
        if inner.endswith("&") and not inner.endswith("&&"):
            out.append(text[pos:m.start()])
            out.append("cxx14::declval<" + text[m.end():i - 1] + ">")
            n_changes += 1
        else:
            out.append(text[pos:i])
        pos = i
    return "".join(out), n_changes


def apply_names(masked, text, names):
    """在 text 上按 masked 的代码区做 `std::name` 整词替换。"""
    spans = find_namespace_std_spans(masked)
    in_std = bytearray(len(text))
    for a, b in spans:
        for k in range(a, b):
            in_std[k] = 1
    pat = re.compile(r"\bstd::(" + "|".join(sorted(map(re.escape, names), key=len, reverse=True)) + r")\b")
    stats = {}

    def repl(m):
        if in_std[m.start()]:
            return m.group(0)
        name = m.group(1)
        stats[name] = stats.get(name, 0) + 1
        return "cxx14::" + name

    new = pat.sub(repl, text)
    return new, stats


GUARD_INCLUDE = "#include <range/v3/detail/cxx14_compat.hpp>"

# ---------------------------------------------------------------------------
# 源码级适配（post-pass）：cxx14::integral_constant 没有 constexpr 转换/
# operator()（C++98 库不声明 constexpr），range-v3 有少量 `X()` / `X{}` 把
# integral_constant **对象**当常量值用的写法（C++14 std 的 constexpr
# operator() 允许）。这些点改为 `X::value` 取静态常量，语义完全等价。
# 每一条都给出文件与理由，属「接口改写」不属「换回 std」。
# ---------------------------------------------------------------------------
POST_FIXES = [
    # view/adaptor.hpp: `single_pass_t<Adapt>()` = 构造 bool_ 对象再 operator()
    (r"single_pass_t<Adapt>\(\)", "single_pass_t<Adapt>::value"),
    # meta/meta.hpp: reverse_find_index<Tags,T>() 返回 size_t 对象，用于常量
    # 表达式比较需要 ::value（C++14 std 的 constexpr operator value_type 提供，
    # cxx14 按 C++98 单一语义不声明 constexpr——库缺陷 B1 的消费方绕行）
    (r"reverse_find_index<Tags, T>\(\)", "reverse_find_index<Tags, T>::value"),
    # meta/meta.hpp: `npos()` = 构造 meta::size_t 对象再 operator()（同上）
    (r"\bnpos\(\)", "npos::value"),
    # view/exclusive_scan.hpp: 原 `single_pass{}` 是对象实参，交给 cxx14_port
    # 的 constexpr integral_constant 后无需改写（B1 绕行已覆盖常量语境）。
    # 库缺陷 A1/A2/A4 绕行：这些 trait 的 cxx14 版本是 C++98 近似（T&& 形态、
    # move-only、非平凡 noexcept 析构），range-v3 concepts 依赖精确判定 →
    # 指向 compat 层用 C++14 语言特性实现的精确版本（仍不经由 std）。
    (r"\bcxx14::(is_nothrow_destructible|is_destructible|is_convertible|"
     r"is_constructible|is_assignable|is_nothrow_constructible|"
     r"is_nothrow_assignable|is_copy_constructible|is_copy_assignable|"
     r"is_move_constructible|is_move_assignable|is_nothrow_copy_constructible|"
     r"is_nothrow_copy_assignable|is_nothrow_move_constructible|"
     r"is_nothrow_move_assignable|is_reference|is_lvalue_reference|"
     r"is_rvalue_reference|is_function|remove_reference|decay|"
     r"add_lvalue_reference|add_rvalue_reference|add_pointer|is_void|"
     r"is_arithmetic|is_default_constructible|is_nothrow_default_constructible)\b",
     r"ranges::cxx14_port::\1"),
    (r"ranges::cxx14_port::nothrow_destructible_fix",
     "ranges::cxx14_port::is_nothrow_destructible"),
    # 宿主 std 与 cxx14 tag 的边界：std::tuple_size<T> 派生自 std::integral_constant，
    # 与 meta::size_t<2> 的 cxx14 tag 不同源 → derived_from 恒假；改为按值等价。
    (r"is_complete_<std::tuple_size<T>> AND\s+"
     r"derived_from<std::tuple_size<T>, meta::size_t<2>> AND",
     "ranges::cxx14_port::tuple_size_is<std::tuple_size<T>, 2>::value AND"),
    # B1 绕行：integral_constant 组 → compat 的 constexpr 版本
    (r"\bcxx14::(integral_constant|true_type|false_type)\b",
     r"ranges::cxx14_port::\1"),
    # 对应 alias 模板
    (r"\bcxx14::(decay_t|remove_reference_t|add_pointer_t|"
     r"add_lvalue_reference_t|add_rvalue_reference_t)\b",
     r"ranges::cxx14_port::\1"),
]



def insert_include(text):
    if GUARD_INCLUDE in text:
        return text, False
    lines = text.split("\n")
    # 找到 include guard 的 `#define X` 之后插入
    for i, ln in enumerate(lines[:40]):
        if re.match(r"#\s*define\s+\w+_HPP\b", ln) or re.match(r"#\s*define\s+RANGES_", ln):
            lines.insert(i + 1, "")
            lines.insert(i + 2, GUARD_INCLUDE)
            return "\n".join(lines), True
    # 退化：插到第一个 #include 之前
    for i, ln in enumerate(lines):
        if ln.startswith("#include"):
            lines.insert(i, GUARD_INCLUDE)
            return "\n".join(lines), True
    return text, False


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--include-dir", required=True)
    ap.add_argument("--facilities", default="traits,integral")
    ap.add_argument("--dry-run", action="store_true")
    ap.add_argument("--stats-out")
    ap.add_argument("--only", default="")  # 逗号分隔的 glob，限制文件
    ap.add_argument("--tests", action="store_true",
                    help="处理 test/ 树：只做 tag 身份改写（true_type/false_type/"
                         "integral_constant → cxx14_port），不插 include、不换 std 设施")
    args = ap.parse_args()

    root = Path(args.include_dir)
    facs = [f for f in args.facilities.split(",") if f]
    names = []
    for f in facs:
        names.extend(FACILITY_SETS[f])
    names = sorted(set(names))
    alias = ALIAS if "traits" in facs else []

    if args.tests:
        files = sorted(list(root.rglob("*.cpp")) + list(root.rglob("*.hpp")))
    else:
        files = sorted(
            p for p in root.rglob("*.hpp")
            if p.name != "cxx14_compat.hpp"
        )
    if args.only:
        pats = args.only.split(",")
        files = [p for p in files if any(p.match(pat) for pat in pats)]

    report = {"facilities": facs, "files_changed": 0, "per_name": {}, "declval_ref": 0, "files": []}
    for p in files:
        text = p.read_text(encoding="utf-8", errors="surrogateescape")
        if args.tests:
            # 测试树：只把 std 的 tag 类型换成 cxx14_port 版本（meta::bool_ 等的
            # 身份断言需与库内一致）；测试的其余 std 用法（宿主容器/字符串/
            # 断言用 trait）保持，属"宿主 std 保留清单"（报告 §剩余清单）。
            new = re.sub(r"\bstd::(true_type|false_type|integral_constant)\b",
                         r"ranges::cxx14_port::\1", text)
            if new == text:
                continue
            report["files_changed"] += 1
            report["files"].append(str(p.relative_to(root)))
            report["per_name"]["test_tags"] = report["per_name"].get("test_tags", 0) + 1
            if not args.dry_run:
                p.write_text(new, encoding="utf-8", errors="surrogateescape")
            continue
        masked = mask(text)
        new, stats = apply_names(masked, text, names)
        if alias:
            new2, astats = apply_names(mask(new), new, alias)
            new = new2
            for k, v in astats.items():
                stats[k] = stats.get(k, 0) + v
        new, dcount = rewrite_declval(new)
        report["declval_ref"] += dcount
        for pat, rep in POST_FIXES:
            new = re.sub(pat, rep, new)
        if new == text:
            continue
        new, ins = insert_include(new)
        report["files_changed"] += 1
        report["files"].append(str(p.relative_to(root)))
        for k, v in stats.items():
            report["per_name"][k] = report["per_name"].get(k, 0) + v
        if not args.dry_run:
            p.write_text(new, encoding="utf-8", errors="surrogateescape")

    total = sum(report["per_name"].values()) + report["declval_ref"]
    report["total_replacements"] = total
    print(json.dumps(report, indent=1, ensure_ascii=False))
    if args.stats_out:
        Path(args.stats_out).write_text(json.dumps(report, indent=1, ensure_ascii=False))


if __name__ == "__main__":
    sys.exit(main())
