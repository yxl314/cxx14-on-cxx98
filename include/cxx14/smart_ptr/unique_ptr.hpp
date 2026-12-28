// 原始版权与许可声明（GCC 原文，逐字保留）：
// unique_ptr implementation -*- C++ -*-
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <对应 GCC 6.4 libstdc++ 头>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2008-2016 Free Software Foundation, Inc.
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

#ifndef CXX14_UNIQUE_PTR_H
#define CXX14_UNIQUE_PTR_H 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <cxx14/detail/smart_ptr/hash_include.hpp>
#include <cxx14/detail/smart_ptr/compare_ops.hpp>
#include <cxx14/detail/smart_ptr/unwrap_ref.hpp>
#include <cxx14/detail/smart_ptr/nullptr_marker.hpp>
#include <cxx14/smart_ptr/detail/pre47_compat_include.hpp>
#include <cassert>
#include <algorithm>
#include <functional>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/smart_ptr/detail/default_delete.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/smart_ptr/detail/tuple_include.hpp>

#define CXX14_UNIQUE_PTR_STATIC_ASSERT(cond, tag, msg) \
	CXX14_STATIC_ASSERT_DEPENDENT((cond), tag)

namespace cxx14
{
}

namespace cxx14
{

namespace detail
{
namespace smart_ptr
{

template<typename _B1, typename _B2 = true_type, typename _B3 = true_type,
	 typename _B4 = true_type, typename _B5 = true_type,
	 typename _B6 = true_type>
  struct __and_
  : integral_constant<bool, _B1::value && _B2::value && _B3::value && _B4::value
		  && _B5::value && _B6::value>
  { };

template<typename _B1, typename _B2 = false_type, typename _B3 = false_type,
	 typename _B4 = false_type, typename _B5 = false_type,
	 typename _B6 = false_type>
  struct __or_
  : integral_constant<bool, _B1::value || _B2::value || _B3::value || _B4::value
		  || _B5::value || _B6::value>
  { };

template<typename _B>
  struct __not_ : integral_constant<bool, !_B::value>
  { };

template<typename _Up>
  struct _HasPointer
  {
    template<typename _V>
      static char __test(typename _V::pointer*);

    template<typename _V>
      static char (&__test(...))[2];

    enum { value = sizeof(__test<_Up>(0)) == 1 };
  };

template<typename _Del, typename _Tp, bool = _HasPointer<_Del>::value>
  struct _PointerOf
  { typedef _Tp* type; };

template<typename _Del, typename _Tp>
  struct _PointerOf<_Del, _Tp, true>
  { typedef typename _Del::pointer type; };

template<typename _Up>
  struct _Is_null_pointer_const : false_type
  { };

template<>
  struct _Is_null_pointer_const<int> : true_type
  { };

template<>
  struct _Is_null_pointer_const<long> : true_type
  { };

template<typename _Up>
  struct _Is_nullptr_t
  : __and_<is_fundamental<_Up>, __not_<is_void<_Up> >,
	   __not_<is_arithmetic<_Up> > >
  { };

struct _Nullptr_ctor_tag { };

template<typename _Up>
  struct _Nullptr_ctor_enable
  : ::cxx14::enable_if< _Is_nullptr_t<_Up>::value, _Nullptr_ctor_tag >
  { };

template<typename _T1, typename _T2>
  struct _Ref_tuple
  {
    _T1 _M_first;
    _T2 _M_second;

    _Ref_tuple(_T1 __a, _T2 __b) : _M_first(__a), _M_second(__b) { }
  };

template<typename _T1, typename _T2>
  inline void
  swap(_Ref_tuple<_T1, _T2>& __a, _Ref_tuple<_T1, _T2>& __b)
  {
    std::swap(__a._M_first, __b._M_first);
    std::swap(__a._M_second, __b._M_second);
  }

template<int _I, typename _T1, typename _T2>
  struct _Ref_tuple_get;

template<typename _T1, typename _T2>
  struct _Ref_tuple_get<0, _T1, _T2>
  {
    static _T1& get(_Ref_tuple<_T1, _T2>& __t) { return __t._M_first; }
    static const _T1& get(const _Ref_tuple<_T1, _T2>& __t) { return __t._M_first; }
  };

template<typename _T1, typename _T2>
  struct _Ref_tuple_get<1, _T1, _T2>
  {
    static _T2 get(_Ref_tuple<_T1, _T2>& __t) { return __t._M_second; }
    static _T2 get(const _Ref_tuple<_T1, _T2>& __t) { return __t._M_second; }
  };

template<int _I, typename _T1, typename _T2>
  struct _Ref_tuple_ref;

template<typename _T1, typename _T2>
  struct _Ref_tuple_ref<0, _T1, _T2> { typedef _T1& type; };

template<typename _T1, typename _T2>
  struct _Ref_tuple_ref<1, _T1, _T2> { typedef _T2 type; };

template<int _I, typename _T1, typename _T2>
  struct _Ref_tuple_cref;

template<typename _T1, typename _T2>
  struct _Ref_tuple_cref<0, _T1, _T2> { typedef const _T1& type; };

template<typename _T1, typename _T2>
  struct _Ref_tuple_cref<1, _T1, _T2> { typedef _T2 type; };

template<typename _T1, typename _T2, bool = is_reference<_T2>::value>
  struct _Tuple_equiv
  { typedef cxx14::tuple<_T1, _T2> type; };

template<typename _T1, typename _T2>
  struct _Tuple_equiv<_T1, _T2, true>
  { typedef _Ref_tuple<_T1, _T2> type; };

template<typename _Dp, bool = is_reference<_Dp>::value>
  struct _Deleter_arg
  { typedef const _Dp& type; };

template<typename _Dp>
  struct _Deleter_arg<_Dp, true>
  { typedef _Dp type; };

template<typename _Dp, bool = is_reference<_Dp>::value>
  struct _Const_deleter_ref
  { typedef const _Dp& type; };

template<typename _Dp>
  struct _Const_deleter_ref<_Dp, true>
  { typedef _Dp type; };

}
}

using detail::smart_ptr::__and_;
using detail::smart_ptr::__or_;
using detail::smart_ptr::__not_;
using detail::smart_ptr::_Is_null_pointer_const;

template<int _I, typename _T1, typename _T2>
  inline typename detail::smart_ptr::_Ref_tuple_ref<_I, _T1, _T2>::type
  get(detail::smart_ptr::_Ref_tuple<_T1, _T2>& __t)
  { return detail::smart_ptr::_Ref_tuple_get<_I, _T1, _T2>::get(__t); }

template<int _I, typename _T1, typename _T2>
  inline typename detail::smart_ptr::_Ref_tuple_cref<_I, _T1, _T2>::type
  get(const detail::smart_ptr::_Ref_tuple<_T1, _T2>& __t)
  { return detail::smart_ptr::_Ref_tuple_get<_I, _T1, _T2>::get(__t); }

using std::size_t;


  namespace detail
  {
  namespace smart_ptr
  {
  template<typename _Pointer, typename _Dp>
    struct _Unique_ptr_ops
    {
      typedef _Pointer pointer;
      typedef typename _Tuple_equiv<pointer, _Dp>::type __tuple_type;
      typedef typename add_lvalue_reference<_Dp>::type deleter_ref;
      typedef typename _Const_deleter_ref<_Dp>::type const_deleter_ref;

      static pointer
      get(const __tuple_type& __t)
      { return cxx14::get<0>(__t); }

      static deleter_ref
      get_deleter(__tuple_type& __t)
      { return cxx14::get<1>(__t); }

      static const_deleter_ref
      get_deleter(const __tuple_type& __t)
      { return cxx14::get<1>(__t); }

      static pointer
      release(__tuple_type& __t)
      {
	pointer __p = cxx14::get<0>(__t);
	cxx14::get<0>(__t) = pointer();
	return __p;
      }

      static void
      destroy(__tuple_type& __t)
      {
	pointer& __ptr = cxx14::get<0>(__t);
	if (__ptr != pointer())
	  cxx14::get<1>(__t)(__ptr);
	__ptr = pointer();
      }

      static void
      reset(__tuple_type& __t, pointer __p)
      {
	pointer __old = cxx14::get<0>(__t);
	cxx14::get<0>(__t) = pointer();
	if (__old != pointer())
	  cxx14::get<1>(__t)(__old);
	cxx14::get<0>(__t) = __p;
      }

      static void
      swap_storage(__tuple_type& __a, __tuple_type& __b)
      {
	using std::swap;
	swap(__a, __b);
      }

      static void
      move_from(__tuple_type& __t, __tuple_type& __u)
      {
	cxx14::get<0>(__t) = cxx14::get<0>(__u);
	cxx14::get<0>(__u) = pointer();
      }

      template<typename _Other>
	static void
	adopt(__tuple_type& __t, _Other& __src)
	{
	  cxx14::get<0>(__t) = __src.get();
	  __src.release();
	}

      template<typename _Other>
	static void
	adopt_from(__tuple_type& __t, _Other& __src)
	{
	  reset(__t, __src.release());
	  cxx14::get<1>(__t) = __src.get_deleter();
	}

      static void
      assign_from(__tuple_type& __t, __tuple_type& __u)
      {
	reset(__t, release(__u));
	cxx14::get<1>(__t) = cxx14::get<1>(__u);
      }

      static bool
      is_nonnull(const __tuple_type& __t)
      { return cxx14::get<0>(__t) == pointer() ? false : true; }
    };
  }
  }

  template <typename _Tp, typename _Dp = default_delete<_Tp> >
    class unique_ptr
    {
      class _Pointer
      {
	template<typename _Up>
	  static typename _Up::pointer __test(typename _Up::pointer*);

	template<typename _Up>
	  static _Tp* __test(...);

	typedef typename remove_reference<_Dp>::type _Del;

      public:
	typedef typename detail::smart_ptr::_PointerOf<_Del, _Tp>::type type;
      };

      typedef typename detail::smart_ptr::_Tuple_equiv<typename _Pointer::type, _Dp>::type __tuple_type;
      __tuple_type                                      _M_t;
      typedef detail::smart_ptr::_Unique_ptr_ops<typename _Pointer::type, _Dp> _Ops;

    public:
      typedef typename _Pointer::type   pointer;
      typedef _Tp                       element_type;
      typedef _Dp                       deleter_type;


      template<typename _Up, typename _Ep>
	struct __safe_conversion_up
	: __and_<
	        is_convertible<typename unique_ptr<_Up, _Ep>::pointer, pointer>,
                __not_<is_array<_Up> >,
                __or_<__and_<is_reference<deleter_type>,
                             is_same<deleter_type, _Ep> >,
                      __and_<__not_<is_reference<deleter_type> >,
                             is_convertible<_Ep, deleter_type> >
                >
              >
	{ };

      CXX14_DETAIL_CONSTEXPR unique_ptr() CXX14_DETAIL_NOEXCEPT
      : _M_t()
      { CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_pointer<deleter_type>::value, uptr_no_fn_ptr,
		     "constructed with null function pointer deleter"); }

      template<typename _Up>
	CXX14_DETAIL_CONSTEXPR
	unique_ptr(_Up,
		   typename detail::smart_ptr::_Nullptr_ctor_enable<_Up>::type
		   = detail::smart_ptr::_Nullptr_ctor_tag())
	CXX14_DETAIL_NOEXCEPT
	: _M_t()
	{ CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_pointer<deleter_type>::value, uptr_nullptr_ctor,
		     "constructed with null function pointer deleter"); }

      explicit
      unique_ptr(pointer __p) CXX14_DETAIL_NOEXCEPT
      : _M_t()
      {
	cxx14::get<0>(_M_t) = __p;
	CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_pointer<deleter_type>::value, uptr_no_fn_ptr2,
		     "constructed with null function pointer deleter");
      }

      unique_ptr(pointer __p,
	  typename detail::smart_ptr::_Deleter_arg<_Dp>::type __d) CXX14_DETAIL_NOEXCEPT
      : _M_t(__p, __d) { }

      unique_ptr(pointer __p,
	  const cxx14::tag<typename remove_reference<deleter_type>::type>& __d) CXX14_DETAIL_NOEXCEPT
      : _M_t(__p, __d.get())
      { CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_reference<deleter_type>::value, uptr_rvalue_del,
		      "rvalue deleter bound to reference"); }

      unique_ptr(const cxx14::tag<unique_ptr>& __u) CXX14_DETAIL_NOEXCEPT
      : _M_t(pointer(), __u.get().get_deleter())
      {
	_Ops::move_from(_M_t, __u.get()._M_t);
      }

      template<typename _Up, typename _Ep>
	unique_ptr(const cxx14::tag<unique_ptr<_Up, _Ep> >& __u,
		   typename enable_if<
		     __and_<
		       __safe_conversion_up<_Up, _Ep>,
		       typename conditional<is_reference<_Dp>::value,
					    is_same<_Ep, _Dp>,
					    is_convertible<_Ep, _Dp> >::type
		     >::value>::type* = 0) CXX14_DETAIL_NOEXCEPT
	: _M_t(pointer(), __u.get().get_deleter())
	{
	  _Ops::adopt(_M_t, __u.get());
	}


      ~unique_ptr() CXX14_DETAIL_NOEXCEPT
      {
	_Ops::destroy(_M_t);
      }

      unique_ptr&
      operator=(const cxx14::tag<unique_ptr>& __u) CXX14_DETAIL_NOEXCEPT
      {
	_Ops::assign_from(_M_t, __u.get()._M_t);
	return *this;
      }

      template<typename _Up, typename _Ep>
        typename enable_if< __and_<
          __safe_conversion_up<_Up, _Ep>,
          is_convertible<_Ep, deleter_type>
          >::value,
          unique_ptr&>::type
	operator=(const cxx14::tag<unique_ptr<_Up, _Ep> >& __u) CXX14_DETAIL_NOEXCEPT
	{
	  _Ops::adopt_from(_M_t, __u.get());
	  return *this;
	}

      unique_ptr&
      operator=(detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
      {
	reset();
	return *this;
      }

      typename add_lvalue_reference<element_type>::type
      operator*() const
      {
	assert(get() != pointer());
	return *get();
      }

      pointer
      operator->() const CXX14_DETAIL_NOEXCEPT
      {
	return get();
      }

      pointer
      get() const CXX14_DETAIL_NOEXCEPT
      { return _Ops::get(_M_t); }

      typename add_lvalue_reference<deleter_type>::type
      get_deleter() CXX14_DETAIL_NOEXCEPT
      { return _Ops::get_deleter(_M_t); }

      typename detail::smart_ptr::_Const_deleter_ref<deleter_type>::type
      get_deleter() const CXX14_DETAIL_NOEXCEPT
      { return _Ops::get_deleter(_M_t); }

      typedef void (unique_ptr::*_UnspecifiedBoolType)() const;
      operator _UnspecifiedBoolType() const CXX14_DETAIL_NOEXCEPT
      { return _M_bool() ? &unique_ptr::_M_bool_dummy : 0; }

      pointer
      release() CXX14_DETAIL_NOEXCEPT
      { return _Ops::release(_M_t); }

      void
      reset(pointer __p = pointer()) CXX14_DETAIL_NOEXCEPT
      { _Ops::reset(_M_t, __p); }

      void
      swap(unique_ptr& __u) CXX14_DETAIL_NOEXCEPT
      { _Ops::swap_storage(_M_t, __u._M_t); }

    private:
      bool
      _M_bool() const
      { return _Ops::is_nonnull(_M_t); }

      void
      _M_bool_dummy() const { }

      unique_ptr(const unique_ptr&);
      unique_ptr& operator=(const unique_ptr&);
  };

  template<typename _Tp, typename _Dp>
    class unique_ptr<_Tp[], _Dp>
    {
      class _Pointer
      {
	template<typename _Up>
	  static typename _Up::pointer __test(typename _Up::pointer*);

	template<typename _Up>
	  static _Tp* __test(...);

	typedef typename remove_reference<_Dp>::type _Del;

      public:
	typedef typename detail::smart_ptr::_PointerOf<_Del, _Tp>::type type;
      };

      typedef typename detail::smart_ptr::_Tuple_equiv<typename _Pointer::type, _Dp>::type __tuple_type;
      __tuple_type                                      _M_t;
      typedef detail::smart_ptr::_Unique_ptr_ops<typename _Pointer::type, _Dp> _Ops;

      template<typename _Up>
	struct __rm_cv
	{ typedef typename remove_cv<_Up>::type type; };

      template<typename _Up>
	struct __is_derived_Tp
	  : __and_< is_base_of<_Tp, _Up>,
		    __not_<is_same<typename __rm_cv<_Tp>::type,
				   typename __rm_cv<_Up>::type> > >
	{ };


    public:
      typedef typename _Pointer::type	pointer;
      typedef _Tp		 	element_type;
      typedef _Dp                       deleter_type;

      template<typename _Up, typename _Ep,
               typename _Up_up = unique_ptr<_Up, _Ep>,
	       typename _Up_element_type = typename _Up_up::element_type>
	struct __safe_conversion_up
	: __and_<
          is_array<_Up>,
          is_same<pointer, element_type*>,
          is_same<typename _Up_up::pointer, _Up_element_type*>,
          is_convertible<_Up_element_type(*)[], element_type(*)[]>,
          __or_<__and_<is_reference<deleter_type>, is_same<deleter_type, _Ep> >,
                __and_<__not_<is_reference<deleter_type> >,
                       is_convertible<_Ep, deleter_type> > >
        >
	{ };

      template<typename _Up>
	struct __safe_conversion_raw
	: __and_<
          __or_<__or_<is_same<_Up, pointer>,
                      _Is_null_pointer_const<_Up> >,
                __and_<is_pointer<_Up>,
                       is_same<pointer, element_type*>,
                       is_convertible<
                         typename remove_pointer<_Up>::type(*)[],
                         element_type(*)[]>
                >
          >
        >
	{ };

      template<typename _Up>
        static pointer
        _S_to_pointer(_Up __p, false_type)
        { return __p; }

      template<typename _Up>
        static pointer
        _S_to_pointer(_Up, true_type)
        { return pointer(); }

      template<typename _Up>
        static pointer
        _S_to_pointer(_Up __p)
        { return _S_to_pointer(__p, _Is_null_pointer_const<_Up>()); }

      CXX14_DETAIL_CONSTEXPR unique_ptr() CXX14_DETAIL_NOEXCEPT
      : _M_t()
      { CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_pointer<deleter_type>::value, uptr_arr_no_fn_ptr,
		      "constructed with null function pointer deleter"); }

      template<typename _Up>
	CXX14_DETAIL_CONSTEXPR
	unique_ptr(_Up,
		   typename detail::smart_ptr::_Nullptr_ctor_enable<_Up>::type
		   = detail::smart_ptr::_Nullptr_ctor_tag())
	CXX14_DETAIL_NOEXCEPT
      : _M_t()
      { CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_pointer<deleter_type>::value, uptr_arr_nullptr_ctor,
		      "constructed with null function pointer deleter"); }

      template<typename _Up,
               typename = typename enable_if<
                 __safe_conversion_raw<_Up>::value, bool>::type>
        struct _Raw_enable
        { typedef void type; };

      template<typename _Up,
               typename = typename enable_if<
                 __or_<__safe_conversion_raw<_Up>,
                       detail::smart_ptr::_Is_nullptr_t<_Up> >::value,
                 bool>::type>
        struct _Raw_enable_del
        { typedef void type; };

      template<typename _Up>
      explicit
      unique_ptr(_Up __p, typename _Raw_enable<_Up>::type* = 0) CXX14_DETAIL_NOEXCEPT
      : _M_t(_S_to_pointer(__p), deleter_type())
      { CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_pointer<deleter_type>::value, uptr_arr_ptr_ctor,
		      "constructed with null function pointer deleter"); }

      template<typename _Up>
      unique_ptr(_Up __p,
                 typename detail::smart_ptr::_Deleter_arg<_Dp>::type __d,
		 typename _Raw_enable_del<_Up>::type* = 0) CXX14_DETAIL_NOEXCEPT
      : _M_t(_S_to_pointer(__p), __d) { }

      template<typename _Up>
      unique_ptr(_Up __p, typename
		 cxx14::tag<typename remove_reference<deleter_type>::type> const& __d,
		 typename _Raw_enable_del<_Up>::type* = 0) CXX14_DETAIL_NOEXCEPT
      : _M_t(_S_to_pointer(__p), __d.get())
      { CXX14_UNIQUE_PTR_STATIC_ASSERT(!is_reference<deleter_type>::value, uptr_arr_rvalue2,
		      "rvalue deleter bound to reference"); }

      unique_ptr(const cxx14::tag<unique_ptr>& __u) CXX14_DETAIL_NOEXCEPT
      : _M_t(pointer(), __u.get().get_deleter())
      {
	_Ops::move_from(_M_t, __u.get()._M_t);
      }

      template<typename _Up, typename _Ep>
	unique_ptr(const cxx14::tag<unique_ptr<_Up, _Ep> >& __u,
		   typename enable_if<
		     __safe_conversion_up<_Up, _Ep>::value>::type* = 0) CXX14_DETAIL_NOEXCEPT
	: _M_t(pointer(), __u.get().get_deleter())
	{
	  _Ops::adopt(_M_t, __u.get());
	}

      ~unique_ptr()
      {
	_Ops::destroy(_M_t);
      }

      unique_ptr&
      operator=(const cxx14::tag<unique_ptr>& __u) CXX14_DETAIL_NOEXCEPT
      {
	_Ops::assign_from(_M_t, __u.get()._M_t);
	return *this;
      }

      template<typename _Up, typename _Ep>
	typename
	enable_if<__and_<__safe_conversion_up<_Up, _Ep>,
                         is_convertible<_Ep, deleter_type>
                  >::value,
                  unique_ptr&>::type
	operator=(const cxx14::tag<unique_ptr<_Up, _Ep> >& __u) CXX14_DETAIL_NOEXCEPT
	{
	  _Ops::adopt_from(_M_t, __u.get());
	  return *this;
	}

      unique_ptr&
      operator=(detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
      {
	reset();
	return *this;
      }

      typename cxx14::add_lvalue_reference<element_type>::type
      operator[](size_t __i) const
      {
	assert(get() != pointer());
	return get()[__i];
      }

      pointer
      get() const CXX14_DETAIL_NOEXCEPT
      { return _Ops::get(_M_t); }

      typename add_lvalue_reference<deleter_type>::type
      get_deleter() CXX14_DETAIL_NOEXCEPT
      { return _Ops::get_deleter(_M_t); }

      typename detail::smart_ptr::_Const_deleter_ref<deleter_type>::type
      get_deleter() const CXX14_DETAIL_NOEXCEPT
      { return _Ops::get_deleter(_M_t); }

      typedef void (unique_ptr::*_UnspecifiedBoolType)() const;
      operator _UnspecifiedBoolType() const CXX14_DETAIL_NOEXCEPT
      { return _M_bool() ? &unique_ptr::_M_bool_dummy : 0; }

      pointer
      release() CXX14_DETAIL_NOEXCEPT
      { return _Ops::release(_M_t); }

      template <typename _Up,
                typename = typename enable_if<
                  __or_<is_same<_Up, pointer>,
                        __and_<is_same<pointer, element_type*>,
                               is_pointer<_Up>,
                               is_convertible<
                                 typename remove_pointer<_Up>::type(*)[],
                                 element_type(*)[]
                               >
                        >
                  >::value>::type>
        struct _Reset_enable
        { typedef void type; };

      template <typename _Up>
      void
      reset(_Up __p, typename _Reset_enable<_Up>::type* = 0) CXX14_DETAIL_NOEXCEPT
      { _Ops::reset(_M_t, pointer(__p)); }

      void reset(detail::smart_ptr::nullptr_t = 0) CXX14_DETAIL_NOEXCEPT
      {
        reset(pointer());
      }

      void
      swap(unique_ptr& __u) CXX14_DETAIL_NOEXCEPT
      { _Ops::swap_storage(_M_t, __u._M_t); }

    private:
      bool
      _M_bool() const
      { return _Ops::is_nonnull(_M_t); }

      void
      _M_bool_dummy() const { }

      unique_ptr(const unique_ptr&);
      unique_ptr& operator=(const unique_ptr&);
    };

  template<typename _Tp, typename _Dp>
    inline void
    swap(unique_ptr<_Tp, _Dp>& __x,
	 unique_ptr<_Tp, _Dp>& __y) CXX14_DETAIL_NOEXCEPT
    { __x.swap(__y); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator==(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return detail::smart_ptr_compare::eq_ptr(__x.get(), __y.get()); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator==(const unique_ptr<_Tp, _Dp>& __x, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::eq_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator==(detail::smart_ptr::nullptr_t, const unique_ptr<_Tp, _Dp>& __x) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::eq_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator!=(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return detail::smart_ptr_compare::ne_ptr(__x.get(), __y.get()); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator!=(const unique_ptr<_Tp, _Dp>& __x, detail::smart_ptr::nullptr_t) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::ne_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator!=(detail::smart_ptr::nullptr_t, const unique_ptr<_Tp, _Dp>& __x) CXX14_DETAIL_NOEXCEPT
    { return detail::smart_ptr_compare::ne_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator<(const unique_ptr<_Tp, _Dp>& __x,
	      const unique_ptr<_Up, _Ep>& __y)
    { return detail::smart_ptr_compare::lt_ptr(__x.get(), __y.get()); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator<(const unique_ptr<_Tp, _Dp>& __x, detail::smart_ptr::nullptr_t)
    { return detail::smart_ptr_compare::lt_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator<(detail::smart_ptr::nullptr_t, const unique_ptr<_Tp, _Dp>& __x)
    { return detail::smart_ptr_compare::lt_null_ptr_rev(__x.get(), 0); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator<=(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return detail::smart_ptr_compare::le_ptr(__x.get(), __y.get()); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator<=(const unique_ptr<_Tp, _Dp>& __x, detail::smart_ptr::nullptr_t)
    { return detail::smart_ptr_compare::le_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator<=(detail::smart_ptr::nullptr_t, const unique_ptr<_Tp, _Dp>& __x)
    { return detail::smart_ptr_compare::le_null_ptr_rev(__x.get(), 0); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator>(const unique_ptr<_Tp, _Dp>& __x,
	      const unique_ptr<_Up, _Ep>& __y)
    { return detail::smart_ptr_compare::gt_ptr(__x.get(), __y.get()); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator>(const unique_ptr<_Tp, _Dp>& __x, detail::smart_ptr::nullptr_t)
    { return detail::smart_ptr_compare::gt_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator>(detail::smart_ptr::nullptr_t, const unique_ptr<_Tp, _Dp>& __x)
    { return detail::smart_ptr_compare::gt_null_ptr_rev(__x.get(), 0); }

  template<typename _Tp, typename _Dp,
	   typename _Up, typename _Ep>
    inline bool
    operator>=(const unique_ptr<_Tp, _Dp>& __x,
	       const unique_ptr<_Up, _Ep>& __y)
    { return detail::smart_ptr_compare::ge_ptr(__x.get(), __y.get()); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator>=(const unique_ptr<_Tp, _Dp>& __x, detail::smart_ptr::nullptr_t)
    { return detail::smart_ptr_compare::ge_null_ptr(__x.get(), 0); }

  template<typename _Tp, typename _Dp>
    inline bool
    operator>=(detail::smart_ptr::nullptr_t, const unique_ptr<_Tp, _Dp>& __x)
    { return detail::smart_ptr_compare::ge_null_ptr_rev(__x.get(), 0); }

  template<typename _Tp, typename _Dp>
    struct hash<unique_ptr<_Tp, _Dp> >
    : public detail::container::__hash_base<size_t, unique_ptr<_Tp, _Dp> >
    {
      size_t
      operator()(const unique_ptr<_Tp, _Dp>& __u) const CXX14_DETAIL_NOEXCEPT
      {
	typedef unique_ptr<_Tp, _Dp> _UP;
	return cxx14::hash<typename _UP::pointer>()(__u.get());
      }
    };

  template<typename _Tp>
    struct _MakeUniq
    { typedef unique_ptr<_Tp> __single_object; };

  template<typename _Tp>
    struct _MakeUniq<_Tp[]>
    { typedef unique_ptr<_Tp[]> __array; };

  template<typename _Tp, size_t _Bound>
    struct _MakeUniq<_Tp[_Bound]>
    { struct __invalid_type { }; };

  template<typename _Tp>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique()
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      __obj __p(
	cxx14::variadic::construct<_Tp, cxx14::null_type>::apply());
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp, typename _A1>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef typename _Unwrap1::type _U1;
      typedef CXX14_TYPELIST_1(_U1) __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1)));
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp, typename _A1, typename _A2>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A2> _Unwrap2;
      typedef typename _Unwrap1::type _U1;
      typedef typename _Unwrap2::type _U2;
      typedef CXX14_TYPELIST_2(_U1, _U2) __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1), _Unwrap2::apply(__a2)));
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A2> _Unwrap2;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A3> _Unwrap3;
      typedef typename _Unwrap1::type _U1;
      typedef typename _Unwrap2::type _U2;
      typedef typename _Unwrap3::type _U3;
      typedef CXX14_TYPELIST_3(_U1, _U2, _U3) __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1), _Unwrap2::apply(__a2), _Unwrap3::apply(__a3)));
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A2> _Unwrap2;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A3> _Unwrap3;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A4> _Unwrap4;
      typedef typename _Unwrap1::type _U1;
      typedef typename _Unwrap2::type _U2;
      typedef typename _Unwrap3::type _U3;
      typedef typename _Unwrap4::type _U4;
      typedef CXX14_TYPELIST_4(_U1, _U2, _U3, _U4) __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1), _Unwrap2::apply(__a2), _Unwrap3::apply(__a3), _Unwrap4::apply(__a4)));
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4, typename _A5>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A2> _Unwrap2;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A3> _Unwrap3;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A4> _Unwrap4;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A5> _Unwrap5;
      typedef typename _Unwrap1::type _U1;
      typedef typename _Unwrap2::type _U2;
      typedef typename _Unwrap3::type _U3;
      typedef typename _Unwrap4::type _U4;
      typedef typename _Unwrap5::type _U5;
      typedef CXX14_TYPELIST_5(_U1, _U2, _U3, _U4, _U5) __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1), _Unwrap2::apply(__a2), _Unwrap3::apply(__a3), _Unwrap4::apply(__a4), _Unwrap5::apply(__a5)));
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4, typename _A5, typename _A6>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A2> _Unwrap2;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A3> _Unwrap3;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A4> _Unwrap4;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A5> _Unwrap5;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A6> _Unwrap6;
      typedef typename _Unwrap1::type _U1;
      typedef typename _Unwrap2::type _U2;
      typedef typename _Unwrap3::type _U3;
      typedef typename _Unwrap4::type _U4;
      typedef typename _Unwrap5::type _U5;
      typedef typename _Unwrap6::type _U6;
      typedef typename concat<CXX14_TYPELIST_5(_U1, _U2, _U3, _U4, _U5),
			      CXX14_TYPELIST_1(_U6) >::type __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1), _Unwrap2::apply(__a2), _Unwrap3::apply(__a3), _Unwrap4::apply(__a4), _Unwrap5::apply(__a5), _Unwrap6::apply(__a6)));
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4, typename _A5, typename _A6, typename _A7>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6,
		const _A7& __a7)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A2> _Unwrap2;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A3> _Unwrap3;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A4> _Unwrap4;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A5> _Unwrap5;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A6> _Unwrap6;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A7> _Unwrap7;
      typedef typename _Unwrap1::type _U1;
      typedef typename _Unwrap2::type _U2;
      typedef typename _Unwrap3::type _U3;
      typedef typename _Unwrap4::type _U4;
      typedef typename _Unwrap5::type _U5;
      typedef typename _Unwrap6::type _U6;
      typedef typename _Unwrap7::type _U7;
      typedef typename concat<CXX14_TYPELIST_5(_U1, _U2, _U3, _U4, _U5),
			      CXX14_TYPELIST_2(_U6, _U7) >::type __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1), _Unwrap2::apply(__a2), _Unwrap3::apply(__a3), _Unwrap4::apply(__a4), _Unwrap5::apply(__a5), _Unwrap6::apply(__a6), _Unwrap7::apply(__a7)));
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp, typename _A1, typename _A2, typename _A3,
	   typename _A4, typename _A5, typename _A6, typename _A7,
	   typename _A8>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__single_object>
    make_unique(const _A1& __a1, const _A2& __a2, const _A3& __a3,
		const _A4& __a4, const _A5& __a5, const _A6& __a6,
		const _A7& __a7, const _A8& __a8)
    {
      typedef typename _MakeUniq<_Tp>::__single_object __obj;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A1> _Unwrap1;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A2> _Unwrap2;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A3> _Unwrap3;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A4> _Unwrap4;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A5> _Unwrap5;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A6> _Unwrap6;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A7> _Unwrap7;
      typedef cxx14::detail::smart_ptr::_Unwrap_ref<_A8> _Unwrap8;
      typedef typename _Unwrap1::type _U1;
      typedef typename _Unwrap2::type _U2;
      typedef typename _Unwrap3::type _U3;
      typedef typename _Unwrap4::type _U4;
      typedef typename _Unwrap5::type _U5;
      typedef typename _Unwrap6::type _U6;
      typedef typename _Unwrap7::type _U7;
      typedef typename _Unwrap8::type _U8;
      typedef typename concat<CXX14_TYPELIST_5(_U1, _U2, _U3, _U4, _U5),
			      CXX14_TYPELIST_3(_U6, _U7, _U8) >::type __args;
      __obj __p(
	variadic::construct<_Tp, __args>::apply(_Unwrap1::apply(__a1), _Unwrap2::apply(__a2), _Unwrap3::apply(__a3), _Unwrap4::apply(__a4), _Unwrap5::apply(__a5), _Unwrap6::apply(__a6), _Unwrap7::apply(__a7), _Unwrap8::apply(__a8)));
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp>
    inline cxx14::rvalue<typename _MakeUniq<_Tp>::__array>
    make_unique(size_t __num)
    {
      typedef typename _MakeUniq<_Tp>::__array __obj;
      typedef typename remove_extent<_Tp>::type __elem;
      __obj __p(new __elem[__num]());
      return cxx14::rvalue<__obj>(__p);
    }

  template<typename _Tp>
    inline typename _MakeUniq<_Tp>::__invalid_type
    make_unique(...)
    {
      CXX14_STATIC_ASSERT_DEPENDENT((sizeof(_Tp) == 0),
			  make_unique_for_array_of_known_bound_is_disabled);
      typedef typename _MakeUniq<_Tp>::__invalid_type __invalid;
      return __invalid();
    }

  namespace memory
  {
  using ::cxx14::make_unique;
  }


}


#endif

#undef CXX14_UNIQUE_PTR_STATIC_ASSERT
