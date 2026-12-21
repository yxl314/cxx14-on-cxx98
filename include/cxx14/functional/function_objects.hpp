// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/stl_function.h（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2001-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation;
// either version 3, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional permissions
// described in the GCC Runtime Library Exception, version 3.1, as published
// by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
//
// cxx14/functional/function_objects.hpp —— 函数对象（GCC 6.4 C++14 分支改造）
//
// 来源：third_party/gcc-6.4/include/c++/6/bits/stl_function.h（1130 行），
// 取 C++14 参考实现语义（C++98 词汇落地）。
//
// 与容器支撑层合并：容器模块的 cxx14/detail/container/functional.hpp 已提供
// 全部普通算术/比较/逻辑/位运算函数对象（容器内部依赖 detail::container::*
// 名字）；本文件作为函数对象模块的公共入口：
//   1. 引入容器支撑层；
//   2. 在 detail::container 上补齐 C++14 的透明函数对象（<void> 特化）：
//      比较与逻辑运算返回 bool，C++98 无 decltype 无法推导异构算术/位运算
//      返回类型，故算术/位运算透明特化跳过（见 docs/cxx14差分-02-STL.md）；
//   3. 在 cxx14 顶层提供 less 主模板与 less<void>（容器支撑层不导出 less，
//      smart_ptr 兼容层占用该名字；合并计划见 docs/cxx14差分-02-STL.md §7）。
//
// C++17 移除项（negators / pointer_to_* / mem_fun* / binders / unary_function /
// binary_function）不实现。
#ifndef CXX14_FUNCTIONAL_FUNCTION_OBJECTS_HPP
#define CXX14_FUNCTIONAL_FUNCTION_OBJECTS_HPP 1


#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>
#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/container/container.hpp>

namespace cxx14
{

namespace detail
{
namespace container
{

// GCC bits/stl_function.h 第 144 行 __is_transparent（C++14 分支）。
struct __is_transparent;  // undefined

template <>
struct greater<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  CXX14_DETAIL_CONSTEXPR
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t > __u;
  }
};

template <>
struct equal_to<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  CXX14_DETAIL_CONSTEXPR
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t == __u;
  }
};

template <>
struct not_equal_to<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  CXX14_DETAIL_CONSTEXPR
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t != __u;
  }
};

template <>
struct less_equal<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  CXX14_DETAIL_CONSTEXPR
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t <= __u;
  }
};

template <>
struct greater_equal<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  CXX14_DETAIL_CONSTEXPR
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t >= __u;
  }
};

template <>
struct logical_and<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  CXX14_DETAIL_CONSTEXPR
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t && __u;
  }
};

template <>
struct logical_or<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  CXX14_DETAIL_CONSTEXPR
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t || __u;
  }
};

template <>
struct logical_not<void>
{
  typedef __is_transparent is_transparent;

  template <typename _Tp>
  CXX14_DETAIL_CONSTEXPR
  bool
  operator()(const _Tp& __t) const
  {
    return !__t;
  }
};

} // namespace container
} // namespace detail

// 1.1.5（noexcept/异常规范）：C++14 透明（<void>）重载的异常规范是条件
// `noexcept(noexcept(expr))`，C++98 无法表达，故保留无规范并登记 B（GCC 6.4
// bits/stl_function.h:412-493/555-591；比较/逻辑运算可能抛，不可误加 CXX14_DETAIL_NOEXCEPT）。
// 非透明函数对象（less<T> 等）在 GCC 6.4 亦无 noexcept，本文件保持一致。

// cxx14::less：GCC bits/stl_function.h 第 381-405 行主模板逐段改造。
// C++14 透明比较器契约（docs/test-contract/functional.md #2）：主模板带
// `= void` 默认实参，使 `cxx14::less<>` 在 C++98/11/14 下都合法；空模板
// 实参选择下面的 less<void> 特化（透明语义），非空实参仍走同质比较。
template <typename _Tp = void>
struct less
{
  typedef _Tp first_argument_type;
  typedef _Tp second_argument_type;
  typedef bool result_type;

  CXX14_DETAIL_CONSTEXPR
  bool
  operator()(const _Tp& __x, const _Tp& __y) const
  {
    return __x < __y;
  }
};

// C++14 透明比较（less<void>）：返回 bool（C++98 无 decltype）。
template <>
struct less<void>
{
  typedef detail::container::__is_transparent is_transparent;

  template <typename _Tp, typename _Up>
  CXX14_DETAIL_CONSTEXPR
  bool
  operator()(const _Tp& __t, const _Up& __u) const
  {
    return __t < __u;
  }
};

} // namespace cxx14

#endif // CXX14_FUNCTIONAL_FUNCTION_OBJECTS_HPP
