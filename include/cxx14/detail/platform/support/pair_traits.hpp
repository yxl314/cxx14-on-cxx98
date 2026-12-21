// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_SUPPORT_PAIR_TRAITS_HPP
#define CXX14_DETAIL_PLATFORM_SUPPORT_PAIR_TRAITS_HPP 1

// cxx14/detail/platform/support/pair_traits.hpp —— pair 元素引用折叠 traits
//
// 跨 container/utility 共享、无单模块 owner（utility 公开 get(pair&) 的返回类型
// 直接引用它们），按平台层 support 收口。定义在 cxx14::detail 根命名空间，故
// pair.hpp 直接 include 本头、utility.hpp 经 detail 链获得同一实体（无重复定义）。
//
// C++98 语义：对 `_Tp` 为引用类型时 `const _Tp&` 会形成“引用的引用”硬错，
// 必须显式折叠为 `_Tp&`；非引用类型用 `const _Tp&`。

#include <cxx14/type_traits/type_traits.hpp>

namespace cxx14
{
namespace detail
{

template <typename _Tp, bool = is_function<_Tp>::value>
struct __pair_param_impl
{
    typedef const _Tp &type;
};

/* 函数类型不能加 cv 限定（MSVC /W4 报 C4180；GCC/Clang 忽略）；
   对函数元素按函数引用 `_Tp&` 处理，保持可绑定到函数引用元素。 */
template <typename _Tp>
struct __pair_param_impl<_Tp, true>
{
    typedef _Tp &type;
};

/* pair 二参构造的形参类型（GCC `const _T1&` 的 C++98 等价）：
   普通元素 -> const A&；引用元素 -> A&；函数元素 -> 函数引用 A&。 */
template <typename _Tp>
struct __pair_param
{
    typedef typename __pair_param_impl<_Tp>::type type;
};

template <typename _Tp>
struct __pair_param<_Tp &>
{
    typedef _Tp &type;
};

/* pair 元素的可写引用类型：对应 C++11 的 `_Tp1&`（引用元素折叠为自身）。 */
template <typename _Tp>
struct __pair_lref
{
    typedef _Tp &type;
};

template <typename _Tp>
struct __pair_lref<_Tp &>
{
    typedef _Tp &type;
};

} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_SUPPORT_PAIR_TRAITS_HPP
