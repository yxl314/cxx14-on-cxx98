#ifndef CXX14_DETAIL_SMART_PTR_DEFAULT_DELETE_HPP
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ bits/unique_ptr.h（default_delete / default_delete<T[]>）（third_party 只读参考），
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
#define CXX14_DETAIL_SMART_PTR_DEFAULT_DELETE_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

// cxx14/smart_ptr/detail/default_delete.hpp —— default_delete 唯一实现源
//
// 来源：GCC 6.4 libstdc++ bits/unique_ptr.h 的 default_delete（C++14 分支）。
// 本头是唯一实现源：<cxx14/memory/memory.hpp> 与 <cxx14/smart_ptr/unique_ptr.hpp>
// 都只包含本头并转发同名实体，任意顺序包含都不会重定义。make_unique 不在本头
// （unique_ptr.hpp 的实体，末尾转发进 cxx14::memory）。

#include <cstddef>
#include <new>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/detail/platform/compiler/type_traits_language.hpp>

namespace cxx14
{
namespace detail
{
namespace memory
{

  /// Primary template of default_delete, used by unique_ptr
  template<typename _Tp>
    struct default_delete
    {
      /// Default constructor
      // 1.1.10 P0：GCC 6.4/标准 [unique.ptr.dltr.dflt] 为
      // `constexpr default_delete() noexcept = default;`（非用户提供 → trivial）。
      // C++11+ 档直接 `= default`（与 GCC 6.4 同形，is_trivial/is_pod 一致）；
      // C++98 无 `= default`，保留空体近似（trivial 默认构造纯 C++98 无法表达，
      // 登记 B；见 docs/验证/1.1.10/smart_ptr.md）。
#if CXX14_TT_CXX11
      CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT = default;
#else
      CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT { }
#endif

      /** @brief Converting constructor.
       *
       * Allows conversion from a deleter for arrays of another type, @p _Up,
       * only if @p _Up* is convertible to @p _Tp*.
       */
      // C++98 垫片：GCC 用函数模板的默认模板实参做 enable_if（C++11 特性），
      // C++98 不允许，改由类模板默认实参承载；声明行与 GCC 原文逐字一致。
      template<typename _Up, typename = typename
	       enable_if<is_convertible<_Up*, _Tp*>::value>::type>
	struct _Conv_enable
	{ typedef void type; };

      template<typename _Up>
        default_delete(const default_delete<_Up>&,
		       typename _Conv_enable<_Up>::type* = 0) CXX14_DETAIL_NOEXCEPT { }

      /// Calls @c delete @p __ptr
      void
      operator()(_Tp* __ptr) const
      {
	CXX14_STATIC_ASSERT_DEPENDENT((!is_void<_Tp>::value), uptr_no_void);
	CXX14_STATIC_ASSERT_DEPENDENT((sizeof(_Tp) > 0), uptr_size_of);
	delete __ptr;
      }
    };

  // LWG 缺陷
  // DR 740 - omit specialization for array objects with a compile time length
  /// Specialization for arrays, default_delete.
  template<typename _Tp>
    struct default_delete<_Tp[]>
    {
    public:
      /// Default constructor
      // 1.1.10 P0：GCC 6.4/标准 [unique.ptr.dltr.dflt] 为
      // `constexpr default_delete() noexcept = default;`（非用户提供 → trivial）。
      // C++11+ 档直接 `= default`（与 GCC 6.4 同形，is_trivial/is_pod 一致）；
      // C++98 无 `= default`，保留空体近似（trivial 默认构造纯 C++98 无法表达，
      // 登记 B；见 docs/验证/1.1.10/smart_ptr.md）。
#if CXX14_TT_CXX11
      CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT = default;
#else
      CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT { }
#endif

      /** @brief Converting constructor.
       *
       * Allows conversion from a deleter for arrays of another type, such as
       * a const-qualified version of @p _Tp.
       *
       * Conversions from types derived from @c _Tp are not allowed because
       * it is unsafe to @c delete[] an array of derived types through a
       * pointer to the base type.
       */
      // C++98 垫片：同主模板（函数模板默认实参 -> 类模板默认实参）。
      template<typename _Up, typename = typename
	       enable_if<is_convertible<_Up(*)[], _Tp(*)[]>::value>::type>
	struct _Conv_enable
	{ typedef void type; };

      template<typename _Up>
        default_delete(const default_delete<_Up[]>&,
		       typename _Conv_enable<_Up>::type* = 0) CXX14_DETAIL_NOEXCEPT { }

      /// Calls @c delete[] @p __ptr
      template<typename _Up>
      typename enable_if<is_convertible<_Up(*)[], _Tp(*)[]>::value>::type
	operator()(_Up* __ptr) const
      {
	CXX14_STATIC_ASSERT_DEPENDENT((sizeof(_Tp) > 0), uptr_size_of_arr);
	delete [] __ptr;
      }
    };

} // namespace memory
} // namespace detail

namespace memory
{
using detail::memory::default_delete;
} // namespace memory

// 顶层同名实体（GCC 原文在 std 命名空间；本库在 cxx14 顶层）。
using detail::memory::default_delete;

} // namespace cxx14

#endif // CXX14_DETAIL_SMART_PTR_DEFAULT_DELETE_HPP
