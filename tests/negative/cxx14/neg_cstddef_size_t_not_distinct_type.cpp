// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* cstddef · 1.1.10 类型属性审查（size_t 与宿主同型别名，C++14 标准模式负向用例；
 * 1.1.11 N1 依据复核）
 *
 * 契约点：docs/test-contract/cxx14.md #19（`cxx14::size_t` 是宿主 `size_t` 的
 * 同型别名；1.1.10 类型属性族）。C++14 [support.types]/6 规定 `size_t` 是
 * 实现定义的无符号整数类型；[expr.sizeof]/1 规定 `sizeof` 的结果类型为
 * `size_t`，故实现中 `decltype(sizeof(0))` 就是该 `size_t` 类型。本库只做
 * `using detail::size_t;` → `typedef ::size_t size_t;` 转发，不引入独立封装
 * 类型。若某次改动把 `cxx14::size_t` 变成新类/枚举/不同位宽别名，
 * `same_type<...>::value` 变 0，本断言 `!value` 变真并编译通过（COMPILED），
 * 从而暴露同型承诺回归。
 * N 类：N1（C++14 [support.types]/6 + [expr.sizeof]/1：`size_t` 是唯一实现
 * 定义无符号 `sizeof` 结果类型；GCC 6.4 `bits/c++config.h` 与宿主
 * `std::size_t` 对拍同为 `long unsigned int`/x86_64 与 `unsigned int`/i386）。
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

static_assert(!same_type<cxx14::size_t, decltype(sizeof(0))>::value, // NEG-LINE: size_t 必须与宿主 size_t 同型，本断言必失败
              "cxx14::size_t must name the host size_t type");
