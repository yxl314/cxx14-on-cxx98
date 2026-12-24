#ifndef CXX14_DETAIL_MEMORY_USES_ALLOCATOR_HPP
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/uses_allocator.h（third_party 只读参考），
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
#define CXX14_DETAIL_MEMORY_USES_ALLOCATOR_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

// cxx14/detail/memory/uses_allocator.hpp —— uses_allocator / allocator_arg
//
// 来源：GCC 6.4 libstdc++ bits/uses_allocator.h（C++14 分支）；保留其名字与分派
// 结构（__erased_type / allocator_arg_t / allocator_arg / __uses_allocator_helper /
// uses_allocator / __uses_alloc_base/0/1/2 / __uses_alloc / __uses_alloc_t /
// __use_alloc）。
//
// C++98 词汇替换：= default / constexpr / noexcept 去掉；__void_t 探测 -> sizeof
// 重载探测；C++98 无 is_constructible<T, allocator_arg_t, Alloc, Args...>，采用
// GCC 语义近似：uses_allocator 为 true 时默认走「allocator 作为最后一个实参」
// （__uses_alloc2），只提供 allocator_arg 前置构造的类型需自身显式支持；变参
// _Args... 分派 -> 0~8 元定长 __uses_alloc 特化（这里只选构造器标记，不转发实参）。

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/container/allocator.hpp>
// cxx14::addressof（_Append_alloc 的 uses-allocator 构造需要）
#include <cxx14/detail/container/memory.hpp>

namespace cxx14
{
namespace detail
{
namespace memory
{

// GCC: __erased_type / __is_erased_or_convertible
struct __erased_type { };

template<typename _Alloc, typename _Tp>
struct __is_erased_or_convertible
  : cxx14::integral_constant<bool,
      cxx14::is_same<_Tp, __erased_type>::value
      || cxx14::is_convertible<_Alloc, _Tp>::value>
{ };

// GCC: __uses_allocator_helper（__void_t<typename _Tp::allocator_type> 探测）
template<typename _Tp>
struct __has_allocator_type
{
  template<typename _U> static char _S_test(typename _U::allocator_type*);
  template<typename _U> static char (&_S_test(...))[2];
  enum { value = sizeof(_S_test<_Tp>(0)) == 1 };
};

template<typename _Tp, typename _Alloc,
	 bool = __has_allocator_type<_Tp>::value>
struct __uses_allocator_helper
  : cxx14::false_type
{ };

template<typename _Tp, typename _Alloc>
struct __uses_allocator_helper<_Tp, _Alloc, true>
  : __is_erased_or_convertible<_Alloc, typename _Tp::allocator_type>
{ };

// [allocator.tag] allocator_arg_t / allocator_arg（GCC: C++14 原文）
struct allocator_arg_t
{
  // 1.1.3 特殊成员：GCC 6.4 为 `explicit allocator_arg_t() = default;`（显式且
  // 不抛）。C++98 无法写 `= default`，保留显式用户构造（阻断 `allocator_arg_t
  // x = {};` 的 C++14 禁止写法），补 CXX14_DETAIL_NOEXCEPT 使 is_nothrow_default_constructible
  // 对齐；trivial/POD 差异为 C++98 载体边界（见 docs/验证/1.1.3/memory.md）。
  // 1.1.6：C++14 模式补 CXX14_DETAIL_CONSTEXPR，使 allocator_arg_t 成为 literal
  // type、allocator_arg 可常量求值（对齐 GCC 6.4 / C++14 [allocator.tag]；C++98
  // 模式宏为空，保持原用户构造与 static const 对象，见 docs/验证/1.1.6/memory.md）。
  // 1.1.10 P0-1（task-251）：C++11+ 档按 GCC 6.4 `bits/uses_allocator.h:46` 改为
  // `explicit allocator_arg_t() = default;`：默认化但显式 → 仍阻断 `= {}` 复制列表
  // 初始化（与 std/GCC 6.4 同向），同时恢复 is_trivial / is_trivially_default_constructible
  // / is_pod（trivial 默认构造 + 平凡拷贝/析构），缺省构造仍为隐式 constexpr/noexcept；
  // C++98 档无 `= default`，保留原用户构造（非平凡/POD，B 边界不重开）。
#if CXX14_TT_CXX11
  explicit allocator_arg_t() = default;
#else
  explicit CXX14_DETAIL_CONSTEXPR allocator_arg_t() CXX14_DETAIL_NOEXCEPT { }
#endif
};

// GCC: constexpr allocator_arg_t allocator_arg = allocator_arg_t();
// C++14 模式为 constexpr；C++98 模式退化为 const 对象（每 TU 内部链接，语义等价）。
static CXX14_DETAIL_CONSTEXPR allocator_arg_t allocator_arg = allocator_arg_t();

// GCC: [allocator.uses.trait] uses_allocator
template<typename _Tp, typename _Alloc>
struct uses_allocator
  : __uses_allocator_helper<_Tp, _Alloc>
{ };

// 构造分派辅助（GCC: __uses_alloc_base/0/1/2）：__uses_alloc0 不需要 allocator
// （用 _Sink 吸收赋值，避免未使用警告）；__uses_alloc1 allocator 作前置实参
// （allocator_arg, alloc）；__uses_alloc2 allocator 作最后实参。
struct __uses_alloc_base { };

struct __uses_alloc0 : __uses_alloc_base
{
  struct _Sink { void operator=(const void*) { } } _M_a;
};

template<typename _Alloc>
struct __uses_alloc1 : __uses_alloc_base { const _Alloc* _M_a; };

template<typename _Alloc>
struct __uses_alloc2 : __uses_alloc_base { const _Alloc* _M_a; };

// GCC: template<bool, typename _Tp, typename _Alloc, typename... _Args>
//        struct __uses_alloc;
// C++98 无 is_constructible，按 GCC 语义的默认分支取 __uses_alloc2（allocator
// 末尾）；这是本库文档化的近似。
template<bool _Uses, typename _Tp, typename _Alloc>
struct __uses_alloc : __uses_alloc0
{ };

template<typename _Tp, typename _Alloc>
struct __uses_alloc<true, _Tp, _Alloc>
  : __uses_alloc2<_Alloc>
{ };

// GCC: __uses_alloc_t<_Tp, _Alloc, _Args...>
template<typename _Tp, typename _Alloc>
struct __uses_alloc_t
  : __uses_alloc<uses_allocator<_Tp, _Alloc>::value, _Tp, _Alloc>
{ typedef __uses_alloc<uses_allocator<_Tp, _Alloc>::value, _Tp, _Alloc> type; };

// GCC: __use_alloc(const _Alloc&)（0 实参构造分派）
template<typename _Tp, typename _Alloc>
inline typename __uses_alloc_t<_Tp, _Alloc>::type
__use_alloc(const _Alloc& __a)
{
  typedef typename __uses_alloc_t<_Tp, _Alloc>::type _Ret;
  _Ret __ret;
  __ret._M_a = cxx14::addressof(__a);
  return __ret;
}

} // namespace memory
} // namespace detail

// 公开面
using detail::memory::allocator_arg_t;
using detail::memory::allocator_arg;
using detail::memory::uses_allocator;

} // namespace cxx14

#endif // CXX14_DETAIL_MEMORY_USES_ALLOCATOR_HPP
