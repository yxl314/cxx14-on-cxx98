#ifndef CXX14_DETAIL_MEMORY_POINTER_TRAITS_HPP
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/ptr_traits.h（third_party 只读参考），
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
#define CXX14_DETAIL_MEMORY_POINTER_TRAITS_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

// cxx14/detail/memory/pointer_traits.hpp —— pointer_traits（公共 <memory> 面）
//
// 来源：GCC 6.4 libstdc++ `bits/ptr_traits.h`（C++14 分支），保留
// `__get_first_arg` / `__replace_first_arg` / `__make_not_void` /
// `pointer_traits` / `pointer_traits<T*>` 结构与命名；C++98 无法使用变参
// 模板与别名模板，改用「首参探测 + rebind 结构」等价实现。
//
// 差异（近似方向，会误判）：C++98 不能对任意 `Template<T, Args...>` 做偏特化，
// 故对不提供 element_type 且非内建指针的「类模板指针」不支持自动取
// element_type；标准库/本库用到的指针（T*、智能指针）均覆盖。
// 详见 docs/cxx14差分-03-智能指针.md。

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/memory/traits_probe.hpp>
#include <cxx14/detail/container/memory.hpp> // cxx14::addressof（GCC: std::addressof）

namespace cxx14
{
namespace detail
{
namespace memory
{

// GCC: class __undefined;（用于「未探测到 element_type」的占位）
class __undefined;

// GCC: __get_first_arg_t<_Tp>：对指针类给出 element_type（缺失时 __undefined）
template<typename _Tp, bool = __has_element_type<_Tp>::value>
struct __pointer_element
{ typedef __undefined type; };

template<typename _Tp>
struct __pointer_element<_Tp, true>
{ typedef typename _Tp::element_type type; };

// GCC: __make_not_void = conditional<is_void<_Tp>::value, __undefined, _Tp>。
// 1.1.2 ref 轮修复：原实现只特化精确 `void`，而 `is_void` 对 const/volatile/
// const volatile void 同样成立；cv void 未映射到 __undefined 时，pointer_to 的
// 形参 `__make_not_void<element_type>::type&` 会形成 `const void&`（引用 void
// 非法），导致 pointer_traits<const void*>（及 volatile/cv void 指针、element_type
// 为 cv void 的花式指针）在**类实例化阶段**即硬错误——与 GCC 6.4 参考实现偏离。
template<typename _Tp>
struct __make_not_void
{ typedef typename conditional<is_void<_Tp>::value, __undefined, _Tp>::type type; };

// GCC: __detected_or_t<ptrdiff_t, __difference_type, _Ptr>
template<typename _Tp, bool = __has_difference_type<_Tp>::value>
struct __pointer_difference
{ typedef ::std::ptrdiff_t type; };

template<typename _Tp>
struct __pointer_difference<_Tp, true>
{ typedef typename _Tp::difference_type type; };

// GCC: __replace_first_arg：本库只支持「指针类自身提供 rebind<U>」的形态。
template<typename _Ptr, typename _Up, bool = true>
struct __pointer_rebind
{ };

// pointer_traits 主模板（GCC: bits/ptr_traits.h 主模板）
template<typename _Ptr>
struct pointer_traits
{
  typedef _Ptr pointer;
  typedef typename __pointer_element<_Ptr>::type element_type;
  typedef typename __pointer_difference<_Ptr>::type difference_type;

  template<typename _Up>
  struct rebind
  { typedef typename _Ptr::template rebind<_Up>::other other; };

  static pointer
  pointer_to(typename __make_not_void<element_type>::type& __e)
  { return _Ptr::pointer_to(__e); }
};

// pointer_traits<T*> 偏特化（GCC: 内建指针）
template<typename _Tp>
struct pointer_traits<_Tp*>
{
  typedef _Tp* pointer;
  typedef _Tp  element_type;
  typedef ::std::ptrdiff_t difference_type;

  template<typename _Up>
  struct rebind
  { typedef _Up* other; };

  // 1.1.5 P0：GCC 6.4 `bits/ptr_traits.h:141` 的 `pointer_to` 声明为
  // noexcept；体内只做 cxx14::addressof（本身 CXX14_DETAIL_NOEXCEPT），如实补 CXX14_DETAIL_NOEXCEPT
  // （C++11+ 下等价 noexcept(true)）。主模板 pointer_to 在 GCC 6.4 中
  // 无 noexcept，保持不标。
  static pointer
  pointer_to(typename __make_not_void<element_type>::type& __r) CXX14_DETAIL_NOEXCEPT
  { return cxx14::addressof(__r); }
};

// GCC: __ptr_rebind（便利别名）
template<typename _Ptr, typename _Tp>
struct __ptr_rebind
{ typedef typename pointer_traits<_Ptr>::template rebind<_Tp>::other type; };

} // namespace memory
} // namespace detail

// 公开面：cxx14::pointer_traits / cxx14::__ptr_rebind
using detail::memory::pointer_traits;
using detail::memory::__ptr_rebind;

} // namespace cxx14

#endif // CXX14_DETAIL_MEMORY_POINTER_TRAITS_HPP
