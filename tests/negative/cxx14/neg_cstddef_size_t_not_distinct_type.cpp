// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* cstddef · 1.1.10 类型属性审查（size_t 与宿主同型别名，C++14 标准模式负向用例）
 *
 * 契约点：docs/test-contract/cxx14.md #19（`cxx14::size_t` 是宿主 `size_t` 的
 * 同型别名；1.1.10 类型属性族）。[cstddef.syn] 要求 `size_t` 即实现提供的
 * 无符号整数类型；本库只做 `using detail::size_t;` → `typedef ::size_t size_t;`
 * 转发，不引入独立封装类型。`decltype(sizeof(0))` 即宿主 `size_t` 类型
 * （无需 std 名字或标准头）。若某次改动把 `cxx14::size_t` 变成新类/枚举/
 * 不同位宽别名，`same_type<...>::value` 变 0，本断言 `!value` 变真并编译通过
 * （COMPILED），从而暴露同型承诺回归。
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
