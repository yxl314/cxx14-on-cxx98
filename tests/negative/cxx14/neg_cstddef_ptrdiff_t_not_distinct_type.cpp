// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* cstddef · 1.1.10 类型属性审查（ptrdiff_t 与宿主同型别名，C++14 标准模式负向用例；
 * 1.1.11 N1 依据复核）
 *
 * 契约点：docs/test-contract/cxx14.md #19（`cxx14::ptrdiff_t` 是宿主
 * `ptrdiff_t` 的同型别名；1.1.10 类型属性族）。C++14 [support.types]/5
 * 规定 `ptrdiff_t` 是实现定义的有符号整数类型；[expr.add]/6 规定同一数组
 * 内两指针相减的结果类型为 `ptrdiff_t`，故实现中 `decltype((int*)0 -
 * (int*)0)` 就是该 `ptrdiff_t` 类型。本库只转发宿主 typedef、不引入独立
 * 类型。若某次改动把 `cxx14::ptrdiff_t` 变成新类/枚举/无符号别名，
 * `same_type<...>::value` 变 0，本断言 `!value` 变真并编译通过（COMPILED），
 * 从而暴露同型承诺回归。
 * N 类：N1（C++14 [support.types]/5 + [expr.add]/6：`ptrdiff_t` 是唯一实现
 * 定义指针差类型；GCC 6.4 `bits/c++config.h` 与宿主 `std::ptrdiff_t` 对拍
 * 同为 `long int`/x86_64 与 `int`/i386）。
 * 说明：本断言在正确实现下恒为假，故本 TU 必须编译失败。
 * 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
 */
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/cstddef.hpp>

namespace
{
template <typename A, typename B>
struct same_type
{
	enum { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
	enum { value = 1 };
};
}

typedef decltype(static_cast<int *>(0) - static_cast<int *>(0)) host_ptrdiff;

static_assert(!same_type<cxx14::ptrdiff_t, host_ptrdiff>::value, // NEG-LINE: ptrdiff_t 必须与宿主 ptrdiff_t 同型，本断言必失败
              "cxx14::ptrdiff_t must name the host ptrdiff_t type");
