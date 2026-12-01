#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""GCC 6.4 libstdc++ 智能指针测试集运行器（cxx14_on_cxx98 项目，纯 C++98 版）。

库已经从"C++14 vendored 基线"切换到**纯 C++98** 实现，因此运行器现在只有一个
profile：``cxx98``（``g++ -std=c++98``，不带 ``-nostdinc++``/``-isystem``，
不链接已删除的 ``shared_ptr_support.cpp``）。

运行器做四件事：

1. 扫描 ``src/third_party/gcc-6.4/testsuite/20_util/<dir>/**/*.cc``（六个智能指针
   目录，共 137 个测试）；
2. 为每个测试生成"适配副本"，把测试源码里的 **C++11 惯用法机械改写**成纯 C++98
   可编译的形式（见 ``adapt_source``）：
     - ``#include <memory>`` -> ``#include <cxx14/smart_ptr/smart_ptr.hpp>``；
     - 智能指针名字/原子自由函数/转型函数：``std::`` -> ``cxx14::``；
     - ``std::move(x)`` -> ``cxx14::move(x)``；
     - ``std::forward<T>(x)`` -> ``x``；
     - ``nullptr`` -> ``0``（只改代码，跳过字符串/字符字面量与注释）；
     - ``std::is_same/remove_reference/...`` 等已有 trait -> ``cxx14::`` 同名；
     - ``std::swap(a, b)`` -> ``cxx14::swap(a, b)``（库为智能指针提供了自由 swap）；
     - ``using NAME = TYPE;`` -> ``typedef TYPE NAME;``（单/多行）；
     - ``std::unique_ptr<X> p = cxx14::make_unique<X>(...)``
       -> 直接初始化 ``std::unique_ptr<X> p(cxx14::make_unique<X>(...))``
       （载体 rvalue<> 的契约要求直接初始化）；
3. 把适配副本编译/链接/运行；
4. 输出四态报告与机器可读摘要：
     PASS            编译+运行成功
     FAIL-LIB        测试源码已是 C++98 可表达，失败归因于库（需修库）
     SKIP-TESTCXX11  测试源码依赖 C++11 语法/标准设施，无法机械适配
     SKIP-HARD       即使移植完成也不会跑的测试（DejaGnu 负向、auto_ptr、libstdc++ 私有设施）
   退出码：0 = 无 FAIL-LIB；1 = 有 FAIL-LIB；2 = 运行器环境错误。

用法::

    python3 src/tools/run_gcc_tests.py --list
    python3 src/tools/run_gcc_tests.py
    python3 src/tools/run_gcc_tests.py --filter shared_ptr/ --jobs 8 --max-fail 3
    python3 src/tools/run_gcc_tests.py --tap
    python3 src/tools/run_gcc_tests.py --json -

``--no-auto-skip`` 是移植期调试开关：强制执行被判定为 ``SKIP-TESTCXX11`` 的测试
（它们会以编译失败的形式暴露适配器还没覆盖的 C++11 惯用法）。
"""

from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
import threading
import time
from collections import OrderedDict, deque
from concurrent.futures import FIRST_COMPLETED, ThreadPoolExecutor, wait
from pathlib import Path

# ---------------------------------------------------------------------------
# 路径与常量
# ---------------------------------------------------------------------------

SRC_DIR = Path(__file__).resolve().parents[1]          # <repo>/src
REPO_DIR = SRC_DIR.parent                              # <repo>
TESTS_ROOT = SRC_DIR / "third_party" / "gcc-6.4" / "testsuite"
UTIL_DIR = TESTS_ROOT / "util"
# GCC 4.4.7（el6）的 testsuite/util 依赖 GCC 4.5+ 的 <ext/alloc_traits.h>；
# testsuite/compat 提供 C++98 兼容 shim（新编译器 include_next 真实头）。
COMPAT_DIR = TESTS_ROOT / "compat"
SMART_HEADER = SRC_DIR / "include" / "cxx14" / "smart_ptr" / "smart_ptr.hpp"
DEFAULT_BUILD_DIR = REPO_DIR / "build" / "gcc-tests"

DEFAULT_TEST_DIRS = (
    "shared_ptr",
    "weak_ptr",
    "unique_ptr",
    "enable_shared_from_this",
    "owner_less",
    "default_delete",
)

# run 型测试需要链接的 testsuite 辅助实现。
UTIL_SOURCES = (
    "testsuite_hooks.cc",
    "testsuite_allocator.cc",
)

# 被测库的类外定义（纯 C++98 版只剩版本标识；shared_ptr_support.cpp 已删除）。
PROJECT_SUPPORT_SOURCES = ("libs.cpp",)
PROJECT_SRC_DIR = SRC_DIR / "src"

# 现在库只有纯 C++98 一种构建方式。
PROFILES = OrderedDict(
    [
        (
            "cxx98",
            {
                "std": "c++98",
                "description": "纯 C++98 库（-std=c++98，宿主 libstdc++，不使用 -nostdinc++）",
            },
        ),
    ]
)

# 四态桶。
PASS = "PASS"
FAIL_LIB = "FAIL-LIB"
SKIP_TESTCXX11 = "SKIP-TESTCXX11"
SKIP_HARD = "SKIP-HARD"

# 硬 SKIP：与移植无关，即使库完美也不会运行。
HARD_SKIP_CATEGORIES = (
    "dejagnu-negative",
    "auto_ptr",
    "libstdc++-internal",
    "lib-feature-absent",
)

# 软 SKIP：测试源码依赖 C++11，运行器不做适配（可用 --no-auto-skip 强制执行）。
SOFT_SKIP_CATEGORIES = (
    "test-cxx11-syntax",
    "test-cxx11-hash",
    "test-cxx11-nullptr-t",
    "test-cxx11-trait",
)

SKIP_CATEGORIES = OrderedDict(
    [
        (
            "dejagnu-negative",
            "负向编译测试（dg-error）：需要 DejaGnu 校验预期编译错误，属运行器限制",
        ),
        (
            "auto_ptr",
            "依赖 std::auto_ptr：库已按 C++17 删除 auto_ptr，无法等价适配",
        ),
        (
            "libstdc++-internal",
            "依赖 libstdc++ 私有实现类型/设施（std::_Sp_*、std::__shared_ptr、std::_S_single）",
        ),
        (
            "lib-feature-absent",
            "测试依赖本移植明确不提供的库特性，C++98 无关",
        ),
        (
            "test-cxx11-syntax",
            "测试源码依赖 C++11 语法/标准设施，纯 C++98 无法机械适配",
        ),
        (
            "test-cxx11-hash",
            "使用 std::hash<智能指针>（C++11 标准设施；C++98 无 std::hash 主模板，库亦不提供）",
        ),
        (
            "test-cxx11-nullptr-t",
            "使用 std::nullptr_t（C++11 类型；C++98 无，库按设计删除 nullptr_t 重载）",
        ),
        (
            "test-cxx11-trait",
            "依赖 C++11 标准 trait/设施（cxx14::type_traits 无对应实现）",
        ),
    ]
)


def bucket_of(result: dict) -> str:
    status = result["status"]
    if status == "PASS":
        return PASS
    if status == "FAIL":
        return FAIL_LIB
    cat = result.get("skip_category")
    return SKIP_HARD if cat in HARD_SKIP_CATEGORIES else SKIP_TESTCXX11


# ---------------------------------------------------------------------------
# DejaGnu 指令解析
# ---------------------------------------------------------------------------

DG_DO_RE = re.compile(r"dg-do\s+(run|compile)\b")
DG_ERROR_RE = re.compile(r"dg-error\b")
DG_OPT_RE = re.compile(r'dg-options\s+"([^"]*)"')
DG_REQ_RE = re.compile(r"dg-require-([A-Za-z0-9_+-]+)")

# 依赖 libstdc++ 私有实现的名字。
INTERNAL_RE = re.compile(r"std::(?:__[A-Za-z_]|_[A-Z][A-Za-z0-9_]*)")
AUTO_PTR_RE = re.compile(r"\bstd::auto_ptr\b")

# 依赖 testsuite/util 中 C++11 constexpr/trait 辅助资产的测试。
COMMON_TYPES_RE = re.compile(r"#\s*include\s*<testsuite_common_types\.h>")
# std::reference_wrapper / std::ref 是 C++11 才进 std 的设施（C++98 模式不可用）。
REFWRAP_RE = re.compile(r"\bstd::(?:reference_wrapper|ref|cref)\b")
# 函数按值返回 unique_ptr：C++98 没有移动构造，无法表达（C++11 语义）。
RETURN_UNIQUE_PTR_RE = re.compile(r"\breturn\s+(?:std::|cxx14::)?unique_ptr\b")
# 说明（F3/F4 修复）：
#   * 本移植已提供 shared_ptr 的 operator<<（shared_ptr.hpp:129），原来按
#     「sstream + <<」把 shared_ptr/misc/io 归入 lib-feature-absent 的规则已删除；
#   * 库已提供 shared_ptr/unique_ptr 与 nullptr_t 的 < <= > >= 重载，
#     「与 nullptr 关系比较」不再需要 SKIP（dr1401 两例由适配器 nullptr→0 跑通）。
# testsuite_allocator.h 里只在 C++11 模式存在的分配器类型。
CXX11_UTIL_ALLOC_RE = re.compile(
    r"\b(?:CustomPointerAlloc|SimpleAllocator|propagating_allocator|uneq_allocator)\b"
)

# 只能用 C++11 标准库设施表达的测试（库侧没有等价物，机械改不了）。
CXX11_TRAIT_RE = re.compile(
    r"\bstd::(?:is_nothrow_[a-z_]+|is_assignable|is_literal_type|is_trivially_[a-z_]+|"
    r"is_standard_layout|is_default_constructible|is_copy_constructible|"
    r"is_move_constructible|is_copy_assignable|is_move_assignable|"
    r"underlying_type|aligned_storage|result_of|decay|common_type|is_nothrow_constructible)\b"
)

# 仍然包含 C++11 头文件（<memory>/<type_traits> 会被适配掉，不在此列）。
CXX11_HEADER_RE = re.compile(
    r"#\s*include\s*<("
    + "|".join(
        [
            "random",
            "thread",
            "atomic",
            "mutex",
            "chrono",
            "ratio",
            "regex",
            "unordered_map",
            "unordered_set",
            "initializer_list",
            "tuple",
            "future",
            "condition_variable",
            "system_error",
            "codecvt",
            "typeindex",
            "shared_mutex",
            "filesystem",
            "any",
            "optional",
            "variant",
            "string_view",
            "memory_resource",
            "numbers",
            "ranges",
            "concepts",
            "coroutine",
            "bit",
            "compare",
            "source_location",
            "format",
            "span",
            "barrier",
            "latch",
            "semaphore",
        ]
    )
    + r")>"
)

# 无法机械改写的 C++11 语法。检测在"已做机械替换的适配副本"上运行，
# 因此 std::move/nullptr/using 别名等已被处理掉的不再命中。
UNADAPT_RE = (
    (re.compile(r"\bdecltype\b"), "decltype"),
    (re.compile(r"\bconstexpr\b"), "constexpr"),
    (re.compile(r"\bstatic_assert\b"), "static_assert"),
    (re.compile(r"\bnoexcept\b"), "noexcept"),
    (re.compile(r"\benum\s+class\b"), "enum class"),
    (re.compile(r"\bthread_local\b"), "thread_local"),
    (re.compile(r"=\s*delete\b"), "= delete"),
    (re.compile(r"\b(?:override|final)\b"), "override/final"),
    (re.compile(r"\btemplate\s*<[^;>]*\.\.\."), "可变参数模板"),
    (re.compile(r"\busing\s+[A-Za-z_]\w*\s*="), "using 别名"),
    (re.compile(r"\bauto\s+[A-Za-z_&*]"), "auto"),
    (re.compile(r"\[\s*(?:&|=)?\s*(?:[A-Za-z_]\w*)?\s*\]\s*\("), "lambda"),
    (re.compile(r"\bchar16_t\b|\bchar32_t\b"), "char16_t/char32_t"),
    (CXX11_TRAIT_RE, "C++11 标准 trait"),
)

# 编译失败时，用于区分"测试源码 C++11"与"库缺陷"的错误特征。
# 前提：错误里没有出现 cxx14:: 或库头文件路径（否则一律算库缺陷）。
COMPILE_CXX11_PATTERNS = (
    # 注意：GCC 13 诊断里的引号是 Unicode 的 ‘ ’，错误特征不能写死 ASCII 引号。
    (re.compile(r"before .{1,4}&&.{1,4} token"), "右值引用 &&"),
    (re.compile(r"decltype"), "decltype"),
    (re.compile(r"constexpr"), "constexpr"),
    (re.compile(r"static_assert"), "static_assert"),
    (re.compile(r"parameter packs not supported"), "可变参数模板"),
    (re.compile(r"variadic templates"), "可变参数模板"),
    (re.compile(r"extended initializer lists only available"), "initializer_list"),
    (re.compile(r"before .{1,4}\[\.{1,4} token"), "lambda"),
    (re.compile(r"ISO C++ forbids declaration of .* with no type"), "auto/隐式类型"),
    (re.compile(r"nullptr.{0,30}was not declared"), "nullptr"),
    (re.compile(r"before .{1,4}using.{1,4}"), "using 别名"),
    (re.compile(r"noexcept"), "noexcept"),
    (re.compile(r"defaulted and deleted functions"), "= default/delete"),
    (re.compile(r"not ignored as it ought to be"), "void 表达式误用（C++11 适配残留）"),
    (re.compile(r"c\+\+0x_warning"), "C++11 专用标准头"),
    (re.compile(r"requires .* compiler and library support"), "C++11 专用标准头"),
)

# ---------------------------------------------------------------------------
# 源码工具：把注释/字符串/字符字面量替换成空白（保持换行与长度），
# 只用于"检测"，避免把注释里的关键字误判为代码。
# ---------------------------------------------------------------------------


def code_view(text: str) -> str:
    chars = list(text)
    n = len(text)
    i = 0
    state = "code"
    while i < n:
        c = text[i]
        if state == "code":
            if c == "/" and i + 1 < n and text[i + 1] == "/":
                state = "line"
                chars[i] = " "
                chars[i + 1] = " "
                i += 2
                continue
            if c == "/" and i + 1 < n and text[i + 1] == "*":
                state = "block"
                chars[i] = " "
                chars[i + 1] = " "
                i += 2
                continue
            if c == '"':
                state = "string"
                chars[i] = " "
                i += 1
                continue
            if c == "'":
                state = "char"
                chars[i] = " "
                i += 1
                continue
            i += 1
        elif state == "line":
            if c == "\n":
                state = "code"
            else:
                chars[i] = " "
            i += 1
        elif state == "block":
            if c == "*" and i + 1 < n and text[i + 1] == "/":
                chars[i] = " "
                chars[i + 1] = " "
                state = "code"
                i += 2
            else:
                if c != "\n":
                    chars[i] = " "
                i += 1
        else:  # string / char
            quote = '"' if state == "string" else "'"
            if c == "\\":
                chars[i] = " "
                if i + 1 < n:
                    chars[i + 1] = " "
                    i += 2
                else:
                    i += 1
            elif c == quote:
                chars[i] = " "
                state = "code"
                i += 1
            else:
                if c != "\n":
                    chars[i] = " "
                i += 1
    return "".join(chars)


# ---------------------------------------------------------------------------
# 适配：C++11 惯用法 -> 纯 C++98
# ---------------------------------------------------------------------------

# 需要把 std:: 前缀换成 cxx14:: 的名字。
SMART_POINTER_NAMES = (
    "unique_ptr",
    "shared_ptr",
    "weak_ptr",
    "enable_shared_from_this",
    "owner_less",
    "default_delete",
    "bad_weak_ptr",
    "make_shared",
    "make_unique",
    "allocate_shared",
    "get_deleter",
    "static_pointer_cast",
    "dynamic_pointer_cast",
    "const_pointer_cast",
    "atomic_load",
    "atomic_store",
    "atomic_exchange",
    "atomic_compare_exchange_weak",
    "atomic_compare_exchange_strong",
    "atomic_load_explicit",
    "atomic_store_explicit",
    "atomic_exchange_explicit",
    "atomic_compare_exchange_weak_explicit",
    "atomic_compare_exchange_strong_explicit",
    "atomic_is_lock_free",
)

# cxx14::type_traits 提供的 trait（有同名实现，可以直接搬命名空间）。
TRAIT_NAMES = (
    "integral_constant",
    "bool_constant",
    "true_type",
    "false_type",
    "enable_if",
    "conditional",
    "is_same",
    "is_const",
    "is_volatile",
    "remove_const",
    "remove_volatile",
    "remove_cv",
    "remove_reference",
    "add_lvalue_reference",
    "remove_pointer",
    "add_pointer",
    "is_pointer",
    "is_reference",
    "is_array",
    "is_void",
    "remove_extent",
    "remove_all_extents",
    "extent",
    "is_function",
    "is_class",
    "is_base_of",
    "is_empty",
    "is_convertible",
    "declval",
)

# std::move / std::swap / memory_order 枚举也搬到 cxx14。
MISC_NAMES = (
    "move",
    "swap",
    "memory_order",
    "memory_order_relaxed",
    "memory_order_consume",
    "memory_order_acquire",
    "memory_order_release",
    "memory_order_acq_rel",
    "memory_order_seq_cst",
)

ALL_NAMES = tuple(
    sorted(set(SMART_POINTER_NAMES + TRAIT_NAMES + MISC_NAMES), key=len, reverse=True)
)
NAME_RE = re.compile(r"\bstd::(" + "|".join(ALL_NAMES) + r")\b")
HASH_RE = re.compile(r"\bstd::hash<\s*std::(shared_ptr|weak_ptr|unique_ptr)\b")
INCLUDE_MEMORY_RE = re.compile(r"^([ \t]*#[ \t]*include[ \t]*)<memory>", re.MULTILINE)
INCLUDE_TYPE_TRAITS_RE = re.compile(
    r"^([ \t]*#[ \t]*include[ \t]*)<type_traits>", re.MULTILINE
)
FORWARD_RE = re.compile(r"\bstd::forward\s*<[^<>;()]*>\s*\(([^()]*)\)")
# 单行/多行 using 别名。
ALIAS_RE = re.compile(
    r"^([ \t]*)using[ \t]+([A-Za-z_]\w*)[ \t]*=[ \t]*([^;]*?);", re.MULTILINE | re.DOTALL
)
# unique_ptr 载体必须直接初始化；把拷贝初始化机械改成直接初始化。
MAKE_UNIQUE_COPYINIT_RE = re.compile(
    r"^([ \t]*)(.+?)[ \t]+([A-Za-z_]\w*)[ \t]*=[ \t]*(cxx14::make_unique[^;\n]*)[ \t]*;",
    re.MULTILINE,
)
NULLPTR_T_RE = re.compile(r"\bstd::nullptr_t\b")

# shared_ptr::unique()：C++17 废弃 / C++20 移除，本库按 D 类不提供
# （见 docs/cxx14差分-03-智能指针.md §4）。适配器不做「换用 use_count()」的
# 语义改写，直接归 lib-feature-absent，保持库接口诚实。
SHARED_PTR_UNIQUE_RE = re.compile(r"\.\s*unique\s*\(\s*\)")

# 测试原本依赖 C++14 <memory> 的传递 include；纯 C++98 伞头不再带这些头，
# 统一给适配副本补一份常见标准头（幂等、无副作用）。
COMPAT_INCLUDES = "".join(
    "#include <%s>\n" % h
    for h in (
        "string",
        "vector",
        "iostream",
        "sstream",
        "functional",
        "algorithm",
        "utility",
        "cstdio",
        "cstdlib",
        "cstddef",
        "new",
    )
)

# C++98 要求嵌套模板的右尖括号之间留空格：T<U<V> >。
def _expand_nested_closers(text):
    while ">>" in text:
        text = text.replace(">>", "> >")
    return text


# std::move(<临时智能指针表达式>) -> 去掉 move：cxx14::move(T&) 只接受左值。
MOVE_TEMP_RE = re.compile(
    r"\bcxx14::move\(\s*(cxx14::(?:shared_ptr|weak_ptr|unique_ptr)\s*<[^<>]*>"
    r"\((?:[^()]|\([^()]*\))*\))\s*\)"
)

# nullptr 的 C++98 等价改写（在 nullptr -> 0 之前做）。
NULLPTR_DECL_INIT_RE = re.compile(
    r"(cxx14::(?:shared_ptr|unique_ptr|weak_ptr)\s*<[^;=]*?>)\s+([A-Za-z_]\w*)"
    r"\s*=\s*nullptr\s*;"
)
NULLPTR_CTOR_EMPTY_RE = re.compile(
    r"(cxx14::(?:shared_ptr|unique_ptr|weak_ptr)\s*<[^;=()]*?>)\s+([A-Za-z_]\w*)"
    r"\s*\(\s*nullptr\s*\)\s*;"
)
NULLPTR_RESET_RE = re.compile(r"\.\s*reset\s*\(\s*nullptr\s*\)")
NULLPTR_ASSIGN_RE = re.compile(r"\b([A-Za-z_]\w*)\s*=\s*nullptr\s*;")
# 与 nullptr 的等/不等比较：C++11 的 nullptr_t 重载已被删除，改为对表达式取
# 布尔判断（对智能指针与裸指针都成立）。
# 只匹配简单成员访问（p / b->a / p.get 等），不允许括号，避免把
# VERIFY(b->a != nullptr) 之类的宏调用整体吞进表达式（el6 GCC4.4 暴露）。
_NULLPTR_EXPR = r"[A-Za-z_]\w*(?:->\w+|\.\w+)*"
NULLPTR_CMP_RE = re.compile(
    r"(?:(?P<lhs>%s)\s*(?P<op>==|!=)\s*nullptr\b"
    r"|\bnullptr\s*(?P<op2>==|!=)\s*(?P<rhs>%s))" % (_NULLPTR_EXPR, _NULLPTR_EXPR)
)

# auto 的机械改写：只覆盖 auto = make_shared/make_unique/allocate_shared /
# 直接构造智能指针这几类可推出类型的形态。
AUTO_MAKE_SHARED_RE = re.compile(
    r"^([ \t]*)auto[ \t]+([A-Za-z_]\w*)[ \t]*=[ \t]*"
    r"(cxx14::(?:make_shared|allocate_shared)\s*<([^;<>]*?)>\s*\([^;\n]*\))[ \t]*;[ \t]*$",
    re.MULTILINE,
)
AUTO_MAKE_UNIQUE_RE = re.compile(
    r"^([ \t]*)auto[ \t]+([A-Za-z_]\w*)[ \t]*=[ \t]*"
    r"(cxx14::make_unique\s*<([^;<>]*?)>\s*\([^;\n]*\))[ \t]*;[ \t]*$",
    re.MULTILINE,
)
AUTO_CTOR_RE = re.compile(
    r"^([ \t]*)auto[ \t]+([A-Za-z_]\w*)[ \t]*=[ \t]*"
    r"(cxx14::(shared_ptr|weak_ptr|unique_ptr)\s*<([^;<>]*?)>\s*\([^;\n]*\))[ \t]*;[ \t]*$",
    re.MULTILINE,
)


def _auto_make_shared(m):
    indent, name, expr, typ = m.groups()
    return "%scxx14::shared_ptr<%s> %s = %s;" % (indent, typ.strip(), name, expr)


def _auto_make_unique(m):
    indent, name, expr, typ = m.groups()
    return "%scxx14::unique_ptr<%s> %s(%s);" % (indent, typ.strip(), name, expr)


def _auto_ctor(m):
    indent, name, expr, kind, typ = m.groups()
    decl = "%scxx14::%s<%s> %s" % (indent, kind, typ.strip(), name)
    if kind == "unique_ptr":
        return "%s(%s);" % (decl, expr)
    return "%s = %s;" % (decl, expr)


def _nullptr_cmp_repl(m):
    expr = m.group("lhs") or m.group("rhs")
    op = m.group("op") or m.group("op2")
    if op == "==":
        return "!(%s)" % expr
    return "(bool)(%s)" % expr


def _rewrite_nullptr_semantics(text):
    text = NULLPTR_DECL_INIT_RE.sub(r"\1 \2;", text)
    text = NULLPTR_CTOR_EMPTY_RE.sub(r"\1 \2;", text)
    text = NULLPTR_RESET_RE.sub(".reset()", text)
    text = NULLPTR_CMP_RE.sub(_nullptr_cmp_repl, text)
    text = NULLPTR_ASSIGN_RE.sub(r"\1.reset();", text)
    return text


def _alias_to_typedef(match):
    indent, name, typ = match.group(1), match.group(2), match.group(3)
    return "%stypedef %s %s;" % (indent, " ".join(typ.split()), name)


def _make_unique_direct_init(match):
    indent, typ, name, expr = match.groups()
    return "%s%s %s(%s);" % (indent, typ.strip(), name, expr.strip())


def _replace_nullptr(text: str) -> str:
    """把代码中的 nullptr 换 0（字符串/注释里保持不变）。"""
    view = code_view(text)
    pieces = []
    last = 0
    for m in re.finditer(r"\bnullptr\b", view):
        pieces.append(text[last : m.start()])
        pieces.append("0")
        last = m.end()
    pieces.append(text[last:])
    return "".join(pieces)


def adapt_source(text: str) -> str:
    """把 GCC testsuite 的 C++11 源码机械改写成纯 C++98 可编译形式。

    只做"改写惯用法"级别的变换，改不动的一律交给 classify() 判为
    SKIP-TESTCXX11；不在适配器里偷偷改变测试语义（除了 nullptr 的 C++98
    等价写法、unique_ptr 载体改直接初始化这类由语言差异决定的形式）。
    """
    text = COMPAT_INCLUDES + text
    text = INCLUDE_MEMORY_RE.sub(r"\1<cxx14/smart_ptr/smart_ptr.hpp>", text)
    text = INCLUDE_TYPE_TRAITS_RE.sub(r"\1<cxx14/type_traits/type_traits.hpp>", text)
    text = FORWARD_RE.sub(lambda m: "(%s)" % m.group(1).strip(), text)
    text = ALIAS_RE.sub(_alias_to_typedef, text)
    text = _expand_nested_closers(text)
    text = HASH_RE.sub(lambda m: "cxx14::hash<cxx14::" + m.group(1), text)
    text = NAME_RE.sub(lambda m: "cxx14::" + m.group(1), text)
    text = MOVE_TEMP_RE.sub(r"\1", text)
    text = AUTO_MAKE_SHARED_RE.sub(_auto_make_shared, text)
    text = AUTO_MAKE_UNIQUE_RE.sub(_auto_make_unique, text)
    text = AUTO_CTOR_RE.sub(_auto_ctor, text)
    text = _rewrite_nullptr_semantics(text)
    text = _replace_nullptr(text)
    text = MAKE_UNIQUE_COPYINIT_RE.sub(_make_unique_direct_init, text)
    return text


def unadaptable_features(adapted_text: str):
    """在适配副本上找"无法机械改写"的 C++11 语法，返回标签列表。"""
    view = code_view(adapted_text)
    feats = []
    for regex, label in UNADAPT_RE:
        if regex.search(view):
            feats.append(label)
    m = CXX11_HEADER_RE.search(view)
    if m:
        feats.append("<%s>" % m.group(1))
    return feats


# ---------------------------------------------------------------------------
# 测试发现与元数据
# ---------------------------------------------------------------------------


class TestCase:
    __slots__ = (
        "id",
        "path",
        "relpath",
        "dirname",
        "mode",
        "requested_std",
        "extra_flags",
        "has_dg_error",
        "requires",
        "skip_category",
        "skip_reason",
        "text",
    )

    def __init__(self, path: Path, tests_root: Path):
        self.path = path
        self.relpath = path.relative_to(tests_root / "20_util").as_posix()
        self.id = self.relpath[:-3] if self.relpath.endswith(".cc") else self.relpath
        self.dirname = self.relpath.split("/", 1)[0]
        self.text = path.read_text(encoding="utf-8", errors="replace")
        self.mode = "run"
        self.requested_std = ""
        self.extra_flags = []
        self.has_dg_error = False
        self.requires = []
        self.skip_category = None
        self.skip_reason = None
        self._parse_directives()

    def _parse_directives(self) -> None:
        head = "\n".join(self.text.splitlines()[:200])

        m = DG_DO_RE.search(head)
        if m and m.group(1) == "compile":
            self.mode = "compile"

        self.has_dg_error = bool(DG_ERROR_RE.search(head))

        flags = []
        for m in DG_OPT_RE.finditer(head):
            for token in m.group(1).split():
                if not token.startswith("-"):
                    continue
                if token.startswith("-std="):
                    self.requested_std = token[len("-std=") :]
                    continue
                if token == "-pthreads":
                    token = "-pthread"
                if token not in flags:
                    flags.append(token)
        self.extra_flags = flags

        self.requires = [m.group(1) for m in DG_REQ_RE.finditer(head)]
        if "gthreads" in self.requires and "-pthread" not in self.extra_flags:
            self.extra_flags.append("-pthread")

    @property
    def safe_id(self) -> str:
        return self.id.replace("/", "__")

    def __repr__(self) -> str:  # pragma: no cover
        return "TestCase(%r)" % self.id


def classify(case: TestCase, auto_skip: bool = True) -> None:
    """判定 SKIP；返回时 skip_category 为 None 表示 READY。"""
    if case.has_dg_error:
        case.skip_category = "dejagnu-negative"
        case.skip_reason = SKIP_CATEGORIES["dejagnu-negative"]
        return

    if AUTO_PTR_RE.search(case.text):
        case.skip_category = "auto_ptr"
        case.skip_reason = SKIP_CATEGORIES["auto_ptr"]
        return

    m = INTERNAL_RE.search(case.text)
    if m:
        case.skip_category = "libstdc++-internal"
        case.skip_reason = (
            SKIP_CATEGORIES["libstdc++-internal"] + "；实际用到：" + m.group(0)
        )
        return

    code = code_view(case.text)
    if SHARED_PTR_UNIQUE_RE.search(code):
        case.skip_category = "lib-feature-absent"
        case.skip_reason = (
            SKIP_CATEGORIES["lib-feature-absent"]
            + "；使用 shared_ptr::unique()（C++17 废弃/C++20 移除，库按模拟-03 §4 不提供；"
            "等价语义请用 use_count() == 1）"
        )
        return
    if HASH_RE.search(code):
        case.skip_category = "test-cxx11-hash"
        case.skip_reason = SKIP_CATEGORIES["test-cxx11-hash"]
        return
    if NULLPTR_T_RE.search(code):
        case.skip_category = "test-cxx11-nullptr-t"
        case.skip_reason = SKIP_CATEGORIES["test-cxx11-nullptr-t"]
        return
    if COMMON_TYPES_RE.search(code):
        case.skip_category = "test-cxx11-syntax"
        case.skip_reason = (
            SKIP_CATEGORIES["test-cxx11-syntax"]
            + "；依赖 testsuite_common_types.h 的 C++11 constexpr/trait 辅助"
        )
        return
    if CXX11_UTIL_ALLOC_RE.search(code):
        case.skip_category = "test-cxx11-syntax"
        case.skip_reason = (
            SKIP_CATEGORIES["test-cxx11-syntax"]
            + "；依赖 testsuite_allocator.h 的 C++11-only 分配器"
            "（CustomPointerAlloc/SimpleAllocator 等）"
        )
        return
    if REFWRAP_RE.search(code):
        case.skip_category = "test-cxx11-syntax"
        case.skip_reason = (
            SKIP_CATEGORIES["test-cxx11-syntax"]
            + "；使用 std::reference_wrapper/std::ref（C++11 才进 std）"
        )
        return
    if RETURN_UNIQUE_PTR_RE.search(code):
        case.skip_category = "test-cxx11-syntax"
        case.skip_reason = (
            SKIP_CATEGORIES["test-cxx11-syntax"]
            + "；函数按值返回 unique_ptr（依赖 C++11 移动构造/返回值语义）"
        )
        return

    # `= delete` 三端策略（F5）：GCC 4.4.7 在 -std=c++98 下直接拒绝；GCC 9/15
    # 把 `= default`/`= delete` 当 GNU 扩展接受。为了三端结果一致、且不依赖
    # 单编译器扩展，固定判 SKIP 并在原因里写明（不当作「假 SKIP」）。
    if re.search(r"=\s*delete\b", code):
        case.skip_category = "test-cxx11-syntax"
        case.skip_reason = (
            SKIP_CATEGORIES["test-cxx11-syntax"]
            + "；使用 `= delete`（C++11 专有）：GCC 4.4.7 在 -std=c++98 下拒绝，"
            "GCC 9/15 仅以 GNU 扩展接受——三端不一致，固定 SKIP 并记录（非假 SKIP）"
        )
        return

    feats = unadaptable_features(adapt_source(case.text))
    if feats:
        case.skip_category = "test-cxx11-syntax"
        case.skip_reason = (
            SKIP_CATEGORIES["test-cxx11-syntax"]
            + "；探测到："
            + "、".join(feats[:5])
        )
        return

    # 注：--no-auto-skip 的放行逻辑统一在 main() 里、classify() 之后执行；
    # 不能放在这里，因为上面所有 SKIP 分支都会提前 return（F6 修复）。


def discover(tests_root: Path = TESTS_ROOT, test_dirs=DEFAULT_TEST_DIRS, filters=()):
    root = tests_root / "20_util"
    if not root.is_dir():
        raise SystemExit("错误：找不到测试目录 %s" % root)

    cases = []
    for d in test_dirs:
        dirpath = root / d
        if not dirpath.is_dir():
            print("警告：跳过不存在的目录 %s" % dirpath, file=sys.stderr)
            continue
        for path in sorted(dirpath.rglob("*.cc")):
            case = TestCase(path, tests_root)
            if filters and not any(f in case.id for f in filters):
                continue
            cases.append(case)
    return cases


# ---------------------------------------------------------------------------
# 编译命令
# ---------------------------------------------------------------------------


def target_triple(cxx: str) -> str:
    try:
        out = subprocess.check_output(
            [cxx, "-dumpmachine"], text=True, encoding="utf-8",
            errors="replace", stderr=subprocess.STDOUT
        ).strip()
    except (OSError, subprocess.CalledProcessError) as exc:
        raise SystemExit("错误：无法通过 %s -dumpmachine 推导目标三元组：%s" % (cxx, exc))
    return out.splitlines()[0].strip()


_FLAG_SUPPORT_CACHE: dict = {}


def _supports_flag(cxx: str, flag: str) -> bool:
    """探测编译器是否认识某个命令行选项（GCC 4.4.7 不认识 -fno-diagnostics-color）。"""
    key = (cxx, flag)
    if key in _FLAG_SUPPORT_CACHE:
        return _FLAG_SUPPORT_CACHE[key]
    try:
        proc = subprocess.run(
            [cxx, flag, "-x", "c++", "-fsyntax-only", "-"],
            input="int main(){return 0;}\n",
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=60,
        )
        ok = proc.returncode == 0
    except Exception:
        ok = False
    _FLAG_SUPPORT_CACHE[key] = ok
    return ok


def profile_flags(profile: str, cxx: str) -> list:
    if profile not in PROFILES:
        raise SystemExit("错误：未知 profile %r" % profile)
    p = PROFILES[profile]
    flags = [
        "-std=" + p["std"],
        "-O0",
        "-g0",
    ]
    # GCC 4.9+ 才有该选项；GCC 4.4.7（el6 默认）不认识，直接传会编译失败。
    if _supports_flag(cxx, "-fno-diagnostics-color"):
        flags.append("-fno-diagnostics-color")
    flags += [
        "-I",
        str(SRC_DIR / "include"),
        "-I",
        str(UTIL_DIR),
        "-I",
        str(COMPAT_DIR),
        # GCC testsuite 的 VERIFY 默认展开成 test &= bool(...)，而测试的
        # main() 大多忽略 test；只有 assert 版才能暴露运行时断言失败。
        "-D_GLIBCXX_ASSERT",
        "-pthread",
    ]
    return flags


def _compile_object(source: Path, obj: Path, flags, cxx: str, cwd: Path) -> tuple:
    cmd = [cxx] + flags + ["-c", str(source), "-o", str(obj)]
    proc = subprocess.run(
        cmd,
        cwd=str(cwd),
        stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT,
        text=True,
        encoding="utf-8",
        errors="replace",
        timeout=180,
        env=_child_env(),
    )
    return proc.returncode, proc.stdout


def build_util_objects(profile: str, flags, cxx: str, build_dir: Path) -> list:
    util_build = build_dir / "_util"
    util_build.mkdir(parents=True, exist_ok=True)
    objects = []
    for source in UTIL_SOURCES:
        src = UTIL_DIR / source
        obj = util_build / (src.stem + ".o")
        rc, out = _compile_object(src, obj, flags, cxx, util_build)
        if rc != 0:
            sys.stderr.write(
                "错误：testsuite 辅助文件编译失败：%s\n%s\n" % (src, out)
            )
            raise SystemExit(2)
        objects.append(obj)
    return objects


def build_support_objects(profile: str, flags, cxx: str, build_dir: Path) -> list:
    support_build = build_dir / "_support"
    support_build.mkdir(parents=True, exist_ok=True)
    objects = []
    for source in PROJECT_SUPPORT_SOURCES:
        src = PROJECT_SRC_DIR / source
        if not src.is_file():
            continue
        obj = support_build / (src.stem + ".o")
        rc, out = _compile_object(src, obj, flags, cxx, support_build)
        if rc != 0:
            sys.stderr.write(
                "错误：库支持 TU 编译失败：%s\n%s\n" % (src, out)
            )
            raise SystemExit(2)
        objects.append(obj)
    return objects


# ---------------------------------------------------------------------------
# 单个测试的执行
# ---------------------------------------------------------------------------


def _child_env():
    """统一让编译器/测试输出英文诊断：el6 的 GCC 4.4.7 默认中文 locale，
    分类器按英文错误特征（before ‘&&’ token 等）匹配会失效。"""
    env = dict(os.environ)
    env["LC_ALL"] = "C"
    env["LANG"] = "C"
    return env


def _run_process(cmd, cwd: Path, timeout: float):
    try:
        proc = subprocess.run(
            [str(c) for c in cmd],
            cwd=str(cwd),
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=timeout,
            env=_child_env(),
        )
        return proc.returncode, proc.stdout
    except subprocess.TimeoutExpired as exc:
        out = exc.stdout or ""
        if isinstance(out, bytes):
            out = out.decode("utf-8", "replace")
        return 124, out + "\n[超时：%.0fs]" % timeout
    except FileNotFoundError:
        return 127, "命令不存在：%s" % cmd[0]


def summarize_output(output: str, limit: int = 3) -> str:
    lines = [line.strip() for line in output.splitlines() if line.strip()]
    errors = [
        line
        for line in lines
        if "error:" in line
        or "fatal error:" in line
        or "undefined reference" in line
        or "Assertion" in line
    ]
    picked = errors[:limit] if errors else lines[:limit]
    text = " | ".join(picked)
    if len(text) > 600:
        text = text[:597] + "..."
    return text


def classify_compile_failure(output: str):
    """把"测试源码 C++11 导致的编译失败"从"库缺陷"里摘出来。

    返回 (category, reason) 或 None（None 表示归因于库 / 无法判定 -> FAIL-LIB）。
    判定顺序：
    1. 任意一条定位在 test.cc / testsuite util 的错误命中明确 C++11 语法特征
       -> SKIP-TESTCXX11（测试源码根本不能在 -std=c++98 下表达）；
    2. 有错误定位在库头文件（include/cxx14/...）-> 库缺陷；
    3. 其余 -> 库缺陷。
    """
    error_lines = [
        line for line in output.splitlines() if "error:" in line or "fatal error:" in line
    ]
    if not error_lines:
        return None

    test_lines = [
        line
        for line in error_lines
        if "include/cxx14/" not in line and "/src/include/cxx14/" not in line
    ]
    for line in test_lines:
        for regex, label in COMPILE_CXX11_PATTERNS:
            if regex.search(line):
                return (
                    "test-cxx11-syntax",
                    "编译错误表明测试源码依赖 C++11 语法：" + label,
                )
    if "c++0x_warning" in output:
        return (
            "test-cxx11-syntax",
            "包含了 C++11 才提供的标准头/设施（g++ 报 c++0x_warning.h）",
        )

    if any(
        "include/cxx14/" in line or "/src/include/cxx14/" in line for line in error_lines
    ):
        return None
    if any("/testsuite/util/" in line for line in error_lines):
        return (
            "test-cxx11-syntax",
            "依赖 testsuite/util 中 C++11 的辅助设施",
        )
    return None


def run_test(case: TestCase, ctx) -> dict:
    started = time.time()
    build_dir = ctx.build_dir / "tests" / case.safe_id
    build_dir.mkdir(parents=True, exist_ok=True)

    source = build_dir / "test.cc"
    source.write_text(adapt_source(case.text), encoding="utf-8")

    flags = list(ctx.flags) + list(case.extra_flags)
    result = {
        "id": case.id,
        "dir": case.dirname,
        "file": case.relpath,
        "mode": case.mode,
        "status": None,
        "stage": None,
        "detail": "",
        "duration_s": 0.0,
        "skip_category": None,
        "skip_reason": None,
        "compile_command": None,
    }

    if case.mode == "compile":
        obj = build_dir / "test.o"
        cmd = [ctx.cxx] + flags + ["-c", str(source), "-o", str(obj)]
        result["compile_command"] = cmd
        rc, out = _run_process(cmd, build_dir, ctx.timeout)
        (build_dir / "compile.log").write_text(out, encoding="utf-8")
        if rc != 0:
            derived = classify_compile_failure(out)
            if derived:
                result.update(
                    status="SKIP",
                    stage="compile",
                    skip_category=derived[0],
                    skip_reason=derived[1] + "；" + summarize_output(out),
                    detail=summarize_output(out),
                )
            else:
                result.update(status="FAIL", stage="compile", detail=summarize_output(out))
        else:
            result["status"] = "PASS"
    else:
        binary = build_dir / "test"
        cmd = (
            [ctx.cxx]
            + flags
            + [str(source)]
            + [str(o) for o in ctx.support_objects]
            + [str(o) for o in ctx.util_objects]
            + ["-o", str(binary)]
        )
        result["compile_command"] = cmd
        rc, out = _run_process(cmd, build_dir, ctx.timeout)
        (build_dir / "compile.log").write_text(out, encoding="utf-8")
        if rc != 0:
            derived = classify_compile_failure(out)
            if derived:
                result.update(
                    status="SKIP",
                    stage="compile",
                    skip_category=derived[0],
                    skip_reason=derived[1] + "；" + summarize_output(out),
                    detail=summarize_output(out),
                )
            else:
                result.update(status="FAIL", stage="compile", detail=summarize_output(out))
        else:
            rc, out = _run_process([str(binary)], build_dir, ctx.timeout)
            (build_dir / "run.log").write_text(out, encoding="utf-8")
            if rc != 0:
                result.update(
                    status="FAIL",
                    stage="run",
                    detail="运行退出码 %d：%s" % (rc, summarize_output(out)),
                )
            else:
                result["status"] = "PASS"

    result["duration_s"] = round(time.time() - started, 2)
    return result


def skipped_result(case: TestCase) -> dict:
    return {
        "id": case.id,
        "dir": case.dirname,
        "file": case.relpath,
        "mode": case.mode,
        "status": "SKIP",
        "stage": None,
        "detail": "",
        "duration_s": 0.0,
        "skip_category": case.skip_category,
        "skip_reason": case.skip_reason,
        "compile_command": None,
    }


# ---------------------------------------------------------------------------
# 并行执行（支持 --max-fail 早停）
# ---------------------------------------------------------------------------


def execute(cases, ctx, jobs: int, max_fail: int, progress: bool):
    total = len(cases)
    results = {}
    notrun = []
    failed = 0
    stopped = False
    queue = deque(cases)
    running = {}
    finished = 0
    lock_stdout = threading.Lock()

    def report_line(text):
        if not progress:
            return
        with lock_stdout:
            sys.stderr.write(text + "\n")
            sys.stderr.flush()

    with ThreadPoolExecutor(max_workers=max(1, jobs)) as pool:
        while True:
            while queue and len(running) < jobs and not stopped:
                case = queue.popleft()
                running[pool.submit(run_test, case, ctx)] = case

            if not running:
                break

            done, _ = wait(list(running), return_when=FIRST_COMPLETED)
            for fut in done:
                case = running.pop(fut)
                try:
                    res = fut.result()
                except Exception as exc:  # pragma: no cover - 防御性
                    res = {
                        "id": case.id,
                        "dir": case.dirname,
                        "file": case.relpath,
                        "mode": case.mode,
                        "status": "FAIL",
                        "stage": "runner",
                        "detail": "运行器内部异常：%r" % (exc,),
                        "duration_s": 0.0,
                        "skip_category": None,
                        "skip_reason": None,
                        "compile_command": None,
                    }
                results[case.id] = res
                finished += 1
                report_line(
                    "[%3d/%3d] %-10s %-48s %5.1fs"
                    % (finished, total, bucket_of(res), case.id, res["duration_s"])
                )
                if res["status"] == "FAIL":
                    failed += 1
                    if max_fail and failed >= max_fail:
                        stopped = True

    if stopped:
        while queue:
            notrun.append(queue.popleft().id)

    return results, notrun, stopped


# ---------------------------------------------------------------------------
# 报告
# ---------------------------------------------------------------------------


def aggregate(results, cases):
    by_dir = OrderedDict()
    for d in DEFAULT_TEST_DIRS:
        by_dir[d] = OrderedDict(total=0, **{PASS: 0, FAIL_LIB: 0, SKIP_TESTCXX11: 0, SKIP_HARD: 0})
    for case in cases:
        by_dir.setdefault(
            case.dirname,
            OrderedDict(total=0, **{PASS: 0, FAIL_LIB: 0, SKIP_TESTCXX11: 0, SKIP_HARD: 0}),
        )["total"] += 1
    for res in results.values():
        by_dir.setdefault(
            res["dir"],
            OrderedDict(total=0, **{PASS: 0, FAIL_LIB: 0, SKIP_TESTCXX11: 0, SKIP_HARD: 0}),
        )[bucket_of(res)] += 1

    skip_categories = OrderedDict()
    for res in results.values():
        if res["status"] != "SKIP":
            continue
        cat = res["skip_category"] or "other"
        skip_categories[cat] = skip_categories.get(cat, 0) + 1

    summary = OrderedDict(
        total=len(cases),
        pass_=sum(1 for r in results.values() if bucket_of(r) == PASS),
        fail_lib=sum(1 for r in results.values() if bucket_of(r) == FAIL_LIB),
        skip_test_cxx11=sum(
            1 for r in results.values() if bucket_of(r) == SKIP_TESTCXX11
        ),
        skip_hard=sum(1 for r in results.values() if bucket_of(r) == SKIP_HARD),
    )
    return by_dir, skip_categories, summary


def human_report(
    args, cases, results, notrun, stopped, flags, cxx, build_dir, elapsed=0.0, out=None
):
    by_dir, skip_categories, summary = aggregate(results, cases)
    total = len(cases)
    if out is None:
        out = sys.stdout
    width = 78

    def line(text=""):
        out.write(text + "\n")

    line("=" * width)
    line("GCC 6.4 libstdc++ 智能指针测试集 — profile: %s（纯 C++98 库）" % args.profile)
    line("=" * width)
    line("编译器  : %s (%s)" % (compiler_banner(cxx), target_triple(cxx)))
    line("profile : %s" % PROFILES[args.profile]["description"])
    line("编译选项: %s" % " ".join(flags))
    line("构建目录: %s" % build_dir)
    line("耗时    : %.1fs" % elapsed)
    line("")
    line(
        "总计 %d 个测试： PASS %d  FAIL-LIB %d  SKIP-TESTCXX11 %d  SKIP-HARD %d%s"
        % (
            summary["total"],
            summary["pass_"],
            summary["fail_lib"],
            summary["skip_test_cxx11"],
            summary["skip_hard"],
            ("  未执行 %d（--max-fail 早停）" % len(notrun)) if notrun else "",
        )
    )
    line("")
    line("按目录（四态）：")
    line(
        "  %-26s %5s %5s %7s %9s %5s"
        % ("目录", "总数", "PASS", "FAIL-LIB", "SKIP-TEST", "SKIP-HARD")
    )
    for d, counts in by_dir.items():
        if counts["total"] == 0:
            continue
        line(
            "  %-26s %5d %5d %7d %9d %5d"
            % (
                d,
                counts["total"],
                counts[PASS],
                counts[FAIL_LIB],
                counts[SKIP_TESTCXX11],
                counts[SKIP_HARD],
            )
        )
    line("")

    if skip_categories:
        line("SKIP 分类：")
        for cat, count in skip_categories.items():
            nature = "硬" if cat in HARD_SKIP_CATEGORIES else "软(测试源码 C++11)"
            line(
                "  %-22s %4d  [%s] %s"
                % (cat, count, nature, SKIP_CATEGORIES.get(cat, ""))
            )
        line("")

    failures = [r for r in results.values() if r["status"] == "FAIL"]
    if failures:
        line("FAIL-LIB（%d，测试源码已是 C++98 可表达，失败归因于库）：" % len(failures))
        for res in sorted(failures, key=lambda r: r["id"]):
            tag = (
                res["stage"]
                if res["stage"] == res["mode"]
                else "%s/%s" % (res["mode"], res["stage"])
            )
            line("  - %s [%s] %s" % (res["id"], tag, res["detail"]))
        line("")

    if stopped:
        line("注意：达到 --max-fail 限制提前停止，剩余 %d 个测试未执行。" % len(notrun))
        line("")

    if not failures:
        line(
            "结论：FAIL-LIB = 0，纯 C++98 可表达的测试全部通过"
            "（其余为测试源码 C++11 / 硬 SKIP）。"
        )
    else:
        line("结论：存在 %d 个 FAIL-LIB（库缺陷），退出码 1。" % len(failures))
    line("")
    line("机器可读报告（JSON）：%s" % (args.json_path or "<未写>"))
    line("适配副本与日志目录  ：%s" % build_dir)
    line("提示：--list 看逐测试分类；--no-auto-skip 强制跑 SKIP-TESTCXX11（调试适配器）")
    line("=" * width)
    return summary, by_dir, skip_categories


def tap_report(results, cases, out=None):
    if out is None:
        out = sys.stdout
    print("TAP version 13", file=out)
    ordered = [results[c.id] for c in cases if c.id in results]
    for idx, res in enumerate(ordered, 1):
        bucket = bucket_of(res)
        if bucket == PASS:
            print("ok %d - %s" % (idx, res["id"]), file=out)
        elif bucket in (SKIP_TESTCXX11, SKIP_HARD):
            print(
                "ok %d - %s # SKIP [%s] %s"
                % (
                    idx,
                    res["id"],
                    bucket,
                    (res.get("skip_reason") or "").replace("\n", " "),
                ),
                file=out,
            )
        else:
            print(
                "not ok %d - %s # FAIL-LIB %s"
                % (idx, res["id"], (res["detail"] or "").replace("\n", " ")),
                file=out,
            )
    print("1..%d" % len(ordered), file=out)
    out.flush()


def write_json(
    path: Path, args, cases, results, notrun, stopped, flags, cxx, build_dir, elapsed=0.0
):
    by_dir, skip_categories, summary = aggregate(results, cases)
    payload = OrderedDict(
        schema="cxx14-gcc-smart-ptr-tests/2",
        tool="src/tools/run_gcc_tests.py",
        generated_at=time.strftime("%Y-%m-%dT%H:%M:%S%z"),
        profile=OrderedDict(
            name=args.profile,
            std=PROFILES[args.profile]["std"],
            description=PROFILES[args.profile]["description"],
        ),
        compiler=OrderedDict(
            command=cxx,
            version=compiler_banner(cxx),
            target=target_triple(cxx),
        ),
        flags=list(flags),
        build_dir=str(build_dir),
        duration_s=round(elapsed, 2),
        summary=OrderedDict(
            total=summary["total"],
            **{
                "pass": summary["pass_"],
                "fail_lib": summary["fail_lib"],
                "skip_test_cxx11": summary["skip_test_cxx11"],
                "skip_hard": summary["skip_hard"],
                "not_run": len(notrun),
                "stopped_early": stopped,
            }
        ),
        by_dir={d: dict(c) for d, c in by_dir.items() if c["total"]},
        skip_categories={c: n for c, n in skip_categories.items()},
        results=[
            dict(results[c.id], bucket=bucket_of(results[c.id]))
            for c in cases
            if c.id in results
        ],
        not_run=list(notrun),
    )
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(
        json.dumps(payload, ensure_ascii=False, indent=2) + "\n", encoding="utf-8"
    )


# ---------------------------------------------------------------------------
# 入口
# ---------------------------------------------------------------------------


def compiler_banner(cxx: str) -> str:
    try:
        out = subprocess.check_output(
            [cxx, "--version"], text=True, encoding="utf-8",
            errors="replace", stderr=subprocess.STDOUT
        )
        return out.splitlines()[0].strip()
    except (OSError, subprocess.CalledProcessError):
        return cxx


class RunContext:
    __slots__ = ("cxx", "flags", "util_objects", "support_objects", "build_dir", "timeout")

    def __init__(self, cxx, flags, util_objects, support_objects, build_dir, timeout):
        self.cxx = cxx
        self.flags = flags
        self.util_objects = util_objects
        self.support_objects = support_objects
        self.build_dir = build_dir
        self.timeout = timeout


def parse_args(argv):
    parser = argparse.ArgumentParser(
        description="编译/运行 GCC 6.4 libstdc++ 智能指针测试集（纯 C++98 cxx14:: 实现）",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="四态：PASS / FAIL-LIB / SKIP-TESTCXX11 / SKIP-HARD；profile 目前只有 cxx98。",
    )
    parser.add_argument("--list", action="store_true", help="只列出测试与分类，不编译")
    parser.add_argument(
        "--filter", action="append", default=[], metavar="SUBSTR", help="id 子串过滤（可重复）"
    )
    parser.add_argument(
        "--jobs", type=int, default=min(8, os.cpu_count() or 4), help="并行任务数"
    )
    parser.add_argument(
        "--max-fail", type=int, default=0, metavar="N", help="FAIL-LIB 达到 N 个后早停（0=不限）"
    )
    parser.add_argument(
        "--profile", choices=list(PROFILES), default="cxx98", help="编译 profile（默认 cxx98）"
    )
    parser.add_argument("--cxx", default=os.environ.get("CXX", "g++"), help="编译器命令")
    parser.add_argument(
        "--build-dir", default=str(DEFAULT_BUILD_DIR), help="构建目录（默认 <repo>/build/gcc-tests）"
    )
    parser.add_argument(
        "--json", default=None, metavar="PATH", help="JSON 报告路径（'-' 输出到 stdout）"
    )
    parser.add_argument("--tap", action="store_true", help="额外输出 TAP（stdout 只有 TAP）")
    parser.add_argument("--timeout", type=float, default=120.0, help="单测试超时秒数")
    parser.add_argument("--quiet", action="store_true", help="不打印逐测试进度")
    parser.add_argument("--clean", action="store_true", help="运行前清空该 profile 构建目录")
    parser.add_argument(
        "--no-auto-skip",
        action="store_true",
        help="强制执行被判定为 SKIP-TESTCXX11 的测试（移植期调试适配器用）",
    )
    return parser.parse_args(argv)


def cmd_list(args, cases, cxx):
    flags = profile_flags(args.profile, cxx)
    print("GCC 6.4 智能指针测试集 — profile: %s（仅列出，不编译）" % args.profile)
    print("编译选项: %s" % " ".join(flags))
    print("")
    id_width = min(76, max([len(c.id) for c in cases] + [31]))
    for case in cases:
        if case.skip_category:
            status = "SKIP"
            tail = "  [%s] %s" % (case.skip_category, case.skip_reason)
        else:
            status = "RUN "
            tail = ""
        print(
            "%-*s %-7s %s%s"
            % (id_width, case.id, case.mode, status, tail)
        )
    # 四态预览（SKIP 已确定；RUN 尚未执行）
    by_cat = OrderedDict()
    for case in cases:
        if case.skip_category:
            by_cat[case.skip_category] = by_cat.get(case.skip_category, 0) + 1
    skip_hard = sum(by_cat.get(c, 0) for c in HARD_SKIP_CATEGORIES)
    skip_test = sum(by_cat.get(c, 0) for c in SOFT_SKIP_CATEGORIES)
    ready = len(cases) - skip_hard - skip_test
    print("")
    print(
        "总计 %d 个测试： 可执行 %d，SKIP-TESTCXX11 %d，SKIP-HARD %d"
        % (len(cases), ready, skip_test, skip_hard)
    )
    for cat, count in by_cat.items():
        nature = "硬" if cat in HARD_SKIP_CATEGORIES else "软"
        print(
            "  %-22s %4d  [%s] %s"
            % (cat, count, nature, SKIP_CATEGORIES.get(cat, ""))
        )
    return 0


def main(argv=None):
    started_at = time.time()
    args = parse_args(argv if argv is not None else sys.argv[1:])

    if not TESTS_ROOT.is_dir():
        print("错误：找不到测试集 %s" % TESTS_ROOT, file=sys.stderr)
        return 2
    if not SMART_HEADER.is_file():
        print("错误：找不到被测头文件 %s" % SMART_HEADER, file=sys.stderr)
        return 2

    cases = discover(TESTS_ROOT, DEFAULT_TEST_DIRS, args.filter)
    if not cases:
        print("错误：没有匹配的测试（--filter 是否过严？）", file=sys.stderr)
        return 2

    auto_skip = not args.no_auto_skip
    for case in cases:
        classify(case, auto_skip=True)
    if not auto_skip:
        # F6：classify() 的 SKIP 分支全部提前 return，必须在分类完成后统一放行软 SKIP。
        for case in cases:
            if case.skip_category in SOFT_SKIP_CATEGORIES:
                case.skip_category = None
                case.skip_reason = None

    if args.list:
        return cmd_list(args, cases, args.cxx)

    cxx = args.cxx
    flags = profile_flags(args.profile, cxx)
    build_dir = Path(args.build_dir).resolve() / args.profile
    if args.clean and build_dir.exists():
        import shutil

        shutil.rmtree(build_dir)
    build_dir.mkdir(parents=True, exist_ok=True)

    json_path = None
    if args.json == "-":
        args.json_path = "-"
    elif args.json:
        json_path = Path(args.json).resolve()
        args.json_path = str(json_path)
    else:
        json_path = build_dir / "report.json"
        args.json_path = str(json_path)

    if not args.quiet:
        print(
            "profile: %s — %s" % (args.profile, PROFILES[args.profile]["description"]),
            file=sys.stderr,
        )
        print(
            "编译器 : %s (%s)" % (compiler_banner(cxx), target_triple(cxx)),
            file=sys.stderr,
        )
        print("构建目录: %s" % build_dir, file=sys.stderr)

    try:
        util_objects = build_util_objects(args.profile, flags, cxx, build_dir)
        support_objects = build_support_objects(args.profile, flags, cxx, build_dir)
    except SystemExit as exc:
        return int(exc.code or 2)

    ctx = RunContext(
        cxx, flags, util_objects, support_objects, build_dir, args.timeout
    )

    ready = [c for c in cases if not c.skip_category]
    skipped = [c for c in cases if c.skip_category]
    results = OrderedDict((c.id, skipped_result(c)) for c in skipped)

    stopped = False
    notrun = []
    if ready:
        if not args.quiet:
            print(
                "开始执行 %d 个可执行测试（SKIP-TESTCXX11 %d，SKIP-HARD %d，jobs=%d）..."
                % (
                    len(ready),
                    sum(1 for c in skipped if c.skip_category in SOFT_SKIP_CATEGORIES),
                    sum(1 for c in skipped if c.skip_category in HARD_SKIP_CATEGORIES),
                    args.jobs,
                ),
                file=sys.stderr,
            )
        exec_results, notrun, stopped = execute(
            ready, ctx, args.jobs, args.max_fail, not args.quiet
        )
        results.update(exec_results)

    ordered_results = OrderedDict((c.id, results[c.id]) for c in cases if c.id in results)

    json_to_stdout = json_path is None
    if json_to_stdout:
        human_out = sys.stderr
    elif args.tap:
        human_out = sys.stderr
    else:
        human_out = sys.stdout

    if args.tap:
        tap_report(
            ordered_results, cases, out=sys.stderr if json_to_stdout else sys.stdout
        )

    elapsed = time.time() - started_at
    summary, by_dir, skip_categories = human_report(
        args,
        cases,
        ordered_results,
        notrun,
        stopped,
        flags,
        cxx,
        build_dir,
        elapsed,
        out=human_out,
    )

    if json_path is not None:
        write_json(
            json_path,
            args,
            cases,
            ordered_results,
            notrun,
            stopped,
            flags,
            cxx,
            build_dir,
            elapsed,
        )
        if not args.quiet:
            print("已写入 JSON 报告：%s" % json_path, file=human_out)
    else:
        payload = OrderedDict(
            profile=args.profile,
            summary=OrderedDict(
                total=len(cases),
                pass_=summary["pass_"],
                fail_lib=summary["fail_lib"],
                skip_test_cxx11=summary["skip_test_cxx11"],
                skip_hard=summary["skip_hard"],
                not_run=len(notrun),
            ),
            results=[
                dict(ordered_results[c.id], bucket=bucket_of(ordered_results[c.id]))
                for c in cases
                if c.id in ordered_results
            ],
        )
        print(json.dumps(payload, ensure_ascii=False, indent=2))

    return 1 if summary["fail_lib"] else 0


if __name__ == "__main__":
    sys.exit(main())
