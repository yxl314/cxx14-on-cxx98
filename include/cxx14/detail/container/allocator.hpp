// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/allocator.h>（third_party 只读参考），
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

#ifndef CXX14_CONTAINER_ALLOCATOR_HPP
#define CXX14_CONTAINER_ALLOCATOR_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <limits>
#include <new>

#include <cxx14/detail/iterator/addressof.hpp>
#include <cxx14/detail/container/throw_helpers.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>

namespace cxx14
{
namespace detail
{
namespace container
{

using ::std::size_t;
using ::std::ptrdiff_t;

template<typename _Tp>
  inline _Tp*
  __addressof(_Tp& __r) CXX14_DETAIL_NOEXCEPT
  {
    return ::cxx14::addressof(__r);
  }

inline ::std::size_t
__aligned_default_align()
{ return CXX14_ALIGNOF(long double); }

inline void*
__aligned_alloc(::std::size_t __bytes, ::std::size_t __align)
{
  const ::std::size_t __limit = static_cast< ::std::size_t>(
    (::std::numeric_limits< ::std::ptrdiff_t>::max)());
  if (__align > __limit - sizeof(void*)
      || __bytes > __limit - __align - sizeof(void*))
    __throw_bad_alloc();

  void* __raw = ::std::malloc(__bytes + __align + sizeof(void*));
  if (__raw == 0)
    __throw_bad_alloc();
  ::std::size_t __p = reinterpret_cast< ::std::size_t>(__raw) + sizeof(void*);
  ::std::size_t __aligned = (__p + (__align - 1)) & ~(__align - 1);
  *reinterpret_cast<void**>(__aligned - sizeof(void*)) = __raw;
  return reinterpret_cast<void*>(__aligned);
}

inline void
__aligned_free(void* __p)
{ ::std::free(*reinterpret_cast<void**>(static_cast<char*>(__p) - sizeof(void*))); }

  template<typename _Tp>
    class new_allocator
    {
    public:
      typedef size_t     size_type;
      typedef ptrdiff_t  difference_type;
      typedef _Tp*       pointer;
      typedef const _Tp* const_pointer;
      typedef _Tp&       reference;
      typedef const _Tp& const_reference;
      typedef _Tp        value_type;

      template<typename _Tp1>
        struct rebind
        { typedef new_allocator<_Tp1> other; };

      typedef cxx14::true_type propagate_on_container_move_assignment;

      new_allocator()
      CXX14_DETAIL_NOEXCEPT
      { }

      new_allocator(const new_allocator&)
      CXX14_DETAIL_NOEXCEPT
      { }

#if CXX14_TT_CXX11
      new_allocator&
      operator=(const new_allocator&) = default;
#endif

      template<typename _Tp1>
        new_allocator(const new_allocator<_Tp1>&)
	CXX14_DETAIL_NOEXCEPT
	{ }

      ~new_allocator()
      CXX14_DETAIL_NOEXCEPT
      { }

      pointer
      address(reference __x) const
      CXX14_DETAIL_NOEXCEPT
      { return ::cxx14::detail::container::__addressof(__x); }

      const_pointer
      address(const_reference __x) const
      CXX14_DETAIL_NOEXCEPT
      { return ::cxx14::detail::container::__addressof(__x); }

      pointer
      allocate(size_type __n, const void* = static_cast<const void*>(0))
      {
	if (__n > this->max_size())
	  __throw_bad_alloc();

	if (CXX14_ALIGNOF(_Tp) > ::cxx14::detail::container::__aligned_default_align())
	  return static_cast<_Tp*>(
	      ::cxx14::detail::container::__aligned_alloc(
		  __n * sizeof(_Tp), CXX14_ALIGNOF(_Tp)));

	return static_cast<_Tp*>(::operator new(__n * sizeof(_Tp)));
      }

      void
      deallocate(pointer __p, size_type)
      {
	if (CXX14_ALIGNOF(_Tp) > ::cxx14::detail::container::__aligned_default_align())
	  ::cxx14::detail::container::__aligned_free(__p);
	else
	  ::operator delete(__p);
      }

      size_type
      max_size() const
      CXX14_DETAIL_NOEXCEPT
      {
	if (CXX14_ALIGNOF(_Tp) > ::cxx14::detail::container::__aligned_default_align())
	  return (size_t(-1) - CXX14_ALIGNOF(_Tp) - sizeof(void*)) / sizeof(_Tp);
	return size_t(-1) / sizeof(_Tp);
      }

#if CXX14_TT_CXX11
      template<typename _Up, typename... _Args>
	void
	construct(_Up* __p, _Args&&... __args)
	{ ::new((void *)__p) _Up(static_cast<_Args&&>(__args)...); }

      template<typename _Up>
	void
	destroy(_Up* __p) { __p->~_Up(); }
#else
      void
      construct(pointer __p, const _Tp& __val)
      { ::new((void *)__p) _Tp(__val); }

      template<typename _Up, typename _A1>
	void
	construct(_Up* __p, const _A1& __a1)
	{ ::new((void *)__p) _Up(__a1); }

      template<typename _Up, typename _A1>
	void
	construct(_Up* __p, _A1& __a1)
	{ ::new((void *)__p) _Up(__a1); }

      void
      destroy(pointer __p) { __p->~_Tp(); }
#endif
    };

  template<typename _Tp>
    inline bool
    operator==(const new_allocator<_Tp>&, const new_allocator<_Tp>&)
    { return true; }

  template<typename _Tp>
    inline bool
    operator!=(const new_allocator<_Tp>&, const new_allocator<_Tp>&)
    { return false; }


template<typename _Tp>
  class __allocator_base : public new_allocator<_Tp>
  {
  public:
    __allocator_base()
    CXX14_DETAIL_NOEXCEPT
    { }

    __allocator_base(const __allocator_base& __a)
    CXX14_DETAIL_NOEXCEPT
    : new_allocator<_Tp>(__a)
    { }

#if CXX14_TT_CXX11
    __allocator_base&
    operator=(const __allocator_base&) = default;
#endif
  };

  template<typename _Tp>
    class allocator: public __allocator_base<_Tp>
    {
   public:
      typedef size_t     size_type;
      typedef ptrdiff_t  difference_type;
      typedef _Tp*       pointer;
      typedef const _Tp* const_pointer;
      typedef _Tp&       reference;
      typedef const _Tp& const_reference;
      typedef _Tp        value_type;

      template<typename _Tp1>
        struct rebind
        { typedef allocator<_Tp1> other; };

      typedef cxx14::true_type propagate_on_container_move_assignment;

      typedef cxx14::true_type is_always_equal;

      allocator() CXX14_DETAIL_NOEXCEPT { }

      allocator(const allocator& __a) CXX14_DETAIL_NOEXCEPT
      : __allocator_base<_Tp>(__a) { }

#if CXX14_TT_CXX11
      allocator&
      operator=(const allocator&) = default;
#endif

      template<typename _Tp1>
        allocator(const allocator<_Tp1>&) CXX14_DETAIL_NOEXCEPT { }

      ~allocator() CXX14_DETAIL_NOEXCEPT { }

    };

  template<>
    class allocator<void>
    {
    public:
      typedef size_t      size_type;
      typedef ptrdiff_t   difference_type;
      typedef void*       pointer;
      typedef const void* const_pointer;
      typedef void        value_type;

      template<typename _Tp1>
        struct rebind
        { typedef allocator<_Tp1> other; };

      typedef cxx14::true_type propagate_on_container_move_assignment;

      typedef cxx14::true_type is_always_equal;
    };


  template<typename _T1, typename _T2>
    inline bool
    operator==(const allocator<_T1>&, const allocator<_T2>&)
    CXX14_DETAIL_NOEXCEPT
    { return true; }

  template<typename _Tp>
    inline bool
    operator==(const allocator<_Tp>&, const allocator<_Tp>&)
    CXX14_DETAIL_NOEXCEPT
    { return true; }

  template<typename _T1, typename _T2>
    inline bool
    operator!=(const allocator<_T1>&, const allocator<_T2>&)
    CXX14_DETAIL_NOEXCEPT
    { return false; }

  template<typename _Tp>
    inline bool
    operator!=(const allocator<_Tp>&, const allocator<_Tp>&)
    CXX14_DETAIL_NOEXCEPT
    { return false; }

  template<typename _Alloc, bool = cxx14::is_empty<_Alloc>::value>
    struct __alloc_swap
    { static void _S_do_it(_Alloc&, _Alloc&) CXX14_DETAIL_NOEXCEPT { } };

  template<typename _Alloc>
    struct __alloc_swap<_Alloc, false>
    {
      static void
      _S_do_it(_Alloc& __one, _Alloc& __two) CXX14_DETAIL_NOEXCEPT
      {
	if (__one != __two)
	  ::std::swap(__one, __two);
      }
    };

  template<typename _Alloc, bool = cxx14::is_empty<_Alloc>::value>
    struct __alloc_neq
    {
      static bool
      _S_do_it(const _Alloc&, const _Alloc&)
      { return false; }
    };

  template<typename _Alloc>
    struct __alloc_neq<_Alloc, false>
    {
      static bool
      _S_do_it(const _Alloc& __one, const _Alloc& __two)
      { return __one != __two; }
    };

template<typename _Alloc>
  struct __has_pocca
  {
    template<typename _A>
      static char _S_test(typename _A::propagate_on_container_copy_assignment*);
    template<typename _A>
      static char (&_S_test(...))[2];
    enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
  };

template<typename _Alloc, bool = __has_pocca<_Alloc>::value>
  struct __pocca_select
  { typedef cxx14::false_type type; };

template<typename _Alloc>
  struct __pocca_select<_Alloc, true>
  { typedef typename _Alloc::propagate_on_container_copy_assignment type; };

template<typename _Alloc>
  struct __has_pocma
  {
    template<typename _A>
      static char _S_test(typename _A::propagate_on_container_move_assignment*);
    template<typename _A>
      static char (&_S_test(...))[2];
    enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
  };

template<typename _Alloc, bool = __has_pocma<_Alloc>::value>
  struct __pocma_select
  { typedef cxx14::false_type type; };

template<typename _Alloc>
  struct __pocma_select<_Alloc, true>
  { typedef typename _Alloc::propagate_on_container_move_assignment type; };

template<typename _Alloc>
  struct __has_pocs
  {
    template<typename _A>
      static char _S_test(typename _A::propagate_on_container_swap*);
    template<typename _A>
      static char (&_S_test(...))[2];
    enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
  };

template<typename _Alloc, bool = __has_pocs<_Alloc>::value>
  struct __pocs_select
  { typedef cxx14::false_type type; };

template<typename _Alloc>
  struct __pocs_select<_Alloc, true>
  { typedef typename _Alloc::propagate_on_container_swap type; };

template<typename _Alloc>
  struct __has_select
  {
    template<typename _U>
      static char _S_test(char (*)[sizeof(((const _U*)0)
	->select_on_container_copy_construction())]);
    template<typename _U> static char (&_S_test(...))[2];
    enum { value = sizeof(_S_test<_Alloc>(0)) == 1 };
  };

template<typename _Alloc, bool = __has_select<_Alloc>::value>
  struct __select_select
  {
    static _Alloc _S_select(const _Alloc& __a) { return __a; }
  };
template<typename _Alloc>
  struct __select_select<_Alloc, true>
  {
    static _Alloc _S_select(const _Alloc& __a)
    { return __a.select_on_container_copy_construction(); }
  };

namespace alloc_rebind_detail
{

template<typename _Alloc, typename _Up>
  struct __has_rebind
  {
    template<typename _A, typename _U>
      static char _S_test(typename _A::template rebind<_U>::other*);
    template<typename _A, typename _U>
      static char (&_S_test(...))[2];
    enum { value = sizeof(_S_test<_Alloc, _Up>(0)) == 1 };
  };

template<typename _Alloc, typename _Up,
	 bool = __has_rebind<_Alloc, _Up>::value>
  struct __alloc_rebind_impl
  { };

template<typename _Alloc, typename _Up>
  struct __alloc_rebind_impl<_Alloc, _Up, true>
  { typedef typename _Alloc::template rebind<_Up>::other type; };

template<template<typename> class _Tmpl, typename _Tp, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp>, _Up, false>
  { typedef _Tmpl<_Up> type; };

template<template<typename, typename> class _Tmpl, typename _Tp, typename _A1, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp, _A1>, _Up, false>
  { typedef _Tmpl<_Up, _A1> type; };

template<template<typename, typename, typename> class _Tmpl, typename _Tp, typename _A1, typename _A2, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp, _A1, _A2>, _Up, false>
  { typedef _Tmpl<_Up, _A1, _A2> type; };

template<template<typename, typename, typename, typename> class _Tmpl, typename _Tp, typename _A1, typename _A2, typename _A3, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp, _A1, _A2, _A3>, _Up, false>
  { typedef _Tmpl<_Up, _A1, _A2, _A3> type; };

template<template<typename, typename, typename, typename, typename> class _Tmpl, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp, _A1, _A2, _A3, _A4>, _Up, false>
  { typedef _Tmpl<_Up, _A1, _A2, _A3, _A4> type; };

template<template<typename, typename, typename, typename, typename, typename> class _Tmpl, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp, _A1, _A2, _A3, _A4, _A5>, _Up, false>
  { typedef _Tmpl<_Up, _A1, _A2, _A3, _A4, _A5> type; };

template<template<typename, typename, typename, typename, typename, typename, typename> class _Tmpl, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp, _A1, _A2, _A3, _A4, _A5, _A6>, _Up, false>
  { typedef _Tmpl<_Up, _A1, _A2, _A3, _A4, _A5, _A6> type; };

template<template<typename, typename, typename, typename, typename, typename, typename, typename> class _Tmpl, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Up>
  struct __alloc_rebind_impl<_Tmpl<_Tp, _A1, _A2, _A3, _A4, _A5, _A6, _A7>, _Up, false>
  { typedef _Tmpl<_Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7> type; };

}

template<typename _Alloc, typename _Up>
  struct __alloc_rebind : alloc_rebind_detail::__alloc_rebind_impl<_Alloc, _Up>
  { };


template<typename _Alloc, typename _Tp>
  struct __alloc_has_construct0
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T>
      static auto
      _S_test(_A* __a, _T* __p, ...) -> decltype((__a->construct(__p), char()));
#else
    template<typename _A, typename _T>
      static char
      _S_test(_A* __a, _T* __p,
              char (*)[sizeof((__a->construct(__p), 0))]);
#endif
    template<typename _A, typename _T>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp>((_Alloc*)0, (_Tp*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1>
  struct __alloc_has_construct1
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, ...) -> decltype((__a->construct(__p, *__b1), char()));
#else
    template<typename _A, typename _T, typename _B1>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1,
              char (*)[sizeof((__a->construct(__p, *__b1), 0))]);
#endif
    template<typename _A, typename _T, typename _B1>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1>((_Alloc*)0, (_Tp*)0, (_A1*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1, typename _A2>
  struct __alloc_has_construct2
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1, typename _B2>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, ...) -> decltype((__a->construct(__p, *__b1, *__b2), char()));
#else
    template<typename _A, typename _T, typename _B1, typename _B2>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2,
              char (*)[sizeof((__a->construct(__p, *__b1, *__b2), 0))]);
#endif
    template<typename _A, typename _T, typename _B1, typename _B2>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1, _A2>((_Alloc*)0, (_Tp*)0, (_A1*)0, (_A2*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3>
  struct __alloc_has_construct3
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, ...) -> decltype((__a->construct(__p, *__b1, *__b2, *__b3), char()));
#else
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3,
              char (*)[sizeof((__a->construct(__p, *__b1, *__b2, *__b3), 0))]);
#endif
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1, _A2, _A3>((_Alloc*)0, (_Tp*)0, (_A1*)0, (_A2*)0, (_A3*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4>
  struct __alloc_has_construct4
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, ...) -> decltype((__a->construct(__p, *__b1, *__b2, *__b3, *__b4), char()));
#else
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4,
              char (*)[sizeof((__a->construct(__p, *__b1, *__b2, *__b3, *__b4), 0))]);
#endif
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1, _A2, _A3, _A4>((_Alloc*)0, (_Tp*)0, (_A1*)0, (_A2*)0, (_A3*)0, (_A4*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  struct __alloc_has_construct5
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5, ...) -> decltype((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5), char()));
#else
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5,
              char (*)[sizeof((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5), 0))]);
#endif
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1, _A2, _A3, _A4, _A5>((_Alloc*)0, (_Tp*)0, (_A1*)0, (_A2*)0, (_A3*)0, (_A4*)0, (_A5*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  struct __alloc_has_construct6
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5, _B6* __b6, ...) -> decltype((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5, *__b6), char()));
#else
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5, _B6* __b6,
              char (*)[sizeof((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5, *__b6), 0))]);
#endif
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1, _A2, _A3, _A4, _A5, _A6>((_Alloc*)0, (_Tp*)0, (_A1*)0, (_A2*)0, (_A3*)0, (_A4*)0, (_A5*)0, (_A6*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  struct __alloc_has_construct7
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5, _B6* __b6, _B7* __b7, ...) -> decltype((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5, *__b6, *__b7), char()));
#else
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5, _B6* __b6, _B7* __b7,
              char (*)[sizeof((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5, *__b6, *__b7), 0))]);
#endif
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1, _A2, _A3, _A4, _A5, _A6, _A7>((_Alloc*)0, (_Tp*)0, (_A1*)0, (_A2*)0, (_A3*)0, (_A4*)0, (_A5*)0, (_A6*)0, (_A7*)0, 0)) == 1
    };
  };

template<typename _Alloc, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  struct __alloc_has_construct8
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7, typename _B8>
      static auto
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5, _B6* __b6, _B7* __b7, _B8* __b8, ...) -> decltype((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5, *__b6, *__b7, *__b8), char()));
#else
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7, typename _B8>
      static char
      _S_test(_A* __a, _T* __p, _B1* __b1, _B2* __b2, _B3* __b3, _B4* __b4, _B5* __b5, _B6* __b6, _B7* __b7, _B8* __b8,
              char (*)[sizeof((__a->construct(__p, *__b1, *__b2, *__b3, *__b4, *__b5, *__b6, *__b7, *__b8), 0))]);
#endif
    template<typename _A, typename _T, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7, typename _B8>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>((_Alloc*)0, (_Tp*)0, (_A1*)0, (_A2*)0, (_A3*)0, (_A4*)0, (_A5*)0, (_A6*)0, (_A7*)0, (_A8*)0, 0)) == 1
    };
  };

template <typename _Tp>
  struct __alloc_is_move_tag : public cxx14::false_type
  {
  };

template <typename _Tp>
  struct __alloc_is_move_tag<cxx14::tag<_Tp> > : public cxx14::true_type
  {
  };

template <typename _Tp>
  struct __alloc_is_move_tag<const _Tp> : public __alloc_is_move_tag<_Tp>
  {
  };

template<typename _Alloc, typename _Tp>
  struct __alloc_has_destroy
  {
#if CXX14_COMPILER_MSVC
    template<typename _A, typename _T>
      static auto
      _S_test(_A* __a, _T* __p, ...) -> decltype((__a->destroy(__p), char()));
#else
    template<typename _A, typename _T>
      static char
      _S_test(_A* __a, _T* __p,
              char (*)[sizeof((__a->destroy(__p), 0))]);
#endif
    template<typename _A, typename _T>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp>((_Alloc*)0, (_Tp*)0, 0)) == 1
    };
  };


#if CXX14_COMPILER_MSVC
# pragma warning(push)
# pragma warning(disable: 4180)
#endif
template<typename _Alloc, typename _Up, bool = __alloc_has_construct0<_Alloc, _Up>::value>
  struct __alloc_construct_dispatch0
  {
    static void
    _S_do(_Alloc& __a, _Up* __p)
    { __a.construct(__p); }
  };

template<typename _Alloc, typename _Up>
  struct __alloc_construct_dispatch0<_Alloc, _Up, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p)
    { ::new (const_cast<void *>(static_cast<const void *>(__p))) _Up(); }
  };

template<typename _Alloc, typename _Up, typename _A1, bool = __alloc_has_construct1<_Alloc, _Up, _A1>::value && !__alloc_is_move_tag<_A1>::value>
  struct __alloc_construct_dispatch1
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1)
    { __a.construct(__p, __a1); }
  };

template<typename _Alloc, typename _Up, typename _A1>
  struct __alloc_construct_dispatch1<_Alloc, _Up, _A1, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_1(_A1)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, bool = __alloc_has_construct2<_Alloc, _Up, _A1, _A2>::value && !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value>
  struct __alloc_construct_dispatch2
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2)
    { __a.construct(__p, __a1, __a2); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2>
  struct __alloc_construct_dispatch2<_Alloc, _Up, _A1, _A2, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1, const _A2& __a2)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_2(_A1, _A2)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, bool = __alloc_has_construct3<_Alloc, _Up, _A1, _A2, _A3>::value && !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value>
  struct __alloc_construct_dispatch3
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3)
    { __a.construct(__p, __a1, __a2, __a3); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3>
  struct __alloc_construct_dispatch3<_Alloc, _Up, _A1, _A2, _A3, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_3(_A1, _A2, _A3)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, bool = __alloc_has_construct4<_Alloc, _Up, _A1, _A2, _A3, _A4>::value && !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value>
  struct __alloc_construct_dispatch4
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
    { __a.construct(__p, __a1, __a2, __a3, __a4); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4>
  struct __alloc_construct_dispatch4<_Alloc, _Up, _A1, _A2, _A3, _A4, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_4(_A1, _A2, _A3, _A4)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, bool = __alloc_has_construct5<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5>::value && !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value>
  struct __alloc_construct_dispatch5
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  struct __alloc_construct_dispatch5<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_5(_A1, _A2, _A3, _A4, _A5)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, bool = __alloc_has_construct6<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6>::value && !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value && !__alloc_is_move_tag<_A6>::value>
  struct __alloc_construct_dispatch6
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5, __a6); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  struct __alloc_construct_dispatch6<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_6(_A1, _A2, _A3, _A4, _A5, _A6)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5, __a6);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, bool = __alloc_has_construct7<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7>::value && !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value && !__alloc_is_move_tag<_A6>::value && !__alloc_is_move_tag<_A7>::value>
  struct __alloc_construct_dispatch7
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5, __a6, __a7); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  struct __alloc_construct_dispatch7<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_7(_A1, _A2, _A3, _A4, _A5, _A6, _A7)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5, __a6, __a7);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, bool = __alloc_has_construct8<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>::value && !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value && !__alloc_is_move_tag<_A6>::value && !__alloc_is_move_tag<_A7>::value && !__alloc_is_move_tag<_A8>::value>
  struct __alloc_construct_dispatch8
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  struct __alloc_construct_dispatch8<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_8(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
    }
  };

template<typename _Alloc, typename _Up, typename _A1,
	 bool = __alloc_has_construct1<_Alloc, _Up, _A1>::value>
  struct __alloc_construct_refdispatch1
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1)
    { __a.construct(__p, __a1); }
  };

template<typename _Alloc, typename _Up, typename _A1>
  struct __alloc_construct_refdispatch1<_Alloc, _Up, _A1, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_1(_A1&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2,
	 bool = __alloc_has_construct2<_Alloc, _Up, _A1, _A2>::value>
  struct __alloc_construct_refdispatch2
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2)
    { __a.construct(__p, __a1, __a2); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2>
  struct __alloc_construct_refdispatch2<_Alloc, _Up, _A1, _A2, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1, _A2& __a2)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_2(_A1&, _A2&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3,
	 bool = __alloc_has_construct3<_Alloc, _Up, _A1, _A2, _A3>::value>
  struct __alloc_construct_refdispatch3
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3)
    { __a.construct(__p, __a1, __a2, __a3); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3>
  struct __alloc_construct_refdispatch3<_Alloc, _Up, _A1, _A2, _A3, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_3(_A1&, _A2&, _A3&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4,
	 bool = __alloc_has_construct4<_Alloc, _Up, _A1, _A2, _A3, _A4>::value>
  struct __alloc_construct_refdispatch4
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
    { __a.construct(__p, __a1, __a2, __a3, __a4); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4>
  struct __alloc_construct_refdispatch4<_Alloc, _Up, _A1, _A2, _A3, _A4, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_4(_A1&, _A2&, _A3&, _A4&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,
	 bool = __alloc_has_construct5<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5>::value>
  struct __alloc_construct_refdispatch5
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  struct __alloc_construct_refdispatch5<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_5(_A1&, _A2&, _A3&, _A4&, _A5&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6,
	 bool = __alloc_has_construct6<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6>::value>
  struct __alloc_construct_refdispatch6
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5, __a6); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  struct __alloc_construct_refdispatch6<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_6(_A1&, _A2&, _A3&, _A4&, _A5&, _A6&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5, __a6);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7,
	 bool = __alloc_has_construct7<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7>::value>
  struct __alloc_construct_refdispatch7
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5, __a6, __a7); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  struct __alloc_construct_refdispatch7<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_7(_A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5, __a6, __a7);
    }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8,
	 bool = __alloc_has_construct8<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>::value>
  struct __alloc_construct_refdispatch8
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
    { __a.construct(__p, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }
  };

template<typename _Alloc, typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  struct __alloc_construct_refdispatch8<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
    {
      typedef cxx14::variadic::construct<_Up, CXX14_TYPELIST_8(_A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&, _A8&)> _C;
      _C::in_place(const_cast<void *>(static_cast<const void *>(__p)), __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
    }
  };

#if CXX14_COMPILER_MSVC
# pragma warning(pop)
#endif

template<typename _Alloc, typename _Up, bool = __alloc_has_destroy<_Alloc, _Up>::value>
  struct __alloc_destroy_dispatch
  {
    static void
    _S_do(_Alloc& __a, _Up* __p)
    { __a.destroy(__p); }
  };

template<typename _Alloc, typename _Up>
  struct __alloc_destroy_dispatch<_Alloc, _Up, false>
  {
    static void
    _S_do(_Alloc&, _Up* __p)
    { __p->~_Up(); }
  };

#if CXX14_TT_CXX11
template<typename _Alloc, typename _Tp, typename... _Args>
  struct __alloc_has_construct_fwd
  {
    template<typename _A, typename _T, typename... _B>
      static auto
      _S_test(int) -> decltype(
	  (static_cast<_A*>(0)->construct(static_cast<_T*>(0),
		static_cast<_Args&&>(*static_cast<_B*>(0))...),
	   char()));
    template<typename _A, typename _T, typename... _B>
      static char (&_S_test(...))[2];
    enum
    {
      value = sizeof(_S_test<_Alloc, _Tp, typename cxx14::remove_reference<_Args>::type...>(0)) == 1
    };
  };

template<typename _Alloc, typename _Up, bool, typename... _Args>
  struct __alloc_construct_fwd_impl;

template<typename _Alloc, typename _Up, typename... _Args>
  struct __alloc_construct_fwd_impl<_Alloc, _Up, true, _Args...>
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _Args&&... __args)
    { __a.construct(__p, static_cast<_Args&&>(__args)...); }
  };

template<typename _Alloc, typename _Up, typename... _Args>
  struct __alloc_construct_fwd_impl<_Alloc, _Up, false, _Args...>
  {
    static void
    _S_do(_Alloc&, _Up* __p, _Args&&... __args)
    {
      ::new (const_cast<void *>(static_cast<const void *>(__p)))
	_Up(static_cast<_Args&&>(__args)...);
    }
  };

template<typename _Alloc, typename _Up, typename... _Args>
  struct __alloc_construct_fwd
  {
    static void
    _S_do(_Alloc& __a, _Up* __p, _Args&&... __args)
    {
      __alloc_construct_fwd_impl<_Alloc, _Up,
	  __alloc_has_construct_fwd<_Alloc, _Up, _Args...>::value,
	  _Args...>::_S_do(__a, __p, static_cast<_Args&&>(__args)...);
    }
  };
#endif

template<typename _Alloc>
  struct __alloc_construct_ops
  {
#if CXX14_TT_CXX11
    template<typename _Up, typename... _Args>
      static void
      construct(_Alloc& __a, _Up* __p, _Args&&... __args)
      {
	__alloc_construct_fwd<_Alloc, _Up, _Args...>::_S_do(
	    __a, __p, static_cast<_Args&&>(__args)...);
      }
#else
    template<typename _Up>
      static void
      construct(_Alloc& __a, _Up* __p)
      { __alloc_construct_dispatch0<_Alloc, _Up>::_S_do(__a, __p); }

    template<typename _Up, typename _A1>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1)
      { __alloc_construct_dispatch1<_Alloc, _Up, _A1>::_S_do(__a, __p, __a1); }

    template<typename _Up, typename _A1, typename _A2>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2)
      {
	__alloc_construct_dispatch2<_Alloc, _Up, _A1, _A2>::_S_do(
	    __a, __p, __a1, __a2);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2,
		const _A3& __a3)
      {
	__alloc_construct_dispatch3<_Alloc, _Up, _A1, _A2, _A3>::_S_do(
	    __a, __p, __a1, __a2, __a3);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3,
	     typename _A4>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2,
		const _A3& __a3, const _A4& __a4)
      {
	__alloc_construct_dispatch4<_Alloc, _Up, _A1, _A2, _A3, _A4>::_S_do(
	    __a, __p, __a1, __a2, __a3, __a4);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2,
		const _A3& __a3, const _A4& __a4, const _A5& __a5)
      {
	__alloc_construct_dispatch5<_Alloc, _Up, _A1, _A2, _A3, _A4,
				    _A5>::_S_do(__a, __p, __a1, __a2, __a3,
						__a4, __a5);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5, typename _A6>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2,
		const _A3& __a3, const _A4& __a4, const _A5& __a5,
		const _A6& __a6)
      {
	__alloc_construct_dispatch6<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5,
				    _A6>::_S_do(__a, __p, __a1, __a2, __a3,
						__a4, __a5, __a6);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5, typename _A6, typename _A7>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2,
		const _A3& __a3, const _A4& __a4, const _A5& __a5,
		const _A6& __a6, const _A7& __a7)
      {
	__alloc_construct_dispatch7<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5,
				    _A6, _A7>::_S_do(__a, __p, __a1, __a2,
						     __a3, __a4, __a5, __a6,
						     __a7);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3,
	     typename _A4, typename _A5, typename _A6, typename _A7,
	     typename _A8>
      static void
      construct(_Alloc& __a, _Up* __p, const _A1& __a1, const _A2& __a2,
		const _A3& __a3, const _A4& __a4, const _A5& __a5,
		const _A6& __a6, const _A7& __a7, const _A8& __a8)
      {
	__alloc_construct_dispatch8<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5,
				    _A6, _A7, _A8>::_S_do(
	    __a, __p, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
      }

    template<typename _Up, typename _A1>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1)
      {
	__alloc_construct_refdispatch1<_Alloc, _Up, _A1>::_S_do(
	    __a, __p, __a1);
      }

    template<typename _Up, typename _A1, typename _A2>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2)
      {
	__alloc_construct_refdispatch2<_Alloc, _Up, _A1, _A2>::_S_do(
	    __a, __p, __a1, __a2);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3)
      {
	__alloc_construct_refdispatch3<_Alloc, _Up, _A1, _A2, _A3>::_S_do(
	    __a, __p, __a1, __a2, __a3);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3, typename _A4>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
      {
	__alloc_construct_refdispatch4<_Alloc, _Up, _A1, _A2, _A3, _A4>::_S_do(
	    __a, __p, __a1, __a2, __a3, __a4);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
      {
	__alloc_construct_refdispatch5<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5>::_S_do(
	    __a, __p, __a1, __a2, __a3, __a4, __a5);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value && !__alloc_is_move_tag<_A6>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
      {
	__alloc_construct_refdispatch6<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6>::_S_do(
	    __a, __p, __a1, __a2, __a3, __a4, __a5, __a6);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value && !__alloc_is_move_tag<_A6>::value && !__alloc_is_move_tag<_A7>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
      {
	__alloc_construct_refdispatch7<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7>::_S_do(
	    __a, __p, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
      }

    template<typename _Up, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
      static typename cxx14::enable_if<
	  !__alloc_is_move_tag<_A1>::value && !__alloc_is_move_tag<_A2>::value && !__alloc_is_move_tag<_A3>::value && !__alloc_is_move_tag<_A4>::value && !__alloc_is_move_tag<_A5>::value && !__alloc_is_move_tag<_A6>::value && !__alloc_is_move_tag<_A7>::value && !__alloc_is_move_tag<_A8>::value, void>::type
      construct(_Alloc& __a, _Up* __p, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
      {
	__alloc_construct_refdispatch8<_Alloc, _Up, _A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8>::_S_do(
	    __a, __p, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
      }
#endif

    template<typename _Up>
      static void
      destroy(_Alloc& __a, _Up* __p)
      { __alloc_destroy_dispatch<_Alloc, _Up>::_S_do(__a, __p); }
  };

template<typename _Alloc>
  struct allocator_traits : public __alloc_construct_ops<_Alloc>
  {
    typedef _Alloc allocator_type;
    typedef typename _Alloc::value_type value_type;
    typedef typename _Alloc::pointer pointer;
    typedef typename _Alloc::const_pointer const_pointer;
    typedef void* void_pointer;
    typedef const void* const_void_pointer;
    typedef typename _Alloc::difference_type difference_type;
    typedef typename _Alloc::size_type size_type;

    typedef typename __pocca_select<_Alloc>::type
      propagate_on_container_copy_assignment;
    typedef typename __pocma_select<_Alloc>::type
      propagate_on_container_move_assignment;
    typedef typename __pocs_select<_Alloc>::type
      propagate_on_container_swap;
    typedef cxx14::integral_constant<bool, cxx14::is_empty<_Alloc>::value>
      is_always_equal;

  private:

  public:

    static pointer
    allocate(_Alloc& __a, size_type __n)
    { return __a.allocate(__n); }

    static void
    deallocate(_Alloc& __a, pointer __p, size_type __n)
    { __a.deallocate(__p, __n); }

    static size_type
    max_size(const _Alloc& __a)
    CXX14_DETAIL_NOEXCEPT
    { return __a.max_size(); }

    static _Alloc
    select_on_container_copy_construction(const _Alloc& __rhs)
    { return __select_select<_Alloc>::_S_select(__rhs); }

  };

template<typename _Alloc>
  void
  __do_alloc_on_swap(_Alloc& __one, _Alloc& __two, cxx14::true_type)
  { ::std::swap(__one, __two); }

template<typename _Alloc>
  void
  __do_alloc_on_swap(_Alloc&, _Alloc&, cxx14::false_type)
  { }

template<typename _Alloc>
  void
  __alloc_on_swap(_Alloc& __one, _Alloc& __two)
  {
    typedef typename allocator_traits<_Alloc>::propagate_on_container_swap
      __pocs;
    __do_alloc_on_swap(__one, __two, __pocs());
  }

template<typename _Alloc>
  void
  __do_alloc_on_copy(_Alloc& __one, const _Alloc& __two, cxx14::true_type)
  { __one = __two; }

template<typename _Alloc>
  void
  __do_alloc_on_copy(_Alloc&, const _Alloc&, cxx14::false_type)
  { }

template<typename _Alloc>
  void
  __alloc_on_copy(_Alloc& __one, const _Alloc& __two)
  {
    typedef typename allocator_traits<_Alloc>::propagate_on_container_copy_assignment
      __pocca;
    __do_alloc_on_copy(__one, __two, __pocca());
  }

template<typename _Alloc>
  _Alloc
  __alloc_on_copy(const _Alloc& __a)
  { return allocator_traits<_Alloc>::select_on_container_copy_construction(__a); }

template<typename _Alloc>
  void
  __do_alloc_on_move(_Alloc& __one, _Alloc& __two, cxx14::true_type)
  { __one = __two; }

template<typename _Alloc>
  void
  __do_alloc_on_move(_Alloc&, _Alloc&, cxx14::false_type)
  { }

template<typename _Alloc>
  void
  __alloc_on_move(_Alloc& __one, _Alloc& __two)
  {
    typedef typename allocator_traits<_Alloc>::propagate_on_container_move_assignment
      __pocma;
    __do_alloc_on_move(__one, __two, __pocma());
  }

template<typename _Alloc>
  struct __alloc_traits : public allocator_traits<_Alloc>
  {
    static _Alloc
    _S_select_on_copy(const _Alloc& __a)
    { return allocator_traits<_Alloc>::select_on_container_copy_construction(__a); }

    static void
    _S_on_swap(_Alloc& __one, _Alloc& __two)
    { __alloc_on_swap(__one, __two); }

    static void
    _S_on_copy(_Alloc& __one, const _Alloc& __two)
    { __alloc_on_copy(__one, __two); }

    static void
    _S_on_move(_Alloc& __one, _Alloc& __two)
    { __alloc_on_move(__one, __two); }

    static bool
    _S_propagate_on_copy_assign()
    { return allocator_traits<_Alloc>::propagate_on_container_copy_assignment::value; }

    static bool
    _S_propagate_on_move_assign()
    { return allocator_traits<_Alloc>::propagate_on_container_move_assignment::value; }

    static bool
    _S_always_equal()
    { return allocator_traits<_Alloc>::is_always_equal::value; }
  };

template<typename _Alloc, typename _Up>
  struct __alloc_rebind_traits
  : public allocator_traits<typename __alloc_rebind<_Alloc, _Up>::type>
  {
  };

}
}
}

#endif
