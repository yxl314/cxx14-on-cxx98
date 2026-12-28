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

#ifndef CXX14_DETAIL_SMART_PTR_DEFAULT_DELETE_HPP
#define CXX14_DETAIL_SMART_PTR_DEFAULT_DELETE_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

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

  template<typename _Tp>
    struct default_delete
    {
#if CXX14_TT_CXX11
      CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT = default;
#else
      CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT { }
#endif

      template<typename _Up, typename = typename
	       enable_if<is_convertible<_Up*, _Tp*>::value>::type>
	struct _Conv_enable
	{ typedef void type; };

      template<typename _Up>
        default_delete(const default_delete<_Up>&,
		       typename _Conv_enable<_Up>::type* = 0) CXX14_DETAIL_NOEXCEPT { }

      void
      operator()(_Tp* __ptr) const
      {
	CXX14_STATIC_ASSERT_DEPENDENT((!is_void<_Tp>::value), uptr_no_void);
	CXX14_STATIC_ASSERT_DEPENDENT((sizeof(_Tp) > 0), uptr_size_of);
	delete __ptr;
      }
    };

  template<typename _Tp>
    struct default_delete<_Tp[]>
    {
    public:
#if CXX14_TT_CXX11
      CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT = default;
#else
      CXX14_DETAIL_CONSTEXPR default_delete() CXX14_DETAIL_NOEXCEPT { }
#endif

      template<typename _Up, typename = typename
	       enable_if<is_convertible<_Up(*)[], _Tp(*)[]>::value>::type>
	struct _Conv_enable
	{ typedef void type; };

      template<typename _Up>
        default_delete(const default_delete<_Up[]>&,
		       typename _Conv_enable<_Up>::type* = 0) CXX14_DETAIL_NOEXCEPT { }

      template<typename _Up>
      typename enable_if<is_convertible<_Up(*)[], _Tp(*)[]>::value>::type
	operator()(_Up* __ptr) const
      {
	CXX14_STATIC_ASSERT_DEPENDENT((sizeof(_Tp) > 0), uptr_size_of_arr);
	delete [] __ptr;
      }
    };

}
}

namespace memory
{
using detail::memory::default_delete;
}

using detail::memory::default_delete;

}

#endif
